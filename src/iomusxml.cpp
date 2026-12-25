/////////////////////////////////////////////////////////////////////////////
// Name:        iomusxml.cpp
// Author:      Laurent Pugin and Klaus Rettinghaus
// Created:     22/09/2015
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#include "iomusxml.h"

//----------------------------------------------------------------------------

#include <algorithm>
#include <cassert>
#include <climits>
#include <cmath>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <numeric>
#include <optional>
#include <regex>
#include <set>
#include <sstream>
#include <tuple>

//----------------------------------------------------------------------------

#include "accid.h"
#include "arpeg.h"
#include "beam.h"
#include "beamspan.h"
#include "beatrpt.h"
#include "bracketspan.h"
#include "breath.h"
#include "btrem.h"
#include "caesura.h"
#include "chord.h"
#include "clef.h"
#include "comparison.h"
#include "course.h"
#include "customtuning.h"
#include "dir.h"
#include "doc.h"
#include "dynam.h"
#include "ending.h"
#include "f.h"
#include "fb.h"
#include "fermata.h"
#include "fing.h"
#include "ftrem.h"
#include "gliss.h"
#include "grpsym.h"
#include "hairpin.h"
#include "harm.h"
#include "instrdef.h"
#include "keyaccid.h"
#include "keysig.h"
#include "label.h"
#include "labelabbr.h"
#include "layer.h"
#include "lb.h"
#include "lv.h"
#include "mdiv.h"
#include "measure.h"
#include "metersiggrp.h"
#include "mnum.h"
#include "mordent.h"
#include "mrest.h"
#include "mrpt.h"
#include "mspace.h"
#include "multirest.h"
#include "note.h"
#include "octave.h"
#include "pb.h"
#include "pedal.h"
#include "pgfoot.h"
#include "pghead.h"
#include "reh.h"
#include "rend.h"
#include "repeatmark.h"
#include "rest.h"
#include "sb.h"
#include "score.h"
#include "scoredef.h"
#include "section.h"
#include "slur.h"
#include "smufl.h"
#include "space.h"
#include "staff.h"
#include "staffdef.h"
#include "staffgrp.h"
#include "syl.h"
#include "tabdursym.h"
#include "tabgrp.h"
#include "tempo.h"
#include "text.h"
#include "tie.h"
#include "trill.h"
#include "tuning.h"
#include "tuplet.h"
#include "turn.h"
#include "verse.h"
#include "vrv.h"

namespace vrv {

// The node the path [query] selects from [context], [value] given to the path as its variable $value (a part's id, a
// volta's number). The file's text was pasted between the path's quotes: one that held an apostrophe, or was cut at
// 2047 bytes (RC355), made a path that does not parse, and pugixml's exception ended the process. MuseNote patch 249,
// RC356.
static pugi::xpath_node SelectWithValue(const pugi::xml_node &context, const char *query, const std::string &value)
{
    pugi::xpath_variable_set variables;
    if (!variables.set("value", value.c_str())) {
        LogError("MusicXML import: '%s' could not be given to the path %s", value.c_str(), query);
        return pugi::xpath_node();
    }
    return context.select_node(query, &variables);
}

// Using flags mordent can be easily visualized with the value. E.g.
// 0x212 - approach and depart are both below and form is normal
// APPR_Below | FORM_Normal | DEP_Below
enum MordentExtSymbolFlags {
    APPR_Above = 0x100,
    APPR_Below = 0x200,
    FORM_Normal = 0x10,
    FORM_Inverted = 0x20,
    DEP_Above = 0x1,
    DEP_Below = 0x2
};

enum class MetronomeElements { BEAT_UNIT, BEAT_UNIT_DOT, PER_MINUTE, SEPARATOR };

//----------------------------------------------------------------------------
// MusicXmlInput
//----------------------------------------------------------------------------

MusicXmlInput::MusicXmlInput(Doc *doc) : Input(doc) {}

MusicXmlInput::~MusicXmlInput()
{
    // Clean the collected garbage
    for (Object *object : m_garbage) {
        delete object;
    }
}

#ifndef NO_MUSICXML_SUPPORT

bool MusicXmlInput::Import(const std::string &musicxml)
{
    try {
        m_doc->Reset();
        m_doc->SetType(Raw);
        pugi::xml_document xmlDoc;
        xmlDoc.load_string(musicxml.c_str());
        pugi::xml_node root = xmlDoc.first_child();
        return ReadMusicXml(root);
    }
    catch (char *str) {
        LogError("%s", str);
        return false;
    }
}

//////////////////////////////////////////////////////////////////////////////
// XML helpers

bool MusicXmlInput::HasAttributeWithValue(
    const pugi::xml_node node, const std::string &attribute, const std::string &value) const
{
    assert(node);

    if (node.attribute(attribute.c_str()).value() == value) {
        return true;
    }
    return false;
}

bool MusicXmlInput::IsElement(const pugi::xml_node node, const std::string &name) const
{
    assert(node);

    if (std::string(node.name()) == name) {
        return true;
    }
    return false;
}

bool MusicXmlInput::HasContentWithValue(const pugi::xml_node node, const std::string &value) const
{
    assert(node);

    if (GetContent(node) == value) {
        return true;
    }
    return false;
}

std::string MusicXmlInput::GetContent(const pugi::xml_node node) const
{
    assert(node);

    if (node.text()) {
        return std::string(node.text().as_string());
    }
    return "";
}

std::string MusicXmlInput::GetContentOfChild(const pugi::xml_node node, const std::string &child) const
{
    pugi::xpath_node childNode = node.select_node(child.c_str());
    if (childNode.node()) {
        return GetContent(childNode.node());
    }
    return "";
}

void MusicXmlInput::ProcessClefChangeQueue(Section *section)
{
    while (!m_clefChangeQueue.empty()) {
        musicxml::ClefChange clefChange = m_clefChangeQueue.front();
        m_clefChangeQueue.pop_front();
        // MuseNote patch 335 (RC504): every part is read by now, and what is still held of a meter and of divisions is
        // the last bar's: a gap before the clef is filled in its own bar's divisions
        m_ppq = clefChange.m_ppq;
        // The bar of the score the clef's bar went into (by its number it was the first bar with that number:
        // MuseNote RC54)
        Measure *currentMeasure = this->ContentMeasureOf(clefChange.m_measure);
        if (!currentMeasure) {
            LogWarning("MusicXML import: Clef change at measure %s, staff %d, time %d not inserted",
                clefChange.m_measure ? clefChange.m_measure->GetN().c_str() : "", clefChange.m_staff->GetN(),
                clefChange.m_scoreOnset);
            delete clefChange.m_clef;
            continue;
        }
        if (!clefChange.m_scoreOnset && !clefChange.m_afterBarline) {
            Measure *previousMeasure = NULL;
            // First try to check whether current measure already exists in the section. Since *measure might
            // not match with the one in the section, comparison search should be done
            previousMeasure = vrv_cast<Measure *>(section->GetPrevious(currentMeasure, MEASURE));
            if (!previousMeasure) {
                this->AddClefs(currentMeasure, clefChange);
                continue;
            }
            AttNIntegerComparison comparisonStaff(STAFF, clefChange.m_staff->GetN());
            Staff *previousStaff = vrv_cast<Staff *>(previousMeasure->FindDescendantByComparison(&comparisonStaff));
            if (previousStaff == NULL) {
                this->AddClefs(currentMeasure, clefChange);
                continue;
            }
            Layer *previousLayer
                = vrv_cast<Layer *>(previousStaff->FindDescendantByType(LAYER, UNLIMITED_DEPTH, BACKWARD));
            if (previousLayer == NULL) {
                this->AddClefs(currentMeasure, clefChange);
            }
            else {
                // At the end of the previous measure, whatever its length: after any time in it. (The time was one more
                // step than the last meter read, the piece's, holds: in a longer bar the clef stood before its last
                // notes. MuseNote patch 335, RC504.) No bar, since it doesn't matter
                musicxml::ClefChange previousClefChange(NULL, previousStaff, previousLayer, clefChange.m_clef,
                    std::numeric_limits<int>::max(), 0, m_ppq, false);
                this->AddClefs(previousMeasure, previousClefChange);
            }
        }
        else {
            this->AddClefs(currentMeasure, clefChange);
        }
    }
}

void MusicXmlInput::AddClefs(Measure *measure, const musicxml::ClefChange &clefChange)
{
    // For both measure and staff make sure that corresponding staff/layer is actually a child of it
    int idx = measure->GetChildIndex(clefChange.m_staff);
    if (idx != -1) {
        idx = clefChange.m_staff->GetChildIndex(clefChange.m_layer);
        if (!clefChange.m_layer) {
            Layer *firstLayer = vrv_cast<Layer *>(clefChange.m_staff->GetChild(0, LAYER));
            if (firstLayer) {
                this->InsertClefToLayer(clefChange.m_staff, firstLayer, clefChange.m_clef, clefChange.m_scoreOnset);
            }
        }
        else if (idx != -1) {
            this->InsertClefToLayer(clefChange.m_staff, clefChange.m_layer, clefChange.m_clef, clefChange.m_scoreOnset);
        }
        else {
            // If staff doesn't have fitting layer for the clef but has layer with mSpace - this should be a case with
            // cross-staff clef. The clef goes into that time (the mSpace was taken out for it, and the staff's other
            // layers had no clef: MuseNote RC543)
            Object *mSpace = clefChange.m_staff->FindDescendantByType(MSPACE);
            Layer *layer = mSpace ? dynamic_cast<Layer *>(mSpace->GetParent()) : NULL;
            if (!layer) layer = vrv_cast<Layer *>(clefChange.m_staff->GetChild(0, LAYER));
            if (layer) {
                this->InsertClefToLayer(clefChange.m_staff, layer, clefChange.m_clef, clefChange.m_scoreOnset);
            }
        }
    }
}

void MusicXmlInput::InsertClefToLayer(Staff *staff, Layer *layer, Clef *clef, int scoreOnset)
{
    // Since AddClef handles #sameas clef only for the future layers, we need to check any previous existing layers for
    // the same staff to see if we need to insert #sameas clef to them.
    ListOfObjects staffLayers = staff->FindAllDescendantsByType(LAYER, false);
    for (const auto &listLayer : staffLayers) {
        Layer *otherLayer = vrv_cast<Layer *>(listLayer);
        if (m_layerTimes.find(otherLayer) == m_layerTimes.end()) continue;
        this->EndUnseenTimeAt(otherLayer, scoreOnset, listLayer == layer);
        // Get first element for the same (or higher if same is not present) duration
        const auto &start = m_layerTimes.at(otherLayer).lower_bound(scoreOnset);
        // Add either clef or #sameas, depending on the layer we're adding to
        Clef *clefToAdd = NULL;
        if (listLayer == layer) {
            clefToAdd = clef;
        }
        else {
            clefToAdd = new Clef();
            clefToAdd->SetSameas("#" + clef->GetID());
        }

        // In case scoreOnset is 0 - add clef before the first element
        if (!scoreOnset) {
            this->InsertClefIntoObject(start->second, clefToAdd, otherLayer, scoreOnset, false);
        }
        else {
            // If corresponding time couldn't be found (i.e. it's higher than any other duration in the layer) - add
            // clef to the end of the layer
            if (start == m_layerTimes.at(otherLayer).end()) {
                otherLayer->AddChild(clefToAdd);
                m_layerTimes.at(otherLayer).emplace(std::prev(m_layerTimes.at(otherLayer).end())->first, clefToAdd);
            }
            else {
                // Always try to add clefs at the end of current duration, to honor their order in the musicxml
                const int actualScoreOnSet = start->first;
                auto end = m_layerTimes.at(otherLayer).upper_bound(actualScoreOnSet);
                LayerElement *layerElement = (--end)->second;
                this->InsertClefIntoObject(layerElement, clefToAdd, otherLayer, actualScoreOnSet, true);
            }
        }
    }
}

void MusicXmlInput::InsertClefIntoObject(
    Object *layerElement, Clef *clef, Layer *layer, int scoreOnset, bool insertAfter)
{
    if (layerElement->GetParent()->Is(LAYER)) {
        this->InsertClefIntoObject(layer, clef, layerElement, insertAfter);
    }
    else {
        Object *parent = layerElement->GetParent();
        if (parent->Is({ CHORD, FTREM, TABGRP })) {
            this->InsertClefIntoObject(parent->GetParent(), clef, parent, insertAfter);
        }
        else {
            this->InsertClefIntoObject(parent, clef, layerElement, insertAfter);
        }
    }
    if (insertAfter) m_layerTimes.at(layer).emplace(scoreOnset, clef);
}

void MusicXmlInput::InsertClefIntoObject(Object *parent, Clef *clef, Object *layerElement, bool insertAfter)
{
    if (parent->GetChildIndex(layerElement) == -1) return;
    if (insertAfter) {
        parent->InsertAfter(layerElement, clef);
    }
    else {
        parent->InsertBefore(layerElement, clef);
    }
}

std::pair<Measure *, double> MusicXmlInput::WhereItsTimeFalls(Section *section, Measure *bar, double beat) const
{
    // Before the bar's start (a negative offset), past MEI's left barline, 0: in an earlier bar; before the first,
    // at its left barline
    while (bar && (beat < -1e-6)) {
        const auto own = m_barEnds.find(bar);
        Measure *previous = vrv_cast<Measure *>(section->GetPrevious(bar, MEASURE));
        const auto preceding = previous ? m_barEnds.find(previous) : m_barEnds.end();
        if ((own == m_barEnds.end()) || (preceding == m_barEnds.end())) return { bar, 0.0 };
        // the quarters before this bar's start, as a beat counted back from the previous bar's end
        const double quarters = (1.0 - beat) * 4.0 / (double)own->second.second;
        bar = previous;
        beat = preceding->second.first - quarters * (double)preceding->second.second / 4.0;
    }
    while (bar) {
        const auto own = m_barEnds.find(bar);
        if ((own == m_barEnds.end()) || (beat <= own->second.first + 1e-6)) break;
        Measure *next = vrv_cast<Measure *>(section->GetNext(bar, MEASURE));
        const auto followed = next ? m_barEnds.find(next) : m_barEnds.end();
        if (followed == m_barEnds.end()) return { bar, own->second.first };
        // the quarters past this bar's end, as a beat of the next bar's meter
        const double quarters = (beat - own->second.first) * 4.0 / (double)own->second.second;
        bar = next;
        beat = quarters * (double)followed->second.second / 4.0 + 1.0;
    }
    return { bar, beat };
}

Measure *MusicXmlInput::PlaceByItsTime(Section *section, Measure *bar, ControlElement *element) const
{
    // A mark placed by its offset past its bar's end was given a time stamp past the bar (MEI's are from the left
    // barline, 0, to the right one): the engine moved the bar's end to it, and the bar played its notes and then
    // waited (MuseNote RC55). The reader times a mark inside its bar by its offset; past the barline its time is
    // in a following bar, and it is placed there (one placed before its bar's start, in an earlier bar). A jump or a sign stays in its own bar, at its right barline: its
    // sound takes effect where the file gives it, and the order of play reads it in that bar.
    TimePointInterface *point = element->GetTimePointInterface();
    if (!point || !point->HasTstamp() || point->HasStartid()) return bar;
    const auto own = m_barEnds.find(bar);
    if (own == m_barEnds.end()) return bar;
    if ((point->GetTstamp() <= own->second.first + 1e-6) && (point->GetTstamp() >= -1e-6)) return bar;
    const Dir *dir = element->Is(DIR) ? vrv_cast<const Dir *>(element) : NULL;
    static const std::set<std::string> jumps = { "dacapo", "dalsegno", "tocoda", "fine", "coda", "segno" };
    if (element->Is(REPEATMARK) || (dir && jumps.count(dir->GetType()))) {
        point->SetTstamp((point->GetTstamp() < 0.0) ? 0.0 : own->second.first);
        return bar;
    }
    const auto [startBar, startBeat] = this->WhereItsTimeFalls(section, bar, point->GetTstamp());
    // A mark that spans keeps its end: counted in bars from the one it now starts in
    TimeSpanningInterface *span = element->GetTimeSpanningInterface();
    if (span && span->HasTstamp2()) {
        Measure *endBar = bar;
        for (int k = 0; (k < span->GetTstamp2().first) && endBar; ++k) {
            endBar = vrv_cast<Measure *>(section->GetNext(endBar, MEASURE));
        }
        if (endBar) {
            const auto [end, endBeat] = this->WhereItsTimeFalls(section, endBar, span->GetTstamp2().second);
            int bars = 0;
            const Measure *at = startBar;
            while (at && (at != end)) {
                at = vrv_cast<const Measure *>(section->GetNext(at, MEASURE));
                ++bars;
            }
            // (an end before the start it now has, which no file's offsets give: in its start's bar)
            span->SetTstamp2({ at ? bars : 0, endBeat });
        }
    }
    point->SetTstamp(startBeat);
    return startBar;
}

void MusicXmlInput::KeepGroupsApart(Section *section)
{
    // The marks of a group, in the order the engine draws them: bar by bar, each bar's in its order. Each with the
    // bar it stands in, by its place among the section's bars (they are the section's children until its parts and
    // endings are made)
    std::vector<std::pair<ControlElement *, int>> marks;
    std::vector<const Measure *> barsInOrder; // the section's bars, by their place
    int last = 0; // the highest group: a group of its own is numbered past it
    int bars = 0;
    for (Object *child : section->GetChildren()) {
        if (!child->Is(MEASURE)) continue;
        barsInOrder.push_back(vrv_cast<const Measure *>(child));
        for (Object *element : child->GetChildren()) {
            if (!element->Is({ DIR, DYNAM, HAIRPIN, PEDAL })) continue;
            ControlElement *mark = vrv_cast<ControlElement *>(element);
            const AttVerticalGroup *group = dynamic_cast<const AttVerticalGroup *>(mark);
            if (!group || !group->HasVgrp()) continue;
            marks.push_back({ mark, bars });
            last = std::max(last, group->GetVgrp());
        }
        ++bars;
    }

    // A pedal's group is its own: one height (its default-y, which its group was made of) and one function, as the
    // engine draws one line of a function on a staff at a time (PreparePedalsFunctor). A damper and a sostenuto pedal
    // held at once were aligned at one height, their lines drawn one over the other. One pedal's presses keep one
    // group, however they are numbered: MusicXML's number tells pedals apart only while they overlap, and a stop is
    // already the pedal's held under its number (MuseNote RC369). The first pedal met at a height keeps its group
    std::map<std::pair<int, std::string>, int> pedalGroups;
    std::set<int> heights;
    for (const auto &[mark, bar] : marks) {
        if (!mark->Is(PEDAL)) continue;
        Pedal *pedal = vrv_cast<Pedal *>(mark);
        const auto [group, isNew] = pedalGroups.try_emplace({ pedal->GetVgrp(), pedal->GetFunc() });
        if (isNew) group->second = heights.insert(pedal->GetVgrp()).second ? pedal->GetVgrp() : ++last;
        pedal->SetVgrp(group->second);
    }

    // Words are aligned in their group, and dynamics with wedges in theirs, on each staff, above it and below it
    // (dynamics between two staves too): two marks of a group that meet there were drawn on one spot ("Swing" and
    // "Foxtrot" written side by side at one time, "f" and "p" at one time). Two meet where they start at one time
    // (a dynamics at a wedge's start is the wedge's line, "p <", and does not), or where one starts within the other's
    // span (a wedge, a line of dashes: one at its end does not, "< f"). A mark that a later mark of its group meets is
    // left out, in a group of its own, which the engine stacks as any other: the engine stacks a staff's marks in the
    // order it draws them, each further from the staff, and then moves each group's members only further from it, so
    // it never moves the later onto the earlier. (In a group of none, a dynamics at a wedge's end, or a wedge at a
    // dynamics or a wedge, would be taken into the group of the mark it is linked with.)
    struct Member {
        ControlElement *mark;
        AttVerticalGroup *group;
        std::pair<int, double> start;
        std::optional<std::pair<int, double>> end;
        std::vector<int> staves;
    };
    // Where a mark is drawn in its bar: its time moved by its @to, @startto or @endto (MuseNote RC385), and at the
    // bar's right barline where that is past the bar's end, as the engine draws it
    const auto drawnIn = [this, &barsInOrder](const ControlElement *mark, int bar, double beat, bool isStart) {
        const double drawn = TimePointInterface::DrawnBeat(mark, beat, isStart);
        if ((bar < 0) || (bar >= (int)barsInOrder.size())) return drawn;
        const auto end = m_barEnds.find(barsInOrder.at(bar));
        return (end == m_barEnds.end()) ? drawn : std::min(drawn, end->second.first);
    };
    const auto before = [](const std::pair<int, double> &a, const std::pair<int, double> &b) {
        return (a.first < b.first) || ((a.first == b.first) && (a.second < b.second - 1e-6));
    };
    const auto meet = [&before](const Member &a, const Member &b) {
        const bool aWedge = a.mark->Is(HAIRPIN);
        const bool bWedge = b.mark->Is(HAIRPIN);
        if (!before(a.start, b.start) && !before(b.start, a.start)) {
            if (a.end.has_value() == b.end.has_value()) return true;
            return !((aWedge && !b.end) || (bWedge && !a.end));
        }
        const Member &first = before(a.start, b.start) ? a : b;
        const Member &second = before(a.start, b.start) ? b : a;
        return first.end && before(second.start, *first.end);
    };
    std::map<std::tuple<bool, int, data_STAFFREL>, std::vector<Member>> groups;
    for (const auto &[mark, bar] : marks) {
        if (mark->Is(PEDAL)) continue;
        AttVerticalGroup *group = dynamic_cast<AttVerticalGroup *>(mark);
        const AttPlacementRelStaff *placed = dynamic_cast<const AttPlacementRelStaff *>(mark);
        const data_STAFFREL place = (placed && placed->HasPlace()) ? placed->GetPlace() : STAFFREL_below;
        // (the engine aligns no group within a staff, nor words or wedges between two)
        const bool between = mark->Is(DYNAM) && (place == STAFFREL_between);
        if ((place != STAFFREL_above) && (place != STAFFREL_below) && !between) continue;
        const TimeSpanningInterface *span = mark->GetTimeSpanningInterface();
        if (!span) continue;
        Member member{ mark, group, { bar, 0.0 }, std::nullopt, span->GetStaff() };
        if (span->HasStartid()) {
            const auto beat = mark->Is(DYNAM) ? m_noteDynamBeats.find(vrv_cast<const Dynam *>(mark))
                                              : m_noteDynamBeats.end();
            if (beat == m_noteDynamBeats.end()) continue;
            member.start.second = beat->second;
        }
        else if (span->HasTstamp()) {
            member.start.second = drawnIn(mark, bar, span->GetTstamp(), true);
        }
        else {
            continue;
        }
        if (span->HasTstamp2()) {
            const int endBar = bar + span->GetTstamp2().first;
            member.end = std::make_pair(endBar, drawnIn(mark, endBar, span->GetTstamp2().second, false));
        }
        // (a wedge with no end is not drawn)
        else if (mark->Is(HAIRPIN)) {
            continue;
        }
        groups[{ mark->Is(DIR), group->GetVgrp(), place }].push_back(member);
    }
    for (const auto &[key, members] : groups) {
        std::vector<AttVerticalGroup *> leftOut;
        for (auto a = members.begin(); a != members.end(); ++a) {
            for (auto b = std::next(a); b != members.end(); ++b) {
                const bool sameStaff = std::any_of(a->staves.begin(), a->staves.end(), [&b](int n) {
                    return std::find(b->staves.begin(), b->staves.end(), n) != b->staves.end();
                });
                if (sameStaff && meet(*a, *b)) {
                    leftOut.push_back(a->group);
                    break;
                }
            }
        }
        for (AttVerticalGroup *group : leftOut) group->SetVgrp(++last);
    }
}

Measure *MusicXmlInput::ContentMeasureOf(const Measure *read) const
{
    const auto iter = m_contentMeasures.find(read);
    return (iter != m_contentMeasures.end()) ? iter->second : NULL;
}

void MusicXmlInput::AddMeasure(Section *section, Measure *measure, int i)
{
    assert(section);
    assert(i >= 0);

    Measure *contentMeasure = NULL;

    // we just need to add a measure
    if (section->GetChildCount(MEASURE) <= i - GetMrestMeasuresCountBeforeIndex(i)) {
        section->AddChild(measure);
        contentMeasure = measure;
    }
    // otherwise copy the content to the corresponding existing measure
    else {
        Measure *existingMeasure = NULL;
        // Search by measure number first
        ListOfObjects matchingMeasures;
        AttNNumberLikeComparison comparisonMeasure(MEASURE, measure->GetN());
        section->FindAllDescendantsByComparison(&matchingMeasures, &comparisonMeasure, 1);
        // For now take the first match
        if (!matchingMeasures.empty()) {
            existingMeasure = vrv_cast<Measure *>(matchingMeasures.front());
        }
        // Prefer any measure with matching index (measure numbers might be non-unique)
        for (Object *object : matchingMeasures) {
            Measure *matchingMeasure = vrv_cast<Measure *>(object);
            if (m_measureCounts.at(matchingMeasure) == i) {
                existingMeasure = matchingMeasure;
                break;
            }
        }
        if (existingMeasure) {
            for (auto current : measure->GetChildren()) {
                if (!current->Is(STAFF)) {
                    continue;
                }
                current->MoveItselfTo(existingMeasure);
            }
            measure->ClearRelinquishedChildren();
        }
        else {
            // The measure was not transferred and not added to the tree. Its entire content will be deleted at the end.
            LogError("MusicXML import: Mismatching measure number %s", measure->GetN().c_str());
        }
        contentMeasure = existingMeasure;

        m_measureCounts.erase(measure);
        m_garbage.push_back(measure);
    }
    // What was read in this bar is placed in the bar of the score its content went into (MuseNote RC54)
    m_contentMeasures[measure] = contentMeasure;

    // Insert the measure in the section/ending structure that will be expanded at the end.
    if (contentMeasure && !MeasureInExistingSection(contentMeasure)) {
        // starting a new section
        if (m_sectionStart) {
            musicxml::SectionInfo info = *m_sectionStart;
            if ((info.m_classId == ENDING) && (info.m_endingInfo.m_type == "start")) {
                m_openEnding = info.m_endingInfo;
                m_openEndingGroup = m_endingGroups++;
            }
            else if (m_openEnding) {
                // A part begun inside an ending (at a sign, a repeat start) is the ending's: played in its passes and
                // drawn under its bracket. (It was a section of its own after the ending: a first ending's bars after
                // a sign were played in the second pass too, and the bracket stopped at the sign: MuseNote RC62)
                info.merge(*m_openEnding);
            }
            if (m_openEnding) info.m_endingGroup = m_openEndingGroup;
            m_sections.push_back({ info, {} });
        }
        // add current measure to current section
        if (!m_sections.empty()) {
            m_sections.back().second.push_back(contentMeasure);
        }
        // jump and fine info
        if (!m_jumps.empty() && !m_sections.empty()) {
            m_sections.back().first.m_jumps = m_jumps;
        }
        if (m_fineInfo && !m_sections.empty()) {
            m_sections.back().first.m_fineInfo = *m_fineInfo;
        }
        // closing a section: open a new one
        if (m_sectionStop && !m_sections.empty()) {
            if (m_sectionStop->m_classId == ENDING) {
                // The stop says how the ending's bracket ends (a stop: with a hook; a discontinue: with none), and no
                // more: the ending's number and printed text are its start's, which a stop of the same number closes.
                // (The stop's replaced them, its text empty in every file: an ending drawn by its number, not by what
                // its page prints, "1" for "2" in a second ending numbered "1", "2" for "2.". MuseNote RC409.)
                m_sections.back().first.m_endingInfo.m_type = m_sectionStop->m_endingInfo.m_type;
                m_openEnding.reset();
                // A repeat sign on the barline that ends it is played as written: its count is kept. (It was
                // dropped: the count fell to once, and a repeat whose barline also holds an ending's stop was not
                // played, nor its times kept where it closes an ending: W51, W54)
                m_sections.back().first.m_repeatInfo = m_sectionStop->m_repeatInfo;
            }
            else {
                m_sections.back().first.m_repeatInfo = m_sectionStop->m_repeatInfo;
            }
            // (after a repeat sign inside an ending that goes on, the next part is the ending's too: MuseNote RC62)
            musicxml::SectionInfo next;
            if (m_openEnding) {
                next.merge(*m_openEnding);
                next.m_endingGroup = m_openEndingGroup;
            }
            m_sections.push_back({ next, {} });
        }
    }
    m_sectionStart.reset();
    m_sectionStop.reset();
    m_jumps.clear();
    m_fineInfo.reset();
}

namespace {
    /**
     * An element this reader builds where 6.2.0's built none: its id is [owner]'s with [name], and it takes no place in
     * the sequence the other ids come from. MuseNote's marks and takes name notes by the ids of that sequence, and one
     * element more would give every later note another's id (MuseNote RC473). One that is built no more leaves its id
     * untaken (Object::GenerateHashID), for the same reason.
     */
    template <class T> T *NewBesideSequence(const Object *owner, const std::string &name)
    {
        const uint32_t counter = Object::GetIDCounter();
        T *element = new T();
        Object::SetIDCounter(counter);
        element->SetID(owner->GetID() + "-" + name);
        return element;
    }

    int NearestTick(const Fraction &place)
    {
        return static_cast<int>(std::lround(place.ToDouble()));
    }

    // The ticks of a quarter as a file says them (<divisions>): above 0 (MusicXML 4.0), and so few that 64 quarters
    // are counted in an int. 0 for any other number, as where it says none (MuseNote RC544)
    int DivisionsOf(double ticks)
    {
        return ((ticks >= 1) && (ticks <= std::numeric_limits<int>::max() / 64)) ? static_cast<int>(ticks) : 0;
    }

    // Whether [quarters] is a sum of written values (its denominator is a power of two)
    bool IsSumOfValues(const Fraction &quarters)
    {
        return (quarters.GetDenominator() & (quarters.GetDenominator() - 1)) == 0;
    }

    // Whether two places are one, as far as a file's divisions tell
    bool IsWithinATick(const Fraction &a, const Fraction &b)
    {
        return (a < b + 1) && (b < a + 1);
    }

    // [ticks], [ppq] a quarter, or the step of [length]'s own values next to it (a septuplet's are sevenths of a beat),
    // where it is a hair from one: a file's divisions round such a place
    Fraction OnStepOf(const Fraction &ticks, const Fraction &length, int ppq)
    {
        const Fraction step = Fraction(ppq) / Fraction((length / Fraction(ppq)).GetDenominator());
        const Fraction exact = Fraction(NearestTick(ticks / step)) * step;
        return IsWithinATick(exact, ticks) ? exact : ticks;
    }

    // Whether a gap of [ticks], [ppq] a quarter, is longer than any bar of music: a number gone wrong in the file, its
    // divisions' among them (by 0 of them, a gap was filled without end: MuseNote RC544)
    bool IsNoGapOfMusic(const Fraction &ticks, int ppq)
    {
        return ticks.ToDouble() > (double)GAP_LIMIT * ppq;
    }

    // The values of the spaces that fill [ticks], [ppq] a quarter: the longest first, a half at most, each step cut to
    // whole ticks (in quarters). None for a number gone wrong: they would fill the memory (MuseNote RC544)
    std::vector<double> ValuesOfSpaces(int ticks, int ppq)
    {
        std::vector<double> values;
        if (IsNoGapOfMusic(ticks, ppq)) return values;
        while (ticks > 0) {
            double quarters = (double)ticks / (double)ppq;
            quarters = pow(2, floor(log(quarters) / log(2)));
            // limit space for now
            if (quarters > 2) quarters = 2;
            values.push_back(quarters);
            ticks -= ppq * quarters;
        }
        return values;
    }
} // namespace

void MusicXmlInput::AddLayerElement(
    Layer *layer, LayerElement *element, int duration, const std::optional<Fraction> &length)
{
    assert(layer);
    assert(element);

    this->FillSpace(layer, m_place, m_count, true);

    // (those of a gap before the beam this note begins: BeamIdTaken)
    for (Object *space : m_gapBeforeBeam) space->ResetID();
    m_gapBeforeBeam.clear();

    if (m_elementStackMap.at(layer).empty()) {
        layer->AddChild(element);
    }
    else {
        m_elementStackMap.at(layer).back()->AddChild(element);
    }
    // Recheck if AddChild was successful
    if (!element->GetParent()) return;

    // (as long as it is written, where the file's ticks round that; a chord's notes last beside each other)
    const Fraction time = length.value_or(Fraction(duration));
    musicxml::LayerEnd &end = m_layerEndTimes[layer];
    end.m_count = NearestTick(Fraction(m_count) + duration);
    end.m_time = NearestTick(m_place + time);
    if (!element->GetParent()->Is({ CHORD, TABGRP })) end.m_held = end.m_held + time;
    if (!element->Is({ BEAM, TUPLET })) {
        m_layerTimes[layer].emplace(end.m_time, element);
    }
}

Layer *MusicXmlInput::SelectLayer(pugi::xml_node node, Measure *measure)
{
    // Find voice number of node
    short int layerNum = (node.child("voice")) ? node.child("voice").text().as_int() : 1;

    // A node that names no voice, or the current layer's, stays in the current layer (a note of that voice on another
    // staff is drawn there, cross-staff). One of another voice goes to that voice's layer also with no <backup> before
    // it: a voice can begin or resume where the cursor already is (it went into the current layer: MuseNote RC112)
    const bool otherVoice = m_isLayerInitialized && m_currentLayer && node.child("voice")
        && (std::max<short int>(layerNum, 1) != m_currentLayer->GetN());
    if (m_isLayerInitialized && !otherVoice) return m_currentLayer;

    if (layerNum < 1) {
        LogWarning("MusicXML import: Layer %d cannot be found", layerNum);
        layerNum = 1;
    }

    // If not initialized and layer is not set - get first layer in the first staff
    if (!m_currentLayer) {
        Staff *staff = vrv_cast<Staff *>(measure->GetChild(0, STAFF));
        assert(staff);
        m_currentLayer = SelectLayer(layerNum, staff);
        m_isLayerInitialized = true;
        return m_currentLayer;
    }

    // if not, take staff info of node element
    short int staffNum = (node.child("staff")) ? node.child("staff").text().as_int() : 1;
    if ((staffNum < 1) || (staffNum > measure->GetStaffCount())) {
        LogWarning("MusicXML import: Staff %d cannot be found", staffNum);
        staffNum = 1;
    }
    staffNum--;
    Staff *staff = vrv_cast<Staff *>(measure->GetChild(staffNum, STAFF));
    assert(staff);
    // (another voice with no backup, not yet on this staff but in this bar on another: its notes' layer there, the
    // note drawn cross-staff as the voice's others are)
    AttNIntegerComparison isVoice(LAYER, layerNum);
    if (otherVoice && !staff->FindDescendantByComparison(&isVoice, 1)) {
        Layer *elsewhere = vrv_cast<Layer *>(measure->FindDescendantByComparison(&isVoice, 2));
        if (elsewhere) {
            m_currentLayer = elsewhere;
            return m_currentLayer;
        }
    }
    m_currentLayer = SelectLayer(layerNum, staff);

    m_isLayerInitialized = true;
    return m_currentLayer;
}

Layer *MusicXmlInput::SelectLayer(short int staffNum, Measure *measure)
{
    staffNum--;
    Staff *staff = vrv_cast<Staff *>(measure->GetChild(staffNum, STAFF));
    assert(staff);
    // layer -1 means the first one
    return SelectLayer(-1, staff);
}

Layer *MusicXmlInput::SelectLayer(short int layerNum, Staff *staff)
{
    Layer *layer = NULL;
    // no layer specified, return the first one (if any)
    if (layerNum == -1) {
        if (staff->GetChildCount() > 0) {
            layer = dynamic_cast<Layer *>(staff->GetChild(0));
        }
        // otherwise set @n to 1
        layerNum = 1;
    }
    else {
        AttNIntegerComparison comparisonLayer(LAYER, layerNum);
        layer = vrv_cast<Layer *>(staff->FindDescendantByComparison(&comparisonLayer, 1));
    }
    if (layer) return layer;
    // else add it
    // add at least one layer
    layer = new Layer();
    layer->SetN(layerNum);
    staff->AddChild(layer);
    std::vector<LayerElement *> stack;
    m_elementStackMap[layer] = stack;
    return layer;
}

void MusicXmlInput::RemoveLastFromStack(ClassId classId, Layer *layer)
{
    std::vector<LayerElement *>::reverse_iterator riter;
    for (riter = m_elementStackMap.at(layer).rbegin(); riter != m_elementStackMap.at(layer).rend(); ++riter) {
        if ((*riter)->Is(classId)) {
            m_elementStackMap.at(layer).erase((riter + 1).base());
            return;
        }
    }
}

bool MusicXmlInput::IsInStack(ClassId classId, Layer *layer)
{
    return (m_elementStackMap.at(layer).end()
        != std::find_if(m_elementStackMap.at(layer).begin(), m_elementStackMap.at(layer).end(),
            [classId](LayerElement *element) { return element->Is(classId); }));
}

int MusicXmlInput::DepthOfTuplet(Layer *layer, const std::string &number) const
{
    const std::vector<LayerElement *> &stack = m_elementStackMap.at(layer);
    for (int i = static_cast<int>(stack.size()) - 1; i >= 0; --i) {
        if (!stack.at(i)->Is(TUPLET)) continue;
        const auto level = m_tupletNumbers.find(stack.at(i));
        if ((level != m_tupletNumbers.end()) && (level->second == number)) return i;
    }
    return -1;
}

Fraction MusicXmlInput::OpenTupletRatio(Layer *layer) const
{
    Fraction ratio(1);
    for (const LayerElement *open : m_elementStackMap.at(layer)) {
        if (!open->Is(TUPLET)) continue;
        const Tuplet *tuplet = vrv_cast<const Tuplet *>(open);
        if ((tuplet->GetNum() > 0) && (tuplet->GetNumbase() > 0)) {
            ratio = ratio * Fraction(tuplet->GetNum(), tuplet->GetNumbase());
        }
    }
    return ratio;
}

void MusicXmlInput::CloseTuplet(Layer *layer, const std::string &measureNum, const std::string &number)
{
    std::vector<LayerElement *> &stack = m_elementStackMap.at(layer);
    // The level the stop names; a stop whose number no open level has (a file that numbers it otherwise) closes the
    // innermost one, as every stop did
    const int depth = this->DepthOfTuplet(layer, number);
    auto tuplet = (depth >= 0) ? stack.rbegin() + (static_cast<int>(stack.size()) - 1 - depth)
                               : std::find_if(stack.rbegin(), stack.rend(), [](LayerElement *e) { return e->Is(TUPLET); });
    if (tuplet == stack.rend()) return;
    // The chord this note begins stays open: its other notes follow, and its own last note closes it
    LayerElement *chord = (stack.back()->Is(CHORD) || stack.back()->Is(TABGRP)) ? stack.back() : nullptr;
    const size_t opened = std::distance(stack.rbegin(), tuplet) - (chord ? 1 : 0);
    if (opened > 0) {
        LogWarning("MusicXML import: %zu element(s) opened inside a tuplet in measure %s end with it",
            opened, measureNum.c_str());
    }
    stack.erase((tuplet + 1).base(), stack.end());
    if (chord) stack.push_back(chord);
}

namespace {

    // The voice a MusicXML note is in ("1" when it names none).
    std::string VoiceOfNote(const pugi::xml_node &note)
    {
        const pugi::xml_node voice = note.child("voice");
        return voice ? std::string(voice.text().as_string()) : std::string("1");
    }

    // The level a <tuplet> notation names ("1" when it names none).
    std::string TupletNumberOf(const pugi::xml_node &notation)
    {
        const pugi::xml_attribute number = notation.attribute("number");
        return number ? std::string(number.as_string()) : std::string("1");
    }

    constexpr int stopsPastTheMeasure = std::numeric_limits<int>::max();

    // Where the level [start] opens on [note] stops: the index in [measureNodes] of the first note of its voice, from
    // [note] on, with a stop of its number (else, a file that numbers its stop otherwise, its first stop)
    int StopIndexOf(
        const pugi::xml_node &note, const pugi::xml_node &start, const std::vector<pugi::xml_node> &measureNodes)
    {
        const std::string number = TupletNumberOf(start);
        const std::string voice = VoiceOfNote(note);
        const auto from = std::find(measureNodes.begin(), measureNodes.end(), note);
        int firstStop = stopsPastTheMeasure;
        for (auto it = from; it != measureNodes.end(); ++it) {
            if ((std::string(it->name()) != "note") || (VoiceOfNote(*it) != voice)) continue;
            const int index = static_cast<int>(std::distance(measureNodes.begin(), it));
            for (const pugi::xpath_node &stop : it->select_nodes("notations/tuplet[@type='stop']")) {
                if (TupletNumberOf(stop.node()) == number) return index;
                firstStop = std::min(firstStop, index);
            }
        }
        return firstStop;
    }

    // The first note of [note]'s voice a level holds directly: after the level inside it stops ([innerStop]) and up
    // to its own stop ([ownStop]), in no level opened after [note]; none when there is no such note
    pugi::xml_node FirstNoteHeldDirectly(
        const pugi::xml_node &note, int innerStop, int ownStop, const std::vector<pugi::xml_node> &measureNodes)
    {
        if (innerStop == stopsPastTheMeasure) return pugi::xml_node();
        const std::string voice = VoiceOfNote(note);
        std::set<std::string> inside;
        for (int i = innerStop + 1; (i <= ownStop) && (i < static_cast<int>(measureNodes.size())); ++i) {
            const pugi::xml_node &other = measureNodes.at(i);
            if ((std::string(other.name()) != "note") || (VoiceOfNote(other) != voice) || other.child("chord")
                || other.child("grace")) {
                continue;
            }
            for (const pugi::xpath_node &start : other.select_nodes("notations/tuplet[@type='start']")) {
                inside.insert(TupletNumberOf(start.node()));
            }
            if (inside.empty()) return other;
            for (const pugi::xpath_node &stop : other.select_nodes("notations/tuplet[@type='stop']")) {
                inside.erase(TupletNumberOf(stop.node()));
            }
        }
        return pugi::xml_node();
    }

    // The note whose <beam> marks [note] reads. A chord's marks are the chord's, read once, at its first note: from
    // the first of its notes that carries any (files write them on the first, on every one, or on another). A later
    // note of a chord reads none: empty
    pugi::xml_node BeamMarksOf(const pugi::xml_node &note)
    {
        if (note.child("chord")) return pugi::xml_node();
        for (pugi::xml_node it = note; it; it = it.next_sibling("note")) {
            if ((it != note) && !it.child("chord")) break;
            if (it.child("beam")) return it;
        }
        return note;
    }

    // The first beam's mark on [note] (a chord's, at its first note): "begin", "continue", "end", or "" for none
    std::string BeamMarkOf(const pugi::xml_node &note)
    {
        for (const pugi::xml_node beam : BeamMarksOf(note).children("beam")) {
            // (MusicXML: "The default value is 1")
            if (beam.attribute("number").as_int(1) == 1) return beam.text().as_string();
        }
        return "";
    }

    // The next note or rest of [note]'s beaming group, a chord by its first note, in its measure or the one after: none
    // where that holds nothing of the group. MusicXML 4.0: "Beaming groups are distinguished by being in different
    // voices, and/or the presence or absence of <grace> and <cue> elements". A grace note's are those of its own main
    // note
    pugi::xml_node NextOfBeamingGroup(const pugi::xml_node &note)
    {
        const auto kindOf = [](const pugi::xml_node &it) { return it.child("grace") ? 1 : (it.child("cue") ? 2 : 0); };
        const std::string voice = VoiceOfNote(note);
        pugi::xml_node measure = note.parent();
        pugi::xml_node it = note.next_sibling();
        for (int i = 0; i < 2; ++i) {
            for (; it; it = it.next_sibling()) {
                if ((std::string(it.name()) != "note") || it.child("chord") || (VoiceOfNote(it) != voice)) continue;
                if (kindOf(it) == kindOf(note)) return it;
                if (note.child("grace")) return pugi::xml_node();
            }
            measure = measure.next_sibling("measure");
            it = measure.first_child();
        }
        return pugi::xml_node();
    }

    // How long [value] is with its dots, each half of the one before, as DurationInterface counts them (2 to the power
    // of a file's own dots was made an int, which many dots do not fit: MuseNote RC490)
    Fraction WithDots(data_DURATION value, int dots)
    {
        const Fraction plain(value);
        Fraction last = plain;
        for (; (dots > 0) && (last != 0); --dots) last = last / 2;
        return plain * 2 - last;
    }

    // Whether a tuplet begins in the beam from [first] to [last] and ends after it, or ends in it and began before
    // ([open]: the numbers of those, outer first): neither can hold the other in MEI then, and the beam is a <beamSpan>
    // (MuseNote RC505). Starts and stops as the reader takes them: a chord's starts from its first note, its stops from
    // any; and a stop of a number that no level has is the innermost one's (CloseTuplet)
    bool IsCrossedByTuplet(const pugi::xml_node &first, const pugi::xml_node &last, std::vector<std::string> open)
    {
        const size_t before = open.size();
        size_t mayGoOn = before; // how many of them may end after the beam: those begun before it, and with it
        for (pugi::xml_node note = first; note; note = NextOfBeamingGroup(note)) {
            for (const pugi::xpath_node &start : note.select_nodes("notations/tuplet[@type='start']")) {
                open.push_back(TupletNumberOf(start.node()));
            }
            if (note == first) mayGoOn = open.size();
            std::set<std::string> stops;
            for (pugi::xml_node it = note; it && ((it == note) || it.child("chord")); it = it.next_sibling("note")) {
                for (const pugi::xpath_node &stop : it.select_nodes("notations/tuplet[@type='stop']")) {
                    stops.insert(TupletNumberOf(stop.node()));
                }
            }
            size_t left = open.size();
            size_t unnamed = 0;
            for (const std::string &number : stops) {
                const auto level = std::find(open.rbegin(), open.rend(), number);
                if (level == open.rend()) {
                    ++unnamed;
                }
                else {
                    left = std::min(left, static_cast<size_t>(std::distance(level, open.rend())) - 1);
                }
            }
            left -= std::min(left, unnamed);
            if (note == last) return left > mayGoOn;
            if (left < before) return true;
            open.resize(left);
            mayGoOn = std::min(mayGoOn, left);
        }
        return false;
    }

    // Whether a beat starts on [rest] or in it ([beat]: how long one is, in the file's divisions)
    bool HoldsBeat(const pugi::xml_node &rest, int beat)
    {
        if (beat <= 0) return false;
        int onset = 0;
        for (pugi::xml_node it = rest.parent().first_child(); it != rest; it = it.next_sibling()) {
            const std::string name = it.name();
            const int duration = it.child("duration").text().as_int();
            if (name == "backup") {
                onset -= duration;
            }
            else if ((name == "forward") || ((name == "note") && !it.child("chord"))) {
                onset += duration;
            }
        }
        return (onset + beat - 1) / beat * beat < onset + rest.child("duration").text().as_int();
    }

    // Whether [direction] stands in the bar it is written in also when its <offset> is a time (MuseNote RC646)
    bool StaysInItsBar(const pugi::xml_node &direction)
    {
        int64_t time = 0;
        int64_t end = 0;
        int64_t place = 0;
        for (const pugi::xml_node &child : direction.parent()) {
            if (child == direction) place = time + direction.child("offset").text().as_int();
            const std::string name = child.name();
            const int duration = child.child("duration").text().as_int();
            if (name == "backup") {
                time -= duration;
            }
            else if ((name == "forward") || ((name == "note") && !child.child("chord"))) {
                time += duration;
            }
            end = std::max(end, time);
        }
        return (place >= 0) && (place <= end);
    }

    // The last note of the beam that begins on [note]: none where none begins there, or where it holds no other note.
    // The one place that says where a beam begins and where it ends (an end was looked for in five places, each in its
    // own way: MuseNote RC321). The reader comes to each note once, in order: [beamed] holds the notes that the beams
    // begun before it go on to, and gets this one's
    //
    // MusicXML 4.0: a beam is its begin and its group's marks after it, over rests and over the barline, to its end. It
    // does not say what a missing begin or end means. A beam marked on straight after its end, or never ended, goes to
    // the last marked note before the group's next begin or a note with no mark (Notation Composer writes "continue" on
    // a beam's last note; OpenSheetMusicDisplay closes such a beam so). With no end that says so, it goes over no rest
    // that a beat ([beat] divisions) starts on or in, nor over a barline beside a rest. One never begun begins at its
    // first marked note
    //
    // MuseNote patch 333 (RC502): where [isSetting], a mark is no beam's but its note's own setting in Sibelius, which
    // Dolet copied before its version 4: "begin" parts the note from the one before it, "end" from the one after,
    // "continue" joins it to both, over the barline too; and a rest parts a beam by itself, which no mark says
    // (Sibelius Reference Guide, 4.15 and 4.17). Read as beams, they ran on over every rest, and none began after one
    pugi::xml_node LastNoteOfBeam(
        const pugi::xml_node &note, bool isSetting, int beat, std::set<pugi::xml_node> &beamed)
    {
        const auto isMarkedOn = [](const std::string &mark) { return (mark == "continue") || (mark == "end"); };
        const std::string first = BeamMarkOf(note);
        if (((first != "begin") && !isMarkedOn(first)) || beamed.contains(note)) return pugi::xml_node();
        std::vector<pugi::xml_node> notes;
        size_t notesUpToRest = 0;
        bool isPastRest = false;
        bool isEnded = isSetting && (first == "end");
        for (pugi::xml_node it = note, next; (next = NextOfBeamingGroup(it)); it = next) {
            const bool isRest = next.child("rest");
            const bool isOverBarline = (next.parent() != it.parent());
            if (isSetting ? (isEnded || isRest) : (isEnded && isOverBarline)) break;
            const std::string mark = BeamMarkOf(next);
            if (isMarkedOn(mark)) {
                notes.push_back(next);
                isEnded = (mark == "end");
            }
            else if ((mark == "begin") || isEnded || !isRest) {
                break;
            }
            // (its end says that it goes over all before it; and a beat starts on a rest that a bar begins with)
            isPastRest
                = !isEnded && (isPastRest || (isRest && HoldsBeat(next, beat)) || (isOverBarline && it.child("rest")));
            if (!isPastRest) notesUpToRest = notes.size();
        }
        notes.resize(notesUpToRest);
        beamed.insert(notes.begin(), notes.end());
        return notes.empty() ? pugi::xml_node() : notes.back();
    }

} // namespace

pugi::xml_node MusicXmlInput::OpenOuterTupletLevels(
    const pugi::xml_node &node, Layer *layer, bool isChord, const std::vector<pugi::xml_node> &measureNodes)
{
    std::vector<std::pair<int, pugi::xml_node>> levels; // where each one stops, its start
    for (const pugi::xpath_node &start : node.select_nodes("notations/tuplet[@type='start']")) {
        levels.push_back({ StopIndexOf(node, start.node(), measureNodes), start.node() });
    }
    if (levels.empty()) return pugi::xml_node();
    // Outer first: the level that stops later holds the others; on one stop, the one written first
    std::stable_sort(levels.begin(), levels.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
    if (!isChord) {
        for (size_t i = 0; i + 1 < levels.size(); ++i) {
            const pugi::xml_node timedBy
                = FirstNoteHeldDirectly(node, levels.at(i + 1).first, levels.at(i).first, measureNodes);
            this->ReadMusicXmlTupletStart(levels.at(i).second, layer, timedBy);
        }
    }
    return levels.back().second;
}

void MusicXmlInput::NestBeamAndTupletByTheirEnds(const pugi::xml_node &node, const pugi::xml_node &beamEnd,
    const pugi::xml_node &tupletStart, Layer *layer, const std::vector<pugi::xml_node> &measureNodes)
{
    std::vector<LayerElement *> &stack = m_elementStackMap.at(layer);
    if (stack.size() < 2) return;
    LayerElement *inner = stack.back();
    LayerElement *outer = stack.at(stack.size() - 2);
    const bool beamOverTuplet = outer->Is(BEAM) && inner->Is(TUPLET);
    if (!beamOverTuplet && !(outer->Is(TUPLET) && inner->Is(BEAM))) return;
    // Only the two just built: the inner one the outer one's only child, both empty
    if ((inner->GetParent() != outer) || (outer->GetChildCount() != 1) || (inner->GetChildCount() != 0)) return;

    const auto last = std::find(measureNodes.begin(), measureNodes.end(), beamEnd);
    const int beamEndIndex = (last != measureNodes.end())
        ? static_cast<int>(std::distance(measureNodes.begin(), last))
        : stopsPastTheMeasure;
    // The tuplet's own stop: its number's, the innermost level that starts on the note being the one built here
    const int tupletEnd = StopIndexOf(node, tupletStart, measureNodes);
    // The longer one goes outside; on a tie (both end on one note, or neither in the measure) the beam does, as
    // the import has always nested them then
    const bool beamOutside = (beamEndIndex >= tupletEnd);
    if (beamOutside == beamOverTuplet) return;

    Object *parent = outer->GetParent();
    const int index = parent->GetChildIndex(outer);
    if (index < 0) return;
    outer->DetachChild(0);
    parent->DetachChild(index);
    parent->InsertChild(inner, index);
    inner->AddChild(outer);
    std::swap(stack.at(stack.size() - 1), stack.at(stack.size() - 2));
}

void MusicXmlInput::FillSpace(Layer *layer, const Fraction &place, int count, bool withClefs)
{
    assert(layer);

    // From where the layer ends to [place], which the file counts as [count]. (Its divisions tell no gap that is
    // shorter than one of them)
    musicxml::LayerEnd &end = m_layerEndTimes[layer];
    end.m_ppq = m_ppq;
    const int ticks = NearestTick(Fraction(count) - end.m_count);
    const Fraction gap = place - end.m_held;
    if ((ticks <= 0) && (gap < 1)) return;
    if (IsNoGapOfMusic(gap, m_ppq)) {
        LogWarning("MusicXML import: a gap of %d ticks (%d a quarter) is longer than any bar, and is left out",
            NearestTick(gap), m_ppq);
        end.m_held = place;
        return;
    }

    // A clef change of the layer that stands in the gap stands at one of its steps. (Its place in the bar was held
    // against the gap's length, which is right for a layer that holds nothing yet: the gap after a clef at the bar's
    // beginning was lost, and a clef in a later gap stood after it. MuseNote RC543.) As many ids are taken as that
    // rule, by the file's count, made spaces: no note's id moves (MuseNote RC473)
    size_t ids = 0;
    int counted = -1;
    for (musicxml::ClefChange &clefChange : m_clefChangeQueue) {
        if (withClefs && (clefChange.m_countedLayer == layer) && (clefChange.m_count < ticks)) {
            ids += ValuesOfSpaces(clefChange.m_count - std::max(counted, 0), m_ppq).size();
            counted = clefChange.m_count;
        }
        const Fraction onset = clefChange.m_scoreOnset;
        if ((clefChange.m_layer != layer) || (onset <= end.m_held - 1) || (onset >= place + 1)) continue;
        clefChange.m_scoreOnset = NearestTick(end.m_held + OnStepOf(onset - end.m_held, gap, m_ppq));
    }
    if (counted != 0) ids += ValuesOfSpaces(ticks - std::max(counted, 0), m_ppq).size();

    size_t made = 0;
    if (gap > 0) {
        std::vector<LayerElement *> spaces;
        const std::vector<double> values = ValuesOfSpaces(NearestTick(gap), m_ppq);
        int time = NearestTick(end.m_held);
        for (const double quarters : values) {
            std::multimap<int, LayerElement *> &times = m_layerTimes[layer];
            Space *space = (made++ < ids) ? new Space()
                                          : NewBesideSequence<Space>(layer, "space" + std::to_string(times.size()));
            spaces.push_back(space);
            space->SetDur(space->AttDurationLog::StrToDuration(std::to_string(int(4 / quarters))));
            space->SetDurPpq(m_ppq * quarters);
            if (m_elementStackMap.at(layer).empty()) {
                layer->AddChild(space);
            }
            else {
                m_elementStackMap.at(layer).back()->AddChild(space);
            }
            time += m_ppq * quarters;
            // (the last one ends where the gap does)
            times.emplace((spaces.size() == values.size()) ? NearestTick(place) : time, space);
        }
        // A length that is no sum of written values (its quarters' denominator is not a power of two): the spaces above
        // fall short of it, each step cut to whole ticks. And spaces that went into an open tuplet play at its ratio.
        // Such a gap is written again, exactly, after the import.
        if (m_ppq > 0) {
            const Fraction scale = this->OpenTupletRatio(layer);
            if ((gap.GetDenominator() != 1) || !IsSumOfValues(gap / Fraction(m_ppq)) || (scale != Fraction(1))) {
                m_inexactGaps.push_back({ spaces, gap, m_ppq, scale });
            }
        }
        end.m_held = place;
    }
    for (; made < ids; ++made) Object::GenerateHashID();
}

void MusicXmlInput::EndUnseenTimeAt(Layer *layer, int place, bool isItsOwn)
{
    // A clef change's place in its layer is what the layer holds before it. Inside a hidden rest, or a gap filled
    // before the clef was read, it stood after that time; in a layer that ends earlier, where the layer ends (MuseNote
    // RC543)
    std::multimap<int, LayerElement *> &times = m_layerTimes.at(layer);
    const auto holder = times.lower_bound(place);
    if (holder == times.end()) {
        if (!isItsOwn) return;
        const musicxml::LayerEnd &end = m_layerEndTimes[layer];
        const auto bar = m_barEnds.find(vrv_cast<Measure *>(layer->GetFirstAncestor(MEASURE)));
        if (bar == m_barEnds.end()) return;
        m_ppq = end.m_ppq;
        const double quarters = (bar->second.first - 1.0) * 4.0 / bar->second.second;
        m_elementStackMap[layer] = {};
        this->FillSpace(layer, std::min(place, static_cast<int>(std::lround(quarters * m_ppq))), end.m_count);
        return;
    }
    LayerElement *element = holder->second;
    if (!element->Is({ MSPACE, SPACE })) return;
    // A gap that is written again after the import, with one space or several, is two then: a clef between its spaces
    // left it as it was. (A hidden rest in a tuplet stays as it is, the clef after it)
    const auto gap = std::find_if(m_inexactGaps.begin(), m_inexactGaps.end(), [element](const auto &gap) {
        return std::find(gap.m_spaces.begin(), gap.m_spaces.end(), element) != gap.m_spaces.end();
    });
    const bool isKnown = (gap != m_inexactGaps.end());
    musicxml::InexactGap before{ { element }, 0, m_ppq, Fraction(1) };
    if (isKnown) before = *gap;
    if (!isItsOwn && (before.m_spaces.size() == 1)) return;
    if (!isKnown && element->GetFirstAncestor(TUPLET)) return;
    const auto first = std::find_if(
        times.begin(), holder, [&before](const auto &time) { return time.second == before.m_spaces.front(); });
    const int start = (first == times.begin()) ? 0 : std::prev(first)->first;
    if (!isKnown) before.m_ticks = holder->first - start;
    musicxml::InexactGap after = before;
    const auto split = std::find(before.m_spaces.begin(), before.m_spaces.end(), element) - before.m_spaces.begin()
        + ((place == holder->first) ? 1 : 0);
    before.m_spaces.resize(split);
    after.m_spaces.erase(after.m_spaces.begin(), after.m_spaces.begin() + split);
    if ((place <= start) || after.m_spaces.empty()) return; // (the clef is at its beginning, or at its end)
    before.m_ticks = OnStepOf(place - start, before.m_ticks, before.m_ppq);
    after.m_ticks = after.m_ticks - before.m_ticks;
    if (isKnown) m_inexactGaps.erase(gap);

    if (place < holder->first) {
        Object *parent = element->GetParent();
        Space *space = NewBesideSequence<Space>(element, "to" + std::to_string(place));
        parent->InsertBefore(element, space);
        before.m_spaces.push_back(space);
        times.emplace(place, space);
        if (element->Is(MSPACE)) {
            Space *rest = NewBesideSequence<Space>(element, "space");
            rest->SetID(element->GetID());
            parent->ReplaceChild(element, rest);
            delete element;
            holder->second = rest;
            after.m_spaces.front() = rest;
        }
    }
    m_inexactGaps.push_back(before);
    m_inexactGaps.push_back(after);
}

void MusicXmlInput::GenerateID(pugi::xml_node node)
{
    std::string id = std::string(node.name()).at(0) + Object::GenerateHashID();
    node.append_attribute("xml:id").set_value(id.c_str());
}

//////////////////////////////////////////////////////////////////////////////
// Tie and slurs stack management

void MusicXmlInput::OpenTie(Note *note, Tie *tie, int layerNum, int position, const Measure *measure, int end)
{
    tie->SetStartid("#" + note->GetID());
    m_tieStack.push_back(musicxml::OpenTie(tie, note, layerNum, position, measure, end));
}

void MusicXmlInput::CloseTie(Note *note, int layerNum, int position, int onset)
{
    // a stop no open tie ends where it is read: its start may be read after it (in a voice read later), matched at
    // the measure's end
    m_tieStopStack.push_back(musicxml::CloseTie(note, layerNum, position, onset));
}

void MusicXmlInput::PassTies(int layerNum, int position)
{
    for (musicxml::OpenTie &tie : m_tieStack) {
        if ((tie.m_layerNum != layerNum) || (position <= tie.m_position)) continue;
        if (tie.m_nextPosition < 0) {
            tie.m_nextPosition = position;
        }
        else if (tie.m_nextPosition != position) {
            tie.m_passed = true;
        }
    }
}

bool MusicXmlInput::EndsAt(
    const musicxml::OpenTie &tie, int layerNum, int position, const Measure *measure, int onset)
{
    // A tie joins a note to the next note of its voice (MusicXML: the start on one note, the stop on the next; a gap
    // no note or rest fills is no notation), or to a note of another voice that begins where it ends. (Any later
    // stop of its pitch closed it, however many notes on, or in another part: W55)
    if (tie.m_layerNum == layerNum) {
        return !tie.m_passed && (tie.m_nextPosition == position);
    }
    if (measure == tie.m_measure) return !tie.m_carried && (tie.m_end == onset);
    return tie.m_atBarLine && (onset == 0);
}

void MusicXmlInput::OfferToTies(const Note *note, int layerNum, const Measure *measure, int onset)
{
    for (musicxml::OpenTie &tie : m_tieStack) {
        // (a grace note takes no time: its tie ends where the note itself begins)
        if (tie.m_next || (tie.m_note == note) || (tie.m_layerNum != layerNum)) continue;
        // (its written pitch: unpitched notes all compare as one, but for their place on the staff)
        if (!note->IsUnisonWith(tie.m_note) || (note->GetLoc() != tie.m_note->GetLoc())) continue;
        const bool isAtItsEnd
            = (measure == tie.m_measure) ? (tie.m_end == onset) : (tie.m_atBarLine && (onset == 0));
        if (isAtItsEnd) tie.m_next = note;
    }
}

void MusicXmlInput::EndTie(Tie *tie, const Note *note)
{
    tie->SetEndid("#" + note->GetID());
    m_tieEnds.insert(note);
}

void MusicXmlInput::EndOpenTie(std::vector<musicxml::OpenTie>::iterator tie, const std::string &measureNum)
{
    // MusicXML 4.0 joins "two notes of the same pitch" by a start on the first and a stop on the second, and says
    // nothing of a start whose file writes no stop (Dolet for Sibelius, Notation Composer, MuseScore 0.9: 3,071 ties of
    // MuseNote's songs). MuseScore ends it on the note of its pitch and spelling that follows straight after it in its
    // voice, and so does this. (It was left out, neither drawn nor heard: MuseNote RC299.) A note another tie ends on is
    // that one's.
    if (tie->m_next && !m_tieEnds.contains(tie->m_next)) {
        this->EndTie(tie->m_tie, tie->m_next);
        m_tieStack.erase(tie);
        return;
    }
    LogWarning("MusicXML import: a tie in measure %s that no note of its pitch continues is left out",
        measureNum.c_str());
    Tie *dropped = tie->m_tie;
    std::erase_if(m_controlElements, [dropped](const auto &element) { return element.second == dropped; });
    delete dropped;
    m_tieStack.erase(tie);
}

void MusicXmlInput::OpenSlur(Measure *measure, short int number, Slur *slur, curvature_CURVEDIR dir)
{
    // try to match open slur with slur stops within that measure
    for (auto iter = m_slurStopStack.begin(); iter != m_slurStopStack.end(); ++iter) {
        if ((iter->second.m_number == number) && (iter->second.m_measure == measure)) {
            slur->SetEndid("#" + iter->first->GetID());
            slur->SetCurvedir(CombineCurvedir(dir, iter->second.m_curvedir));
            m_slurStopStack.erase(iter);
            return;
        }
    }
    // create new slur otherwise
    musicxml::OpenSlur openSlur(measure, number, dir);
    m_slurStack.push_back({ slur, openSlur });
}

void MusicXmlInput::CloseSlur(Measure *measure, short int number, LayerElement *element, curvature_CURVEDIR dir)
{
    // try to match slur stop to open slurs by slur number
    std::vector<std::pair<Slur *, musicxml::OpenSlur>>::reverse_iterator riter;
    for (riter = m_slurStack.rbegin(); riter != m_slurStack.rend(); ++riter) {
        if (riter->second.m_number == number) {
            riter->first->SetEndid("#" + element->GetID());
            riter->first->SetCurvedir(CombineCurvedir(riter->second.m_curvedir, dir));
            m_slurStack.erase(std::next(riter).base());
            return;
        }
    }
    // add to m_slurStopStack, if not able to be closed
    musicxml::CloseSlur closeSlur(measure, number, dir);
    m_slurStopStack.push_back({ element, closeSlur });
}

int MusicXmlInput::ContainersAroundBeams(Layer *layer) const
{
    const std::vector<LayerElement *> &stack = m_elementStackMap.at(layer);
    return static_cast<int>(
        std::count_if(stack.begin(), stack.end(), [](const LayerElement *element) { return !element->Is(BEAM); }));
}

MusicXmlInput::BeamId MusicXmlInput::BeamIdTaken(const pugi::xml_node &node, bool hasTupletStart, Layer *layer)
{
    // (as the reader judged it: the first "end" of any voice further on in the measure, and a beam left open takes the
    // next begin of its layer into it)
    if (!BeamMarksOf(node).select_node("beam[@number='1' and text()='begin']")) return BeamId::None;
    const pugi::xml_node end = node.select_node("./following-sibling::note[beam[@number='1' and text()='end']]").node();
    bool isInTuplet = false;
    if (hasTupletStart) {
        // the tuplet was opened first where its stop comes after the beam's end, or never
        const pugi::xml_node stop = node.select_node("./following-sibling::note[notations/tuplet[@type='stop']]").node();
        isInTuplet = end && (end != stop);
        for (pugi::xml_node it = stop; isInTuplet && it; it = it.next_sibling()) isInTuplet = (it != end);
    }
    else {
        const pugi::xml_node staff = node.child("staff");
        const pugi::xml_node endStaff = end.child("staff");
        if (!end || (staff && endStaff && (staff.text().as_int() != endStaff.text().as_int()))) return BeamId::AfterNote;
    }
    if (node.select_node("notations/ornaments/tremolo[@type='start']")) return BeamId::None;
    std::vector<int> &open = m_beamsOpenBefore[layer];
    const int around = this->ContainersAroundBeams(layer);
    if (!isInTuplet && !open.empty() && (open.back() >= around) && !node.child("grace")) return BeamId::None;
    open.push_back(around + (isInTuplet ? 1 : 0));
    return BeamId::AheadOfNote;
}

void MusicXmlInput::CloseBeams(const pugi::xml_node &node, Layer *layer, LayerElement *element)
{
    // a beam that takes no id of the sequence (BeamIdTaken)
    if (m_beamWithNoId) m_beamWithNoId->SetID(element->GetID() + "-beam");
    m_beamWithNoId = NULL;
    const pugi::xml_node marks = BeamMarksOf(node);
    std::vector<int> &open = m_beamsOpenBefore[layer];
    if (!open.empty() && marks.select_node("beam[text()='end']") && !marks.select_node("beam[text()='continue']")) {
        open.pop_back();
    }

    std::erase_if(m_openBeams, [&](const auto &open) {
        if (open.second != node) return false;
        std::erase(m_elementStackMap.at(layer), open.first);
        return true;
    });
    std::erase_if(m_beamspanStack, [&](const auto &open) {
        if (open.second != node) return false;
        open.first->SetEndid("#" + element->GetID());
        return true;
    });
}

//////////////////////////////////////////////////////////////////////////////
// Text rendering

std::string MusicXmlInput::GetWordsOrDynamicsText(const pugi::xml_node node) const
{
    if (IsElement(node, "words")) {
        return GetContent(node);
    }
    if (IsElement(node, "dynamics")) {
        std::string dynamStr;
        for (pugi::xml_node xmlDynamPart : node.children()) {
            if (std::string(xmlDynamPart.name()) == "other-dynamics") {
                if (xmlDynamPart != node.first_child()) dynamStr += " ";
                dynamStr += xmlDynamPart.text().as_string();
                if (xmlDynamPart != node.last_child()) dynamStr += " ";
            }
            else {
                dynamStr += xmlDynamPart.name();
            }
        }
        return dynamStr;
    }
    return std::string();
}

void MusicXmlInput::TextRendition(const pugi::xpath_node_set words, ControlElement *element) const
{
    for (pugi::xpath_node_set::const_iterator it = words.begin(); it != words.end(); ++it) {
        pugi::xml_node textNode = it->node();
        pugi::xml_node soundNode = textNode.parent().next_sibling("sound");
        std::string textStr = GetWordsOrDynamicsText(textNode);
        std::string textColor = textNode.attribute("color").as_string();
        Object *textParent = element;
        if (!std::strncmp(textNode.name(), "symbol", 6)) {
            Symbol *symbol = new Symbol();
            symbol->SetGlyphAuth("smufl");
            symbol->SetColor(textColor);
            symbol->SetGlyphName(textNode.text().as_string());
            element->AddChild(symbol);
            continue;
        }
        else if (!std::strncmp(textNode.name(), "coda", 4) || !std::strncmp(textNode.name(), "segno", 5)) {
            // for cases we have coda/segno and text in one direction
            Symbol *symbol = new Symbol();
            symbol->SetGlyphAuth("smufl");
            symbol->SetColor(textColor);
            symbol->SetGlyphName(textNode.name());
            element->AddChild(symbol);
            continue;
        }
        // 6.2.0 built a rend for words with one of these attributes, or with any sound but a dynamics' or a tempo's:
        // one built for other words takes no id of the sequence (MuseNote RC473)
        const bool styled = textNode.attribute("xml:lang") || textNode.attribute("xml:space")
            || textNode.attribute("color") || textNode.attribute("halign") || textNode.attribute("font-family")
            || textNode.attribute("font-style") || textNode.attribute("font-weight") || textNode.attribute("enclosure");
        const bool hadRend
            = styled || (soundNode && !(soundNode.attribute("dynamics") || soundNode.attribute("tempo")));
        const auto newRend = [element, hadRend]() {
            return hadRend ? new Rend()
                           : NewBesideSequence<Rend>(element, "words" + std::to_string(element->GetChildCount() + 1));
        };
        if (styled || textNode.attribute("justify")) {
            Rend *rend = newRend();
            rend->SetLang(textNode.attribute("xml:lang").as_string());
            rend->SetColor(textColor);
            // (its halign, or its justify where it has none: the justify was not read, MuseNote RC439)
            rend->SetHalign(rend->AttHorizontalAlign::StrToHorizontalalignment(HalignOf(textNode)));
            rend->SetSpace(textNode.attribute("xml:space").as_string());
            rend->SetFontfam(textNode.attribute("font-family").as_string());
            rend->SetFontstyle(rend->AttTypography::StrToFontstyle(textNode.attribute("font-style").as_string()));
            rend->SetFontweight(rend->AttTypography::StrToFontweight(textNode.attribute("font-weight").as_string()));
            rend->SetRend(ConvertEnclosure(textNode.attribute("enclosure").as_string()));
            element->AddChild(rend);
            textParent = rend;
        }
        // The words of a jump whose sound says it (a D.C., a D.S., a To Coda, a Fine: as ReadMusicXmlSound reads
        // them) are drawn right-aligned, ending where the jump is; a jump's words that stand at their bar's end (after
        // all of its music, or after its last note or rest has begun) are so drawn whatever their sound, once every
        // part is read (AlignJumpWordsAtBarEnd). (Any words with a sound but a
        // dynamics or a tempo were: a coda's heading where the coda starts (a sound coda), and words whose sound says
        // no jump (an empty one, or one that only says where they take effect, as MuseNote's MusicXML export writes
        // for words drawn away from it) were drawn ending at their place, over the bar before. MuseNote RC426.)
        else if (SoundSaysJump(soundNode)) {
            Rend *rend = newRend();
            rend->SetHalign(HORIZONTALALIGNMENT_right);
            element->AddChild(rend);
            textParent = rend;
        }
        else if (hadRend) {
            Object::GenerateHashID();
        }
        // Whitespace line breaks are significant in MusicXML => split into lines
        std::stringstream sstream(textStr);
        std::string line;
        bool firstLine = true;
        while (std::getline(sstream, line)) {
            if (!firstLine) {
                textParent->AddChild(new Lb());
            }
            Text *text = new Text();
            text->SetText(UTF8to32(line));
            textParent->AddChild(text);
            firstLine = false;
        }
        // One at the text's end is layout where the mark ends, and divides it from what follows it in its
        // <direction-type> (it was lost, and both stood on one line: MuseNote RC595)
        if (textStr.ends_with('\n') && textNode.select_node("following-sibling::*[normalize-space()]")) {
            textParent->AddChild(
                NewBesideSequence<Lb>(textParent, "break" + std::to_string(textParent->GetChildCount() + 1)));
        }
    }
}

std::string MusicXmlInput::HalignOf(const pugi::xml_node node)
{
    const pugi::xml_attribute halign = node.attribute("halign");
    return (halign ? halign : node.attribute("justify")).as_string();
}

//////////////////////////////////////////////////////////////////////////////
// Style part and group names

std::string MusicXmlInput::StyleLabel(pugi::xml_node display)
{
    std::string displayText;
    for (pugi::xml_node child : display.children()) {
        if (!std::strncmp(child.name(), "display", 7)) displayText += child.text().as_string();
        if (!std::strncmp(child.name(), "accidental", 10)) displayText += ConvertFigureGlyph(child.text().as_string());
    }
    return displayText;
}

//////////////////////////////////////////////////////////////////////////////
// Print Metronome

void MusicXmlInput::PrintMetronome(pugi::xml_node metronome, Tempo *tempo)
{
    std::string rawText;

    const Text *tempoText = vrv_cast<const Text *>(tempo->FindDescendantByType(TEXT, 1));
    if (tempoText) {
        // if there is a tempo text, insert a space
        std::string tempoString = UTF32to8(tempoText->GetText());
        if (!isspace(tempoString.back())) {
            Text *text = new Text();
            text->SetText(UTF8to32(" "));
            tempo->AddChild(text);
        }
    }

    bool paren = false;
    if (metronome.attribute("parentheses").as_bool()) {
        Text *text = new Text();
        text->SetText(UTF8to32("("));
        tempo->AddChild(text);
        paren = true;
    }

    // build a sequence based on the elements present in the metronome
    std::list<std::pair<MetronomeElements, std::string>> metronomeElements;
    for (pugi::xml_node child : metronome.children()) {
        if ("beat-unit-dot" == std::string(child.name())) {
            metronomeElements.emplace_back(std::make_pair(MetronomeElements::BEAT_UNIT_DOT, ""));
        }
        else if ("beat-unit" == std::string(child.name())) {
            if (!metronomeElements.empty()) {
                metronomeElements.emplace_back(std::make_pair(MetronomeElements::SEPARATOR, " = "));
            }
            metronomeElements.emplace_back(std::make_pair(MetronomeElements::BEAT_UNIT, child.text().as_string()));
        }
        else if ("per-minute" == std::string(child.name())) {
            if (!metronomeElements.empty()) {
                metronomeElements.emplace_back(std::make_pair(MetronomeElements::SEPARATOR, " = "));
            }
            metronomeElements.emplace_back(std::make_pair(MetronomeElements::PER_MINUTE, child.text().as_string()));
        }
    }

    bool start = true;
    // process metronome element sequence
    for (auto iter = metronomeElements.begin(); iter != metronomeElements.end(); ++iter) {
        switch (iter->first) {
            case MetronomeElements::BEAT_UNIT: {
                std::u32string verovioText = ConvertTypeToVerovioText(iter->second);
                // find separator or use end() if there is no separator
                const auto separator = std::find_if(iter, metronomeElements.end(),
                    [](const auto pair) { return pair.first == MetronomeElements::SEPARATOR; });
                const short int dotCount = (short int)std::count_if(
                    iter, separator, [](const auto pair) { return pair.first == MetronomeElements::BEAT_UNIT_DOT; });
                for (short int i = 0; i < dotCount; ++i) {
                    verovioText += UTF8to32(" ");
                    verovioText += U"\xECB7"; // SMUFL augmentation dot
                }
                // set @mmUnit and @mmDots attributes only based on the first beat-unit in the sequence
                if (start) {
                    tempo->SetMmUnit(ConvertTypeToDur(iter->second));
                    if (dotCount) tempo->SetMmDots(dotCount);
                    start = false;
                }
                if (!verovioText.empty()) {
                    Rend *rend = new Rend;
                    rend->SetGlyphAuth("smufl");
                    Text *text = new Text();
                    text->SetText(verovioText);
                    rend->AddChild(text);
                    tempo->AddChild(rend);
                }
                break;
            }
            case MetronomeElements::BEAT_UNIT_DOT: {
                // don't do anything here, dots are counted in the BEAT_UNIT section
                break;
            }
            case MetronomeElements::PER_MINUTE: {
                // Use the first floating-point number on the line to set @mm:
                std::string matches("0123456789");
                std::size_t offset = iter->second.find_first_of(matches);
                if (offset < iter->second.length()) {
                    // (std::stod threw, out of the library, for a number too large or too small for a double)
                    const double mmval = std::strtod(iter->second.c_str() + offset, NULL);
                    if (std::isfinite(mmval)) tempo->SetMm(mmval);
                }
                if (!iter->second.empty()) {
                    Text *text = new Text();
                    text->SetText(UTF8to32(iter->second));
                    tempo->AddChild(text);
                }
                break;
            }
            case MetronomeElements::SEPARATOR: {
                Text *text = new Text();
                text->SetText(UTF8to32(iter->second));
                tempo->AddChild(text);
                break;
            }
        }
    }

    if (paren) {
        Text *text = new Text();
        text->SetText(UTF8to32(")"));
        tempo->AddChild(text);
    }
}

//////////////////////////////////////////////////////////////////////////////
// Parsing methods

namespace {

    // A text as MEI holds it, in [parent] and in all it holds (MuseNote patch 89, RC103): texts side by side are one (a
    // tempo's "(", " = ", its number and ")" were four), an empty text is none (an empty lyric), and white space with a
    // line break at the start of the first child or the end of the last, which the MEI reader takes as the file's
    // layout, is taken off (a lyric "nel" and a newline). The score read back from its MEI is the score it was: the
    // reader's transposed and one-part views are drawn from it
    void HoldTextsAsMeiHoldsThem(Object *parent)
    {
        std::vector<Object *> gone;
        Text *previous = NULL;
        for (Object *child : parent->GetChildren()) {
            if (!child->Is(TEXT)) {
                previous = NULL;
                continue;
            }
            Text *text = vrv_cast<Text *>(child);
            if (previous) {
                previous->SetText(previous->GetText() + text->GetText());
                gone.push_back(text);
            }
            else {
                previous = text;
            }
        }
        for (Object *text : gone) parent->DeleteChild(text);
        const ArrayOfObjects &children = parent->GetChildren();
        if (!children.empty() && children.front()->Is(TEXT)) {
            Text *first = vrv_cast<Text *>(children.front());
            first->SetText(LeftTrimLaidOut(first->GetText()));
        }
        if (!children.empty() && children.back()->Is(TEXT)) {
            Text *last = vrv_cast<Text *>(children.back());
            last->SetText(RightTrimLaidOut(last->GetText()));
        }
        gone.clear();
        for (Object *child : parent->GetChildren()) {
            if (child->Is(TEXT) && vrv_cast<Text *>(child)->GetText().empty()) gone.push_back(child);
        }
        for (Object *text : gone) parent->DeleteChild(text);
        for (Object *child : parent->GetChildren()) HoldTextsAsMeiHoldsThem(child);
    }

    // [ending] named as its MusicXML start [info] names it (MuseNote RC409). The number names the passes the ending is
    // played in: MEI's @n, which the order of play, the editors and the exports read. The text is what the page prints
    // where it differs from the number ("1.", "Fine", the "2" of a second ending its exporter numbers "1"): MEI's
    // @label, which the engine draws before @n (upstream 57f56d0da). (Upstream's reader writes the text as @n, and the
    // passes are then read from what is printed: an ending "Fine" names none, and "1." is no MusicXML number.)
    //
    // A number of spaces alone is MusicXML's blank number, "used when software knows that an ending is present, but
    // cannot determine the type of the ending": it names no pass, as an empty one, and gives no @n, which MEI's @n
    // (a word, no spaces) would not allow (MuseNote RC417).
    void NameEnding(Ending *ending, const musicxml::EndingInfo &info)
    {
        if (info.m_number.find_first_not_of(' ') != std::string::npos) ending->SetN(info.m_number);
        if (!info.m_text.empty() && (info.m_text != info.m_number)) ending->SetLabel(info.m_text);
    }

} // namespace

namespace {

    // MuseNote patch 330 (RC486): whether the file is MuseScore's from before 3.5, which wrote <cue/> for every small
    // chord (its exportxml.cpp up to 3.4.2: "else if (note->chord()->small()) // need this only once per chord").
    // From 3.5 on it is a small note's that does not play (isCueNote)
    bool IsMuseScoreBefore3_5(const pugi::xml_node &root)
    {
        const pugi::xpath_node software
            = root.select_node("/score-partwise/identification/encoding/software[starts-with(., 'MuseScore ')]");
        if (!software) return false;
        static const std::regex version("MuseScore (\\d+)\\.(\\d+).*");
        const std::string name = software.node().text().as_string();
        std::smatch m;
        if (!std::regex_match(name, m, version)) return false;
        const std::optional<int> major = ToInt(m[1].str());
        const std::optional<int> minor = ToInt(m[2].str());
        return major && minor && ((*major < 3) || ((*major == 3) && (*minor < 5)));
    }

    // MuseNote patch 330 (RC486): a cue note, and the size a note, chord or rest is drawn at where a cue note's own
    // size does not say it
    template <class ELEMENT> void SetCueAndSize(ELEMENT *element, bool isCue, bool isSmall)
    {
        element->SetCue(isCue ? BOOLEAN_true : BOOLEAN_NONE);
        data_FONTSIZE size;
        if (isSmall != isCue) size.SetTerm(isSmall ? FONTSIZETERM_small : FONTSIZETERM_normal);
        element->SetFontsize(size);
    }

    // A grace note's or chord's stroke and time (MusicXML 4.0, <grace>). The stroke is @slash. The time is taken from
    // the note before or after it by @steal-time-previous and @steal-time-following, a percentage of that note; with
    // neither (or as much of both), one with a stroke takes it from the note before. (The stroke alone decided it:
    // MuseNote RC531) MEI says the stroke by @stem.mod
    template <class ELEMENT> void SetGraceAndStroke(ELEMENT *element, const pugi::xml_node &grace)
    {
        const bool stroke = grace.attribute("slash").as_bool();
        const auto percentOf = [&grace](const char *name) { // (MusicXML's percent: 0 to 100)
            const double value = grace.attribute(name).as_double();
            return ((value > 0) && (value <= 100)) ? value : 0.0;
        };
        const double previous = percentOf("steal-time-previous");
        const double following = percentOf("steal-time-following");
        const bool before = (previous == following) ? stroke : (previous > following);
        element->SetGrace(before ? GRACE_unacc : GRACE_acc);
        if (stroke || before) element->SetStemMod(stroke ? STEMMODIFIER_1slash : STEMMODIFIER_none);
        if (const double percent = std::max(previous, following); percent > 0) element->SetGraceTime(percent);
    }

    // MuseNote patch 333 (RC502): whether the file is of Dolet for Sibelius before its version 4: "Dolet 3.2 for
    // Sibelius", "Dolet for Sibelius 1.3"
    bool IsDoletForSibeliusBefore4(const pugi::xml_node &root)
    {
        const pugi::xpath_node software
            = root.select_node("/score-partwise/identification/encoding/software[contains(., 'for Sibelius')]");
        if (!software) return false;
        static const std::regex version("Dolet (?:(\\d+)\\S* )?for Sibelius(?: (\\d+))?.*");
        const std::string name = software.node().text().as_string();
        std::smatch m;
        if (!std::regex_match(name, m, version)) return false;
        return ToInt(m[1].matched ? m[1].str() : m[2].str()).value_or(4) < 4;
    }

} // namespace

bool MusicXmlInput::ReadMusicXml(pugi::xml_node root)
{
    assert(root);

    m_isBeamMarkSetting = IsDoletForSibeliusBefore4(root);

    m_isCueSmall = IsMuseScoreBefore3_5(root);

    m_isOffsetTime
        = !!root.select_node("/score-partwise/identification/encoding/software[starts-with(., 'MuseScore ')]");

    // initialize accidentals map
    this->ResetAccidentals();

    // check for multimetric music
    bool multiMetric = root.select_node("/score-partwise/part/measure[@non-controlling='yes']");
    if (multiMetric) {
        LogError("MusicXML import: Multimetric music detected. Import cancelled.");
        // (The file is not read. The process is not the reader's to end: MuseNote RC624)
        return false;
    }

    this->ReadMusicXmlTitle(root);

    // the mdiv
    Mdiv *mdiv = new Mdiv();
    mdiv->SetVisibility(Visible);
    m_doc->AddChild(mdiv);
    // the score
    Score *score = new Score();
    mdiv->AddChild(score);
    // the section
    Section *section = new Section();
    score->AddChild(section);
    m_sections.push_back({ musicxml::SectionInfo(), {} });
    // initialize layout
    if (root.select_node("/score-partwise/part/measure/print[@new-system or @new-page]")) {
        m_layoutInformation = LAYOUT_ENCODED;
        if (!root.select_node("/score-partwise/part[1]/measure[1]/print[@new-system or @new-page]")) {
            // always start with a new page
            Pb *pb = new Pb();
            section->AddChild(pb);
        }
    }

    pugi::xpath_node layout = root.select_node("/score-partwise/defaults/page-layout");
    const float bottom = layout.node().select_node("page-margins/bottom-margin").node().text().as_float();

    // generate page head
    pugi::xpath_node_set credits = root.select_nodes("/score-partwise/credit[@page='1']/credit-words");
    if (!credits.empty()) {
        PgHead *head = NULL;
        PgFoot *foot = NULL;
        for (pugi::xpath_node_set::const_iterator it = credits.begin(); it != credits.end(); ++it) {
            pugi::xpath_node words = *it;
            Rend *rend = new Rend();
            Text *text = new Text();
            text->SetText(UTF8to32(words.node().text().as_string()));
            std::string lang = words.node().attribute("xml:lang").as_string();
            rend->SetColor(words.node().attribute("color").as_string());
            // (its halign, or its justify where it has none: the justify alone was read, MuseNote RC439)
            rend->SetHalign(rend->AttHorizontalAlign::StrToHorizontalalignment(HalignOf(words.node())));
            rend->SetValign(
                rend->AttVerticalAlign::StrToVerticalalignment(words.node().attribute("valign").as_string()));
            rend->SetFontstyle(rend->AttTypography::StrToFontstyle(words.node().attribute("font-style").as_string()));
            // rend->SetFontsize(rend->AttTypography::StrToFontsize(words.node().attribute("font-size").as_string()+std::string("pt")));
            rend->SetFontweight(
                rend->AttTypography::StrToFontweight(words.node().attribute("font-weight").as_string()));
            rend->AddChild(text);
            if (words.node().attribute("default-y").as_float() < 2 * bottom) {
                if (!foot) {
                    foot = new PgFoot();
                }
                foot->AddChild(rend);
            }
            else {
                if (!head) {
                    head = new PgHead();
                }
                head->SetFunc(PGFUNC_first);
                head->AddChild(rend);
            }
        }
        if (head) {
            assert(score->GetScoreDef());
            score->GetScoreDef()->AddChild(head);
        }
        if (foot) {
            assert(score->GetScoreDef());
            score->GetScoreDef()->AddChild(foot);
        }
    }

    std::vector<StaffGrp *> m_staffGrpStack;
    StaffGrp *staffGrp = new StaffGrp();
    assert(score->GetScoreDef());
    score->GetScoreDef()->AddChild(staffGrp);
    m_staffGrpStack.push_back(staffGrp);

    short int staffOffset = 0;

    pugi::xpath_node scoreMidiBpm = root.select_node("/score-partwise/part[1]/measure[1]/sound[@tempo][1]");
    if (scoreMidiBpm) {
        assert(score->GetScoreDef());
        score->GetScoreDef()->SetMidiBpm(scoreMidiBpm.node().attribute("tempo").as_double());
        // The tempo the score starts at, before its first bar (MuseNote RC182: a bare <sound tempo> is judged by it),
        // read as every tempo is (MuseNote RC191)
        m_tempoPlaces[{ -1, 0.0 }] = Tempo::PlaysAt(score->GetScoreDef(), score->GetScoreDef());
    }

    pugi::xpath_node_set partListChildren = root.select_nodes("/score-partwise/part-list/*");
    for (pugi::xpath_node_set::const_iterator it = partListChildren.begin(); it != partListChildren.end(); ++it) {
        pugi::xpath_node xpathNode = *it;
        if (IsElement(xpathNode.node(), "part-group")) {
            if (HasAttributeWithValue(xpathNode.node(), "type", "start")) {
                StaffGrp *staffGrp = new StaffGrp();
                // read the group-symbol (MEI @symbol)
                const std::string groupGymbol = xpathNode.node().child("group-symbol").text().as_string();
                if (!groupGymbol.empty()) {
                    GrpSym *grpSym = new GrpSym();
                    if (groupGymbol == "brace") {
                        grpSym->SetSymbol(staffGroupingSym_SYMBOL_brace);
                    }
                    else if (groupGymbol == "line") {
                        grpSym->SetSymbol(staffGroupingSym_SYMBOL_line);
                    }
                    else if (groupGymbol == "bracket") {
                        grpSym->SetSymbol(staffGroupingSym_SYMBOL_bracket);
                    }
                    else if (groupGymbol == "square") {
                        grpSym->SetSymbol(staffGroupingSym_SYMBOL_bracketsq);
                    }
                    staffGrp->AddChild(grpSym);
                }
                const std::string groupBarline = xpathNode.node().child("group-barline").text().as_string();
                if (!groupBarline.empty()) staffGrp->SetBarThru((groupBarline == "no") ? BOOLEAN_false : BOOLEAN_true);
                if (groupBarline == "Mensurstrich") staffGrp->SetBarMethod(BARMETHOD_mensur);
                // now stack it
                const std::string groupName
                    = GetContentOfChild(xpathNode.node(), "group-name[not(@print-object='no')]");
                const std::string groupAbbr
                    = GetContentOfChild(xpathNode.node(), "group-abbreviation[not(@print-object='no')]");
                if (!groupName.empty() && !m_label) {
                    m_label = new Label();
                    if (xpathNode.node().select_node("group-name-display[not(@print-object='no')]")) {
                        const std::string name = StyleLabel(xpathNode.node().child("group-name-display"));
                        Text *text = new Text();
                        text->SetText(UTF8to32(name));
                        m_label->AddChild(text);
                    }
                    else {
                        Text *text = new Text();
                        text->SetText(UTF8to32(groupName));
                        m_label->AddChild(text);
                    }
                    staffGrp->AddChild(m_label);
                    m_label = NULL;
                }
                if (!groupAbbr.empty() && !m_labelAbbr) {
                    m_labelAbbr = new LabelAbbr();
                    if (xpathNode.node().select_node("group-abbreviation-display[not(@print-object='no')]")) {
                        const std::string name = StyleLabel(xpathNode.node().child("group-abbreviation-display"));
                        Text *text = new Text();
                        text->SetText(UTF8to32(name));
                        m_labelAbbr->AddChild(text);
                    }
                    else {
                        Text *text = new Text();
                        text->SetText(UTF8to32(groupAbbr));
                        m_labelAbbr->AddChild(text);
                    }
                    staffGrp->AddChild(m_labelAbbr);
                    m_labelAbbr = NULL;
                }
                m_staffGrpStack.back()->AddChild(staffGrp);
                m_staffGrpStack.push_back(staffGrp);
            }
            // this is the end of a part-group. One without a start must not take the root group off the stack:
            // the score-parts that follow are added to its back()
            else if (m_staffGrpStack.size() > 1) {
                StaffGrp *closed = m_staffGrpStack.back();
                m_staffGrpStack.pop_back();
                // A group closed with no part in it would be an empty <staffGrp>, which MEIInput refuses when the
                // document is read back from its own MEI (for the MIDI document, or by whoever loads the export)
                if (!closed->FindDescendantByType(STAFFDEF)) {
                    m_staffGrpStack.back()->DeleteChild(closed);
                }
            }
        }
        else if (IsElement(xpathNode.node(), "score-part")) {
            // get the attributes element of the first measure of the part
            const std::string partId = xpathNode.node().attribute("id").as_string();
            pugi::xpath_node partFirstMeasure
                = SelectWithValue(root, "/score-partwise/part[@id = $value]/measure[1]", partId);
            if (!partFirstMeasure.node().child("attributes")) {
                LogWarning("MusicXML import: Could not find the 'attributes' element in the first "
                           "measure of part '%s'",
                    partId.c_str());
                continue;
            }
            // part-name should be revised, as soon MEI can suppress labels
            const std::string partName = GetContentOfChild(xpathNode.node(), "part-name[not(@print-object='no')]");
            const std::string partAbbr
                = GetContentOfChild(xpathNode.node(), "part-abbreviation[not(@print-object='no')]");
            pugi::xml_node midiInstrument = xpathNode.node().child("midi-instrument");
            if (!partName.empty() && !m_label) {
                m_label = new Label();
                if (xpathNode.node().select_node("part-name-display[not(@print-object='no')]")) {
                    const std::string name = StyleLabel(xpathNode.node().child("part-name-display"));
                    Text *text = new Text();
                    text->SetText(UTF8to32(name));
                    m_label->AddChild(text);
                }
                else {
                    std::stringstream sstream(partName);
                    std::string line;
                    bool firstLine = true;
                    while (std::getline(sstream, line)) {
                        if (!firstLine) {
                            m_label->AddChild(new Lb());
                        }
                        Text *text = new Text();
                        text->SetText(UTF8to32(line));
                        m_label->AddChild(text);
                        firstLine = false;
                    }
                }
            }
            if (!partAbbr.empty() && !m_labelAbbr) {
                m_labelAbbr = new LabelAbbr();
                if (xpathNode.node().select_node("part-abbreviation-display[not(@print-object='no')]")) {
                    const std::string name = StyleLabel(xpathNode.node().child("part-abbreviation-display"));
                    Text *text = new Text();
                    text->SetText(UTF8to32(name));
                    m_labelAbbr->AddChild(text);
                }
                else {
                    std::stringstream sstream(partAbbr);
                    std::string line;
                    bool firstLine = true;
                    while (std::getline(sstream, line)) {
                        if (!firstLine) {
                            m_labelAbbr->AddChild(new Lb());
                        }
                        Text *text = new Text();
                        text->SetText(UTF8to32(line));
                        m_labelAbbr->AddChild(text);
                        firstLine = false;
                    }
                }
            }
            if (midiInstrument && !m_instrdef) {
                m_instrdef = new InstrDef;
                m_instrdef->SetMidiInstrname(m_instrdef->AttMidiInstrument::StrToMidinames(
                    midiInstrument.child("midi-name").text().as_string()));
                pugi::xml_node midiChannel = midiInstrument.child("midi-channel");
                if (midiChannel) m_instrdef->SetMidiChannel(midiChannel.text().as_int() - 1);
                // pugi::xml_node midiPan = midiInstrument.child("pan");
                // if (midiPan) instrdef->SetMidiPan(midiPan.text().as_int());
                pugi::xml_node midiProgram = midiInstrument.child("midi-program");
                if (midiProgram) m_instrdef->SetMidiInstrnum(midiProgram.text().as_int() - 1);
                pugi::xml_node midiVolume = midiInstrument.child("volume");
                if (midiVolume) m_instrdef->SetMidiVolume(midiVolume.text().as_int());
            }
            // MIDI keys of unpitched notes, only for parts playing on the percussion channel 10
            const pugi::xpath_node_set midiInstruments = xpathNode.node().select_nodes("midi-instrument");
            const bool isPercussion = (midiInstrument.child("midi-channel").text().as_int() == 10);
            for (const pugi::xpath_node &instrument : midiInstruments) {
                const int key = instrument.node().child("midi-unpitched").text().as_int();
                if (!isPercussion || (key < 1) || (key > 128)) continue;
                m_unpitchedKeys[partId][instrument.node().attribute("id").as_string()] = key - 1;
                if (midiInstruments.size() == 1) m_unpitchedKeys[partId][""] = key - 1;
            }
            // create the staffDef(s)
            StaffGrp *partStaffGrp = new StaffGrp();
            partStaffGrp->SetID(partId.c_str());
            const short int nbStaves
                = ReadMusicXmlPartAttributesAsStaffDef(partFirstMeasure.node(), partStaffGrp, staffOffset);
            // if we have more than one staff in the part we create a new staffGrp
            if (nbStaves > 1) {
                partStaffGrp->SetBarThru(BOOLEAN_true);
                if (!m_staffGrpStack.back()->GetChild(0, GRPSYM)) {
                    GrpSym *partGrpSym = new GrpSym();
                    partGrpSym->SetSymbol(staffGroupingSym_SYMBOL_brace);
                    partStaffGrp->AddChild(partGrpSym);
                }
                m_staffGrpStack.back()->AddChild(partStaffGrp);
            }
            else {
                m_staffGrpStack.back()->MoveChildrenFrom(partStaffGrp);
                delete partStaffGrp;
            }

            // find the part and read it
            pugi::xpath_node part = SelectWithValue(root, "/score-partwise/part[@id = $value]", partId);
            if (!part) {
                LogWarning("MusicXML import: Could not find the part '%s'", partId.c_str());
                continue;
            }
            this->ReadMusicXmlPart(part.node(), section, nbStaves, staffOffset);
            // increment the staffOffset for reading the next part
            staffOffset += nbStaves;
        }
        else {
            // do nothing
        }
    }
    // here we could check that there is only one staffGrp left in m_staffGrpStack

    // (the jump instructions at their bars' ends, once every part is read: MuseNote RC426, W379)
    this->AlignJumpWordsAtBarEnd();

    // (the staves' own key and meter changes, once every part is read)
    this->ResolveStaffChanges(section, staffOffset);

    this->ProcessClefChangeQueue(section);

    // Each element goes into the bar of the score its bar went into (by its number it went into the first bar with
    // that number, and a bar's number may repeat in a part: MuseNote RC54)
    for (auto iter : m_controlElements) {
        Measure *measure = this->ContentMeasureOf(iter.first);
        if (!measure) {
            LogWarning("MusicXML import: Element '%s' could not be added to measure %s",
                iter.second->GetClassName().c_str(), iter.first ? iter.first->GetN().c_str() : "");
            delete iter.second;
            continue;
        }
        measure = this->PlaceByItsTime(section, measure, iter.second);
        measure->AddChild(iter.second);
    }
    this->KeepGroupsApart(section);

    // manage sections: create new <section> / <ending> elements and move the corresponding measures into them
    // (a part that holds no bar is none: left in, it stood between two parts of one ending and parted them)
    std::erase_if(m_sections, [](const auto &part) { return part.second.empty(); });
    for (auto iter = m_sections.begin(); iter != m_sections.end();) {
        std::vector<Measure *> measures = iter->second;
        if (measures.empty()) {
            iter = m_sections.erase(iter);
            continue;
        }

        // The parts of one ending written in the score: one ending element, each part a section inside it (MuseNote
        // RC62). A part of an ending alone is the ending element itself, as before
        const int group = (iter->first.m_classId == ENDING) ? iter->first.m_endingGroup : -1;
        auto last = iter;
        while ((group >= 0) && (std::next(last) != m_sections.end()) && (std::next(last)->first.m_endingGroup == group)
            && !std::next(last)->second.empty()) {
            ++last;
        }
        if (last != iter) {
            Ending *ending = new Ending();
            const musicxml::EndingInfo &first = iter->first.m_endingInfo;
            NameEnding(ending, first);
            ending->SetLendsym((last->first.m_endingInfo.m_type == "discontinue") ? LINESTARTENDSYMBOL_none
                                                                                  : LINESTARTENDSYMBOL_angledown);
            section->InsertBefore(iter->second.front(), ending);
            for (auto part = iter;; ++part) {
                Section *inside = new Section();
                part->first.m_target = inside;
                ending->AddChild(inside);
                for (Measure *measure : part->second) {
                    Object *sibling = measure;
                    std::list<Object *> siblings;
                    while ((sibling = section->GetPrevious(sibling))) {
                        if (sibling->GetClassId() == SECTION || sibling->GetClassId() == ENDING) break;
                        siblings.push_front(sibling);
                    }
                    for (Object *before : siblings) {
                        section->DetachChild(section->GetChildIndex(before));
                        inside->AddChild(before);
                    }
                    section->DetachChild(section->GetChildIndex(measure));
                    inside->AddChild(measure);
                }
                if (part == last) break;
            }
            iter = std::next(last);
            continue;
        }

        Object *target = NULL;
        if (iter->first.m_classId == ENDING) {
            Ending *ending = new Ending();
            NameEnding(ending, iter->first.m_endingInfo);
            ending->SetLendsym(LINESTARTENDSYMBOL_angledown); // default, does not need to be written
            if (iter->first.m_endingInfo.m_type == "discontinue") {
                ending->SetLendsym(LINESTARTENDSYMBOL_none); // no ending symbol
            }
            target = ending;
        }
        else {
            target = new Section();
        }

        // remember the target for expansion
        iter->first.m_target = target;
        // insert <section> / <ending> element ahead of first <measure>
        section->InsertBefore(measures.front(), target);
        // go through measures move them info <section> / <ending>
        for (Measure *measure : measures) {
            // also move preceding non-measure siblings
            // keep stacking them in reverse order then transfer them in score order
            Object *sibling = measure;
            std::list<Object *> siblings;
            while ((sibling = section->GetPrevious(sibling))) {
                if (sibling->GetClassId() == SECTION || sibling->GetClassId() == ENDING) break;
                siblings.push_front(sibling);
            }
            for (auto s : siblings) {
                int idx = section->GetChildIndex(s);
                section->DetachChild(idx);
                target->AddChild(s);
            }
            int idx = section->GetChildIndex(measure);
            section->DetachChild(idx);
            target->AddChild(measure); // add <measure> to sub-element
        }

        ++iter;
    }
    CreateExpansion(section);
    m_sections.clear();

    // The top staffGrp cannot remain empty - add at least one staffDef
    if (staffGrp->GetChildCount() == 0) {
        StaffDef *staffDef = new StaffDef();
        staffDef->SetN(1);
        staffDef->SetLines(5);
        staffGrp->AddChild(staffDef);
    }

    // The time the import could not write exactly, written: before the signs and before the repeats are written out
    this->WriteExactTime();

    // The signs of the sounds the page would not show, on the score as it is written: before its repeats are
    // written out (a copy of a bar carries its signs) and before it is paged
    this->WriteSignsOfSound();

    // Its texts as MEI holds them: before its repeats are written out (a copy carries its texts)
    HoldTextsAsMeiHoldsThem(m_doc);

    // finalize document
    m_doc->ExpandExpansions();
    m_doc->ConvertToPageBasedDoc();
    m_doc->ConvertMarkupDoc();

    // clean up stacks
    if (!m_beamspanStack.empty()) {
        LogWarning("MusicXML import: There are %d beamspans left without ending", m_beamspanStack.size());
        m_beamspanStack.clear();
    }

    if (!m_tieStack.empty()) {
        LogWarning("MusicXML import: There are %d ties left open", m_tieStack.size());
        m_tieStack.clear();
    }
    if (!m_slurStack.empty()) { // There are slurs left open
        for (auto iter : m_slurStack) {
            LogWarning("MusicXML import: slur %d from measure %s could not be ended", iter.second.m_number,
                iter.second.m_measure ? iter.second.m_measure->GetN().c_str() : "");
        }
        m_slurStack.clear();
    }
    if (!m_slurStopStack.empty()) { // There are slurs ends without opening
        for (auto iter : m_slurStopStack) {
            LogWarning("MusicXML import: slur ending for element '%s' could not be "
                       "matched to a start element",
                iter.first->GetID().c_str());
        }
        m_slurStopStack.clear();
    }
    if (!m_glissStack.empty()) {
        for (Gliss *gliss : m_glissStack) {
            LogWarning("MusicXML import: gliss for '%s' could not be closed", gliss->GetID().c_str());
        }
        m_glissStack.clear();
    }
    if (!m_trillStack.empty()) { // open trills without ending
        for (auto iter : m_trillStack) {
            LogWarning("MusicXML import: trill extender for '%s' could not be ended", iter.first->GetID().c_str());
        }
        m_trillStack.clear();
    }

    this->GiveStavesTheirClefs();

    return true;
}

void MusicXmlInput::GiveStavesTheirClefs()
{
    // MusicXML 4.0 makes <clef> optional and names no default. The one thing it says of notes without one is that they
    // "should be displayed as if in treble clef" (clef-sign, "none"), which is where the engine places them. MuseScore
    // (4.6) gives such a staff a treble clef whatever its instrument, and a drum part's a percussion clef. (It had an
    // empty one: no clef was drawn, and the key signature stood an octave lower than the notes. MuseNote RC392)
    Object *measure = m_doc->FindDescendantByType(MEASURE);
    for (Object *object : m_doc->GetFirstScoreDef()->FindAllDescendantsByType(STAFFDEF)) {
        StaffDef *staffDef = vrv_cast<StaffDef *>(object);
        assert(staffDef);
        if (staffDef->GetFirst(CLEF)) continue;
        Object *clef = NULL;
        // One at the start of the staff's first measure is the staff's own: its file writes it after another staff's
        // notes, and it was read as a change of clef
        AttNIntegerComparison isStaff(STAFF, staffDef->GetN());
        Object *staff = measure ? measure->FindDescendantByComparison(&isStaff, 1) : NULL;
        for (int i = 0; staff && !clef && (i < staff->GetChildCount()); ++i) {
            Object *layer = staff->GetChild(i);
            if (layer->Is(LAYER) && (layer->GetChildCount() > 0) && layer->GetChild(0)->Is(CLEF)) {
                clef = layer->DetachChild(0);
            }
        }
        if (!clef) {
            Clef *own = NewBesideSequence<Clef>(staffDef, "clef");
            const bool isDrums = m_unpitchedKeys.contains(staffDef->GetID())
                || m_unpitchedKeys.contains(staffDef->GetParent()->GetID());
            own->SetShape(isDrums ? CLEFSHAPE_perc : CLEFSHAPE_G);
            if (!isDrums) own->SetLine(2);
            clef = own;
        }
        // before its key signature and its meter, as one in the part's first <attributes>
        int index = 0;
        for (const Object *child : staffDef->GetChildren()) {
            if (child->Is({ KEYSIG, METERSIG, METERSIGGRP })) break;
            ++index;
        }
        staffDef->InsertChild(clef, index);
    }
}

void MusicXmlInput::CreateExpansion(Section *section)
{
    assert(section);

    Expansion *expansion = new Expansion();
    section->InsertChild(expansion, 0);

    // The rule is the engine's, for every format (WriteOrderOfPlay, expansionmap.cpp).
    expansion->GetPlistInterface()->SetPlist(WriteOrderOfPlay(m_sections));
}

void MusicXmlInput::ReadMusicXmlTitle(pugi::xml_node root)
{
    assert(root);
    pugi::xpath_node workTitle = root.select_node("/score-partwise/work/work-title");
    pugi::xpath_node movementTitle = root.select_node("/score-partwise/movement-title");
    pugi::xpath_node workNumber = root.select_node("/score-partwise/work/work-number");
    pugi::xpath_node movementNumber = root.select_node("/score-partwise/movement-number");
    pugi::xml_node meiHead = m_doc->m_header.append_child("meiHead");

    // <fileDesc> /////////////
    pugi::xml_node fileDesc = meiHead.append_child("fileDesc");
    pugi::xml_node titleStmt = fileDesc.append_child("titleStmt");
    pugi::xml_node meiTitle = titleStmt.append_child("title");
    if (movementTitle)
        meiTitle.text().set(movementTitle.node().text().as_string());
    else if (workTitle)
        meiTitle.text().set(workTitle.node().text().as_string());

    if (movementNumber) {
        pugi::xml_node meiSubtitle = titleStmt.append_child("title");
        meiSubtitle.text().set(movementNumber.node().text().as_string());
        meiSubtitle.append_attribute("type").set_value("subordinate");
    }
    else if (workNumber) {
        pugi::xml_node meiSubtitle = titleStmt.append_child("title");
        meiSubtitle.text().set(workNumber.node().text().as_string());
        meiSubtitle.append_attribute("type").set_value("subordinate");
    }

    pugi::xml_node pubStmt = fileDesc.append_child("pubStmt");

    pugi::xml_node respStmt = titleStmt.append_child("respStmt");

    pugi::xpath_node_set creators = root.select_nodes("/score-partwise/identification/creator");
    for (pugi::xpath_node_set::const_iterator it = creators.begin(); it != creators.end(); ++it) {
        pugi::xpath_node creator = *it;
        pugi::xml_node persName = respStmt.append_child("persName");
        persName.text().set(creator.node().text().as_string());
        persName.append_attribute("role").set_value(creator.node().attribute("type").as_string());
    }

    pugi::xpath_node_set dateSet = root.select_nodes("/score-partwise/identification/encoding/encoding-date");
    for (pugi::xpath_node_set::const_iterator it = dateSet.begin(); it != dateSet.end(); ++it) {
        pugi::xpath_node encodingDate = *it;
        // An encoding date the file leaves empty is no date: none is written, as MEI's @isodate takes a date and no
        // empty value (MuseNote RC424)
        const std::string dateText = encodingDate.node().text().as_string();
        if (dateText.find_first_not_of(" \t\r\n") == std::string::npos) continue;
        pugi::xml_node date = pubStmt.append_child("date");
        date.text().set(encodingDate.node().text().as_string());
        date.append_attribute("isodate").set_value(encodingDate.node().text().as_string());
        date.append_attribute("type").set_value(encodingDate.node().name());
    }

    // Convert rights into availability
    pugi::xpath_node_set rightsSet = root.select_nodes("/score-partwise/identification/rights");
    if (!rightsSet.empty()) {
        pugi::xml_node availability = pubStmt.append_child("availability");
        for (pugi::xpath_node_set::const_iterator it = rightsSet.begin(); it != rightsSet.end(); ++it) {
            pugi::xpath_node rights = *it;
            availability.append_child("distributor").text().set(rights.node().text().as_string());
        }
    }

    pugi::xml_node encodingDesc = meiHead.append_child("encodingDesc");
    pugi::xml_node appInfo = encodingDesc.append_child("appInfo");
    pugi::xml_node app = appInfo.append_child("application");
    pugi::xml_node appName = app.append_child("name");
    appName.text().set("Verovio");
    pugi::xml_node appText = app.append_child("p");
    appText.text().set("Transcoded from MusicXML");

    if (!m_doc->GetOptions()->m_removeIds.GetValue()) {
        this->GenerateID(meiHead);
        this->GenerateID(fileDesc);
        this->GenerateID(titleStmt);
        this->GenerateID(pubStmt);
        this->GenerateID(encodingDesc);
        this->GenerateID(appInfo);
        this->GenerateID(app);
        this->GenerateID(appName);
        this->GenerateID(appText);
    }

    // isodate and version
    time_t t = time(0); // get time now
    struct tm *now = localtime(&t);
    std::string dateStr = StringFormat("%d-%02d-%02dT%02d:%02d:%02d", now->tm_year + 1900, now->tm_mon + 1,
        now->tm_mday, now->tm_hour, now->tm_min, now->tm_sec);
    app.append_attribute("isodate").set_value(dateStr.c_str());
    app.append_attribute("version").set_value(GetVersion().c_str());
}

short int MusicXmlInput::ReadMusicXmlPartAttributesAsStaffDef(
    pugi::xml_node node, StaffGrp *staffGrp, const short int staffOffset)
{
    assert(node);
    assert(staffGrp);

    // First get the number of staves in the part (each is looked for among all: a file's 32767 took a minute, and no
    // part has more than a few, MuseNote RC613)
    constexpr int mostStaves = 100;
    short int nbStaves = 1;
    pugi::xpath_node staves = node.select_node("attributes[1]/staves");
    if (staves) {
        // A part has one staff at the least. (A <staves> that is no number of staves left the part with no staff at
        // all, and its first note was put on the staff that was not there)
        const int count = staves.node().text().as_int();
        nbStaves = ((count >= 1) && (count <= mostStaves)) ? count : 1;
    }
    if (nbStaves > 1) {
        if (m_label) staffGrp->AddChild(m_label);
        if (m_labelAbbr) staffGrp->AddChild(m_labelAbbr);
        if (m_instrdef) staffGrp->AddChild(m_instrdef);
        m_label = NULL;
        m_labelAbbr = NULL;
        m_instrdef = NULL;
    }

    // The <staffDef> of the part's staff [i], made when it is first asked for
    const auto staffDefOf = [&](int i) {
        AttNIntegerComparison comparisonStaffDef(STAFFDEF, i + 1 + staffOffset);
        StaffDef *staffDef = vrv_cast<StaffDef *>(staffGrp->FindDescendantByComparison(&comparisonStaffDef, 1));
        if (!staffDef) {
            staffDef = new StaffDef();
            staffDef->SetN(i + 1 + staffOffset);
            if (nbStaves == 1) {
                staffDef->SetID(staffGrp->GetID());
                if (m_label) staffDef->AddChild(m_label);
                if (m_labelAbbr) staffDef->AddChild(m_labelAbbr);
                if (m_instrdef) staffDef->AddChild(m_instrdef);
                m_label = NULL;
                m_labelAbbr = NULL;
                m_instrdef = NULL;
            }
            staffGrp->AddChild(staffDef);
        }
        return staffDef;
    };

    // The transposition <attributes> [child] gives the part's staff [i]
    const auto readTranspose = [](pugi::xml_node child, int i, StaffDef *staffDef) {
        pugi::xpath_node transpose;
        const std::string xpath = StringFormat("transpose[@number='%d']", i + 1);
        transpose = child.select_node(xpath.c_str());
        if (!transpose) {
            transpose = child.select_node("transpose");
        }
        if (transpose) {
            staffDef->SetTransDiat(transpose.node().child("diatonic").text().as_int());
            staffDef->SetTransSemi(transpose.node().child("chromatic").text().as_int());
            if (transpose.node().child("octave-change")) {
                // (the steps are the diatonic's: upstream took the chromatic's semitones for them)
                staffDef->SetTransDiat(transpose.node().child("diatonic").text().as_int()
                    + 7 * transpose.node().child("octave-change").text().as_int());
                staffDef->SetTransSemi(transpose.node().child("chromatic").text().as_int()
                    + 12 * transpose.node().child("octave-change").text().as_int());
            }
        }
    };

    for (pugi::xml_node child : node) {

        // We read all attribute elements until we reach something else
        // barline, direction, print, and sound elements may be present
        if (!IsElement(child, "attributes") && !IsElement(child, "barline") && !IsElement(child, "direction")
            && !IsElement(child, "print") && !IsElement(child, "sound")) {
            break;
        }

        // we do not want to read it again, just change the name
        if (IsElement(child, "attributes")) {
            child.set_name("mei-read");
        }
        else {
            continue;
        }

        std::string xpath;
        // Create as many staffDef
        for (int i = 0; i < nbStaves; ++i) {
            // Find or create the staffDef
            StaffDef *staffDef = staffDefOf(i);

            // clef sign - first look if we have a clef-sign with the corresponding staff @number
            std::string xpath = StringFormat("clef[@number='%d']", i + 1);
            pugi::xpath_node clef = child.select_node(xpath.c_str());
            // if not, look at a common one
            if (!clef) {
                clef = child.select_node("clef[not(@number)]");
                if (nbStaves > 1) clef.node().remove_attribute("id");
            }
            Clef *meiClef = ConvertClef(clef.node(), staffDef, "clef");
            if (meiClef) {
                staffDef->AddChild(meiClef);
                // if TAB assume guitar tablature until we examine <staff-details>, if any
                if (meiClef->GetShape() == CLEFSHAPE_TAB) staffDef->SetNotationtype(NOTATIONTYPE_tab_guitar);
            }

            // key sig
            xpath = StringFormat("key[@number='%d']", i + 1);
            pugi::xpath_node key = child.select_node(xpath.c_str());
            if (!key) {
                key = child.select_node("key[not(@number)]");
                if (nbStaves > 1) key.node().remove_attribute("id");
            }
            if (key) {
                KeySig *meiKey = ConvertKey(key.node());
                staffDef->AddChild(meiKey);
                if (staffDef->GetNotationtype() == NOTATIONTYPE_tab_guitar) meiKey->IsAttribute(true);
            }

            // staff details
            pugi::xpath_node staffDetails;
            xpath = StringFormat("staff-details[@number='%d']", i + 1);
            staffDetails = child.select_node(xpath.c_str());
            if (!staffDetails) {
                staffDetails = child.select_node("staff-details[not(@number)]");
            }
            // A staff these first <attributes> hide is hidden from the first bar on: renamed below, they are not read
            // again by the bar (MuseNote RC243)
            if (staffDetails) {
                if (this->HasAttributeWithValue(staffDetails.node(), "print-object", "no")) {
                    m_hiddenStaves.insert(i + 1 + staffOffset);
                }
                else {
                    m_hiddenStaves.erase(i + 1 + staffOffset);
                }
            }
            short int staffLines = staffDetails.node().select_node("staff-lines").node().text().as_int();
            if (staffLines) {
                staffDef->SetLines(staffLines);
            }
            else if (!staffDef->HasLines()) {
                staffDef->SetLines(5);
            }
            std::string scaleStr = staffDetails.node().select_node("staff-size").node().text().as_string();
            if (!scaleStr.empty()) {
                staffDef->SetScale(staffDef->AttScalable::StrToPercent(scaleStr + "%"));
            }
            // Tablature?
            if (staffDetails.node().child("staff-tuning") || (staffDef->GetNotationtype() == NOTATIONTYPE_tab_guitar)) {
                // tablature type.  MusicXML does not support German tablature.
                if (HasAttributeWithValue(staffDetails.node(), "show-frets", "letters")) {
                    staffDef->SetNotationtype(NOTATIONTYPE_tab_lute_french);
                }
                else {
                    // Frets are notated with numbers.
                    // Italian tablature if the top staff line has a lower pitch than the bottom line
                    // else guitar tablature.
                    pugi::xml_node topLine = staffDetails.node().find_child_by_attribute(
                        "staff-tuning", "line", std::to_string(staffLines).c_str());
                    pugi::xml_node botLine = staffDetails.node().find_child_by_attribute("staff-tuning", "line", "1");
                    if (topLine && botLine
                        && PitchToMidi(topLine.child("tuning-step").text().as_string(),
                               topLine.child("tuning-alter").text().as_int(),
                               topLine.child("tuning-octave").text().as_int())
                            < PitchToMidi(botLine.child("tuning-step").text().as_string(),
                                botLine.child("tuning-alter").text().as_int(),
                                botLine.child("tuning-octave").text().as_int())) {
                        staffDef->SetNotationtype(NOTATIONTYPE_tab_lute_italian);
                    }
                    else {
                        staffDef->SetNotationtype(NOTATIONTYPE_tab_guitar);
                    }
                }

                // MusicXML specifies the tuning of the staff rather than the instrument,
                // but this will at least give the tuning of some of the courses.
                // For French tablature MusicXML ought to allow zero and negative values
                // of @line to give the tuning for diapasons: 0 => 7, -1 => 8 etc.  But it doesn't.
                // However, we can add the tuning of diapasons as we encounter them in <note>s.
                Tuning *tuning = new Tuning();
                staffDef->AddChild(tuning);

                for (pugi::xml_node staffTuning : staffDetails.node().children("staff-tuning")) {
                    Course *courseTuning = new Course();
                    tuning->AddChild(courseTuning);

                    const int line = staffTuning.attribute("line").as_int();
                    const std::string stepStr = staffTuning.child("tuning-step").text().as_string();
                    const int alterNum = staffTuning.child("tuning-alter").text().as_int();
                    const int octaveNum = staffTuning.child("tuning-octave").text().as_int();

                    if (staffDef->GetNotationtype() == NOTATIONTYPE_tab_lute_italian) {
                        // Italian tablature, line 1 is course 1
                        courseTuning->SetN(std::to_string(line));
                    }
                    else {
                        // guitar and French tablature, line 1 is course = staffLines (typically 6)
                        courseTuning->SetN(std::to_string(staffLines - line + 1));
                    }
                    courseTuning->SetPname(ConvertStepToPitchName(stepStr));
                    courseTuning->SetOct(octaveNum);

                    if (alterNum != 0) {
                        static_assert(
                            static_cast<int>(ACCIDENTAL_WRITTEN_f) == static_cast<int>(ACCIDENTAL_GESTURAL_f));
                        static_assert(
                            static_cast<int>(ACCIDENTAL_WRITTEN_s) == static_cast<int>(ACCIDENTAL_GESTURAL_s));
                        courseTuning->SetAccid(static_cast<data_ACCIDENTAL_WRITTEN>(ConvertAlterToAccid(alterNum)));
                    }
                }
            }

            // time
            pugi::xpath_node time;
            xpath = StringFormat("time[@number='%d']", i + 1);
            time = child.select_node(xpath.c_str());
            if (!time) {
                time = child.select_node("time[not(@number)]");
                if (nbStaves > 1) time.node().remove_attribute("id");
            }
            if (time) {
                this->ReadMusicXMLMeterSig(time.node(), staffDef);
            }
            // add it if necessary

            // transpose
            readTranspose(child, i, staffDef);
            // ppq
            pugi::xpath_node divisions = child.select_node("divisions");
            if (divisions) {
                m_ppq = DivisionsOf(divisions.node().text().as_int());
                if (m_ppq > 0) staffDef->SetPpq(m_ppq);
            }
            // measure style
            pugi::xpath_node measureSlash = child.select_node("measure-style/slash");
            if (measureSlash) {
                m_slash = (HasAttributeWithValue(measureSlash.node(), "type", "start")) ? true : false;
            }
        }
    }

    // Every staff of the part has its <staffDef>, of five lines where no <attributes> said how many. (They were
    // made from the <attributes> the first measure begins with. A part that begins with a note had none: the
    // octave-line table had no place for its staves, so that its notes read past the table's end, and the engine
    // read the <staffDef> that was not there. Only a score of one such part, of one staff, was given one, at the
    // end of the import, and that one without the part's name and instrument)
    // Such a part has the transposition of the first <attributes> of its first measure, as the part that begins with
    // them has. (Those are read as changes where they stand, and a change of transposition is read nowhere: the part
    // was played as written)
    const pugi::xml_node firstAttributes = node.child("mei-read") ? pugi::xml_node() : node.child("attributes");
    for (int i = 0; i < nbStaves; ++i) {
        StaffDef *staffDef = staffDefOf(i);
        if (!staffDef->HasLines()) staffDef->SetLines(5);
        if (firstAttributes) readTranspose(firstAttributes, i, staffDef);
    }

    return nbStaves;
}

void MusicXmlInput::ReadMusicXMLMeterSig(const pugi::xml_node &time, Object *parent)
{
    const bool invisible = HasAttributeWithValue(time, "print-object", "no");
    if ((time.select_nodes("beats").size() > 1) || time.select_node("interchangeable")) {
        MeterSigGrp *meterSigGrp = new MeterSigGrp();
        if (time.attribute("id")) {
            meterSigGrp->SetID(time.attribute("id").as_string());
        }
        pugi::xpath_node interchangeable = time.select_node("interchangeable");
        meterSigGrp->SetFunc(interchangeable ? meterSigGrpLog_FUNC_interchanging : meterSigGrpLog_FUNC_mixed);

        std::tie(m_meterCount, m_meterUnit) = this->GetMeterSigGrpValues(time, meterSigGrp);
        if (interchangeable) {
            std::tie(std::ignore, std::ignore) = this->GetMeterSigGrpValues(interchangeable.node(), meterSigGrp);
        }
        if (invisible) {
            meterSigGrp->SetVisible(BOOLEAN_false);
        }
        parent->AddChild(meterSigGrp);
    }
    else {
        MeterSig *meterSig = new MeterSig();
        if (time.attribute("id")) {
            meterSig->SetID(time.attribute("id").as_string());
        }
        const std::string symbol = time.attribute("symbol").as_string();
        if (!symbol.empty()) {
            if (symbol == "cut" || symbol == "common") {
                meterSig->SetSym(meterSig->AttMeterSigVis::StrToMetersign(symbol.c_str()));
            }
            else if (symbol == "single-number") {
                meterSig->SetForm(METERFORM_num);
            }
            else {
                meterSig->SetForm(METERFORM_norm);
            }
        }
        pugi::xml_node beats = time.child("beats");
        pugi::xml_node beatType = time.child("beat-type");
        if (beats) {
            std::tie(m_meterCount, m_meterSign)
                = meterSig->AttMeterSigLog::StrToMetercountPair(beats.text().as_string());
            meterSig->SetCount({ m_meterCount, m_meterSign });
            m_meterUnit = beatType.text().as_int();
            meterSig->SetUnit(m_meterUnit);
        }
        else if (time.child("senza-misura")) {
            if (time.child("senza-misura").text()) {
                meterSig->SetSym(METERSIGN_open);
            }
            else {
                meterSig->SetVisible(BOOLEAN_false);
            }
        }
        if (invisible) {
            meterSig->SetVisible(BOOLEAN_false);
        }
        parent->AddChild(meterSig);
    }
}

bool MusicXmlInput::ReadMusicXmlPart(pugi::xml_node node, Section *section, short int nbStaves, short int staffOffset)
{
    assert(node);
    assert(section);

    m_lyricNumbers.clear();

    pugi::xpath_node_set measures = node.select_nodes("measure");
    if (measures.size() == 0) {
        LogWarning("MusicXML import: No measure to load");
        return false;
    }

    int i = 0;
    for (pugi::xpath_node_set::const_iterator it = measures.begin(); it != measures.end(); ++it) {
        pugi::xpath_node xmlMeasure = *it;
        if (!IsMultirestMeasure(i)) {
            Measure *measure = new Measure();
            m_measureCounts[measure] = i;
            m_measuresOfPage.emplace(i, static_cast<int>(m_measuresOfPage.size()));
            this->ReadMusicXmlMeasure(xmlMeasure.node(), section, measure, nbStaves, staffOffset, i);
            // Add the measure to the system - if already there from a previous part we'll just merge the content
            this->AddMeasure(section, measure, i);
        }
        // (a bar a multi-bar rest stands for, after its first, is read with the rest: ReadMultiRestMarks)
        ++i;
    }

    // clean up part specific stacks
    if (!m_openDashesStack.empty()) { // open dashes without ending
        for (auto iter : m_openDashesStack) {
            LogWarning(
                "MusicXML import: dashes/extender lines for '%s' could not be closed", iter.first->GetID().c_str());
        }
        m_openDashesStack.clear();
    }
    if (!m_bracketStack.empty()) { // open brackets without ending
        for (auto iter : m_bracketStack) {
            LogWarning("MusicXML import: bracketSpan for '%s' could not be closed", iter.first->GetID().c_str());
        }
        m_bracketStack.clear();
    }
    if (!m_hairpinStack.empty()) {
        LogWarning("MusicXML import: There are %d hairpins left open", m_hairpinStack.size());
        m_hairpinStack.clear();
    }
    // A pedal still held at the end of its part is the part's own: the next part's stop does not lift it
    m_heldPedalFuncs.clear();
    // A tie still open at the end of its part ties nothing (left on the stack, the next part's notes of its pitch
    // ended it)
    while (!m_tieStack.empty()) this->EndOpenTie(m_tieStack.begin(), "the last");
    m_tieStopStack.clear();
    m_tieEnds.clear();
    this->PlaceOctaveLines();

    return false;
}

musicxml::PlaceInPart MusicXmlInput::PlaceInPart(Measure *measure) const
{
    const int order = static_cast<int>(m_notesInPart.size() + m_octaveShifts.size());
    return { m_measureCounts.at(measure), m_backupCount, order, m_place };
}

void MusicXmlInput::PlaceOctaveLines()
{
    using musicxml::NoteInPart, musicxml::OctaveShift;

    // The notes and rests from the start of [line] to [stop] (none: to the part's end), on any staff
    const auto notesUpTo = [this](const OctaveShift &line, const OctaveShift *stop) {
        std::vector<const NoteInPart *> notes;
        auto note = std::lower_bound(m_notesInPart.begin(), m_notesInPart.end(), line.m_place.m_bar,
            [](const NoteInPart &note, int bar) { return note.m_place.m_bar < bar; });
        for (; note != m_notesInPart.end(); ++note) {
            if (stop && (note->m_place.m_bar > stop->m_place.m_bar)) break;
            if (!note->m_place.IsAfter(line.m_place) || (stop && note->m_place.IsAfter(stop->m_place))) continue;
            notes.push_back(&*note);
        }
        return notes;
    };

    // The lines and their stops, in the order of the score: "start" and "stop" are said in that, and a stop may be
    // written before its start, in a voice before it (MusicXML 4.0, start-stop-continue)
    std::stable_sort(m_octaveShifts.begin(), m_octaveShifts.end(), [](const OctaveShift &a, const OctaveShift &b) {
        return std::tie(a.m_place.m_bar, a.m_place.m_time) < std::tie(b.m_place.m_bar, b.m_place.m_time);
    });
    // The same in the order of the file. Two lines of one number do not overlap there, though they may in the score:
    // one for each voice of a staff (MusicXML 4.0, number-level)
    std::vector<OctaveShift *> inFile;
    for (OctaveShift &shift : m_octaveShifts) inFile.push_back(&shift);
    std::sort(inFile.begin(), inFile.end(),
        [](const OctaveShift *a, const OctaveShift *b) { return a->m_place.m_order < b->m_place.m_order; });
    std::map<std::pair<int, std::string>, OctaveShift *> latest;
    for (OctaveShift *shift : inFile) {
        OctaveShift *&before = latest[{ shift->m_staffN, shift->m_number }];
        if (before) before->m_next = shift;
        before = shift;
    }
    std::vector<OctaveShift *> lines;
    for (OctaveShift &shift : m_octaveShifts) {
        if (shift.m_octave) {
            lines.push_back(&shift);
            continue;
        }
        std::vector<OctaveShift *> open = lines;
        std::erase_if(open, [](const OctaveShift *line) { return line->m_stop != NULL; });
        // (where another voice starts one at the stop's own place, that goes on from there, and one before it ends)
        const auto startsHere = [&shift](const OctaveShift *line) { return line->m_place.IsAfter(shift.m_place); };
        if (!std::all_of(open.begin(), open.end(), startsHere)) std::erase_if(open, startsHere);
        const auto isNamed = [&shift](const OctaveShift *line) { return line->m_number == shift.m_number; };
        const auto isOwn = [&shift](const OctaveShift *line) { return line->m_staffN == shift.m_staffN; };
        // A stop whose number one open line has, and only one, is for that line whatever staff the stop is written on.
        // (Numbers that say nothing, the same on every line or none at all, leave it to the staff)
        if (!shift.m_number.empty() && (std::count_if(open.begin(), open.end(), isNamed) == 1)) {
            std::erase_if(open, std::not_fn(isNamed));
        }
        // Otherwise a stop is first of all for the lines of its own staff. Only when that staff has none open is it
        // taken for one of another staff with the same number (it closed both, and the other staff's notes stayed an
        // octave off with no line over them)
        else if (std::any_of(open.begin(), open.end(), isOwn)) {
            std::erase_if(open, std::not_fn(isOwn));
            // (of more than one, one whose own stop is still to come waits for that)
            if (open.size() > 1) {
                std::erase_if(open, [&shift](const OctaveShift *line) {
                    return line->m_next && !line->m_next->m_octave && (line->m_next > &shift);
                });
            }
        }
        else {
            std::erase_if(open, [&](const OctaveShift *line) {
                if (!isNamed(line)) {
                    LogWarning("MusicXML import: octave for '%s' could not be closed", line->m_octave->GetID().c_str());
                    return true;
                }
                // (one that has no note yet is not this stop's: in a piano part the left hand's line is written before
                // the right hand's is stopped)
                const std::vector<const NoteInPart *> notes = notesUpTo(*line, &shift);
                return std::none_of(notes.begin(), notes.end(),
                    [line](const NoteInPart *note) { return note->m_staffN == line->m_staffN; });
            });
        }
        for (OctaveShift *line : open) line->m_stop = &shift;
    }

    std::map<const NoteInPart *, std::pair<int, int>> moved; // the voice whose lines move a note, and how many octaves
    for (const OctaveShift *line : inFile) {
        if (!line->m_octave) continue;
        // (one that its voice starts again before it is stopped ends there)
        const OctaveShift *next = line->m_next;
        const bool isStartedAgain = next && next->m_octave && (next->m_place.m_voice == line->m_place.m_voice)
            && (!line->m_stop || next->m_place.IsBefore(line->m_stop->m_place));
        const OctaveShift *stop = isStartedAgain ? next : line->m_stop;
        const NoteInPart *first = NULL;
        const NoteInPart *last = NULL;
        for (const NoteInPart *note : notesUpTo(*line, stop)) {
            // Its notes are those drawn on its staff: written off by its octaves, each says where it sounds. (So does
            // one of its staff's voices that is drawn on another: it is not moved. MuseNote RC125)
            const bool isUnder = (note->m_staffN == line->m_staffN);
            if (!isUnder && (note->m_layerStaffN != line->m_staffN)) continue;
            if (note->m_note) {
                if (!note->m_note->HasOctGes()) note->m_note->SetOctGes(note->m_note->GetOct());
                if (isUnder) {
                    // Where two voices have a line each, it is under its own voice's (which the file starts before
                    // it), or the last the file starts before it; and under each line of that voice, where one is
                    // inside another
                    const int own = note->m_place.m_voice;
                    const int voice = line->m_place.m_voice;
                    auto &[above, octaves] = moved.try_emplace(note, voice, 0).first->second;
                    if ((above != voice) && (above != own) && (line->m_place.m_order < note->m_place.m_order)) {
                        above = voice;
                        octaves = 0;
                    }
                    if (above == voice) octaves += line->m_octaves;
                }
            }
            if (!isUnder) continue;
            // It starts on the first of them to begin, and of those that begin together on the first written after its
            // sign; and it ends on the last, of those that begin together on the last written before its stop
            const bool isFirstAfterIt = first && (first->m_place.m_order < line->m_place.m_order)
                && (note->m_place.m_order > line->m_place.m_order) && !first->m_place.IsBefore(note->m_place);
            if (!first || note->m_place.IsBefore(first->m_place) || isFirstAfterIt) first = note;
            // (one that is never stopped runs to the last note of its staff, not to a rest after it)
            if (!stop && !note->m_note) continue;
            const bool isLastBeforeIt = last && (!stop || (note->m_place.m_order < stop->m_place.m_order))
                && !note->m_place.IsBefore(last->m_place);
            if (!last || last->m_place.IsBefore(note->m_place) || isLastBeforeIt) last = note;
        }
        const auto entry = std::find_if(m_controlElements.begin(), m_controlElements.end(),
            [line](const auto &element) { return element.second == line->m_octave; });
        assert(entry != m_controlElements.end());
        if (!last) {
            // it stands over nothing
            m_controlElements.erase(entry);
            delete line->m_octave;
            continue;
        }
        entry->first = first->m_measure;
        line->m_octave->SetStartid("#" + first->m_id);
        line->m_octave->SetEndid("#" + last->m_id);
    }
    for (const auto &[note, line] : moved) note->m_note->SetOct(note->m_note->GetOct() - line.second);
    m_octaveShifts.clear();
    m_notesInPart.clear();
}

bool MusicXmlInput::ReadMusicXmlMeasure(
    pugi::xml_node node, Section *section, Measure *measure, short int nbStaves, const short int staffOffset, int index)
{
    assert(node);
    assert(measure);

    // re-initialize the accidentals to the current key signature.
    this->ResetAccidentals(m_currentKeySig);

    const std::string measureNum = node.attribute("number").as_string();
    if (node.attribute("id")) measure->SetID(node.attribute("id").as_string());
    if (measure != NULL) measure->SetN(measureNum);

    bool implicit = node.attribute("implicit").as_bool();
    if (implicit) {
        MNum *mNum = new MNum();
        // An empty mNum means that we like to render this measure number as blank.
        measure->AddChild(mNum);
    }

    pugi::xml_node attributes = node.child("attributes");
    for (int i = 0; i < nbStaves; ++i) {
        // the staff @n must take into account the staffOffset
        Staff *staff = new Staff();
        staff->SetN(i + 1 + staffOffset);
        std::string xpath = StringFormat("staff-details[@number='%d']", i + 1);
        pugi::xpath_node staffDetails = attributes.select_node(xpath.c_str());
        if (!staffDetails) staffDetails = attributes.select_node("staff-details[not(@number)]");
        staff->SetVisible(this->ConvertWordToBool(staffDetails.node().attribute("print-object").value()));
        // The bar's own <staff-details> hides or shows the staff from it on; in a bar with none, a staff hidden before
        // stays hidden: MusicXML's attributes hold until they are changed (MuseNote RC243)
        const int staffN = i + 1 + staffOffset;
        if (staffDetails) {
            if (this->HasAttributeWithValue(staffDetails.node(), "print-object", "no")) {
                m_hiddenStaves.insert(staffN);
            }
            else {
                m_hiddenStaves.erase(staffN);
            }
        }
        else if (m_hiddenStaves.count(staffN)) {
            staff->SetVisible(BOOLEAN_false);
        }
        measure->AddChild(staff);
        // layers will be added in SelectLayer
    }

    // Normally the stack should be empty
    // LogDebug("Measure %s", node.attribute("number").as_string());
    // assert(m_elementStack.empty());
    m_elementStackMap.erase(m_elementStackMap.begin(), m_elementStackMap.end());
    m_openBeams.clear();
    m_beamsOpenBefore.clear();

    // reset measure time
    this->SetPlace(0);
    m_backupCount = 0;
    m_count = 0;
    m_places = { { 0, Fraction(0) } };
    m_lastOnsetOfBar = -1;
    m_forwardReach = 0;
    m_forwardReachPlace = 0;
    m_forwardReachNode = pugi::xml_node();
    m_forwardReachLayer = NULL;

    // reset clef changed flag
    m_clefChanged = 0;

    const auto mrestPositonIter = m_multiRests.find(index);
    bool isMRestInOtherSystem = (mrestPositonIter != m_multiRests.end());
    int multiRestStaffNumber = 1;
    // (a rest another part begins: this part's marks of the bars it stands for are read as that part's are)
    if (isMRestInOtherSystem) {
        this->ReadMultiRestMarks(node.first_child(), node, mrestPositonIter->second - mrestPositonIter->first + 1,
            measure, measureNum, nbStaves, staffOffset, section);
    }

    // read the content of the measure
    for (pugi::xml_node child : node) {
        // first check if there is a multi measure rest (one of fewer bars than one is none, MuseNote RC613)
        const pugi::xml_node multiRestNode = child.select_node(".//multiple-rest").node();
        const int multiRestLength = multiRestNode.text().as_int();
        if (multiRestLength > 0) {
            const std::string symbols = multiRestNode.attribute("use-symbols").as_string();
            MultiRest *multiRest = new MultiRest;
            if (symbols == "no") {
                // default by MusicXML specification
                multiRest->SetBlock(BOOLEAN_true);
            }
            else if (symbols == "yes") {
                multiRest->SetBlock(BOOLEAN_false);
            }
            multiRest->SetNum(multiRestLength);
            Layer *layer = SelectLayer(1, measure);
            this->AddLayerElement(layer, multiRest);
            // (no part has more bars than are counted here)
            m_multiRests[index] = index + std::min(multiRestLength, SHRT_MAX) - 1;
            this->ReadMusicXmlAttributes(child, section, measure, measureNum);
            // The marks of the bars the rest stands for are its own. (This bar was left here, and the bars after it
            // were read for their barlines alone: a segno, a To Coda or a D.S. in them was lost and the jump never
            // taken, and a tempo or words with them. MuseNote RC39)
            // (read already where another part began the rest)
            if (!isMRestInOtherSystem) {
                this->ReadMultiRestMarks(child.next_sibling(), node, multiRestLength, measure, measureNum, nbStaves,
                    staffOffset, section);
            }
            break;
        }
        else if (isMRestInOtherSystem) {
            if ((multiRestStaffNumber > 1) && !IsElement(child, "backup")) continue;
            MultiRest *multiRest = new MultiRest;
            multiRest->SetNum(mrestPositonIter->second - mrestPositonIter->first + 1);
            Layer *layer = SelectLayer(multiRestStaffNumber, measure);
            this->AddLayerElement(layer, multiRest);
            if (multiRestStaffNumber < nbStaves) multiRestStaffNumber++;
            continue;
        }
        if (IsElement(child, "attributes")) {
            this->ReadMusicXmlAttributes(child, section, measure, measureNum);
        }
        else if (IsElement(child, "backup")) {
            this->ReadMusicXmlBackup(child, measure, measureNum);
        }
        else if (IsElement(child, "barline")) {
            this->ReadMusicXmlBarLine(child, measure, measureNum);
        }
        else if (IsElement(child, "direction")) {
            this->ReadMusicXmlDirection(child, measure, measureNum, staffOffset, section);
        }
        else if (IsElement(child, "sound")) {
            this->ReadMusicXmlSound(child, measure, section);
            this->MarkJumpsOfSound(
                child, measure, "", (double)m_durTotal * (double)m_meterUnit / (double)(4 * m_ppq) + 1.0);
        }
        else if (IsElement(child, "figured-bass")) {
            this->ReadMusicXmlFigures(child, measure, measureNum);
        }
        else if (IsElement(child, "forward")) {
            this->ReadMusicXmlForward(child, measure, measureNum);
        }
        else if (IsElement(child, "harmony")) {
            this->ReadMusicXmlHarmony(child, measure, measureNum, nbStaves, staffOffset);
        }
        else if (IsElement(child, "note")) {
            this->ReadMusicXmlNote(child, measure, measureNum, staffOffset, section);
        }
        // for now only check first part
        else if (IsElement(child, "print") && node.select_node("parent::part[not(preceding-sibling::part)]")) {
            this->ReadMusicXmlPrint(child, section, measure);
        }
    }

    // The bar's time: its longest voice's (the cursor stands where the voice written last ends)
    int barTime = m_durTotal;
    int barCount = m_count;
    for (const auto &[layer, end] : m_layerEndTimes) {
        if (layer->GetFirstAncestor(MEASURE) != measure) continue;
        barTime = std::max(barTime, end.m_time);
        barCount = std::max(barCount, end.m_count);
    }
    // A forward that took the cursor past everything the bar holds, and came back: the bar lasts that long all the
    // same, its time carried by space in the forward's voice (MuseNote RC3)
    if (m_forwardReach > barCount) {
        Layer *layer = m_forwardReachLayer;
        if (m_forwardReachNode.child("voice") || !layer) {
            const int voice = std::max(1, m_forwardReachNode.child("voice").text().as_int());
            const int staffNum = std::max(1, m_forwardReachNode.child("staff").text().as_int());
            Staff *staff = vrv_cast<Staff *>(measure->GetChild(std::min(staffNum, measure->GetStaffCount()) - 1, STAFF));
            assert(staff);
            layer = this->SelectLayer(voice, staff);
        }
        this->FillSpace(layer, m_forwardReachPlace, m_forwardReach);
        barTime = std::max(barTime, NearestTick(m_forwardReachPlace));
    }

    // (a rest of several bars: its one measure is as long as a bar, MuseNote RC573)
    if (m_multiRests.contains(index)) barTime = std::max(barTime, this->TicksOfTheBar());

    // set metcon to false for pickup measures: by the bar's time (by the cursor, a bar whose voice written last ends
    // early was marked not full: MuseNote RC116), against the meter as the reader's other full-bar tests measure it
    // (MuseNote RC193: this test multiplied an additive meter's counts, making 3+2/8 a bar of six eighths, and divided
    // by the meter's unit, which a <time> with no <beat-type> leaves at 0). Both in the tick nearest to them: a bar of
    // 3/8 at one tick a quarter is one and a half, and a rest of several such bars was told a pickup (MuseNote RC573)
    const int barTicks = this->TicksOfTheBar();
    if (barTime && barTicks && (barTime != barTicks)) {
        measure->SetMetcon(BOOLEAN_false);
    }
    // where the parts of the order of play that its segnos and codas begin start (MuseNote RC281)
    pugi::xml_node lastBar = node;
    for (int bar = index; m_multiRests.contains(index) && (bar < m_multiRests.at(index)); ++bar) {
        const pugi::xml_node next = lastBar.next_sibling("measure");
        if (!next) break; // (it says more bars than the file has)
        lastBar = next;
    }
    this->StartPartsAtTargets(lastBar, barTime);
    // its jump instructions, its time and its last onset, for those that stand at its end, drawn ending at its
    // barline once every part is read (MuseNote RC426, W379)
    this->NoteJumpWordsOfBar(index, barTime);

    this->MatchTies(measure);
    this->MatchTiesOverNotes(measure);
    m_restPositions.clear();
    // A tie whose voice went on without it, and that no other voice ended, is left out (it ties nothing: it was
    // drawn and played to a later note of its pitch). One whose voice has nothing more in this measure waits for
    // the next measure's first notes, once.
    // Its right barline, as the time stamp of a mark there (MuseNote RC55)
    if ((m_ppq > 0) && (m_meterUnit > 0)) {
        m_barEnds[measure] = { (double)barTime * (double)m_meterUnit / (double)(4 * m_ppq) + 1.0, m_meterUnit };
    }
    // (Nor has it a stop: it ends on the note of its pitch that begins in its voice where it ends, EndOpenTie.)
    for (auto openTie = m_tieStack.begin(); openTie != m_tieStack.end();) {
        if (!openTie->m_carried && (openTie->m_nextPosition < 0)) {
            openTie->m_carried = true;
            openTie->m_atBarLine = (openTie->m_measure == measure) && (openTie->m_end >= barTime);
            ++openTie;
            continue;
        }
        const size_t at = openTie - m_tieStack.begin();
        this->EndOpenTie(openTie, measureNum);
        openTie = m_tieStack.begin() + at;
    }

    // clear stop stacks after each measure
    m_hairpinStopStack.clear();
    m_tieStopStack.clear();

    for (Object *staff : measure->GetChildren()) {
        if (!staff->Is(STAFF)) {
            continue;
        }
        assert(staff);
        if (staff->GetChildCount() == 0) { // add a default layer, if staff completely empty at the end of a measure.
            Layer *emptyLayer = new Layer();
            MSpace *mSpace = new MSpace();
            emptyLayer->AddChild(mSpace);
            staff->AddChild(emptyLayer);
            // (where a clef change can stand: one was lost here, MuseNote RC543)
            m_layerTimes[emptyLayer].emplace(barTime, mSpace);
            m_layerEndTimes[emptyLayer] = { 0, barTime, barTime, m_ppq };
        }
    }

    // clear arpeggio stack so no other notes may be added.
    if (!m_ArpeggioStack.empty()) m_ArpeggioStack.clear();

    // clear prevLayer
    m_prevLayer = NULL;

    // clear current layer
    m_isLayerInitialized = false;
    m_currentLayer = NULL;

    return true;
}

void MusicXmlInput::MatchTies(const Measure *measure)
{
    // match open ties with close ties
    std::vector<musicxml::OpenTie>::iterator iter = m_tieStack.begin();
    while (iter != m_tieStack.end()) {
        bool tieMatched = false;
        std::vector<musicxml::CloseTie>::iterator jter;
        for (jter = m_tieStopStack.begin(); jter != m_tieStopStack.end(); ++jter) {
            // match tie stop with pitch/oct identity, ending its tie (EndsAt)
            if ((iter->m_note->IsEnharmonicWith(jter->m_note))
                && EndsAt(*iter, jter->m_layerNum, jter->m_position, measure, jter->m_onset)) {
                this->EndTie(iter->m_tie, jter->m_note);
                tieMatched = true;
                break;
            }
        }
        if (tieMatched) {
            iter = m_tieStack.erase(iter);
            m_tieStopStack.erase(jter);
        }
        else {
            ++iter;
        }
    }
}

void MusicXmlInput::MatchTiesOverNotes(const Measure *measure)
{
    // MusicXML 4.0 ties two notes of one pitch by a start on the first and a stop on the second, and says nothing of
    // what the voice plays between them: a note on the other staff under one beam, the rest of a broken chord that is
    // held. So a stop that no neighbour ended (EndsAt) ends the last start of its pitch before it in the bar: one of
    // its voice, or of a voice that ends where the stop's note begins. Over notes alone, no rest; and not where a
    // printed note between them starts a tie the file never stops, as in files that write a slur as ties: joined, its
    // last note was not played (W55). A stop that comes after other notes of the next bar ends such a slur too: in the
    // songs each has a word of its own, sung anew
    const auto isStoppedLater = [this](const musicxml::OpenTie &tie) {
        return std::any_of(m_tieStopStack.begin(), m_tieStopStack.end(), [&tie](const musicxml::CloseTie &stop) {
            return (stop.m_onset >= tie.m_end) && tie.m_note->IsEnharmonicWith(stop.m_note);
        });
    };
    for (auto stop = m_tieStopStack.begin(); stop != m_tieStopStack.end();) {
        auto start = m_tieStack.end();
        for (auto open = m_tieStack.begin(); open != m_tieStack.end(); ++open) {
            if (open->m_carried || (open->m_measure != measure) || (open->m_end > stop->m_onset)) continue;
            if (!open->m_note->IsEnharmonicWith(stop->m_note)) continue;
            if (start == m_tieStack.end() || (open->m_end >= start->m_end)) start = open;
        }
        bool isJoined = (start != m_tieStack.end());
        if (isJoined) {
            const int voice = start->m_layerNum;
            const bool isOwnVoice = (voice == stop->m_layerNum);
            const int last = isOwnVoice ? stop->m_position : m_voicePositions[voice] + 1;
            if (!isOwnVoice) {
                const Object *layer = start->m_note->GetFirstAncestor(LAYER);
                const auto end = std::find_if(m_layerEndTimes.begin(), m_layerEndTimes.end(),
                    [layer](const auto &entry) { return entry.first == layer; });
                isJoined = (end != m_layerEndTimes.end()) && (end->second.m_time == stop->m_onset);
            }
            const std::set<int> &rests = m_restPositions[voice];
            const auto rest = rests.upper_bound(start->m_position);
            if ((rest != rests.end()) && (*rest < last)) isJoined = false;
            for (const musicxml::OpenTie &between : m_tieStack) {
                if ((between.m_layerNum != voice) || (between.m_measure != measure)) continue;
                if ((between.m_position <= start->m_position) || (between.m_position >= last)) continue;
                if ((between.m_note->GetVisible() != BOOLEAN_false) && !isStoppedLater(between)) isJoined = false;
            }
        }
        if (!isJoined) {
            ++stop;
            continue;
        }
        this->EndTie(start->m_tie, stop->m_note);
        m_tieStack.erase(start);
        stop = m_tieStopStack.erase(stop);
    }
}

void MusicXmlInput::ReadMusicXmlAttributes(
    pugi::xml_node node, Section *section, Measure *measure, const std::string &measureNum)
{
    assert(node);
    assert(section);
    assert(measure);
    bool divisionChange = false;

    // check for changes in divisions
    pugi::xml_node divisions = node.child("divisions");
    if (divisions) {
        // we'll only convert this to MEI if it actually changes
        const int ppq = DivisionsOf(divisions.text().as_int());
        divisionChange = (m_ppq != ppq);
        m_ppq = ppq;
    }

    // read clef changes as MEI clef and add them to the stack
    for (pugi::xml_node clef : node.children("clef")) {
        // check if we have a staff number
        short int staffNum = clef.attribute("number").as_int();
        staffNum = (staffNum < 1) ? 1 : staffNum;
        Staff *staff = vrv_cast<Staff *>(measure->GetChild(staffNum - 1, STAFF));
        // A staff the part does not have (or does not have yet: its <staves> comes in a later measure). Only an
        // assert said so, and the null staff was kept for the clef's place
        if (!staff) {
            LogWarning("MusicXML import: clef for staff %d, which the part does not have", staffNum);
            continue;
        }
        Clef *meiClef = ConvertClef(clef, staff, "clef" + std::to_string(m_clefChangeQueue.size() + 1));
        if (meiClef) {
            const bool afterBarline = clef.attribute("after-barline").as_bool();
            m_clefChangeQueue.push_back(musicxml::ClefChange(
                measure, staff, m_currentLayer, meiClef, m_durTotal, m_count, m_ppq, afterBarline));
            m_clefChanged++;
        }
    }

    // key and time change
    pugi::xml_node key = node.child("key");
    pugi::xml_node time = node.child("time");

    // The first key change of a bar in the first part is read into a score-wide scoreDef, as it is read: every staff
    // takes it. Each part's change after the first bar is recorded for its staves, and once every part is read, a
    // change not every staff's goes to the staves it is for (ResolveStaffChanges). A later part's change was dropped
    // and one numbered for one staff was every staff's (MuseNote RC127)
    const auto count = m_measureCounts.find(measure);
    const int index = (count != m_measureCounts.end()) ? count->second : -1;
    const bool firstOfBar = !node.select_node("preceding-sibling::attributes/key");
    if ((key || time || divisionChange) && node.select_node("ancestor::part[not(preceding-sibling::part)]")
        && firstOfBar) {
        ScoreDef *scoreDef = GetOrCreateLastScoreDef(section, measure);
        assert(scoreDef);
        musicxml::ScoreWideChange scoreWide;
        scoreWide.m_scoreDef = scoreDef;
        if (key) {
            KeySig *meiKey = ConvertKey(key);
            scoreDef->AddChild(meiKey);
            scoreWide.m_keySig = meiKey;
            scoreWide.m_key = key;
        }

        if (time) {
            const int before = scoreDef->GetChildCount();
            this->ReadMusicXMLMeterSig(time, scoreDef);
            if (scoreDef->GetChildCount() > before) {
                scoreWide.m_meter = scoreDef->GetChild(before);
                scoreWide.m_time = time;
            }
        }

        if (divisions && (m_ppq > 0)) {
            scoreDef->SetPpq(m_ppq);
        }
        if ((index > 0) && (scoreWide.m_keySig || scoreWide.m_meter)) m_scoreWideChanges[index] = scoreWide;
    }
    else if (time && node.select_node("ancestor::part[(preceding-sibling::part)]")) {
        // MuseNote patch 334 (RC503): the meter its bars are measured by, read as the first part's is. Its unit alone
        // was read, and the bars went on by the count of the meter the part begins in: from a change on, a rest of the
        // whole bar was a dotted one, and a full bar one its notes do not fill. (ResolveStaffChanges makes its signs)
        const uint32_t idCounter = Object::GetIDCounter();
        ScoreDef unused;
        this->ReadMusicXMLMeterSig(time, &unused);
        Object::SetIDCounter(idCounter);
    }
    if (index > 0) this->RecordStaffChanges(node, measure, index, firstOfBar);

    pugi::xpath_node measureRepeat = node.select_node("measure-style/measure-repeat");
    pugi::xpath_node measureSlash = node.select_node("measure-style/slash");
    if (measureRepeat) {
        m_mRpt = (HasAttributeWithValue(measureRepeat.node(), "type", "start")) ? true : false;
    }
    if (measureSlash) {
        m_slash = (HasAttributeWithValue(measureSlash.node(), "type", "start")) ? true : false;
    }
}

void MusicXmlInput::ReadMusicXmlBackup(pugi::xml_node node, Measure *measure, const std::string &measureNum)
{
    assert(node);
    assert(measure);

    this->MoveCursor(Fraction(0) - node.child("duration").text().as_int());
    ++m_backupCount;

    m_isLayerInitialized = false;
}

void MusicXmlInput::ReadMusicXmlBarLine(pugi::xml_node node, Measure *measure, const std::string &measureNum)
{
    assert(node);
    assert(measure);

    Staff *staff = vrv_cast<Staff *>(measure->GetFirst(STAFF));
    assert(staff);

    const std::string barStyle = node.child("bar-style").text().as_string();
    pugi::xpath_node repeat = node.select_node("repeat");
    int repeatTimes = 1;
    bool repeatAfterJump = false;
    if (repeat) {
        // (as many as it says: an order is written up to the most that is played, and past that the score is not
        // played. A count of more than a hundred was read as a hundred: MuseNote RC93)
        repeatTimes = repeat.node().attribute("times").as_int(2);
        repeatAfterJump = repeat.node().attribute("after-jump").as_bool(false);
    }
    if (!barStyle.empty()) {
        data_BARRENDITION barRendition = ConvertStyleToRend(barStyle, repeat);
        if (HasAttributeWithValue(node, "location", "left")) {
            measure->SetLeft(barRendition);
        }
        else if (HasAttributeWithValue(node, "location", "middle")) {
            BarLine *barLine = new BarLine();
            barLine->SetColor(node.child("bar-style").attribute("color").as_string());
            barLine->SetForm(barRendition);
            Layer *layer = SelectLayer(node, measure);
            this->AddLayerElement(layer, barLine);
        }
        else {
            measure->SetRight(barRendition);
            if (barStyle == "short" || barStyle == "tick") {
                measure->SetBarLen(4);
                if (barStyle == "short") {
                    measure->SetBarPlace(2);
                }
                else {
                    // bar.place counts in note order (high values are vertically higher).
                    measure->SetBarPlace(6);
                }
            }
        }
    }
    if (barStyle.empty() && repeat) { // add repeat information, also when bar-style is not provided
        if (HasAttributeWithValue(node, "location", "left")) {
            measure->SetLeft(BARRENDITION_rptstart);
        }
        else if (HasAttributeWithValue(node, "location", "middle")) {
            LogWarning("MusicXML import: Unsupported barline location 'middle' in %s", measure->GetN().c_str());
        }
        else {
            measure->SetRight(BARRENDITION_rptend);
        }
    }

    // start or end section
    if (measure->GetLeft() == BARRENDITION_rptstart) {
        if (!m_sectionStart || !m_sectionStart->m_repeatStart) m_sectionStart = musicxml::SectionInfo(true);
    }
    if (measure->GetRight() == BARRENDITION_rptend) {
        m_sectionStop = musicxml::SectionInfo(musicxml::RepeatInfo(repeatTimes, repeatAfterJump));
        // kept on the measure, where the file says more than "twice" (MuseNote RC41)
        if (repeat) {
            std::string type = measure->GetType();
            const auto add = [&type](const std::string &token) { type += (type.empty() ? "" : " ") + token; };
            if (repeatTimes != 2) add(order::RepeatToken(repeatTimes));
            if (repeatAfterJump) add(order::kAfterJump);
            if (!type.empty()) measure->SetType(type);
        }
    }

    // parse endings (prima volta, seconda volta...)
    pugi::xml_node ending = node.child("ending");
    if (ending) {
        std::string endingNumber = ending.attribute("number").as_string();
        std::string endingType = ending.attribute("type").as_string();
        std::string endingText = ending.text().as_string();
        if (endingType == "start") {
            // check for corresponding stop points
            pugi::xpath_node endingEnd
                = SelectWithValue(node, "following::ending[@number = $value][@type != 'start']", endingNumber);
            if (endingEnd) {
                if (!m_sectionStart) m_sectionStart = musicxml::SectionInfo();
                m_sectionStart->merge(musicxml::EndingInfo(endingNumber, endingType, endingText));
            }
        }
        else if (endingType == "stop" || endingType == "discontinue") {
            if (m_sections.empty()) {
                LogWarning("MusicXML import: Dangling ending tag skipped");
            }
            else {
                if (!m_sectionStop) m_sectionStop = musicxml::SectionInfo();
                m_sectionStop->merge(musicxml::EndingInfo(endingNumber, endingType, endingText));
            }
        }
    }

    // fermatas
    short int fermataCounter = 0;
    for (pugi::xml_node xmlFermata : node.children("fermata")) {
        ++fermataCounter;
        Fermata *fermata = new Fermata();
        m_controlElements.push_back({ measure, fermata });
        if (HasAttributeWithValue(node, "location", "left")) {
            fermata->SetTstamp(0);
        }
        else if (HasAttributeWithValue(node, "location", "middle")) {
            LogWarning("MusicXML import: Unsupported barline location 'middle'");
        }
        else {
            fermata->SetTstamp((double)(m_durTotal) * (double)m_meterUnit / (double)(4 * m_ppq) + 1.0);
        }
        if (xmlFermata.attribute("id")) fermata->SetID(xmlFermata.attribute("id").as_string());

        if (fermataCounter < 2) {
            fermata->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
        }
        else {
            Staff *lastStaff = vrv_cast<Staff *>(measure->GetLast());
            assert(lastStaff);
            fermata->SetStaff(lastStaff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(lastStaff->GetN())));
        }

        this->ShapeFermata(fermata, xmlFermata);
    }
}

void MusicXmlInput::ReadMusicXmlDirection(
    pugi::xml_node node, Measure *measure, const std::string &measureNum, const short int staffOffset, Section *section)
{
    assert(node);
    assert(measure);

    const std::string placeStr = node.attribute("placement").as_string();
    const std::string directionId = node.attribute("id").as_string();

    const pugi::xml_node typeNode = node.child("direction-type");
    const pugi::xpath_node voice = node.select_node("voice");
    const int offset = node.child("offset").text().as_int();
    const pugi::xml_node staffNode = node.child("staff");
    const pugi::xml_node soundNode = node.child("sound");

    // It plays where its sound takes effect, the sound's own offset over its own (PlaceOf): at the current location,
    // or where its offset says it sounds. Its offset moves what it shows: each of its marks is drawn there, as MEI's
    // @to (an end, @endto), in beats from where it plays. The offset was added to the time of every mark, and a
    // mark's time is what the MIDI, the timemap and the app's dynamics play by (MuseNote RC385)
    const int playPlace = this->PlaceOf(soundNode ? soundNode : node);
    const double timeStamp = (double)playPlace * (double)m_meterUnit / (double)(4 * m_ppq) + 1.0;
    // (MusicXML 4.0, <offset>: "If an element within a <direction> includes a default-x attribute, the <offset>
    // value will be ignored when determining the appearance of that element")
    const auto drawnShift = [this, offset, playPlace](const pugi::xml_node element) {
        const int drawnPlace = m_durTotal + (element.attribute("default-x") ? 0 : offset);
        return (double)(drawnPlace - playPlace) * (double)m_meterUnit / (double)(4 * m_ppq);
    };
    const auto drawStart = [&drawnShift](OffsetInterface *mark, const pugi::xml_node element) {
        if (const double shift = drawnShift(element); shift != 0.0) mark->SetTo(shift);
    };
    const auto drawEnd = [&drawnShift](OffsetSpanningInterface *mark, const pugi::xml_node element) {
        if (const double shift = drawnShift(element); shift != 0.0) mark->SetEndto(shift);
    };
    // the jump or sign of the sound that this direction's own mark carries (another the sound gives is marked apart)
    std::string carried;

    if (voice) {
        // The voice of a direction only tells where it belongs. It must not select the layer of the notes that follow:
        // a direction of voice 1 between the notes of voice 2 would otherwise move them into layer 1.
        Layer *currentLayer = m_currentLayer;
        const bool isLayerInitialized = m_isLayerInitialized;
        m_isLayerInitialized = false;
        m_prevLayer = this->SelectLayer(node, measure);
        m_currentLayer = currentLayer;
        m_isLayerInitialized = isLayerInitialized;
    }

    // Bracket
    pugi::xml_node bracket = typeNode.child("bracket");
    if (bracket) {
        short int voiceNumber = bracket.attribute("number").as_int();
        voiceNumber = (voiceNumber < 1) ? 1 : voiceNumber;
        if (HasAttributeWithValue(bracket, "type", "stop")) {
            if (m_bracketStack.empty()) {
                // if this is empty, most likely we're dealing with an extender
            }
            else {
                const int measureDifference
                    = this->MeasuresSince(m_bracketStack.front().second.m_lastMeasureCount, measure);
                m_bracketStack.front().first->SetLendsym(
                    this->ConvertLineEndSymbol(bracket.attribute("line-end").as_string()));
                if (measureDifference >= 0) {
                    m_bracketStack.front().first->SetTstamp2(std::pair<int, double>(measureDifference, timeStamp));
                    drawEnd(m_bracketStack.front().first, bracket);
                }
                m_bracketStack.erase(m_bracketStack.begin());
            }
        }
        else {
            BracketSpan *bracketSpan = new BracketSpan();
            musicxml::OpenSpanner openBracket(voiceNumber, m_measureCounts.at(measure));
            bracketSpan->SetColor(bracket.attribute("color").as_string());
            bracketSpan->SetLform(
                bracketSpan->AttLineRendBase::StrToLineform(bracket.attribute("line-type").as_string()));
            // bracketSpan->SetPlace(bracketSpan->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
            bracketSpan->SetFunc(bracketSpanLog_FUNC_uspecified);
            bracketSpan->SetLstartsym(ConvertLineEndSymbol(bracket.attribute("line-end").as_string()));
            bracketSpan->SetTstamp(timeStamp);
            drawStart(bracketSpan, bracket);
            m_controlElements.push_back({ measure, bracketSpan });
            m_bracketStack.push_back({ bracketSpan, openBracket });
        }
    }

    // Dashes (to be connected with previous <dir> or <dynam> as @extender and @tstamp2 attribute
    pugi::xpath_node dashes = typeNode.select_node("bracket|dashes");
    if (dashes) {
        short int dashesNumber = dashes.node().attribute("number").as_int();
        dashesNumber = (dashesNumber < 1) ? 1 : dashesNumber;
        short int staffNum = 1;
        if (staffNode) staffNum = staffNode.text().as_int() + staffOffset;
        if (HasAttributeWithValue(dashes.node(), "type", "stop")) {
            std::vector<std::pair<ControlElement *, musicxml::OpenDashes>>::iterator iter = m_openDashesStack.begin();
            while (iter != m_openDashesStack.end()) {
                if (iter->second.m_dirN == dashesNumber && iter->second.m_staffNum == staffNum) {
                    const int measureDifference = this->MeasuresSince(iter->second.m_measureCount, measure);
                    if (measureDifference >= 0) {
                        if (iter->first->Is(DYNAM))
                            dynamic_cast<Dynam *>(iter->first)
                                ->SetTstamp2(std::pair<int, double>(measureDifference, timeStamp));
                        if (iter->first->Is(DIR))
                            dynamic_cast<Dir *>(iter->first)
                                ->SetTstamp2(std::pair<int, double>(measureDifference, timeStamp));
                        if (OffsetSpanningInterface *ends = iter->first->GetOffsetSpanningInterface()) {
                            drawEnd(ends, dashes.node());
                        }
                    }
                    iter = m_openDashesStack.erase(iter);
                }
                else {
                    ++iter;
                }
            }
        }
        else if (std::strncmp(dashes.node().name(), "dashes", 6) == 0) {
            ControlElement *controlElement = NULL;
            // find last ControlElement of type dynam or dir and activate extender
            // this is bad MusicXML and shouldn't happen
            // (in the bar being read: by its number it was any bar with that number, MuseNote RC54)
            std::vector<std::pair<const Measure *, ControlElement *>>::reverse_iterator riter;
            for (riter = m_controlElements.rbegin(); riter != m_controlElements.rend(); ++riter) {
                if (riter->second->Is(DYNAM)) {
                    Dynam *dynam = dynamic_cast<Dynam *>(riter->second);
                    std::vector<int> staffAttr = dynam->GetStaff();
                    if (std::find(staffAttr.begin(), staffAttr.end(), staffNum + staffOffset) != staffAttr.end()
                        && dynam->GetPlace() == dynam->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str())
                        && riter->first == measure) {
                        dynam->SetExtender(BOOLEAN_true);
                        controlElement = dynam;
                        break;
                    }
                }
                else if (riter->second->Is(DIR)) {
                    Dir *dir = dynamic_cast<Dir *>(riter->second);
                    std::vector<int> staffAttr = dir->GetStaff();
                    if (std::find(staffAttr.begin(), staffAttr.end(), staffNum + staffOffset) != staffAttr.end()
                        && dir->GetPlace() == dir->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str())
                        && riter->first == measure) {
                        dir->SetExtender(BOOLEAN_true);
                        controlElement = dir;
                        break;
                    }
                }
            }
            if (controlElement) {
                musicxml::OpenDashes openDashes(dashesNumber, staffNum, m_measureCounts.at(measure));
                m_openDashesStack.push_back({ controlElement, openDashes });
            }
            else {
                LogInfo("MusicXmlImport: dashes could not be matched to <dir> or <dynam> in measure %s.",
                    measureNum.c_str());
            }
        }
    }

    pugi::xpath_node_set words = node.select_nodes("direction-type/words");
    const bool containsWords = !words.empty();
    bool containsDynamics
        = !node.select_node("direction-type/dynamics").node().empty() || soundNode.attribute("dynamics");
    bool containsTempo = !node.select_node("direction-type/metronome").node().empty() || soundNode.attribute("tempo");

    // Directive
    int defaultY = 0; // y position attribute, only for directives and dynamics
    if (containsWords && !containsTempo && !containsDynamics) {
        pugi::xpath_node_set words
            = node.select_nodes("direction-type/*[self::words or self::symbol or self::coda or self::segno]");
        defaultY = words.first().node().attribute("default-y").as_int();
        defaultY = (defaultY * 10) + words.first().node().attribute("relative-y").as_int();
        std::string wordStr = words.first().node().text().as_string();
        if (wordStr.rfind("cresc", 0) == 0 || wordStr.rfind("dim", 0) == 0 || wordStr.rfind("decresc", 0) == 0) {
            containsDynamics = true;
        }
        else {
            Dir *dir = new Dir();
            if (words.size() == 1) {
                dir->SetLang(words.first().node().attribute("xml:lang").as_string());
            }
            dir->SetPlace(dir->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
            dir->SetTstamp(timeStamp);
            drawStart(dir, words.first().node());
            std::string kind = soundNode.first_attribute().name();
            std::string wordsTokens; // (MuseNote RC75)
            // A jump or sign written as its words alone (MuseNote RC42): read as its phrase says, where the
            // direction's sound says no jump (MusicXML puts playback on <sound>; many exporters write the words only)
            static const std::set<std::string> ofTheOrder{ "dacapo", "dalsegno", "tocoda", "fine", "coda", "segno" };
            bool soundSays = false;
            for (const pugi::xml_attribute attribute : soundNode.attributes()) {
                soundSays = soundSays || ofTheOrder.contains(attribute.name());
            }
            std::string text;
            for (const pugi::xpath_node &w : node.select_nodes("direction-type/words")) {
                text += w.node().text().as_string();
            }
            const auto jump = JumpOfWords(text);
            if (!soundSays) {
                // (where a sound of the score gives a jump of that kind, the sound is its playback, and these
                // words its print: a Fine written beside the final bar whose sound ends the play is no second Fine.
                // Words that name a coda or segno whose sign the measure holds are the sign's name, its print: they
                // were a second target beside it, "coda" written by the coda sign of Livin' La Vida Loca: MuseNote W76.
                // Words that name one in the measure of a jump are that jump's print, as its sign is there ("D.S.",
                // "al", "Coda" written apart: the coda was a target in the bar the D.S. leaves, MuseNote RC282)
                if (jump && !SoundOfScoreGives(node, jump->kind) && !IsTailOfJump(node, text)
                    && !MeasureHoldsSign(node.parent(), jump->kind) && !IsPrintOfJump(node.parent(), jump->kind)) {
                    kind = jump->kind;
                    if (!jump->label.empty() && (jump->label != ((kind == "segno" || kind == "dalsegno") ? "segno" : "coda"))) {
                        dir->SetLabel(jump->label);
                    }
                    this->PlayJumpOfWords(jump->kind, jump->label, this->PlaceOf(node), jump->times, jump->playRepeats);
                    // what the words say more than the jump's name: its passes, and that the repeats are played
                    // again after it, kept in its type as a sound's time-only is (MuseNote RC75)
                    if (!jump->times.empty()) wordsTokens += " " + order::TimesToken(jump->times);
                    if (jump->playRepeats) wordsTokens += " repeats";
                }
            }
            dir->SetType(kind + wordsTokens);
            this->KeepWhatTheSoundSays(dir, soundNode, kind);
            carried = kind;
            if (staffNode) {
                dir->SetStaff(dir->AttStaffIdent::StrToXsdPositiveIntegerList(
                    std::to_string(staffNode.text().as_int() + staffOffset)));
            }
            else if (m_prevLayer) {
                dir->SetStaff(dir->AttStaffIdent::StrToXsdPositiveIntegerList(
                    std::to_string(dynamic_cast<Staff *>(m_prevLayer->GetParent())->GetN())));
            }
            else {
                dir->SetStaff(dir->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(1 + staffOffset)));
            }

            this->TextRendition(words, dir);
            // A jump instruction (its sound says the jump, or its words name one, as a jump written as its words alone
            // is read: also where they are the print of a jump that a sound elsewhere plays) that stands at its bar's
            // end is drawn ending at that barline, where the jump is played: engraving sets a jump's instruction
            // against its bar's closing barline. Its end: after all of the bar's music, or after its last note or rest
            // has begun, with nothing starting between them and the barline (W379), in any part, so known once every
            // part is read (AlignJumpWordsAtBarEnd). (They were right-aligned by a sound alone: a jump's words with no
            // sound, or a sound that says no jump, standing at their bar's end were drawn from its barline over the
            // next bar. MuseNote RC426)
            if (SoundSaysJump(soundNode) || (jump && (jump->kind != "coda") && (jump->kind != "segno"))) {
                m_jumpWordsOfBar.push_back(
                    { dir, m_durTotal + (words.first().node().attribute("default-x") ? 0 : offset) });
            }
            if (defaultY) {
                defaultY = (defaultY < 0) ? std::abs(defaultY) : defaultY + 2000;
                dir->SetVgrp(defaultY);
            }
            m_controlElements.push_back({ measure, dir });
            m_dirStack.push_back(dir);

            pugi::xpath_node extender = (words.end() - 1)->parent().next_sibling("direction-type").first_child();
            if (!strcmp(extender.node().name(), "bracket") || !strcmp(extender.node().name(), "dashes")) {
                short int extNumber = extender.node().attribute("number").as_int();
                extNumber = (extNumber < 1) ? 1 : extNumber;
                short int staffNum = staffNode.text().as_int() + staffOffset;
                staffNum = (staffNum < 1) ? 1 : staffNum;
                dir->SetExtender(BOOLEAN_true);
                if (std::strncmp(extender.node().name(), "bracket", 7) == 0) {
                    dir->SetLform(
                        dir->AttLineRendBase::StrToLineform(extender.node().attribute("line-type").as_string()));
                }
                else {
                    dir->SetLform(LINEFORM_dashed);
                }
                musicxml::OpenDashes openDashes(extNumber, staffNum, m_measureCounts.at(measure));
                m_openDashesStack.push_back({ dir, openDashes });
            }
        }
    }

    // Coda & Segno
    pugi::xpath_node xmlJump = typeNode.select_node("coda|segno");
    // A sign drawn for a jump is the jump its sound says: a To Coda drawn as the coda sign alone, a D.S. as the
    // segno (MusicXML gives in a direction's type what it shows, in its sound what it does). It was the sign: the
    // score had a second coda or segno and no jump, kept only in the order of play, and every export of the score
    // wrote the sign (MuseNote RC34). Such a jump is typed as one given in words with the sign (and drawn so)
    // (asked of a sign with no words that has a sound: a direction without one has nothing to ask)
    const char *jumpOfSign = NULL;
    if (xmlJump && !containsWords && soundNode) {
        if (soundNode.attribute("tocoda")) {
            jumpOfSign = "tocoda";
        }
        else if (soundNode.attribute("dalsegno")) {
            jumpOfSign = "dalsegno";
        }
        else if (HasAttributeWithValue(soundNode, "dacapo", "yes")) {
            jumpOfSign = "dacapo";
        }
    }
    // A sign alone whose own sound gives no target is print (MuseNote RC42) in a score whose sounds give its kind,
    // and a coda sign in a measure that holds a To Coda is that To Coda's sign ("To Coda ⊕"; a To Coda never lands in
    // its own bar: MuseScore's importer keeps one coda mark in a measure, handleRepeats). A segno or coda sign in a
    // measure that holds a D.C. or D.S. is that jump's print ("D.S. § al Coda ⊕": a D.S. never lands in its own bar,
    // nor a To Coda in the bar of the jump back it leaves: MuseNote RC80). It is drawn as a jump drawn as its sign
    // is, untyped: a repeat mark would be a target in the MEI, and every export would play to it.
    const bool signIsPrint = xmlJump && !containsWords && !jumpOfSign
        && !(soundNode && soundNode.attribute(xmlJump.node().name()))
        && (SoundOfScoreGives(node, xmlJump.node().name()) || IsPrintOfJump(node.parent(), xmlJump.node().name()));
    if (jumpOfSign || signIsPrint) {
        Dir *dir = new Dir();
        // (a sign the file places nowhere is drawn above the staff, as a repeat mark is: a direction's own default is
        // below, and the sign moved under the staff)
        dir->SetPlace(placeStr.empty() ? STAFFREL_above : dir->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
        dir->SetTstamp(timeStamp);
        drawStart(dir, xmlJump.node());
        if (jumpOfSign) {
            dir->SetType(jumpOfSign);
            this->KeepWhatTheSoundSays(dir, soundNode, jumpOfSign);
            carried = jumpOfSign;
        }
        dir->SetStaff(dir->AttStaffIdent::StrToXsdPositiveIntegerList("1"));
        Symbol *symbol = new Symbol();
        symbol->SetGlyphAuth("smufl");
        symbol->SetColor(xmlJump.node().attribute("color").as_string());
        symbol->SetGlyphName(xmlJump.node().attribute("smufl") ? xmlJump.node().attribute("smufl").as_string()
                                                               : xmlJump.node().name());
        dir->AddChild(symbol);
        if (xmlJump.node().attribute("id")) dir->SetID(xmlJump.node().attribute("id").as_string());
        m_controlElements.push_back({ measure, dir });
    }
    else if (xmlJump && !containsWords) {
        // a sign alone, in a score whose sounds give no target of its kind, is its target (MuseNote RC42), named by
        // the words beside it that name it ("Coda II": the second coda; MuseNote W76)
        const std::string kind = xmlJump.node().name();
        const std::string name = NameOfSign(node.parent(), kind);
        if (!SoundOfScoreGives(node, kind)) {
            this->PlayJumpOfWords(kind, name.empty() ? kind : name, this->PlaceOf(node));
        }
        RepeatMark *mark = new RepeatMark();
        mark->SetPlace(mark->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
        mark->SetTstamp(timeStamp);
        drawStart(mark, xmlJump.node());
        mark->SetFunc(ConvertJumpType(xmlJump.node().name()));
        if (!name.empty() && (name != kind)) mark->SetLabel(name);
        if (soundNode) this->KeepWhatTheSoundSays(mark, soundNode, xmlJump.node().name());
        // (the sign carries its target: its sound gives it no second mark)
        carried = kind;
        mark->SetStaff(mark->AttStaffIdent::StrToXsdPositiveIntegerList("1"));
        if (xmlJump.node().attribute("smufl")) {
            mark->SetGlyphAuth("smufl");
            mark->SetGlyphName(xmlJump.node().attribute("smufl").as_string());
        }
        if (xmlJump.node().attribute("id")) mark->SetID(xmlJump.node().attribute("id").as_string());
        m_controlElements.push_back({ measure, mark });
    }

    // Dynamics
    if (containsDynamics) {
        pugi::xpath_node_set dynamics = node.select_nodes(
            containsWords ? "direction-type/dynamics|direction-type/words" : "direction-type/dynamics");

        dynamics.sort();

        Dynam *dynam = new Dynam();
        dynam->SetPlace(dynam->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
        dynam->SetTstamp(timeStamp);
        drawStart(dynam, dynamics.first().node());
        if (staffNode) {
            dynam->SetStaff(dynam->AttStaffIdent::StrToXsdPositiveIntegerList(
                std::to_string(staffNode.text().as_int() + staffOffset)));
        }
        else if (m_prevLayer) {
            dynam->SetStaff(dynam->AttStaffIdent::StrToXsdPositiveIntegerList(
                std::to_string(dynamic_cast<Staff *>(m_prevLayer->GetParent())->GetN())));
        }
        else {
            dynam->SetStaff(dynam->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(1 + staffOffset)));
        }

        if (soundNode) {
            const float dynamics = soundNode.attribute("dynamics").as_float(-1.0);
            if (dynamics >= 0.0) {
                dynam->SetVal(ConvertDynamicsToMidiVal(dynamics));
            }
        }

        this->TextRendition(dynamics, dynam);
        if (defaultY == 0) {
            defaultY = dynamics.first().node().attribute("default-y").as_int();
            defaultY = (defaultY * 10) + dynamics.first().node().attribute("relative-y").as_int();
        }
        // parse the default_y attribute and transform to vgrp value, to vertically align dynamics and directives
        defaultY = (defaultY < 0) ? std::abs(defaultY) : defaultY + 2000;
        dynam->SetVgrp(defaultY);
        m_controlElements.push_back({ measure, dynam });
        m_dynamStack.push_back(dynam);

        if (!dynamics.empty()) {
            pugi::xpath_node extender = (dynamics.end() - 1)->parent().next_sibling("direction-type").first_child();
            if (!strcmp(extender.node().name(), "bracket") || !strcmp(extender.node().name(), "dashes")) {
                short int extNumber = extender.node().attribute("number").as_int();
                extNumber = (extNumber < 1) ? 1 : extNumber;
                short int staffNum = staffNode.text().as_int() + staffOffset;
                staffNum = (staffNum < 1) ? 1 : staffNum;
                dynam->SetExtender(BOOLEAN_true);
                if (std::strncmp(extender.node().name(), "bracket", 7) == 0) {
                    dynam->SetLform(
                        dynam->AttLineRendBase::StrToLineform(extender.node().attribute("line-type").as_string()));
                }
                else {
                    dynam->SetLform(LINEFORM_dashed);
                }
                musicxml::OpenDashes openDashes(extNumber, staffNum, m_measureCounts.at(measure));
                m_openDashesStack.push_back({ dynam, openDashes });
            }
        }
    }

    // Hairpins
    pugi::xpath_node_set wedges = node.select_nodes("direction-type/wedge");
    for (pugi::xpath_node_set::const_iterator wedge = wedges.begin(); wedge != wedges.end(); ++wedge) {
        short int hairpinNumber = wedge->node().attribute("number").as_int();
        hairpinNumber = (hairpinNumber < 1) ? 1 : hairpinNumber;
        bool matchedWedge = false;
        if (HasAttributeWithValue(wedge->node(), "type", "stop")) {
            // match wedge type=stop to open hairpin
            std::vector<std::pair<Hairpin *, musicxml::OpenSpanner>>::iterator iter;
            for (iter = m_hairpinStack.begin(); iter != m_hairpinStack.end(); ++iter) {
                if (iter->second.m_dirN == hairpinNumber) {
                    const int measureDifference = this->MeasuresSince(iter->second.m_lastMeasureCount, measure);
                    if (measureDifference >= 0) {
                        iter->first->SetTstamp2(std::pair<int, double>(measureDifference, timeStamp));
                        drawEnd(iter->first, wedge->node());
                    }
                    if (wedge->node().attribute("niente")) {
                        iter->first->SetNiente(ConvertWordToBool(wedge->node().attribute("niente").as_string()));
                    }
                    if (iter->first->GetForm() == hairpinLog_FORM_cres) {
                        if (wedge->node().attribute("spread")) {
                            data_MEASUREMENTSIGNED opening;
                            opening.SetVu(wedge->node().attribute("spread").as_double() / 5);
                            iter->first->SetOpening(opening);
                        }
                    }
                    matchedWedge = true;
                    m_hairpinStack.erase(iter);
                    break;
                }
            }
            if (!matchedWedge) {
                m_hairpinStopStack.push_back(std::tuple<int, double, musicxml::OpenSpanner, double>(0, timeStamp,
                    musicxml::OpenSpanner(hairpinNumber, m_measureCounts.at(measure)), drawnShift(wedge->node())));
            }
        }
        else {
            Hairpin *hairpin = new Hairpin();
            musicxml::OpenSpanner openHairpin(hairpinNumber, m_measureCounts.at(measure));
            if (HasAttributeWithValue(wedge->node(), "type", "crescendo")) {
                hairpin->SetForm(hairpinLog_FORM_cres);
            }
            else if (HasAttributeWithValue(wedge->node(), "type", "diminuendo")) {
                hairpin->SetForm(hairpinLog_FORM_dim);
                if (wedge->node().attribute("spread")) {
                    data_MEASUREMENTSIGNED opening;
                    opening.SetVu(wedge->node().attribute("spread").as_double() / 5);
                    hairpin->SetOpening(opening);
                }
            }
            else {
                delete hairpin;
                return;
            }
            hairpin->SetLform(
                hairpin->AttLineRendBase::StrToLineform(wedge->node().attribute("line-type").as_string()));
            if (wedge->node().attribute("niente")) {
                hairpin->SetNiente(ConvertWordToBool(wedge->node().attribute("niente").as_string()));
            }
            hairpin->SetColor(wedge->node().attribute("color").as_string());
            hairpin->SetPlace(hairpin->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
            hairpin->SetTstamp(timeStamp);
            drawStart(hairpin, wedge->node());
            if (wedge->node().attribute("id")) hairpin->SetID(wedge->node().attribute("id").as_string());
            if (staffNode) {
                hairpin->SetStaff(hairpin->AttStaffIdent::StrToXsdPositiveIntegerList(
                    std::to_string(staffNode.text().as_int() + staffOffset)));
            }
            else if (m_prevLayer) {
                hairpin->SetStaff(hairpin->AttStaffIdent::StrToXsdPositiveIntegerList(
                    std::to_string(dynamic_cast<Staff *>(m_prevLayer->GetParent())->GetN())));
            }
            else {
                hairpin->SetStaff(hairpin->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(1 + staffOffset)));
            }
            int defaultY = wedge->node().attribute("default-y").as_int();
            defaultY = (defaultY * 10) + wedge->node().attribute("relative-y").as_int();
            // parse the default_y attribute and transform to vgrp value, to vertically align hairpins
            defaultY = (defaultY < 0) ? std::abs(defaultY) : defaultY + 2000;
            hairpin->SetVgrp(defaultY);
            // match new hairpin to existing hairpin stop
            for (auto iter = m_hairpinStopStack.begin(); iter != m_hairpinStopStack.end(); ++iter) {
                const int measureDifference = std::get<2>(*iter).m_lastMeasureCount - m_measureCounts.at(measure);
                if ((std::get<2>(*iter).m_dirN == hairpinNumber) && (measureDifference == 0)) {
                    if (measureDifference >= 0) {
                        hairpin->SetTstamp2(std::pair<int, double>(measureDifference, std::get<1>(*iter)));
                        if (std::get<3>(*iter) != 0.0) hairpin->SetEndto(std::get<3>(*iter));
                        m_controlElements.push_back({ measure, hairpin });
                    }
                    matchedWedge = true;
                    m_hairpinStopStack.erase(iter);
                    break;
                }
            }
            if (!matchedWedge) {
                m_controlElements.push_back({ measure, hairpin });
                m_hairpinStack.push_back({ hairpin, openHairpin });
            }
        }
    }

    // Ottava
    pugi::xml_node xmlShift = typeNode.child("octave-shift");
    if (xmlShift) {
        // The first staff of this part when the direction names none, as for every other direction (it was staff 1
        // of the score: in any part but the first the notes under the line were left where they sound)
        const short int staffNum = (staffNode ? staffNode.text().as_int() : 1) + staffOffset;
        // A staff the score does not have: a direction that names staff 2 in a part of one
        if ((staffNum <= staffOffset) || (staffNum > staffOffset + measure->GetStaffCount())) {
            LogWarning("MusicXML import: octave-shift on staff %d, which the score does not have", staffNum);
        }
        else if (HasAttributeWithValue(xmlShift, "type", "stop")) {
            const std::string number = xmlShift.attribute("number").as_string();
            m_octaveShifts.push_back({ NULL, number, staffNum, 0, this->PlaceInPart(measure) });
        }
        else if (HasAttributeWithValue(xmlShift, "type", "continue")) {
            // The line that is open goes on. (It was read as the start of a second line, which took the next
            // note for itself and left the note after the stop an octave off)
        }
        else {
            Octave *octave = new Octave();
            octave->SetColor(xmlShift.attribute("color").as_string());
            octave->SetDisPlace(octave->AttOctaveDisplacement::StrToStaffrelBasic(placeStr.c_str()));
            octave->SetN(xmlShift.attribute("number").as_string());
            const short int octDisNum = xmlShift.attribute("size") ? xmlShift.attribute("size").as_int() : 8;
            octave->SetDis(octave->AttOctaveDisplacement::StrToOctaveDis(std::to_string(octDisNum)));
            int octaves = (octDisNum + 2) / 8;
            if (HasAttributeWithValue(xmlShift, "type", "up")) {
                octave->SetDisPlace(STAFFREL_basic_below);
                octaves *= -1;
            }
            else {
                octave->SetDisPlace(STAFFREL_basic_above);
            }
            octave->SetStaff(octave->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(staffNum)));
            m_controlElements.push_back({ measure, octave });
            // (its notes and its two ends are told at the part's end: PlaceOctaveLines)
            m_octaveShifts.push_back({ octave, octave->GetN(), staffNum, octaves, this->PlaceInPart(measure) });
        }
    }

    // Pedal
    pugi::xml_node xmlPedal = typeNode.child("pedal");
    if (xmlPedal) {
        std::string pedalType = xmlPedal.attribute("type").as_string();
        bool pedalLine = xmlPedal.attribute("line").as_bool();
        // "discontinue" and "resume" break the line off and take it up again while the pedal is held: neither is a
        // pedal of its own (upstream 07f3d27d8 for "discontinue"; MuseNote RC323 for "resume")
        const pedalLog_DIR pedalDir
            = ((pedalType != "continue") && (pedalType != "discontinue") && (pedalType != "resume"))
            ? ConvertPedalTypeToDir(pedalType)
            : pedalLog_DIR_NONE;
        // A pedal not built that tb.77 built (every type but "continue") still takes the id it took, so every id
        // after it is the one each load gave before (a take's notes key on them; MuseNote RC323, as RC264's rest)
        if ((pedalDir == pedalLog_DIR_NONE) && (pedalType != "continue")) Object::GenerateHashID();
        if (pedalDir != pedalLog_DIR_NONE) {
            Pedal *pedal = new Pedal();
            pedal->SetColor(xmlPedal.attribute("color").as_string());
            // pedal->SetN(xmlPedal.attribute("number").as_string());
            if (!placeStr.empty()) pedal->SetPlace(pedal->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
            pedal->SetDir(pedalDir);
            if (pedalLine) pedal->SetForm(PEDALSTYLE_line);
            if (xmlPedal.attribute("abbreviated")) {
                pedal->SetGlyphAuth("smufl");
                AttModule::SetExternalsymbols(pedal, "glyph.num", "U+E651");
            }
            if (pedalType == "sostenuto") {
                pedal->SetFunc("sostenuto");
                if (xmlPedal.attribute("abbreviated")) {
                    pedal->SetGlyphAuth("smufl");
                    AttModule::SetExternalsymbols(pedal, "glyph.num", "U+E65A");
                }
            }
            // A stop or a change lifts the pedal held under its number, so it is that pedal's: a sostenuto pedal's
            // stop lifts the sostenuto pedal, not the damper (MuseNote RC369)
            const int pedalN = std::max(1, xmlPedal.attribute("number").as_int());
            if ((pedalType == "start") || (pedalType == "sostenuto")) {
                m_heldPedalFuncs[pedalN] = pedal->GetFunc();
            }
            else if (const auto held = m_heldPedalFuncs.find(pedalN); held != m_heldPedalFuncs.end()) {
                if (!held->second.empty()) pedal->SetFunc(held->second);
                if (pedalType == "stop") m_heldPedalFuncs.erase(held);
            }
            if (staffNode) {
                pedal->SetStaff(pedal->AttStaffIdent::StrToXsdPositiveIntegerList(
                    std::to_string(staffNode.text().as_int() + staffOffset)));
            }
            else if (m_prevLayer) {
                pedal->SetStaff(pedal->AttStaffIdent::StrToXsdPositiveIntegerList(
                    std::to_string(dynamic_cast<Staff *>(m_prevLayer->GetParent())->GetN())));
            }
            else {
                pedal->SetStaff(pedal->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(1 + staffOffset)));
            }
            pedal->SetTstamp(timeStamp);
            if (pedalType == "stop") pedal->SetTstamp(timeStamp - 0.1);
            drawStart(pedal, xmlPedal);
            int defaultY = xmlPedal.attribute("default-y").as_int();
            defaultY = (defaultY * 10) + xmlPedal.attribute("relative-y").as_int();
            // parse the default_y attribute and transform to vgrp value, to vertically align pedal starts and stops
            defaultY = (defaultY < 0) ? std::abs(defaultY) : defaultY + 2000;
            pedal->SetVgrp(defaultY);
            m_controlElements.push_back({ measure, pedal });
            m_pedalStack.push_back(pedal);
        }
    }

    // Principal voice
    pugi::xml_node lead = typeNode.child("principal-voice");
    if (lead) {
        short int voiceNumber = lead.attribute("number").as_int();
        voiceNumber = (voiceNumber < 1) ? 1 : voiceNumber;
        if (HasAttributeWithValue(lead, "type", "stop") && m_bracketStack.empty()) {
            // (the first of an empty list was read, and the process ended: MuseNote RC611)
            LogWarning("MusicXML import: the end of a principal voice in measure %s, which has no start, is left out",
                measureNum.c_str());
        }
        else if (HasAttributeWithValue(lead, "type", "stop")) {
            const int measureDifference
                = this->MeasuresSince(m_bracketStack.front().second.m_lastMeasureCount, measure);
            if (measureDifference >= 0) {
                m_bracketStack.front().first->SetTstamp2(std::pair<int, double>(measureDifference, timeStamp));
                drawEnd(m_bracketStack.front().first, lead);
            }
            m_bracketStack.erase(m_bracketStack.begin());
        }
        else {
            // std::string symbol = lead.node().attribute("symbol").as_string();
            BracketSpan *bracketSpan = new BracketSpan();
            musicxml::OpenSpanner openBracket(voiceNumber, m_measureCounts.at(measure));
            bracketSpan->SetColor(lead.attribute("color").as_string());
            // bracketSpan->SetPlace(bracketSpan->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
            bracketSpan->SetFunc(bracketSpanLog_FUNC_analytical);
            bracketSpan->SetLstartsym(ConvertLineEndSymbol(lead.attribute("symbol").as_string()));
            bracketSpan->SetTstamp(timeStamp);
            drawStart(bracketSpan, lead);
            bracketSpan->SetType("principal-voice");
            m_controlElements.push_back({ measure, bracketSpan });
            m_bracketStack.push_back({ bracketSpan, openBracket });
        }
    }

    // Rehearsal
    pugi::xml_node rehearsal = typeNode.child("rehearsal");
    if (rehearsal) {
        Reh *reh = new Reh();
        reh->SetPlace(reh->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
        // (its halign, or its justify where it has none: the justify was not read, MuseNote RC439)
        const std::string halign = HalignOf(rehearsal);
        const std::string lang = rehearsal.attribute("xml:lang") ? rehearsal.attribute("xml:lang").as_string() : "it";
        const std::string textStr = GetContent(rehearsal);
        reh->SetColor(rehearsal.attribute("color").as_string());
        short int staffNum = staffNode.text().as_int() + staffOffset;
        staffNum = (staffNum < 1) ? 1 : staffNum;
        reh->SetStaff(reh->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(staffNum)));
        reh->SetLang(lang);
        Rend *rend = new Rend();
        rend->SetFontweight(rend->AttTypography::StrToFontweight(rehearsal.attribute("font-weight").as_string()));
        rend->SetHalign(rend->AttHorizontalAlign::StrToHorizontalalignment(halign));
        const std::string enclosure = rehearsal.attribute("enclosure").as_string();
        rend->SetRend(enclosure.empty() ? TEXTRENDITION_box : ConvertEnclosure(enclosure));
        Text *text = new Text();
        text->SetText(UTF8to32(textStr));
        rend->AddChild(text);
        reh->AddChild(rend);
        // One inside its bar stands at its time (MuseNote RC572); one at the bar's start has none, and the page sets it
        // at the barline
        drawStart(reh, rehearsal);
        if ((timeStamp > 1.0) || reh->HasTo()) reh->SetTstamp(timeStamp);
        m_controlElements.push_back({ measure, reh });
    }

    // Tempo
    if (containsTempo) {
        Tempo *tempo = new Tempo();
        if (!words.empty()) {
            const std::string lang = words.first().node().attribute("xml:lang")
                ? words.first().node().attribute("xml:lang").as_string()
                : "it";
            tempo->SetLang(lang);
        }
        tempo->SetPlace(tempo->AttPlacementRelStaff::StrToStaffrel(placeStr.c_str()));
        if (words.size() != 0) TextRendition(words, tempo);
        pugi::xpath_node metronome = node.select_node("direction-type/metronome[not(@print-object='no')]");
        if (metronome) PrintMetronome(metronome.node(), tempo);
        if (soundNode.attribute("tempo")) {
            tempo->SetMidiBpm(soundNode.attribute("tempo").as_double());
        }
        tempo->SetTstamp(timeStamp);
        // (drawn from its words, else its metronome mark)
        drawStart(tempo, !words.empty() ? words.first().node() : node.select_node("direction-type/metronome").node());
        if (staffNode) {
            tempo->SetStaff(tempo->AttStaffIdent::StrToXsdPositiveIntegerList(
                std::to_string(staffNode.text().as_int() + staffOffset)));
        }
        m_controlElements.push_back({ measure, tempo });
        m_tempoStack.push_back(tempo);
        // The tempo it plays at (its sound's, else its metronome mark's), which a bare <sound tempo> after it is
        // judged by (MuseNote RC182), read as every tempo is (MuseNote RC191)
        if (const double given = Tempo::PlaysAt(tempo, tempo); given > 0) {
            m_tempoPlaces[{ m_measureCounts.at(measure), timeStamp }] = given;
        }
    }

    // other cases
    if (!containsDynamics && !containsTempo && !containsWords && !xmlJump && !bracket && !lead && !xmlShift && !xmlPedal
        && wedges.empty() && !dashes && !rehearsal) {
        LogWarning("MusicXML import: Unsupported direction-type '%s'", typeNode.first_child().name());
    }

    // Sound
    pugi::xml_node xmlSound = node.child("sound");
    if (xmlSound) {
        ReadMusicXmlSound(xmlSound, measure, section);
        this->MarkJumpsOfSound(xmlSound, measure, carried, timeStamp);
    }
}

void MusicXmlInput::ReadMusicXmlFigures(pugi::xml_node node, Measure *measure, const std::string &measureNum)
{
    assert(node);
    assert(measure);

    if (HasAttributeWithValue(node, "print-object", "no")) return;

    std::vector<F *> figures;

    const bool paren = node.attribute("parentheses").as_bool();

    // std::string textColor = node.attribute("color").as_string();
    // std::string textStyle = node.attribute("font-style").as_string();
    // std::string textWeight = node.attribute("font-weight").as_string();
    for (pugi::xml_node figure : node.children("figure")) {
        std::string textStr;
        if (paren) textStr.append("(");
        textStr.append(ConvertFigureGlyph(figure.child("prefix").text().as_string()));
        textStr.append(figure.child("figure-number").text().as_string());
        textStr.append(ConvertFigureGlyph(figure.child("suffix").text().as_string()));
        if (paren) textStr.append(")");
        if (textStr.empty()) continue;
        F *f = new F();
        pugi::xml_node extend = figure.child("extend");
        if (extend && !HasAttributeWithValue(extend, "type", "stop")) {
            f->SetExtender(BOOLEAN_true);
        }
        Text *text = new Text();
        text->SetText(UTF8to32(textStr));
        f->AddChild(text);
        figures.push_back(f);
    }
    if (figures.empty()) return;

    Harm *harm = new Harm();
    Fb *fb = new Fb();
    for (F *fig : figures) {
        fb->AddChild(fig);
    }
    harm->AddChild(fb);
    harm->SetTstamp((double)(m_durTotal + m_durFb) * (double)m_meterUnit / (double)(4 * m_ppq) + 1.0);
    m_durFb += node.child("duration").text().as_int();
    m_controlElements.push_back({ measure, harm });
    m_harmStack.push_back(harm);
    figures.clear();
}

void MusicXmlInput::ReadMusicXmlForward(pugi::xml_node node, Measure *measure, const std::string &measureNum)
{
    assert(node);
    assert(measure);

    // A forward moves the cursor. The bar's last one in time (nothing timed after it, a barline or a direction may
    // follow) brings its voice (its <voice>, else the current layer's) to the cursor, with space where the voice holds
    // nothing yet; any other is the cursor's alone. A forward made time only as the bar's last element (followed by a
    // barline or a direction it made none), and then its whole length after what its voice already held, a forward
    // after a backup too (MuseNote RC3). How far the forwards reach is kept for the bar's end
    this->MoveCursor(node.child("duration").text().as_int());
    if (m_count > m_forwardReach) {
        m_forwardReach = m_count;
        m_forwardReachPlace = m_place;
        m_forwardReachNode = node;
        m_forwardReachLayer = m_currentLayer;
    }
    for (pugi::xml_node next = node.next_sibling(); next; next = next.next_sibling()) {
        if (IsElement(next, "note") || IsElement(next, "backup") || IsElement(next, "forward")) return;
    }
    Layer *layer = SelectLayer(node, measure);
    this->FillSpace(layer, m_place, m_count);
}

void MusicXmlInput::ReadMusicXmlHarmony(pugi::xml_node node, Measure *measure, const std::string &measureNum,
    const short int nbStaves, const short int staffOffset)
{
    assert(node);
    assert(measure);

    int durOffset = 0;

    // root-step@text, when present, replaces the step in the displayed text, and bass-step@text and numeral-root@text
    // theirs. An empty value hides the root, which is how the "none" kind (no chord) is expected to be encoded.
    // Its accidental is not printed where the file hides it ("the text for the root-step element may include root-alter
    // information. In that case, the print-object attribute of the root-alter element can be set to no"), and stands to
    // the right of the step, or to the left of a numeral, where @location does not place it (MusicXML 4.0,
    // <root-alter>, <bass-alter>, <numeral-alter>; MuseNote RC499, RC514)
    const auto nameOf = [](const pugi::xml_node &step, const pugi::xml_node &alter, const char *side) {
        const std::string name = step.attribute("text") ? step.attribute("text").as_string() : step.text().as_string();
        if (std::string(alter.attribute("print-object").as_string()) == "no") return name;
        const std::string accid = ConvertAlterToSymbol(alter.text().as_string());
        return (std::string(alter.attribute("location").as_string(side)) == "left") ? (accid + name) : (name + accid);
    };
    const pugi::xml_node root = node.child("root");
    const pugi::xml_node numeral = node.child("numeral");
    std::string harmText = root.child("root-step")
        ? nameOf(root.child("root-step"), root.child("root-alter"), "right")
        : nameOf(numeral.child("numeral-root"), numeral.child("numeral-alter"), "left");
    pugi::xml_node kind = node.child("kind");
    if (kind) {
        if (HasAttributeWithValue(kind, "use-symbols", "yes")) {
            harmText = harmText + ConvertKindToSymbol(GetContent(kind));
        }
        else if (kind.attribute("text")) {
            harmText = harmText + kind.attribute("text").as_string();
        }
        else {
            harmText = harmText + ConvertKindToText(GetContent(kind));
        }
    }
    harmText += ConvertDegreeToText(node);
    pugi::xml_node bass = node.child("bass");
    if (bass) {
        harmText += "/" + nameOf(bass.child("bass-step"), bass.child("bass-alter"), "right");
    }
    Harm *harm = new Harm();
    Text *text = new Text();
    text->SetText(UTF8to32(harmText));
    harm->SetPlace(harm->AttPlacementRelStaff::StrToStaffrel(node.attribute("placement").as_string()));
    harm->SetType(node.attribute("type").as_string());
    harm->AddChild(text);
    pugi::xml_node offset = node.child("offset");
    if (offset) durOffset = offset.text().as_int();
    harm->SetTstamp((double)(m_durTotal + durOffset) * (double)m_meterUnit / (double)(4 * m_ppq) + 1.0);
    // A chord symbol is its own staff's: its <staff> (1 is the part's top staff), the part's first where it has none or
    // names no staff of the part, as MuseScore reads it. It took the staff of the next note read: one written after the
    // notes it stands over, before another staff's, was that staff's, and one after the part's last note had none, a
    // chord line of its own (MuseNote RC408)
    const int ownStaff = node.child("staff").text().as_int();
    const int staffN = (((ownStaff >= 1) && (ownStaff <= nbStaves)) ? ownStaff : 1) + staffOffset;
    harm->SetStaff(harm->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(staffN)));
    m_controlElements.push_back({ measure, harm });
}

void MusicXmlInput::ReadMusicXmlNote(
    pugi::xml_node node, Measure *measure, const std::string &measureNum, const short int staffOffset, Section *section)
{
    assert(node);
    assert(measure);

    Layer *layer = SelectLayer(node, measure);
    assert(layer);

    // If we just had a clef change, make sure it points to the correct layer: the changes just read are the queue's
    // last. (Its first ones got the layer: any later change in the file kept the layer of the note before it, and could
    // stand at that layer's end. MuseNote RC543)
    for (size_t i = 0; i < std::min(size_t(m_clefChanged), m_clefChangeQueue.size()); ++i) {
        m_clefChangeQueue.at(i).m_countedLayer = layer;
        m_clefChangeQueue.at(m_clefChangeQueue.size() - 1 - i).m_layer = layer;
    }
    m_clefChanged = 0;

    m_prevLayer = layer;

    Staff *staff = vrv_cast<Staff *>(layer->GetFirstAncestor(STAFF));
    assert(staff);
    // find staff's staffDef
    // TODO Tablature: is this the correct way to find a staff's staffDef?
    AttNIntegerComparison cnc(STAFFDEF, staff->GetN());
    StaffDef *staffDef = vrv_cast<StaffDef *>(m_doc->GetFirstScoreDef()->FindDescendantByComparison(&cnc));
    bool isTablature = false;
    Tuning *tuning = NULL;

    if (staffDef) {
        tuning = vrv_cast<Tuning *>(staffDef->FindDescendantByType(TUNING));
        const data_NOTATIONTYPE notationType = staffDef->GetNotationtype();
        isTablature = (notationType == NOTATIONTYPE_tab || notationType == NOTATIONTYPE_tab_guitar
            || notationType == NOTATIONTYPE_tab_lute_italian || notationType == NOTATIONTYPE_tab_lute_french
            || notationType == NOTATIONTYPE_tab_lute_german);
    }

    bool isChord = node.child("chord");

    // reset figured bass offset
    m_durFb = 0;

    LayerElement *element = NULL;
    Note *note = NULL;

    bool nextIsChord = false;

    // for measure repeats add a single <mRpt> and return
    if (m_mRpt) {
        MRpt *mRpt = vrv_cast<MRpt *>(layer->GetFirst(MRPT));
        if (!mRpt) {
            mRpt = new MRpt();
            this->AddLayerElement(layer, mRpt);
        }
        return;
    }

    const pugi::xpath_node notations = node.select_node("notations[not(@print-object='no')]");

    // MuseNote patch 330 (RC486): <cue/> is "a silent note with no playback. Normal notes that play can be specified as
    // cue size using the <type> element. A cue note that is specified as full size using the <type> element will still
    // remain silent" (MusicXML 4.0, <cue>): a cue note is MEI's @cue, a note of cue size its @fontsize. Both were made
    // cue notes. MuseScore before 3.5 wrote <cue/> on the first note of every small chord, one that plays too
    const std::string typeSize = node.child("type").attribute("size").as_string();
    if (!isChord) m_isChordMarkedCue = node.child("cue");
    const bool cue = node.child("cue") && !m_isCueSmall;
    const bool isDrawnSmall
        = (m_isCueSmall && m_isChordMarkedCue) || (typeSize == "cue") || (cue && (typeSize != "full"));
    m_isChordCue = cue && (!isChord || m_isChordCue);
    m_isChordSmall = isDrawnSmall && (!isChord || m_isChordSmall);
    pugi::xml_node grace = node.child("grace");

    // duration string and dots
    // (a grace note may leave its <type> out, and has no <duration> to tell it by: an eighth, as the ABC reader's are.
    // It had no value, and its page showed a head with no stem: MuseNote RC571)
    const std::string typeName = node.child("type").text().as_string();
    const std::string typeStr = (grace && typeName.empty()) ? "eighth" : typeName;
    const int dots = (int)node.select_nodes("dot").size();

    // A place that no written values make, a hair from a step of this note's own, is that step: the file leaves out the
    // rests before the note, and its divisions round them (MuseNote RC532)
    if (const int ticks = node.child("duration").text().as_int(); !isChord && (m_ppq > 0)) {
        const Fraction length = this->LengthOf(node, layer, typeStr, dots, ticks);
        if ((length != Fraction(ticks)) && !IsSumOfValues(m_place / Fraction(m_ppq))) {
            this->SetPlace(OnStepOf(m_place, length, m_ppq));
        }
    }
    const Fraction onset = m_durTotal; // keep note onsets for later

    short int tremSlashNum = -1;

    m_beamId = BeamId::None;
    m_beamWithNoId = NULL;
    const bool readBeamsAndTuplets = ReadMusicXmlBeamsAndTuplets(node, layer, isChord);

    // beam start (a chord's marks, once: BeamMarksOf)
    const pugi::xml_node beamMarks = BeamMarksOf(node);
    bool beamStart = beamMarks.select_node("beam[@number='1'][text()='begin']");
    // tremolos
    pugi::xpath_node tremolo = notations.node().select_node("ornaments/tremolo");

    if (tremolo) {
        if (HasAttributeWithValue(tremolo.node(), "type", "start")) {
            if (!isChord) {
                FTrem *fTrem = new FTrem();
                this->AddLayerElement(layer, fTrem);
                m_elementStackMap.at(layer).push_back(fTrem);
                int beamFloatNum = tremolo.node().text().as_int(); // number of floating beams
                int beamAttachedNum = 0; // number of attached beams
                while (beamStart && beamAttachedNum < 8) { // count number of (attached) beams, max 8
                    std::ostringstream o;
                    o << "beam[@number='" << ++beamAttachedNum + 1 << "'][text()='begin']";
                    beamStart = beamMarks.select_node(o.str().c_str());
                }
                fTrem->SetBeams(beamFloatNum + beamAttachedNum);
                fTrem->SetBeamsFloat(beamFloatNum);
            }
        }
        else if (!HasAttributeWithValue(tremolo.node(), "type", "stop")) {
            // this is default tremolo type in MusicXML
            tremSlashNum = tremolo.node().text().as_int();
            if (!isChord) {
                BTrem *bTrem = new BTrem();
                this->AddLayerElement(layer, bTrem);
                m_elementStackMap.at(layer).push_back(bTrem);
                if (HasAttributeWithValue(tremolo.node(), "type", "unmeasured")) {
                    bTrem->SetForm(tremForm_FORM_unmeas);
                    tremSlashNum = 0;
                }
                else {
                    bTrem->SetForm(tremForm_FORM_meas);
                }
            }
        }
    }

    const std::string noteID = node.attribute("id").as_string();
    int duration = node.child("duration").text().as_int();
    // In chords, make sure a note does not extend first note's duration.
    // See https://github.com/rism-digital/verovio/issues/4225
    // (with a <chord/> on the first note of its layer nothing is before it: the last of nothing was read)
    if (isChord && duration && !m_elementStackMap.at(layer).empty() && m_elementStackMap.at(layer).back()->Is(CHORD)) {
        Chord *chord = vrv_cast<Chord *>(m_elementStackMap.at(layer).back());
        if (chord) duration = std::min(duration, chord->GetDurPpq());
    }
    const int noteStaffNum = node.child("staff").text().as_int();
    // Staff the note is actually on (cross-staff aware), for control events anchored to this note.
    // (Only a staff the score has: a <staff> it does not have leaves the note drawn on its layer's staff. MuseNote
    // RC125)
    const int notationStaffN = ((noteStaffNum > 0) && (noteStaffNum <= measure->GetStaffCount()))
        ? noteStaffNum + staffOffset
        : staff->GetN();
    const pugi::xml_node rest = node.child("rest");
    // A note or a rest that is drawn takes the next place of its voice, the next for the ties before it (a chord
    // takes one; a grace note stands with the note it leads to; a rest not drawn is a gap, as a <forward> is)
    const int onsetTicks = m_durTotal;
    int voicePosition = m_voicePositions[layer->GetN()];
    if (!rest || !HasAttributeWithValue(node, "print-object", "no")) {
        if (!isChord && !node.child("grace")) voicePosition = ++m_voicePositions[layer->GetN()];
        if (rest) m_restPositions[layer->GetN()].insert(voicePosition);
        this->PassTies(layer->GetN(), voicePosition);
    }
    if (m_ppq <= 0 && duration && !typeStr.empty()) {
        // if divisions are missing, or say 0, which are none (MusicXML 4.0; MuseNote RC544), try to calculate
        m_ppq = DivisionsOf((double)duration * pow(2, ConvertTypeToDur(typeStr) - 2) / 4);
    }

    const Fraction length = this->LengthOf(node, layer, typeStr, dots, duration);

    if (rest) {
        const std::string stepStr = rest.child("display-step").text().as_string();
        const std::string octaveStr = rest.child("display-octave").text().as_string();
        if (HasAttributeWithValue(node, "print-object", "no")) {
            // Each branch makes what it places: a Space made first, before the rest's kind was known, was for a
            // typeless one neither placed nor freed (MuseNote RC264). A typeless rest still takes the id that Space
            // took, so every id after it is the one each load gave before (a song's stored annotations key on them)
            if (typeStr.empty()) Object::GenerateHashID();
            if (!typeStr.empty()) {
                Space *space = new Space();
                element = space;
                space->SetDur(ConvertTypeToDur(typeStr));
                space->SetDurPpq(duration);
                if (dots > 0) space->SetDots(dots);
                if (!noteID.empty()) {
                    space->SetID(noteID);
                }
                // set @staff attribute, if existing and different from parent staff number
                if (noteStaffNum > 0 && noteStaffNum + staffOffset != staff->GetN())
                    space->SetStaff(
                        space->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(noteStaffNum + staffOffset)));
                this->AddLayerElement(layer, space, duration, length);
                this->KeepUnbracketedRatio(node, layer, space);
                // A hidden rest is time the page does not show, as a gap is: when what is written for it, in the
                // tuplets open around it, does not play its ticks, it is written again after the import
                if (!node.child("time-modification") && (duration > 0) && (m_ppq > 0)) {
                    const Fraction scale = this->OpenTupletRatio(layer);
                    const Fraction written = WithDots(ConvertTypeToDur(typeStr), dots);
                    if (written != length / Fraction(4 * m_ppq) * scale) {
                        m_inexactGaps.push_back({ { space }, length, m_ppq, scale });
                    }
                }
            }
            else if (!this->TicksFillTheBar(duration)) {
                // A hidden rest with no value that does not fill its bar is a gap of its ticks (an mSpace fills its
                // bar: MuseNote RC56)
                Space *space = new Space();
                element = space;
                space->SetDur(DURATION_4);
                space->SetDurPpq(duration);
                if (!noteID.empty()) space->SetID(noteID);
                if (noteStaffNum > 0 && noteStaffNum + staffOffset != staff->GetN())
                    space->SetStaff(
                        space->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(noteStaffNum + staffOffset)));
                this->AddLayerElement(layer, space, duration);
                m_inexactGaps.push_back({ { space }, duration, m_ppq, this->OpenTupletRatio(layer) });
            }
            else {
                MSpace *mSpace = new MSpace();
                element = mSpace;
                if (!noteID.empty()) {
                    mSpace->SetID(noteID);
                }
                // (the file's count of its layer stays where 6.2.0 left it: MuseNote RC473)
                this->AddLayerElement(layer, mSpace, 0, duration);
            }
        }
        // we assume /note with the duration of an entire bar, or without /type where its ticks fill its bar, to be
        // mRest. (Without a type and shorter than its bar it was one too, and in a bar its meter does not fill the
        // engine plays a whole-bar rest for no time: MuseNote RC56. A rest marked measure="yes" is one only where its
        // ticks fill the bar too; in a pickup it is a rest of its ticks, as one with no type: MuseNote RC196)
        else if ((typeStr.empty() && this->TicksFillTheBar(duration))
            || (rest.attribute("measure").as_bool() && this->TicksFillTheBar(duration))
            || this->FillsItsBarOtherwise(node, layer, typeStr, dots, duration)) {
            if (m_slash) {
                MeterSig tmpMeterSig;
                tmpMeterSig.SetCount({ m_meterCount, m_meterSign });
                const int totalCount = tmpMeterSig.GetTotalCount();
                // (no more than a bar can have: MuseNote RC613)
                for (int i = std::min(totalCount, COUNT_LIMIT); i > 0; --i) {
                    BeatRpt *slash = new BeatRpt;
                    this->AddLayerElement(layer, slash, duration);
                }
                return;
            }
            else {
                MRest *mRest = new MRest();
                element = mRest;
                SetCueAndSize(mRest, cue, isDrawnSmall);
                if (!stepStr.empty()) mRest->SetPloc(ConvertStepToPitchName(stepStr));
                if (const std::optional<int> octave = ToInt(octaveStr)) mRest->SetOloc(*octave);
                if (!noteID.empty()) {
                    mRest->SetID(noteID);
                }
                this->AddLayerElement(layer, mRest, duration);
            }
        }
        else {
            if (isTablature) {
                // rest
                TabGrp *tabGrp = new TabGrp();
                element = tabGrp;
                tabGrp->SetDur(ConvertTypeToDur(typeStr));
                tabGrp->SetDurPpq(duration);
                if (dots > 0) tabGrp->SetDots(dots);
                tabGrp->AddChild(new TabDurSym());
                // modern guitar tablature has CMN rests. Lute tablature use rhythm sign over empty tagGrp
                if (staffDef->GetNotationtype() == NOTATIONTYPE_tab_guitar) {
                    tabGrp->AddChild(new Rest());
                }
                this->AddLayerElement(layer, tabGrp, duration, length);
                this->KeepUnbracketedRatio(node, layer, tabGrp);
            }
            else {
                Rest *rest = new Rest();
                element = rest;
                rest->SetColor(node.attribute("color").as_string());
                rest->SetDur(ConvertTypeToDur(typeStr));
                rest->SetDurPpq(duration);
                if (dots > 0) rest->SetDots(dots);
                // one that says no value has the value its ticks make (MuseNote RC56)
                if (typeStr.empty()) this->WriteItsTicks(rest, layer, duration);
                // the value its ticks play, when the file writes another: the page shows what plays
                data_DURATION played = DURATION_NONE;
                int playedDots = 0;
                if (this->ValueOfItsTicks(node, layer, typeStr, dots, duration, played, playedDots)) {
                    rest->SetDur(played);
                    rest->ResetAugmentDots();
                    if (playedDots > 0) rest->SetDots(playedDots);
                }
                SetCueAndSize(rest, cue, isDrawnSmall);
                if (!stepStr.empty()) rest->SetPloc(ConvertStepToPitchName(stepStr));
                if (const std::optional<int> octave = ToInt(octaveStr)) rest->SetOloc(*octave);
                if (!noteID.empty()) {
                    rest->SetID(noteID);
                }
                // set @staff attribute, if existing and different from parent staff number
                if (noteStaffNum > 0 && noteStaffNum + staffOffset != staff->GetN())
                    rest->SetStaff(
                        rest->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(noteStaffNum + staffOffset)));
                this->AddLayerElement(layer, rest, duration, length);
                this->KeepUnbracketedRatio(node, layer, rest);
                if (grace) m_graceRests.push_back(rest);
            }
        }
    }
    else {
        note = new Note();
        element = note;
        note->SetVisible(ConvertWordToBool(node.attribute("print-object").as_string()));
        note->SetColor(node.attribute("color").as_string());
        if (!noteID.empty()) {
            note->SetID(noteID);
        }
        note->SetScoreTimeOnset(onset); // remember the MIDI onset within that measure
        // set @staff attribute, if existing and different from parent staff number
        if (noteStaffNum > 0 && noteStaffNum + staffOffset != staff->GetN())
            note->SetStaff(
                note->AttStaffIdent::StrToXsdPositiveIntegerList(std::to_string(noteStaffNum + staffOffset)));

        // accidentals
        auto accidentals = node.children("accidental");
        for (auto it = accidentals.end(); it != accidentals.begin();) {
            --it;
            AddAccidental(*it, note);
        }
        auto accidental_marks = node.select_nodes("notations/accidental-mark");
        accidental_marks.sort(true);
        for (pugi::xpath_node accidental : accidental_marks) {
            AddAccidental(accidental.node(), note);
        }

        // stem direction - taken into account below for the chord or the note
        data_STEMDIRECTION stemDir = STEMDIRECTION_NONE;
        const pugi::xml_node stem = node.child("stem");
        const std::string stemText = stem.text().as_string();
        if (stemText == "down") {
            stemDir = STEMDIRECTION_down;
        }
        else if (stemText == "up") {
            stemDir = STEMDIRECTION_up;
        }

        // pitch and octave, optional, not needed for tablature
        pugi::xml_node pitch = node.child("pitch");
        if (pitch && !isTablature) {
            const std::string stepStr = pitch.child("step").text().as_string();
            const int octaveNum = pitch.child("octave").text().as_int();
            if (!stepStr.empty()) note->SetPname(ConvertStepToPitchName(stepStr));
            // (as it sounds: PlaceOctaveLines writes one under an octave line where the page has it)
            note->SetOct(octaveNum);

            // adjust accidental (including glyph) based on carried-over accidentals
            // or update the carried-over accidentals with current accidental value.
            if (note->HasPname()) {
                ListOfObjects accids = note->FindAllDescendantsByType(ACCID);
                // How the file says the note sounds: its <alter> (none is a natural). What is carried over below
                // is only how the importer believes it sounds, from one key and one bar of accidentals held for
                // the whole score: a part after the first is read under the key it began in (its changes of key
                // are not read), a tie does not hold an accidental over the barline, an accidental is carried to
                // every octave and staff, and a sound the file gives with no <accidental> is not known at all.
                const float alter = pitch.child("alter").text().as_float();
                const data_ACCIDENTAL_WRITTEN said = Att::AccidentalGesturalToWritten(ConvertAlterToAccid(alter));
                // Taken only where the accidental made from it plays exactly what the file says: whole
                // semitones the importer has a sign for. A quarter tone or three flats would be played as a
                // natural, further from the file than what is carried (an <alter> with no sign at all gives
                // no accidental here, which plays 0, and is never the file's own 0: that one is a natural)
                const bool saidIsPlayed = (TransPitch::GetChromaticAlteration(ACCIDENTAL_GESTURAL_NONE, said) == alter);
                if (!accids.size()) {
                    try {
                        // (each a copy: what the file says of this note changes nothing of what the bar carries)
                        for (musicxml::Accidental current : m_currentAccids.at(note->GetPname())) {
                            // Where the two would not play the same key, the file is right: the note is given what
                            // a carried accidental of the file's sound gives. A natural is written out too
                            // (accid.ges="n", as a carried natural is): a reader of the MEI that fills in the key for
                            // a note with no accidental, as MuseNote's own does, must find it said
                            if (saidIsPlayed
                                && (TransPitch::GetChromaticAlteration(ACCIDENTAL_GESTURAL_NONE, said)
                                    != TransPitch::GetChromaticAlteration(
                                        Att::AccidentalWrittenToGestural(current.m_accid), ACCIDENTAL_WRITTEN_NONE))) {
                                current = musicxml::Accidental(said, "", "");
                            }
                            Accid *accid = new Accid();
                            note->AddChild(accid);
                            accid->IsAttribute(false);

                            // to make sure the new *gestural* accidental conforms to the carried-over *written*
                            // accidental, we translate the latter to a SMuFL glyph and set the gestural accidental to
                            // the MEI equivalent of the written accidental. The custom tuning will always choose
                            // the SMuFL glyph over the gestural or written accidentals.
                            accid->SetAccidGes(Att::AccidentalWrittenToGestural(current.m_accid));
                            if (!current.m_glyphName.empty()) {
                                accid->SetGlyphName(current.m_glyphName);
                                accid->SetGlyphAuth(current.m_glyphAuth);
                            }
                            else if (current.m_accid != ACCIDENTAL_WRITTEN_NONE) {
                                char32_t glyph = Accid::GetAccidGlyph(current.m_accid);
                                accid->SetGlyphName(CustomTuning::GetGlyphName(glyph, m_doc));
                                accid->SetGlyphAuth("smufl");
                            }
                        }
                    }
                    catch (std::out_of_range &e) {
                        LogWarning("MusicXML import: Unexpected pitch %d", note->GetPname());
                    }
                }
                else {
                    m_currentAccids[note->GetPname()].clear();
                    for (Object *object : accids) {
                        Accid *accid = vrv_cast<Accid *>(object);
                        accid->SetAccidGes(Att::AccidentalWrittenToGestural(accid->GetAccid()));
                        // (its sign is what is written, <alter> what sounds: MusicXML 4.0, <accidental>, <alter>. Where
                        // they would not play the same key the note has <alter>'s sound: a word that is none of
                        // MusicXML's, "double-flat", left it a natural. MuseNote RC547)
                        if (saidIsPlayed
                            && (TransPitch::GetChromaticAlteration(accid->GetAccidGes(), ACCIDENTAL_WRITTEN_NONE)
                                != alter)) {
                            accid->SetAccidGes(ConvertAlterToAccid(alter));
                        }
                        m_currentAccids[note->GetPname()].push_back(
                            musicxml::Accidental(accid->GetAccid(), accid->GetGlyphName(), accid->GetGlyphAuth()));
                    }
                }
            }
        }
        else if (node.child("unpitched").child("display-step")) {
            pugi::xml_node unpitched = node.child("unpitched");
            const std::string stepStr = unpitched.child("display-step").text().as_string();
            const int octaveNum = unpitched.child("display-octave").text().as_int();
            const int loc = note->CalcLoc(ConvertStepToPitchName(stepStr), octaveNum, -2);
            note->SetLoc(loc);
            // MIDI key of the note's instrument, or of the only instrument of the part
            const auto &keys = m_unpitchedKeys[node.parent().parent().attribute("id").as_string()];
            const auto key = keys.find(node.child("instrument").attribute("id").as_string());
            if (key != keys.end()) note->SetPnum(key->second);
        }

        // dynamics (MIDI velocity)
        const float dynamics = node.attribute("dynamics").as_float(-1.0);
        if (dynamics >= 0.0) {
            note->SetVel(ConvertDynamicsToMidiVal(dynamics));
        }

        // notehead
        const pugi::xml_node notehead = node.child("notehead");
        if (notehead) {
            note->SetHeadColor(notehead.attribute("color").as_string());
            note->SetHeadShape(ConvertNotehead(notehead.text().as_string()));
            if (notehead.attribute("parentheses").as_bool()) note->SetHeadMod(NOTEHEADMODIFIER_paren);
            note->SetGlyphName(notehead.attribute("smufl").as_string());
            auto noteHeadFill = notehead.attribute("filled");
            if (noteHeadFill) note->SetHeadFill(noteHeadFill.as_bool() ? FILL_solid : FILL_void);
            if (!std::strncmp(notehead.text().as_string(), "none", 4)) note->SetHeadVisible(BOOLEAN_false);
        }
        if (node.child("notehead-text")) LogWarning("MusicXML import: notehead-text is not supported");

        // look at the next note to see if we are starting or ending a chord
        pugi::xpath_node nextNote = node.select_node("./following-sibling::note");
        if (nextNote.node().child("chord")) nextIsChord = true;
        Chord *chord = NULL;
        TabGrp *tabGrp = NULL;
        if (isTablature) {
            // create the tabGrp if we are starting a new tabGrp
            if (m_elementStackMap.at(layer).empty() || !m_elementStackMap.at(layer).back()->Is(TABGRP)) {
                tabGrp = new TabGrp();
                tabGrp->SetDur(ConvertTypeToDur(typeStr));
                tabGrp->SetDurPpq(duration);
                if (dots > 0) tabGrp->SetDots(dots);
                if (stemText != "none") tabGrp->AddChild(new TabDurSym());
                this->AddLayerElement(layer, tabGrp, duration, length);
                this->KeepUnbracketedRatio(node, layer, tabGrp);
                m_elementStackMap.at(layer).push_back(tabGrp);
                element = tabGrp;
            }
        }
        else if (nextIsChord) {
            // create the chord if we are starting a new chord
            if (m_elementStackMap.at(layer).empty() || !m_elementStackMap.at(layer).back()->Is(CHORD)) {
                chord = new Chord();
                chord->SetDur(ConvertTypeToDur(typeStr));
                chord->SetDurPpq(duration);
                if (dots > 0) chord->SetDots(dots);
                data_DURATION played = DURATION_NONE;
                int playedDots = 0;
                if (this->ValueOfItsTicks(node, layer, typeStr, dots, duration, played, playedDots)) {
                    chord->SetDur(played);
                    chord->ResetAugmentDots();
                    if (playedDots > 0) chord->SetDots(playedDots);
                }
                chord->SetStemDir(stemDir);
                if (!strcmp(notehead.text().as_string(), "cluster")) chord->SetCluster(CLUSTER_white);
                if (stemText == "none") chord->SetStemVisible(BOOLEAN_false);
                if (tremSlashNum > 0) {
                    chord->SetStemMod(chord->AttStems::StrToStemmodifier(std::to_string(tremSlashNum) + "slash"));
                }
                else if (tremSlashNum == 0) {
                    chord->SetStemMod(STEMMODIFIER_z);
                }
                this->AddLayerElement(layer, chord, duration, length);
                this->KeepUnbracketedRatio(node, layer, chord);
                m_elementStackMap.at(layer).push_back(chord);
                element = chord;
                if (grace) SetGraceAndStroke(chord, grace);
            }
        }
        // If the current note is part of a chord.
        if (!isTablature && (nextIsChord || node.child("chord"))) {
            if (chord == NULL && m_elementStackMap.at(layer).size() > 0
                && m_elementStackMap.at(layer).back()->Is(CHORD)) {
                chord = vrv_cast<Chord *>(m_elementStackMap.at(layer).back());
            }
            if (!chord) {
                LogError("MusicXML import: Chord starting point has not been found");
                // (the note is no one's: it was lost to memory. MuseNote RC155, upstream f1998d2b0)
                delete note;
                return;
            }
            // Mark a chord as cue=true if and only if all its child notes are cue, and as small if all are drawn small.
            // (This causes it to have a smaller stem).
            SetCueAndSize(chord, m_isChordCue, m_isChordSmall);
            grace = pugi::xml_node();
        }

        // single grace note
        if (grace) SetGraceAndStroke(note, grace);
        SetCueAndSize(note, cue, isDrawnSmall);

        // set attributes to the note if we are not in a chord
        if (!isTablature && (m_elementStackMap.at(layer).empty() || !m_elementStackMap.at(layer).back()->Is(CHORD))) {
            if (!typeStr.empty()) note->SetDur(ConvertTypeToDur(typeStr));
            note->SetDurPpq(duration);
            if (dots > 0) note->SetDots(dots);
            data_DURATION played = DURATION_NONE;
            int playedDots = 0;
            if (this->ValueOfItsTicks(node, layer, typeStr, dots, duration, played, playedDots)) {
                note->SetDur(played);
                note->ResetAugmentDots();
                if (playedDots > 0) note->SetDots(playedDots);
            }
            note->SetStemDir(stemDir);
            if (node.attribute("default-y") && stem.attribute("default-y")) {
                float stemLen
                    = abs(node.attribute("default-y").as_float() - stem.attribute("default-y").as_float()) / 5;
                note->SetStemLen(stemLen);
            }
            if (stemText == "none") note->SetStemVisible(BOOLEAN_false);
            if (tremSlashNum > 0) {
                note->SetStemMod(chord->AttStems::StrToStemmodifier(std::to_string(tremSlashNum) + "slash"));
            }
            else if (tremSlashNum == 0) {
                note->SetStemMod(STEMMODIFIER_z);
            }
        }

        // beamspan
        if ((m_beamId == BeamId::AfterNote) && readBeamsAndTuplets) {
            // the id its <beamSpan> took (BeamIdTaken)
            if (m_beamWithNoId) {
                m_beamWithNoId->ResetID();
            }
            else {
                Object::GenerateHashID();
            }
            m_beamWithNoId = NULL;
        }
        if (!readBeamsAndTuplets) {
            BeamSpan *meiBeamSpan
                = (m_beamId == BeamId::AfterNote) ? new BeamSpan() : NewBesideSequence<BeamSpan>(element, "beam");
            meiBeamSpan->SetStartid("#" + element->GetID());
            m_controlElements.push_back({ measure, meiBeamSpan });
            m_beamspanStack.push_back({ meiBeamSpan, m_beamEnd });
        }

        // verse / syl
        // In MusicXML, the last note of an extender is marked with <extend type="stop"/>. In MEI, an extender is ended
        // by the presence of a syllable on the next note.
        std::set<int> extenderStops;
        if (!isChord && (element->Is(CHORD) || element->Is(NOTE))) {
            const auto pending = m_pendingExtenderStops.find({ staff->GetN(), layer->GetN() });
            if (pending != m_pendingExtenderStops.end()) {
                extenderStops = pending->second;
                m_pendingExtenderStops.erase(pending);
            }
        }

        for (pugi::xml_node lyric : node.children("lyric")) {
            pugi::xml_node extendStop;
            bool hasStartingExtend = false;
            for (pugi::xml_node extend : lyric.children("extend")) {
                if (HasAttributeWithValue(extend, "type", "stop")) {
                    extendStop = extend;
                }
                else {
                    hasStartingExtend = true;
                }
            }
            if (!lyric.child("text") && !extendStop) continue; // Dorico exports non-valid MusicXML
            // The number is an NMTOKEN: a token that is not an integer (Sibelius writes "part1verse2") gets the next
            // free number in its part, so that distinct lines stay distinct
            const std::string number = lyric.attribute("number").as_string();
            const bool isInteger = std::all_of(number.begin(), number.end(), ::isdigit);
            if (!isInteger) m_lyricNumbers.try_emplace(number, static_cast<int>(m_lyricNumbers.size()) + 1);
            const int lyricNumber
                = std::max(1, isInteger ? lyric.attribute("number").as_int() : m_lyricNumbers.at(number));
            if (extendStop) m_pendingExtenderStops[{ staff->GetN(), layer->GetN() }].insert(lyricNumber);
            if (!lyric.child("text")) continue;
            Verse *verse = new Verse();
            verse->SetColor(lyric.attribute("color").as_string());
            // The lyric's side of the staff (upstream e5f1b2456; MuseNote RC206: a lyric marked above was drawn below)
            if (lyric.attribute("placement")) {
                verse->SetPlace(verse->AttPlacementRelStaff::StrToStaffrel(lyric.attribute("placement").as_string()));
            }
            verse->SetLabel(lyric.attribute("name").as_string());
            verse->SetN(lyricNumber);
            std::string syllabic = "single";
            for (pugi::xml_node childNode : lyric.children()) {
                if (!strcmp(childNode.name(), "syllabic")) syllabic = GetContent(childNode);
                if (!strcmp(childNode.name(), "text") && !HasAttributeWithValue(lyric, "print-object", "no")) {
                    // const std::string textColor = textNode.attribute("color").as_string();
                    const std::string textStyle = childNode.attribute("font-style").as_string();
                    const std::string textWeight = childNode.attribute("font-weight").as_string();
                    const short int lineThrough = childNode.attribute("line-through").as_int();
                    const std::string lang = childNode.attribute("xml:lang").as_string();
                    std::string textStr = childNode.text().as_string();

                    // convert verse numbers to labels
                    static const std::regex labelSearch("^([^[:alpha:]]*\\d[^[:alpha:]]*)$");
                    std::smatch labelSearchMatches;
                    static const std::regex labelPrefixSearch("^([^[:alpha:]]*\\d[^[:alpha:]]*)[\\s\\u00A0]+");
                    std::smatch labelPrefixSearchMatches;
                    if (!textStr.empty() && std::regex_search(textStr, labelSearchMatches, labelSearch)
                        && labelSearchMatches.ready() && childNode.next_sibling("elision")) {
                        // entire textStr is a label (MusicXML from Finale)

                        Label *label = new Label();

                        Text *text = new Text();
                        text->SetText(UTF8to32(labelSearchMatches[0]));
                        label->AddChild(text);
                        verse->AddChild(label);

                        continue;
                    }
                    else if (!textStr.empty() && std::regex_search(textStr, labelPrefixSearchMatches, labelPrefixSearch)
                        && labelPrefixSearchMatches.ready()) {
                        // first part of textStr is a label (MusicXML from Sibelius, MuseScore)

                        Label *label = new Label();

                        Text *text = new Text();
                        text->SetText(UTF8to32(labelPrefixSearchMatches[0].str().erase(
                            labelPrefixSearchMatches[0].str().find_last_not_of(" \f\n\r\t\v\u00A0") + 1)));
                        label->AddChild(text);
                        verse->AddChild(label);

                        textStr = textStr.erase(0, labelPrefixSearchMatches[0].length());
                    }

                    Syl *syl = new Syl();
                    syl->SetLang(lang.c_str());
                    if (syllabic == "single") {
                        syl->SetWordpos(sylLog_WORDPOS_s);
                        syl->SetCon(sylLog_CON_s);
                    }
                    else if (syllabic == "begin") {
                        syl->SetWordpos(sylLog_WORDPOS_i);
                        syl->SetCon(sylLog_CON_d);
                    }
                    else if (syllabic == "middle") {
                        syl->SetWordpos(sylLog_WORDPOS_m);
                        syl->SetCon(sylLog_CON_d);
                    }
                    else if (syllabic == "end") {
                        syl->SetWordpos(sylLog_WORDPOS_t);
                        syl->SetCon(sylLog_CON_s);
                    }

                    // override @con if we have elisions or extensions
                    if (pugi::xml_node elision = childNode.next_sibling("elision")) {
                        syl->SetCon(ConvertElisionToCon(elision));
                    }
                    else if (hasStartingExtend) {
                        syl->SetCon(sylLog_CON_u);
                    }

                    if (!textStyle.empty()) syl->SetFontstyle(syl->AttTypography::StrToFontstyle(textStyle.c_str()));
                    if (!textWeight.empty())
                        syl->SetFontweight(syl->AttTypography::StrToFontweight(textWeight.c_str()));

                    Text *text = new Text();
                    text->SetText(UTF8to32(textStr));
                    if (lineThrough) {
                        Rend *rend = new Rend();
                        rend->AddChild(text);
                        rend->SetRend(TEXTRENDITION_line_through);
                        syl->AddChild(rend);
                    }
                    else {
                        syl->AddChild(text);
                    }
                    verse->AddChild(syl);
                }
            }
            if (extenderStops.erase(lyricNumber) && !verse->GetFirst(SYL)) {
                verse->AddChild(new Syl());
            }
            // TODO Tablature: <tabGrp> does not support child <verse>
            if (element->Is(CHORD) || element->Is(NOTE)) {
                element->AddChild(verse);
            }
            else {
                // this should not happen
                delete verse;
            }
        }

        // End extenders by adding a verse with empty syl
        for (int lyricNumber : extenderStops) {
            // TODO Tablature: <tabGrp> does not support child <verse>
            if (element->Is(TABGRP)) continue;
            Verse *verse = new Verse();
            verse->SetN(lyricNumber);
            verse->AddChild(new Syl());
            element->AddChild(verse);
        }

        // slurs
        pugi::xpath_node_set slurs = node.select_nodes("notations/slur");
        for (pugi::xpath_node_set::const_iterator it = slurs.begin(); it != slurs.end(); ++it) {
            pugi::xml_node slur = it->node();
            short int slurNumber = slur.attribute("number").as_int();
            slurNumber = (slurNumber < 1) ? 1 : slurNumber;
            const curvature_CURVEDIR dir = InferCurvedir(slur);
            if (HasAttributeWithValue(slur, "type", "stop")) {
                this->CloseSlur(measure, slurNumber, note, dir);
            }
            else if (HasAttributeWithValue(slur, "type", "start")) {
                Slur *meiSlur = new Slur();
                // color
                meiSlur->SetColor(slur.attribute("color").as_string());
                // lineform
                meiSlur->SetLform(meiSlur->AttLineRendBase::StrToLineform(slur.attribute("line-type").as_string()));
                if (slur.attribute("id")) meiSlur->SetID(slur.attribute("id").as_string());
                meiSlur->SetStartid("#" + note->GetID());
                // add it to the stack
                m_controlElements.push_back({ measure, meiSlur });
                this->OpenSlur(measure, slurNumber, meiSlur, dir);
            }
        }

        // ties
        this->ReadMusicXmlTies(node, layer, note, measure, measureNum, voicePosition, onsetTicks,
            NearestTick(m_place + length) - onsetTicks);
        this->OfferToTies(note, layer->GetN(), measure, onsetTicks);

        // articulation
        std::list<Artic *> artics;
        for (pugi::xml_node articulations : notations.node().children("articulations")) {
            // TODO Tablature: <tabGrp> does not support child <artic>
            if (element->Is(TABGRP)) continue;
            for (pugi::xml_node articulation : articulations.children()) {
                Artic *artic = new Artic();
                data_ARTICULATION articVal = ConvertArticulations(articulation.name());
                if (!std::strcmp(articulation.name(), "detached-legato")) {
                    // we need to split up this one
                    artic->SetArtic({ articVal });
                    artic->SetColor(articulation.attribute("color").as_string());
                    artic->SetPlace(
                        artic->AttPlacementRelEvent::StrToStaffrel(articulation.attribute("placement").as_string()));
                    artics.push_back(artic);
                    artic = new Artic();
                    articVal = ARTICULATION_ten;
                }
                if (articVal == ARTICULATION_NONE) {
                    delete artic;
                    continue;
                }
                artic->SetArtic({ articVal });
                artic->SetColor(articulation.attribute("color").as_string());
                artic->SetPlace(
                    artic->AttPlacementRelEvent::StrToStaffrel(articulation.attribute("placement").as_string()));
                // Always put stacc at the front of the list
                (artic->GetArticFirst() == ARTICULATION_stacc) ? artics.push_front(artic) : artics.push_back(artic);
            }
        }
        for (Artic *artic : artics) element->AddChild(artic);
        // Not strictly necessary
        artics.clear();

        // technical
        for (pugi::xml_node technical : notations.node().children("technical")) {
            for (pugi::xml_node technicalChild : technical.children()) {
                const std::string technicalChildName = technicalChild.name();

                // fingering
                if (technicalChildName == "fingering") {
                    const std::string fingText = technicalChild.text().as_string();
                    Fing *fing = new Fing();
                    Text *text = new Text();
                    text->SetText(UTF8to32(fingText));
                    m_controlElements.push_back({ measure, fing });
                    const std::string startID = note ? ("#" + note->GetID()) : m_ID;
                    fing->SetStartid(startID);
                    fing->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
                    fing->SetPlace(
                        fing->AttPlacementRelStaff::StrToStaffrel(technicalChild.attribute("placement").as_string()));
                    fing->AddChild(text);
                }
                else if (technicalChildName == "thumb-position") {
                    continue;
                }
                else if (technicalChildName == "string") {
                    continue; // handled with fret
                }
                else if (technicalChildName == "fret") {
                    // set @tab.string and @tab.fret, on whatever staff it stands
                    const int fret = technicalChild.text().as_int();
                    const int course = technical.child("string").text().as_int();
                    note->SetTabFret(fret);
                    note->SetTabCourse(course);

                    // Do we have the pitch for this note, if so do we have the tuning for this course?
                    pugi::xml_node pitch = node.child("pitch");
                    if (tuning && pitch) {
                        AttNNumberLikeComparison cnc(COURSE, std::to_string(course));
                        Course *courseTuning = vrv_cast<Course *>(tuning->FindDescendantByComparison(&cnc));

                        if (!courseTuning) {
                            // we have the note's pitch, but not the course's tuning, set it

                            const int midi = PitchToMidi(pitch.child("step").text().as_string(),
                                pitch.child("alter").text().as_int(),
                                pitch.child("octave").text().as_int()); // note's midi note number

                            // course's pitch
                            std::string stepStr;
                            int alterNum = 0;
                            int octaveNum = 0;
                            this->MidiToPitch(midi - fret, stepStr, alterNum, octaveNum);

                            courseTuning = new Course();
                            tuning->AddChild(courseTuning);

                            courseTuning->SetN(std::to_string(course));
                            courseTuning->SetPname(ConvertStepToPitchName(stepStr));
                            courseTuning->SetOct(octaveNum);

                            if (alterNum != 0) {
                                static_assert(
                                    static_cast<int>(ACCIDENTAL_WRITTEN_f) == static_cast<int>(ACCIDENTAL_GESTURAL_f));
                                static_assert(
                                    static_cast<int>(ACCIDENTAL_WRITTEN_s) == static_cast<int>(ACCIDENTAL_GESTURAL_s));
                                courseTuning->SetAccid(
                                    static_cast<data_ACCIDENTAL_WRITTEN>(ConvertAlterToAccid(alterNum)));
                            }
                        }
                    }
                }
                else {
                    // A tab group holds no articulation: a technical mark on a tab note is left out, as an
                    // articulation is (20c1936cc). (It was refused with an error, and lost to memory: MuseNote RC149)
                    if (element->Is(TABGRP)) continue;
                    pugi::xml_node articulation = technicalChild;
                    Artic *artic = new Artic();
                    data_ARTICULATION articVal = ConvertArticulations(articulation.name());
                    if (articVal != ARTICULATION_NONE) artic->SetArtic({ articVal });
                    artic->SetColor(articulation.attribute("color").as_string());
                    artic->SetGlyphName(articulation.attribute("smufl").as_string());
                    artic->SetPlace(
                        artic->AttPlacementRelEvent::StrToStaffrel(articulation.attribute("placement").as_string()));
                    artic->SetType("technical");
                    element->AddChild(artic);
                }
            }
        }

        // add the note to the layer or to the current container
        this->AddLayerElement(layer, note, duration, length);
        // a note of a chord is timed by its chord, kept when it was made, a tablature's by its group (MuseNote RC597)
        if (!note->GetFirstAncestor(CHORD) && !note->GetFirstAncestor(TABGRP)) {
            this->KeepUnbracketedRatio(node, layer, note);
        }

        // if we are ending a chord or tabGrp remove it from the stack
        if (!nextIsChord) {
            const ClassId classId = isTablature ? TABGRP : CHORD;
            if (!m_elementStackMap.at(layer).empty() && m_elementStackMap.at(layer).back()->Is(classId)) {
                this->SetChordStaff(layer);

                this->RemoveLastFromStack(classId, layer);
            }
        }
    }

    m_ID = "#" + element->GetID();
    m_notesInPart.push_back({ (note && note->HasOct()) ? note : NULL, element->GetID(), notationStaffN, staff->GetN(),
        measure, this->PlaceInPart(measure) });

    // breath marks
    pugi::xpath_node xmlBreath = notations.node().select_node("articulations/breath-mark");
    if (xmlBreath) {
        Breath *breath = new Breath();
        m_controlElements.push_back({ measure, breath });
        breath->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        breath->SetPlace(
            breath->AttPlacementRelStaff::StrToStaffrel(xmlBreath.node().attribute("placement").as_string()));
        breath->SetColor(xmlBreath.node().attribute("color").as_string());
        breath->SetTstamp((double)(m_durTotal + duration) * (double)m_meterUnit / (double)(4 * m_ppq) + 0.9);
    }

    // caesura
    pugi::xpath_node xmlCaesura = notations.node().select_node("articulations/caesura");
    if (xmlCaesura) {
        Caesura *caesura = new Caesura();
        m_controlElements.push_back({ measure, caesura });
        caesura->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        caesura->SetPlace(
            caesura->AttPlacementRelStaff::StrToStaffrel(xmlCaesura.node().attribute("placement").as_string()));
        caesura->SetColor(xmlCaesura.node().attribute("color").as_string());
        caesura->SetTstamp((double)(m_durTotal + duration) * (double)m_meterUnit / (double)(4 * m_ppq) + 0.9);
    }

    // the bar's last onset: where its last note or rest that takes time starts, in any of its voices (a grace note
    // takes none, and a rest not drawn is a gap, as a <forward> is), for its jump instructions after it
    // (AlignJumpWordsAtBarEnd: MuseNote W379)
    if ((duration > 0) && (!rest || !HasAttributeWithValue(node, "print-object", "no"))) {
        m_lastOnsetOfBar = std::max(m_lastOnsetOfBar, m_durTotal);
    }

    // add duration to measure time
    if (!nextIsChord) {
        m_places.emplace(m_count, m_place);
        m_count = NearestTick(Fraction(m_count) + duration);
        this->SetPlace(m_place + length);
        m_places.emplace(m_count, m_place);
    }

    // dynamics
    pugi::xml_node xmlDynam = notations.node().child("dynamics");
    if (xmlDynam) {
        Dynam *dynam = new Dynam();
        m_controlElements.push_back({ measure, dynam });
        dynam->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        dynam->SetStartid(m_ID);
        m_noteDynamBeats[dynam] = (double)onsetTicks * (double)m_meterUnit / (double)(4 * m_ppq) + 1.0;
        if (xmlDynam.attribute("id")) dynam->SetID(xmlDynam.attribute("id").as_string());
        // place
        dynam->SetPlace(dynam->AttPlacementRelStaff::StrToStaffrel(xmlDynam.attribute("placement").as_string()));
        int defaultY = xmlDynam.attribute("default-y").as_int();
        defaultY = (defaultY * 10) + xmlDynam.attribute("relative-y").as_int();
        defaultY = (defaultY < 0) ? std::abs(defaultY) : defaultY + 2000;
        dynam->SetVgrp(defaultY);
        std::string dynamStr;
        for (pugi::xml_node xmlDynamPart : xmlDynam.children()) {
            if (std::string(xmlDynamPart.name()) == "other-dynamics") {
                dynamStr += xmlDynamPart.text().as_string();
            }
            else {
                dynamStr += xmlDynamPart.name();
            }
            if (xmlDynamPart != xmlDynam.last_child()) dynamStr += " ";
        }
        Text *text = new Text();
        text->SetText(UTF8to32(dynamStr));
        dynam->AddChild(text);
    }

    // fermatas
    pugi::xml_node xmlFermata = notations.node().child("fermata");
    if (xmlFermata) {
        Fermata *fermata = new Fermata();
        m_controlElements.push_back({ measure, fermata });
        fermata->SetStartid(m_ID);
        fermata->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        if (xmlFermata.attribute("id")) fermata->SetID(xmlFermata.attribute("id").as_string());
        this->ShapeFermata(fermata, xmlFermata);
    }

    // glissando and slide
    pugi::xpath_node_set glissandi = notations.node().select_nodes("glissando|slide");
    for (pugi::xpath_node_set::const_iterator it = glissandi.begin(); it != glissandi.end(); ++it) {
        // (the note it is written on. It was the first child of a chord, for every note of it: its <verse> where the
        // chord has words. MuseNote RC546)
        const std::string noteID = note ? ("#" + note->GetID()) : m_ID;
        pugi::xml_node xmlGlissando = it->node();
        if (HasAttributeWithValue(xmlGlissando, "type", "start")) {
            Gliss *gliss = new Gliss();
            m_controlElements.push_back({ measure, gliss });
            gliss->SetColor(xmlGlissando.attribute("color").as_string());
            gliss->SetLform(gliss->AttLineRendBase::StrToLineform(xmlGlissando.attribute("line-type").as_string()));
            gliss->SetN(xmlGlissando.attribute("number").as_string());
            gliss->SetStartid(noteID);
            gliss->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
            gliss->SetType(xmlGlissando.name());
            if (xmlGlissando.attribute("id")) gliss->SetID(xmlGlissando.attribute("id").as_string());
            m_glissStack.push_back(gliss);
        }
        else if (!m_glissStack.empty()) {
            short int extNumber = xmlGlissando.attribute("number").as_int();
            std::vector<Gliss *>::iterator iter = m_glissStack.begin();
            while (iter != m_glissStack.end()) {
                if ((ToInt((*iter)->GetN()).value_or(0) == extNumber) && ((*iter)->GetType() == xmlGlissando.name())) {
                    (*iter)->SetEndid(noteID);
                    iter = m_glissStack.erase(iter);
                }
                else {
                    ++iter;
                }
            }
        }
    }

    // mordents
    pugi::xpath_node xmlMordent = notations.node().select_node("ornaments/*[contains(name(), 'mordent')]");
    if (xmlMordent) {
        Mordent *mordent = new Mordent();
        m_controlElements.push_back({ measure, mordent });
        mordent->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        mordent->SetStartid(m_ID);
        // color
        mordent->SetColor(xmlMordent.node().attribute("color").as_string());
        // long
        mordent->SetLong(ConvertWordToBool(xmlMordent.node().attribute("long").as_string()));
        // place
        mordent->SetPlace(
            mordent->AttPlacementRelStaff::StrToStaffrel(xmlMordent.node().attribute("placement").as_string()));
        // form
        mordent->SetForm(mordentLog_FORM_lower);
        if (!std::strncmp(xmlMordent.node().name(), "inverted", 7)) {
            mordent->SetForm(mordentLog_FORM_upper);
        }
        for (pugi::xml_node xmlAccidMark : notations.node().children("accidental-mark")) {
            const data_ACCIDENTAL_WRITTEN accid = ConvertAccidentalToAccid(xmlAccidMark.text().as_string());
            if (HasAttributeWithValue(xmlAccidMark, "placement", "above")) {
                mordent->SetAccidupper(accid);
            }
            else if (HasAttributeWithValue(xmlAccidMark, "placement", "below")) {
                mordent->SetAccidlower(accid);
            }
            else {
                if (mordent->GetForm() == mordentLog_FORM_upper) mordent->SetAccidupper(accid);
                if (mordent->GetForm() == mordentLog_FORM_lower) mordent->SetAccidlower(accid);
            }
        }
        if (BOOLEAN_true == mordent->GetLong()) {
            int mordentFlags = (mordentLog_FORM_upper == mordent->GetForm()) ? FORM_Inverted : FORM_Normal;
            if (xmlMordent.node().attribute("approach")) {
                mordentFlags |= (std::string(xmlMordent.node().attribute("approach").as_string()) == "above")
                    ? APPR_Above
                    : APPR_Below;
            }
            if (xmlMordent.node().attribute("departure")) {
                mordentFlags |= (std::string(xmlMordent.node().attribute("departure").as_string()) == "above")
                    ? DEP_Above
                    : DEP_Below;
            }
            const std::string smuflCode = GetOrnamentGlyphNumber(mordentFlags);
            if (!smuflCode.empty()) {
                AttModule::SetExternalsymbols(mordent, "glyph.num", smuflCode);
                AttModule::SetExternalsymbols(mordent, "glyph.auth", "smufl");
            }
        }
    }

    // schleifer/haydn (counts as mordent with different glyph)
    pugi::xpath_node xmlExtOrnament
        = notations.node().select_node("ornaments/*[contains(name(), 'schleifer') or contains(name(), 'haydn')]");
    if (xmlExtOrnament) {
        Mordent *mordent = new Mordent();
        m_controlElements.push_back({ measure, mordent });
        mordent->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        mordent->SetStartid(m_ID);
        // color
        mordent->SetColor(xmlExtOrnament.node().attribute("color").as_string());
        // place
        mordent->SetPlace(
            mordent->AttPlacementRelStaff::StrToStaffrel(xmlExtOrnament.node().attribute("placement").as_string()));
        const bool isHaydn = std::string(xmlExtOrnament.node().name()) == "haydn";
        AttModule::SetExternalsymbols(mordent, "glyph.num", isHaydn ? "U+E56F" : "U+E587");
        AttModule::SetExternalsymbols(mordent, "glyph.auth", "smufl");
    }

    // trill
    pugi::xpath_node xmlTrill = notations.node().select_node("ornaments/trill-mark");
    pugi::xpath_node xmlTrillLine = notations.node().select_node("ornaments/wavy-line[@type='start']");
    if (xmlTrill || xmlTrillLine) {
        Trill *trill = new Trill();
        m_controlElements.push_back({ measure, trill });
        trill->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        trill->SetStartid(m_ID);
        // color
        trill->SetColor(xmlTrill.node().attribute("color").as_string());
        // place
        trill->SetPlace(trill->AttPlacementRelStaff::StrToStaffrel(xmlTrill.node().attribute("placement").as_string()));
        if (xmlTrillLine) {
            trill->SetExtender(BOOLEAN_true);
            trill->SetN(xmlTrillLine.node().attribute("number").as_string());
            if (!xmlTrill) {
                trill->SetLstartsym(LINESTARTENDSYMBOL_none);
                trill->SetColor(xmlTrillLine.node().attribute("color").as_string());
                trill->SetPlace(
                    trill->AttPlacementRelStaff::StrToStaffrel(xmlTrillLine.node().attribute("placement").as_string()));
            }
            musicxml::OpenSpanner openTrill(1, m_measureCounts.at(measure));
            m_trillStack.push_back({ trill, openTrill });
        }
        for (pugi::xml_node xmlAccidMark = xmlTrill.node().next_sibling("accidental-mark"); xmlAccidMark;
            xmlAccidMark = xmlAccidMark.next_sibling("accidental-mark")) {
            if (HasAttributeWithValue(xmlAccidMark, "placement", "below")) {
                trill->SetAccidlower(ConvertAccidentalToAccid(xmlAccidMark.text().as_string()));
            }
            else {
                trill->SetAccidupper(ConvertAccidentalToAccid(xmlAccidMark.text().as_string()));
            }
        }
    }
    if (!m_trillStack.empty() && notations.node().select_node("ornaments/wavy-line[@type='stop']")) {
        short int extNumber
            = notations.node().select_node("ornaments/wavy-line[@type='stop']").node().attribute("number").as_int();
        std::vector<std::pair<Trill *, musicxml::OpenSpanner>>::iterator iter = m_trillStack.begin();
        while (iter != m_trillStack.end()) {
            const int measureDifference = this->MeasuresSince(iter->second.m_lastMeasureCount, measure);
            if (ToInt(iter->first->GetN()).value_or(0) == extNumber) {
                (iter->first)
                    ->SetTstamp2(std::pair<int, double>(
                        measureDifference, (double)(m_durTotal) * (double)m_meterUnit / (double)(4 * m_ppq) + 1));
                iter = m_trillStack.erase(iter);
            }
            else {
                ++iter;
            }
        }
    }

    // turns
    pugi::xpath_node xmlTurn = notations.node().select_node("ornaments/*[contains(name(), 'turn')]");
    if (xmlTurn) {
        Turn *turn = new Turn();
        m_controlElements.push_back({ measure, turn });
        turn->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(notationStaffN)));
        turn->SetStartid(m_ID);
        turn->SetColor(xmlTurn.node().attribute("color").as_string());
        turn->SetPlace(turn->AttPlacementRelStaff::StrToStaffrel(xmlTurn.node().attribute("placement").as_string()));
        turn->SetForm(turnLog_FORM_upper);
        for (pugi::xml_node xmlAccidMark = xmlTurn.node().next_sibling("accidental-mark"); xmlAccidMark;
            xmlAccidMark = xmlAccidMark.next_sibling("accidental-mark")) {
            if (HasAttributeWithValue(xmlAccidMark, "placement", "above")) {
                turn->SetAccidupper(ConvertAccidentalToAccid(xmlAccidMark.text().as_string()));
            }
            else if (HasAttributeWithValue(xmlAccidMark, "placement", "below")) {
                turn->SetAccidlower(ConvertAccidentalToAccid(xmlAccidMark.text().as_string()));
            }
            else {
                LogWarning("MusicXML import: Cannot add an accidental to a turn without placement");
            }
        }
        if (xmlTurn.node().attribute("slash").as_bool()) {
            AttModule::SetExternalsymbols(turn, "glyph.auth", "smufl");
            AttModule::SetExternalsymbols(turn, "glyph.num", "U+E569");
        }
        if (!std::strncmp(xmlTurn.node().name(), "inverted", 8)) {
            turn->SetForm(turnLog_FORM_lower);
            if (std::string(xmlTurn.node().name()).find("vertical") != std::string::npos) {
                turn->SetType("vertical");
                AttModule::SetExternalsymbols(turn, "glyph.auth", "smufl");
                AttModule::SetExternalsymbols(turn, "glyph.num", "U+E56B");
            }
        }
        if (!std::strncmp(xmlTurn.node().name(), "delayed", 7)) {
            turn->SetDelayed(BOOLEAN_true);
        }
        if (!std::strncmp(xmlTurn.node().name(), "vertical", 8)) {
            turn->SetType("vertical");
            AttModule::SetExternalsymbols(turn, "glyph.auth", "smufl");
            AttModule::SetExternalsymbols(turn, "glyph.num", "U+E56A");
        }
    }

    // arpeggio
    pugi::xpath_node xmlArpeggiate = notations.node().select_node("*[contains(name(), 'arpeggiate')]");
    if (xmlArpeggiate) {
        std::string elementID = (isTablature) ? note->GetID() : element->GetID();
        short int arpegN = xmlArpeggiate.node().attribute("number").as_int();
        arpegN = (arpegN < 1) ? 1 : arpegN;
        const std::string direction = xmlArpeggiate.node().attribute("direction").as_string();
        bool added = false;
        if (!m_ArpeggioStack.empty()) { // check existing arpeggios
            for (const auto &iter : m_ArpeggioStack) {
                if (iter.second.m_arpegN == arpegN && onset == iter.second.m_timeStamp) {
                    // don't add other chord notes, because the chord is already referenced.
                    if (isTablature || !isChord) iter.first->GetPlistInterface()->AddRef("#" + elementID);
                    added = true; // so that no new Arpeg gets created below
                    break;
                }
            }
        }
        if (!added) {
            Arpeg *arpeggio = new Arpeg();
            arpeggio->GetPlistInterface()->AddRef("#" + elementID);
            // color
            arpeggio->SetColor(xmlArpeggiate.node().attribute("color").as_string());
            // direction (up/down) and in MEI arrow
            if (!direction.empty()) {
                arpeggio->SetArrow(BOOLEAN_true);
                if (direction == "up") {
                    arpeggio->SetOrder(arpegLog_ORDER_up);
                }
                else if (direction == "down") {
                    arpeggio->SetOrder(arpegLog_ORDER_down);
                }
                else {
                    arpeggio->SetOrder(arpegLog_ORDER_NONE);
                }
            }
            if (!std::strncmp(xmlArpeggiate.node().name(), "non", 3)) {
                arpeggio->SetOrder(arpegLog_ORDER_nonarp);
            }
            m_ArpeggioStack.push_back({ arpeggio, musicxml::OpenArpeggio(arpegN, onset) });
            m_controlElements.push_back({ measure, arpeggio });
        }
    }

    // tremolo end
    if (tremolo) {
        if (HasAttributeWithValue(tremolo.node(), "type", "stop")) {
            this->RemoveLastFromStack(FTREM, layer);
        }
        else if (!HasAttributeWithValue(tremolo.node(), "type", "start") && !isChord) {
            this->RemoveLastFromStack(BTREM, layer);
        }
    }

    // a secondary beam ends and the first goes on
    if ((BeamMarkOf(node) == "continue") && beamMarks.select_node("beam[text()='end']")) {
        int breakSec = (int)beamMarks.select_nodes("beam[text()='continue']").size();
        if (element->Is(NOTE)) {
            Note *note = vrv_cast<Note *>(element);
            note->SetBreaksec(breakSec);
        }
        else if (element->Is(CHORD)) {
            Chord *chord = vrv_cast<Chord *>(element);
            chord->SetBreaksec(breakSec);
        }
        else if (element->Is(TABGRP)) {
            TabGrp *tabGrp = vrv_cast<TabGrp *>(element);
            tabGrp->SetBreaksec(breakSec);
        }
        if (element->Is(REST)) {
            Rest *rest = vrv_cast<Rest *>(element);
            rest->SetBreaksec(breakSec);
        }
    }
    // beam end
    this->CloseBeams(node, layer, element);

    // tuplet ends, after the note's own beam end: what a tuplet closes is only what goes on past it. Each stop closes
    // its level, the inner ones first; one a chord's earlier note gave is not given again
    if (!isChord) m_chordTupletStops.clear();
    std::vector<std::pair<int, std::string>> tupletStops; // the depth of the level each stop names, its number
    for (const pugi::xpath_node &stop : node.select_nodes("notations/tuplet[@type='stop']")) {
        const std::string number = TupletNumberOf(stop.node());
        if (!m_chordTupletStops.insert(number).second) continue;
        tupletStops.push_back({ this->DepthOfTuplet(layer, number), number });
    }
    std::stable_sort(tupletStops.begin(), tupletStops.end(),
        [](const auto &a, const auto &b) { return a.first > b.first; });
    for (const auto &stop : tupletStops) this->CloseTuplet(layer, measureNum, stop.second);

    // add StartIDs to dir, dynam, and pedal
    if (!m_dirStack.empty()) {
        for (Dir *dir : m_dirStack) {
            if (!dir->HasStaff()) {
                dir->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
            }
        }
        m_dirStack.clear();
    }
    if (!m_dynamStack.empty()) {
        for (Dynam *dynam : m_dynamStack) {
            if (!dynam->HasStaff()) {
                dynam->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
            }
        }
        m_dynamStack.clear();
    }
    if (!m_harmStack.empty()) {
        for (Harm *harm : m_harmStack) {
            harm->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
        }
        m_harmStack.clear();
    }
    if (!m_pedalStack.empty()) {
        for (Pedal *ped : m_pedalStack) {
            if (!ped->HasStaff()) {
                ped->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
            }
        }
        m_pedalStack.clear();
    }
    if (!m_bracketStack.empty()) {
        for (const auto &iter : m_bracketStack) {
            if (!(iter.first)->HasStaff())
                iter.first->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
        }
    }
    if (!m_tempoStack.empty()) {
        for (Tempo *tempo : m_tempoStack) {
            if (!tempo->HasStaff())
                tempo->SetStaff(staff->AttNInteger::StrToXsdPositiveIntegerList(std::to_string(staff->GetN())));
        }
        m_tempoStack.clear();
    }
}

void MusicXmlInput::AddAccidental(pugi::xml_node accidental, Note *note)
{
    assert(accidental);
    assert(note);

    Accid *accid = new Accid();
    accid->SetAccid(ConvertAccidentalToAccid(accidental.text().as_string()));
    accid->SetColor(accidental.attribute("color").as_string());
    accid->SetGlyphName(accidental.attribute("smufl").as_string());
    if (accid->HasGlyphName()) {
        accid->SetGlyphAuth("smufl");
        if (!accid->HasAccid()) {
            accid->SetAccid(ACCIDENTAL_WRITTEN_n);
        }
    }
    accid->SetPlace(accid->AttPlacementRelEvent::StrToStaffrel(accidental.attribute("placement").as_string()));
    if (accidental.attribute("id")) accid->SetID(accidental.attribute("id").as_string());
    if (HasAttributeWithValue(accidental, "cautionary", "yes")) accid->SetFunc(accidLog_FUNC_caution);
    if (HasAttributeWithValue(accidental, "editorial", "yes")) accid->SetFunc(accidLog_FUNC_edit);
    if (HasAttributeWithValue(accidental, "bracket", "yes")) accid->SetEnclose(ENCLOSURE_brack);
    if (HasAttributeWithValue(accidental, "parentheses", "yes")) accid->SetEnclose(ENCLOSURE_paren);
    if (!strcmp(accidental.name(), "accidental-mark")) accid->SetOnstaff(BOOLEAN_false);
    note->AddChild(accid);
}

// Adds [element] to [section] before [bar], or last where there is none
static void AddBefore(Section *section, Object *bar, Object *element)
{
    if (bar) {
        section->InsertBefore(bar, element);
    }
    else {
        section->AddChild(element);
    }
}

void MusicXmlInput::ReadMusicXmlPrint(pugi::xml_node node, Section *section, Measure *measure)
{
    assert(node);
    assert(section);
    assert(measure);

    // (a break stands before its own bar, whichever part made that: MuseNote RC614)
    Object *bar = this->BarReadFor(section, measure);

    if (node.attribute("new-page").as_bool()) {
        // (a positive integer, and no more than a score can have: MuseNote RC613)
        const int pageBreaks = std::clamp(node.attribute("blank-page").as_int(), 0, COUNT_LIMIT) + 1;
        for (int i = 0; i < pageBreaks; ++i) {
            AddBefore(section, bar, new Pb());
        }
    }

    if (node.attribute("new-system").as_bool()) AddBefore(section, bar, new Sb());

    if (std::string(node.child("measure-numbering").text().as_string()) == "none") {
        m_doc->GetFirstScoreDef()->SetMnumVisible(BOOLEAN_false);
    }
}

void MusicXmlInput::ReadMusicXmlSound(pugi::xml_node node, Measure *measure, Section *section)
{
    assert(node);
    assert(measure);
    assert(section);

    // get MEI tuning
    pugi::xpath_node meiTuning = node.select_node("play/other-play[@type='tuning-mei']");
    if (meiTuning) {
        const std::string value
            = std::regex_replace(meiTuning.node().text().as_string(), std::regex("(^\\s+|\\s+$)"), "");
        data_TEMPERAMENT temperament = TEMPERAMENT_NONE;
        if (value == "none" || value == "")
            temperament = TEMPERAMENT_NONE;
        else if (value == "equal")
            temperament = TEMPERAMENT_equal;
        else if (value == "just")
            temperament = TEMPERAMENT_just;
        else if (value == "mean")
            temperament = TEMPERAMENT_mean;
        else if (value == "pythagorean")
            temperament = TEMPERAMENT_pythagorean;
        else
            LogWarning("MusicXML import: Invalid MEI temperament '%s'", value.c_str());
        ScoreDef *scoreDef = GetOrCreateLastScoreDef(section, measure);
        assert(scoreDef);
        scoreDef->SetTuneTemper(temperament);
    }

    // get custom (Ableton) tuning
    pugi::xpath_node abletonTuning = node.select_node("play/other-play[@type='tuning-ableton']");
    if (abletonTuning) {
        const std::string tuningDef
            = std::regex_replace(abletonTuning.node().text().as_string(), std::regex("(^\\s+|\\s+$)"), "");
        CustomTuning tuning(tuningDef, m_doc, true);
        if (tuning.IsValid()) {
            ScoreDef *scoreDef = GetOrCreateLastScoreDef(section, measure);
            assert(scoreDef);
            scoreDef->SetCustomTuning(tuning);
        }
        else {
            LogWarning("MusicXML import: Error parsing tuning definition");
        }
    }

    // segno and coda: the bar's target of the kind, at the sound's place (MuseNote RC281)
    for (const char *kind : { "segno", "coda" }) {
        if (!node.attribute(kind)) continue;
        const std::string label = node.attribute(kind).as_string();
        m_jumpTargets[kind] = { label.empty() ? kind : label, this->PlaceOf(node) };
    }

    // forward-repeat
    if (HasAttributeWithValue(node, "forward-repeat", "yes")) {
        if (!m_sectionStart) m_sectionStart = musicxml::SectionInfo();
    }

    // The times a jump is taken: those the sound names (time-only), or what the jump means without them
    const pugi::xml_attribute timeOnly = node.attribute("time-only");
    const auto timesOf = [&timeOnly](const char *meant) { return parseInts(timeOnly ? timeOnly.as_string() : meant); };
    const bool timesGiven = !timeOnly.empty();

    // dacapo
    if (HasAttributeWithValue(node, "dacapo", "yes")) {
        if (!m_sectionStop) m_sectionStop = musicxml::SectionInfo();
        m_jumps.push_back(musicxml::JumpInfo(musicxml::JumpInfo::DACAPO, timesOf("1"), timesGiven));
    }

    // dalsegno
    if (node.attribute("dalsegno")) {
        if (!m_sectionStop) m_sectionStop = musicxml::SectionInfo();
        std::string label = node.attribute("dalsegno").as_string();
        if (label.empty()) label = "segno";
        m_jumps.push_back(musicxml::JumpInfo(musicxml::JumpInfo::DALSEGNO, label, timesOf("1"), timesGiven));
    }

    // tocoda
    if (node.attribute("tocoda")) {
        if (!m_sectionStop) m_sectionStop = musicxml::SectionInfo();
        std::string label = node.attribute("tocoda").as_string();
        if (label.empty()) label = "coda";
        m_jumps.push_back(musicxml::JumpInfo(musicxml::JumpInfo::TOCODA, label, timesOf("2"), timesGiven));
    }

    // fine (with the passes the sound names: MuseNote RC79)
    if (node.attribute("fine")) {
        if (!m_sectionStop) m_sectionStop = musicxml::SectionInfo();
        m_fineInfo = musicxml::FineInfo(true);
        if (timesGiven) {
            m_fineInfo->m_times = parseInts(timeOnly.as_string());
            m_fineInfo->m_timesGiven = true;
        }
    }

    // A tempo within a direction is already handled by ReadMusicXmlDirection
    const bool inDirection = IsElement(node.parent(), "direction");
    // Read whole, as the score's start tempo and a direction's are, so the same number is the same tempo
    const double bpm = node.attribute("tempo").as_double();
    if (bpm > 0 && !inDirection) {
        // (as a direction's: a short held no offset past 32,767 divisions, four quarters at 10,080 a quarter)
        const int offset = node.child("offset").text().as_int();
        const double timeStamp = (double)(m_durTotal + offset) * (double)m_meterUnit / (double)(4 * m_ppq) + 1.0;
        // MuseNote (RC182): built only where it changes the tempo in effect at its place. A bare <sound> that gives
        // that tempo again (the start tempo in each part, as 350 of MuseNote's songs do) builds nothing: no object, so
        // no id after it moves.
        const int measureCount = m_measureCounts.at(measure);
        if (this->TempoAt(measureCount, timeStamp) != bpm) {
            Tempo *tempo = new Tempo();
            tempo->SetMidiBpm(bpm);
            tempo->SetTstamp(timeStamp);
            m_controlElements.push_back({ measure, tempo });
            m_tempoStack.push_back(tempo);
            m_tempoPlaces[{ measureCount, timeStamp }] = bpm;
        }
    }
}

double MusicXmlInput::TempoAt(int measureCount, double tstamp) const
{
    const auto after = m_tempoPlaces.upper_bound({ measureCount, tstamp });
    return (after == m_tempoPlaces.begin()) ? MIDI_TEMPO : std::prev(after)->second;
}

void MusicXmlInput::KeepWhatTheSoundSays(ControlElement *mark, const pugi::xml_node sound, const std::string &kind) const
{
    static const std::map<std::string, std::string> unlabelled{
        { "tocoda", "coda" }, { "coda", "coda" }, { "dalsegno", "segno" }, { "segno", "segno" }
    };
    if (const auto it = unlabelled.find(kind); it != unlabelled.end()) {
        const std::string label = sound.attribute(kind.c_str()).as_string();
        if (!label.empty() && (label != it->second)) mark->SetLabel(label);
    }
    if (((kind == "tocoda") || (kind == "dalsegno") || (kind == "dacapo") || (kind == "fine"))
        && sound.attribute("time-only")) {
        mark->SetType(mark->GetType() + " " + order::TimesToken(parseInts(sound.attribute("time-only").as_string())));
    }
}

void MusicXmlInput::MarkJumpsOfSound(
    const pugi::xml_node sound, const Measure *measure, const std::string &carried, double tstamp)
{
    // (A segno or coda a sound gives with no sign or words for it was not marked: the order the reader writes had it,
    // but not the MEI, and the order worked out from its marks found no target for its D.S. or To Coda. MuseNote
    // RC412)
    for (const std::string kind : { "dacapo", "dalsegno", "tocoda", "fine", "segno", "coda" }) {
        if (!sound.attribute(kind.c_str()) || (kind == carried)) continue;
        if ((kind == "dacapo") && !HasAttributeWithValue(sound, "dacapo", "yes")) continue;
        // (a segno or coda of a sound alone is built since RC412: RC473)
        const bool isTarget = (kind == "segno") || (kind == "coda");
        Dir *dir = isTarget ? NewBesideSequence<Dir>(measure, kind + std::to_string(m_controlElements.size() + 1))
                            : new Dir();
        dir->SetTstamp(tstamp);
        dir->SetType(kind);
        this->KeepWhatTheSoundSays(dir, sound, kind);
        dir->SetStaff(dir->AttStaffIdent::StrToXsdPositiveIntegerList("1"));
        m_controlElements.push_back({ measure, dir });
    }
}

std::optional<MusicXmlInput::WordsJump> MusicXmlInput::JumpOfWords(const std::string &text)
{
    // The phrases of MuseScore's MusicXML importer (importmusicxmlpass2.cpp, matchRepeat), whole, with their spacing
    // not part of them ("D.S.alCoda", "ToCoda"): a roman numeral names a second segno or coda
    std::string plain;
    for (const char c : text) {
        if (!std::isspace(static_cast<unsigned char>(c))) plain += std::tolower(static_cast<unsigned char>(c));
    }
    // (MuseNote RC75) A comma written for a dot ("D,S,al.fine"), and a phrase in brackets ("(fine)", "(Per la coda)"),
    // are the phrase
    std::replace(plain.begin(), plain.end(), ',', '.');
    if ((plain.size() > 2) && (plain.front() == '(') && (plain.back() == ')')) plain = plain.substr(1, plain.size() - 2);
    // A D.C. or a D.S. followed by an instruction with no part in the order (to fade out, the lyric verse to sing) is
    // that jump: "D.S. and fade", "D.S. to fade", "D.S., vamp and fade on E", "D.C. (to Verse 2)". (Only whole
    // phrases were read, and such a jump was not played: MuseNote RC75)
    static const std::regex instruction("^(.*?)[.:;\\-]*(\\(?(and|to)?fade.*|vampandfade.*|\\(?toverse\\d+\\)?)$");
    // "with repeat", "(w. repeat)", "play repeat": the repeats are played again after the jump (MuseNote RC75)
    static const std::regex withRepeat("^(.*?)[.:;\\-]*(\\(?w(ith)?\\.?repeats?\\)?|playrepeats?)$");
    std::smatch m;
    std::string jumpOnly;
    bool playRepeats = false;
    if (std::regex_match(plain, m, withRepeat)) {
        jumpOnly = m[1].str();
        playRepeats = true;
    }
    else if (std::regex_match(plain, m, instruction)) {
        jumpOnly = m[1].str();
    }
    // A To Coda for the pass its words name: "2nd Time to Coda", "at 5th verse go to Coda" (MuseNote RC75)
    static const std::regex passToCoda("^(at)?(\\d+)(st|nd|rd|th)(time|verse)(go)?(to)?coda$");
    if (std::regex_match(plain, m, passToCoda)) {
        const std::optional<int> time = ToInt(m[2].str());
        if (time) return WordsJump{ "tocoda", "coda", { *time }, false };
    }
    // "al" also written "a" or with a dot after it ("D.S. a Coda", "D.C.al.Coda")
    static const std::regex daCapo("^(d\\.?|da)(c\\.?|capo)(al?\\.?(fine|coda(i{0,3})))?$");
    static const std::regex dalSegno(
        "^(d\\.?|d[ae]l)(s\\.?(s\\.?)?|segno\\.?)(i{0,3})(\\(.*\\))?(al?\\.?(fine|coda(i{0,3})))?$");
    static const std::regex fine("^fine$");
    static const std::regex segno("^segno(segno)?(i{0,3})$");
    // a To Coda in the words of other languages and editions: "Zur Coda", "Per la coda", "Al Coda" (MuseNote RC75)
    static const std::regex toCoda("^(to|zur|perla|al)coda(coda)?(i{0,3})$");
    static const std::regex coda("^coda(coda)?(i{0,3})$");
    if (!jumpOnly.empty() && (std::regex_match(jumpOnly, daCapo) || std::regex_match(jumpOnly, dalSegno))) {
        plain = jumpOnly;
    }
    else {
        playRepeats = false;
    }
    // a label: the sign's own name, with its numeral where it is more than the first
    const auto labelled = [](const std::string &sign, const std::string &numeral) {
        return (numeral.empty() || numeral == "i") ? sign : sign + numeral;
    };
    if (std::regex_match(plain, m, daCapo)) return WordsJump{ "dacapo", "", {}, playRepeats };
    if (std::regex_match(plain, m, dalSegno)) {
        // "D.S.S." names the second segno, as its numeral does
        const std::string numeral = m[3].matched ? "ii" : m[4].str();
        return WordsJump{ "dalsegno", labelled("segno", numeral), {}, playRepeats };
    }
    if (std::regex_match(plain, m, fine)) return WordsJump{ "fine", "", {}, false };
    if (std::regex_match(plain, m, segno)) return WordsJump{ "segno", labelled("segno", m[2].str()), {}, false };
    if (std::regex_match(plain, m, toCoda)) return WordsJump{ "tocoda", labelled("coda", m[3].str()), {}, false };
    if (std::regex_match(plain, m, coda)) return WordsJump{ "coda", labelled("coda", m[2].str()), {}, false };
    return std::nullopt;
}

void MusicXmlInput::PlayJumpOfWords(
    const std::string &kind, const std::string &label, int place, const std::list<int> &times, bool playRepeats)
{
    if (kind == "segno" || kind == "coda") {
        // (a target's sound in the measure is the one: it is not overwritten, and overwrites this)
        if (!m_jumpTargets.contains(kind)) m_jumpTargets[kind] = { label.empty() ? kind : label, place };
        return;
    }
    if (!m_sectionStop) m_sectionStop = musicxml::SectionInfo();
    if (kind == "fine") {
        m_fineInfo = musicxml::FineInfo(true);
        return;
    }
    // (the passes the words name, and whether the repeats are played again after the jump: MuseNote RC75)
    const bool timesGiven = !times.empty();
    if (kind == "dacapo") {
        m_jumps.push_back(musicxml::JumpInfo(musicxml::JumpInfo::DACAPO, timesGiven ? times : std::list<int>{ 1 }, timesGiven));
    }
    if (kind == "dalsegno") {
        m_jumps.push_back(musicxml::JumpInfo(musicxml::JumpInfo::DALSEGNO, label.empty() ? "segno" : label,
            timesGiven ? times : std::list<int>{ 1 }, timesGiven));
    }
    if (kind == "tocoda") {
        m_jumps.push_back(musicxml::JumpInfo(musicxml::JumpInfo::TOCODA, label.empty() ? "coda" : label,
            timesGiven ? times : std::list<int>{ 2 }, timesGiven));
    }
    if (!m_jumps.empty() && ((kind == "dacapo") || (kind == "dalsegno"))) m_jumps.back().m_playRepeats = playRepeats;
}

int MusicXmlInput::PlaceOf(const pugi::xml_node node) const
{
    assert(node);

    // a sound's own offset moves what it plays, over its direction's (MusicXML 4.0, <sound>)
    const bool isSound = this->IsElement(node, "sound");
    if (isSound && node.child("offset")) return m_durTotal + node.child("offset").text().as_int();
    // a direction's moves what it shows, and what it plays where it says so (MusicXML 4.0, <offset>: "The current
    // musical location is always within the current measure, even at the end of a measure")
    const pugi::xml_node direction = isSound ? node.parent() : node;
    const pugi::xml_node offset = this->IsElement(direction, "direction") ? direction.child("offset") : pugi::xml_node();
    // (MuseScore writes a mark that stands between two notes at the one before, with the time between them as an offset
    // that says nothing of the sound, and it reads any file's so. Its tempos and dynamics played from the note before.
    // Its marks stand in the bar they are written in: one that leads out of it, its first versions wrote some, is no
    // time: MuseNote RC646)
    const bool isTime = offset && m_isOffsetTime && !offset.attribute("sound") && StaysInItsBar(direction);
    const bool moves = offset && (isTime || this->HasAttributeWithValue(offset, "sound", "yes"));
    return m_durTotal + (moves ? offset.text().as_int() : 0);
}

void MusicXmlInput::StartPartsAtTargets(const pugi::xml_node node, int barTime)
{
    // MusicXML places a direction and its sound at their time in the bar. A segno or a coda after all of the bar's
    // music, in every voice, stands at its right barline, which is the next bar's start, and a jump returns there. It
    // was this bar's start: a D.S. to a segno written after a bar's last note played that bar again (MuseNote RC281).
    // A bar that keeps no time of its own (a multi-bar rest's, read with its marks alone) keeps its own, as the last
    // bar does, which has none after it.
    const bool barFollows = !node.next_sibling("measure").empty();
    const auto labelOf = [this](const std::string &kind) -> std::string & {
        if (!m_sectionStart) m_sectionStart = musicxml::SectionInfo();
        return (kind == "segno") ? m_sectionStart->m_segnoLabel : m_sectionStart->m_codaLabel;
    };
    std::map<std::string, std::string> atEnd;
    for (const auto &[kind, target] : m_jumpTargets) {
        if ((barTime > 0) && (target.m_place >= barTime) && barFollows) {
            atEnd[kind] = target.m_label;
        }
        else {
            labelOf(kind) = target.m_label;
        }
    }
    // the bar before's, at this bar's start. Where the bar has one of its own of the kind, they are one target if they
    // are named alike; otherwise its own is kept, as a part of the order has one segno and one coda
    for (const auto &[kind, label] : m_targetsOfNextBar) {
        std::string &own = labelOf(kind);
        if (own.empty()) {
            own = label;
        }
        else if (own != label) {
            LogWarning("MusicXML import: the %s '%s' after the music of the bar before bar %s, and that bar's own '%s', "
                       "stand at its start: its own is kept",
                kind.c_str(), label.c_str(), node.attribute("number").as_string(), own.c_str());
        }
    }
    m_targetsOfNextBar = std::move(atEnd);
    m_jumpTargets.clear();
}

void MusicXmlInput::NoteJumpWordsOfBar(int index, int barTime)
{
    // in quarter notes, which every part counts alike (each counts its divisions per quarter note: with none read, its
    // durations are counted as written, as the bar's time is)
    const int unit = (m_ppq > 0) ? m_ppq : 1;
    auto &[end, lastOnset] = m_timesOfBars.try_emplace(index, Fraction(0), Fraction(-1)).first->second;
    end = std::max(end, Fraction(barTime, unit));
    if (m_lastOnsetOfBar >= 0) lastOnset = std::max(lastOnset, Fraction(m_lastOnsetOfBar, unit));
    for (const auto &[dir, place] : m_jumpWordsOfBar) {
        m_jumpWords.push_back({ dir, index, Fraction(place, unit) });
    }
    m_jumpWordsOfBar.clear();
}

void MusicXmlInput::AlignJumpWordsAtBarEnd()
{
    for (const auto &[dir, index, place] : m_jumpWords) {
        if (!dir->GetChildCount()) continue;
        // (their bar's times are noted with them)
        const auto &[end, lastOnset] = m_timesOfBars.at(index);
        // (a bar with no music has no end for them to stand at)
        if (end <= Fraction(0)) continue;
        // at its end, or after the start of its last note or rest, in any part: nothing starts between them and its
        // barline (W379: Dolet for Sibelius writes them 3 divisions before it)
        const bool atEnd = !(place < end);
        const bool afterItsMusic = (lastOnset >= Fraction(0)) && (lastOnset < place);
        if (!atEnd && !afterItsMusic) continue;
        // the alignment its drawing takes (ControlElement::GetChildRendAlignment), given by the file or by its sound
        Rend *first = vrv_cast<Rend *>(dir->FindDescendantByType(REND));
        if (first && first->HasHalign()) continue;
        // its words in a rend of the file's attributes (a font, an enclosure): aligned there, as the file's halign is
        if ((dir->GetChildCount() == 1) && (dir->GetChild(0) == first)) {
            first->SetHalign(HORIZONTALALIGNMENT_right);
            continue;
        }
        Rend *rend = NewBesideSequence<Rend>(dir, "words");
        rend->SetHalign(HORIZONTALALIGNMENT_right);
        rend->MoveChildrenFrom(dir, -1, true);
        dir->ClearRelinquishedChildren();
        dir->AddChild(rend);
    }
    m_jumpWords.clear();
    m_timesOfBars.clear();
}

bool MusicXmlInput::SoundSaysJump(const pugi::xml_node sound)
{
    return sound
        && ((std::string(sound.attribute("dacapo").value()) == "yes") || sound.attribute("dalsegno")
            || sound.attribute("tocoda") || sound.attribute("fine"));
}

bool MusicXmlInput::MeasureHoldsToCoda(const pugi::xml_node measure)
{
    if (measure.select_node(".//sound[@tocoda]")) return true;
    for (const pugi::xpath_node &direction : measure.select_nodes("direction")) {
        std::string text;
        for (const pugi::xpath_node &w : direction.node().select_nodes("direction-type/words")) {
            text += w.node().text().as_string();
        }
        const auto jump = JumpOfWords(text);
        if (jump && (jump->kind == "tocoda") && !IsTailOfJump(direction.node(), text)) return true;
    }
    return false;
}

bool MusicXmlInput::MeasureHoldsJumpBack(const pugi::xml_node measure)
{
    if (measure.select_node(".//sound[@dalsegno]") || measure.select_node(".//sound[@dacapo='yes']")) return true;
    for (const pugi::xpath_node &direction : measure.select_nodes("direction")) {
        std::string text;
        for (const pugi::xpath_node &w : direction.node().select_nodes("direction-type/words")) {
            text += w.node().text().as_string();
        }
        const auto jump = JumpOfWords(text);
        if (jump && ((jump->kind == "dacapo") || (jump->kind == "dalsegno"))) return true;
    }
    return false;
}

bool MusicXmlInput::MeasureHoldsSign(const pugi::xml_node measure, const std::string &kind)
{
    for (const pugi::xpath_node &direction : measure.select_nodes("direction")) {
        if (direction.node().select_node(("direction-type/" + kind).c_str())
            && !direction.node().select_node("direction-type/words")) {
            return true;
        }
    }
    return false;
}

bool MusicXmlInput::IsPrintOfJump(const pugi::xml_node measure, const std::string &kind)
{
    if ((kind != "segno") && (kind != "coda")) return false;
    return MeasureHoldsJumpBack(measure) || ((kind == "coda") && MeasureHoldsToCoda(measure));
}

std::string MusicXmlInput::NameOfSign(const pugi::xml_node measure, const std::string &kind)
{
    for (const pugi::xpath_node &direction : measure.select_nodes("direction")) {
        std::string text;
        for (const pugi::xpath_node &w : direction.node().select_nodes("direction-type/words")) {
            text += w.node().text().as_string();
        }
        const auto jump = JumpOfWords(text);
        if (jump && (jump->kind == kind)) return jump->label;
    }
    return "";
}

bool MusicXmlInput::IsTailOfJump(const pugi::xml_node direction, const std::string &text)
{
    std::string plain;
    for (const char c : text) {
        if (!std::isspace(static_cast<unsigned char>(c))) plain += std::tolower(static_cast<unsigned char>(c));
    }
    static const std::regex tail("^\\(?al\\.?coda.*");
    return std::regex_match(plain, tail) && MeasureHoldsJumpBack(direction.parent());
}

bool MusicXmlInput::SoundOfScoreGives(const pugi::xml_node node, const std::string &kind)
{
    for (const pugi::xpath_node &sound : node.root().select_nodes("//sound")) {
        if (sound.node().attribute(kind.c_str())) return true;
    }
    return false;
}

void MusicXmlInput::ReadMultiRestMarks(pugi::xml_node from, pugi::xml_node bar, int bars, Measure *measure,
    const std::string &measureNum, const short int nbStaves, const short int staffOffset, Section *section)
{
    // The bars are one measure here, which lasts as long as they do: a mark of bar b, at the time t in it, stands at
    // (b bars + t) of that whole (each was read at the first bar's start: MuseNote RC573). A quarter of the measure is
    // as many as the bars are, and the divisions are counted so meanwhile (as few as DivisionsOf allows): the place is
    // exact, and what a mark's <offset> says is in proportion too
    const int barTicks = this->TicksOfTheBar();
    const int ppq = m_ppq;
    const int scale = std::clamp(std::numeric_limits<int>::max() / 64 / std::max(ppq, 1), 1, std::max(bars, 1));
    m_ppq = ppq * scale;
    for (int b = 0; (b < bars) && bar; ++b, bar = bar.next_sibling("measure")) {
        Fraction time;
        for (pugi::xml_node mark = (b == 0) ? from : bar.first_child(); mark; mark = mark.next_sibling()) {
            const int ticks = mark.child("duration").text().as_int();
            if (IsElement(mark, "note") && !mark.child("chord")) time = time + ticks;
            if (IsElement(mark, "forward")) time = time + ticks;
            if (IsElement(mark, "backup")) time = time - ticks;
            this->SetPlace(
                (Fraction(b) * barTicks + std::clamp(time, Fraction(0), Fraction(barTicks))) * Fraction(scale, bars));
            if (IsElement(mark, "direction")) {
                this->ReadMusicXmlDirection(mark, measure, measureNum, staffOffset, section);
            }
            else if (IsElement(mark, "sound")) {
                this->ReadMusicXmlSound(mark, measure, section);
                this->MarkJumpsOfSound(
                    mark, measure, "", (double)m_durTotal * (double)m_meterUnit / (double)(4 * m_ppq) + 1.0);
            }
            // Its own barlines, its first bar's and its last bar's, wherever the bar writes them, before its measure
            // is placed in the order of play (MuseNote RC110: one after the rest's attributes was lost; RC111: the
            // last bar's were read after, and a repeat end there repeated the bar after the rest)
            else if (IsElement(mark, "barline") && ((b == 0) || (b == bars - 1))) {
                this->ReadMusicXmlBarLine(mark, measure, measureNum);
            }
            // A chord symbol, as before the rest's attributes (one of a later bar had no place in the rest's one
            // measure, and was left out: MuseNote RC110)
            else if (IsElement(mark, "harmony")) {
                this->ReadMusicXmlHarmony(mark, measure, measureNum, nbStaves, staffOffset);
            }
        }
    }
    m_ppq = ppq;
    this->SetPlace(0);
}

bool MusicXmlInput::ReadMusicXmlBeamsAndTuplets(const pugi::xml_node &node, Layer *layer, bool isChord)
{
    // (a beat is three of the meter's units in 3/8, 6/8, 9/8 and 12/8, and never longer than a quarter elsewhere)
    const int steps = std::accumulate(m_meterCount.begin(), m_meterCount.end(), 0);
    const int unitsOfBeat = ((m_meterUnit >= 8) && (steps % 3 == 0)) ? 3 : 1;
    m_beamEnd = LastNoteOfBeam(node, m_isBeamMarkSetting, 4 * m_ppq * unitsOfBeat / std::max(4, m_meterUnit), m_beamed);
    // (a mark with no other note after it is no beam)
    const pugi::xml_node beamEnd = m_beamEnd;
    pugi::xpath_node beamStart;
    if (beamEnd) beamStart = BeamMarksOf(node).select_node("beam[not(@number) or @number='1']");
    pugi::xpath_node currentMeasure = node.select_node("ancestor::measure");

    pugi::xml_node tupletEnd = node.select_node("./following-sibling::note[notations/tuplet[@type='stop']]").node();

    const auto measureNodeChildren = currentMeasure.node().children();
    std::vector<pugi::xml_node> currentMeasureNodes(measureNodeChildren.begin(), measureNodeChildren.end());
    for (int &around : m_beamsOpenBefore[layer]) around = std::min(around, this->ContainersAroundBeams(layer));
    std::vector<std::string> tupletsAround; // the numbers of those open before the note, outer first
    for (const LayerElement *open : m_elementStackMap.at(layer)) {
        if (open->Is(TUPLET)) tupletsAround.push_back(m_tupletNumbers[open]);
    }
    // Every tuplet that starts on the note: the levels around the innermost open here, outer first; the innermost
    // goes through what follows, as one tuplet always has
    const pugi::xml_node tupletStart = this->OpenOuterTupletLevels(node, layer, isChord, currentMeasureNodes);
    m_beamId = this->BeamIdTaken(node, tupletStart, layer);
    // (a begin that makes no <beam> here any more)
    const auto isSpan = [&node, &beamEnd, &tupletsAround]() {
        const pugi::xml_node staff = node.child("staff");
        const pugi::xml_node endStaff = beamEnd.child("staff");
        return (beamEnd.parent() != node.parent())
            || (staff && endStaff && (staff.text().as_int() != endStaff.text().as_int()))
            || IsCrossedByTuplet(node, beamEnd, tupletsAround);
    };
    if ((m_beamId == BeamId::AheadOfNote) && (!beamStart || isSpan())) Object::GenerateHashID();
    // A beam that ends past the measure, or on another staff, or that a tuplet crosses, is a <beamSpan>, which the
    // caller makes; a tuplet that starts with it is read alone. (With one, the beam was read as the measure's own and
    // stopped at its barline)
    if (beamStart && isSpan()) {
        if (tupletStart && !isChord) this->ReadMusicXmlTupletStart(tupletStart, layer, node);
        return false;
    }
    // in case note is a start of both beam and tuplet - need to figure which one is longer
    if (beamStart && tupletStart) {
        const auto beamEndIterator = std::find(currentMeasureNodes.begin(), currentMeasureNodes.end(), beamEnd);
        const auto tupletEndIterator = std::find(currentMeasureNodes.begin(), currentMeasureNodes.end(), tupletEnd);

        // find distance between iterator, i.e. whether beam or tuplet ends first.
        // Negative number - beam ends first, positive - tuplet, zero - both are of the same length
        const int distance = static_cast<int>(std::distance(beamEndIterator, tupletEndIterator));
        if (distance > 0) {
            if (!isChord) this->ReadMusicXmlTupletStart(tupletStart, layer, node);
            this->ReadMusicXmlBeamStart(node, beamStart.node(), layer);
        }
        else {
            this->ReadMusicXmlBeamStart(node, beamStart.node(), layer);
            if (!isChord) this->ReadMusicXmlTupletStart(tupletStart, layer, node);
        }
        // The order above reads the first tuplet stop of any voice and any number
        this->NestBeamAndTupletByTheirEnds(node, beamEnd, tupletStart, layer, currentMeasureNodes);
    }
    // the start of a beam alone: a tuplet in it lies in it whole
    else if (beamStart) {
        this->ReadMusicXmlBeamStart(node, beamStart.node(), layer);
    }
    // no special logic needed if we have just tupletStart - just read it as is
    else if (tupletStart) {
        if (!isChord) this->ReadMusicXmlTupletStart(tupletStart, layer, node);
    }

    return true;
}

void MusicXmlInput::ReadMusicXmlTupletStart(
    const pugi::xml_node &tupletStart, Layer *layer, const pugi::xml_node &timedBy)
{
    // TODO <tuplet> does not support child <tabGrp>

    if (!tupletStart) return;

    // The ratio of this level alone, as MEI's nested tuplets hold it (their ratios multiply): the numbers the file
    // writes for it, else the time-modification of the note it times, which is the whole ratio, over the levels open
    // around it. An outer level with no numbers that holds no note of its own (all of it is inside a level that
    // starts on the same note) is 1 in 1 and shows no number: the levels inside it hold the time
    const Fraction around = this->OpenTupletRatio(layer);
    Tuplet *tuplet = new Tuplet();
    this->AddLayerElement(layer, tuplet);
    m_elementStackMap.at(layer).push_back(tuplet);
    m_tupletNumbers[tuplet] = TupletNumberOf(tupletStart);
    int num = tupletStart.select_node("tuplet-actual/tuplet-number").node().text().as_int();
    int numbase = tupletStart.select_node("tuplet-normal/tuplet-number").node().text().as_int();
    if ((num <= 0) || (numbase <= 0)) {
        std::tie(num, numbase) = this->RatioOf(
            timedBy, timedBy.select_node("notations[not(@print-object='no')]/ornaments/tremolo[@type='start']"));
        if (!timedBy) {
            num = 1;
            numbase = 1;
            tuplet->SetNumVisible(BOOLEAN_false);
        }
        else if ((num > 0) && (numbase > 0) && (around != Fraction(1))) {
            const Fraction own = Fraction(num, numbase) / around;
            num = own.GetNumerator();
            numbase = own.GetDenominator();
        }
    }
    if (num > 0) tuplet->SetNum(num);
    if (numbase > 0) tuplet->SetNumbase(numbase);
    tuplet->SetNumPlace(tuplet->AttTupletVis::StrToStaffrelBasic(tupletStart.attribute("placement").as_string()));
    tuplet->SetBracketPlace(tuplet->AttTupletVis::StrToStaffrelBasic(tupletStart.attribute("placement").as_string()));
    tuplet->SetNumFormat(ConvertTupletNumberValue(tupletStart.attribute("show-number").as_string()));
    if (HasAttributeWithValue(tupletStart, "show-number", "none")) tuplet->SetNumVisible(BOOLEAN_false);
    tuplet->SetBracketVisible(ConvertWordToBool(tupletStart.attribute("bracket").as_string()));
    if (HasAttributeWithValue(tupletStart.parent(), "print-object", "no")) {
        tuplet->SetNumVisible(BOOLEAN_false);
        tuplet->SetBracketVisible(BOOLEAN_false);
    }
}

void MusicXmlInput::ReadMusicXmlBeamStart(const pugi::xml_node &node, const pugi::xml_node &beamStart, Layer *layer)
{
    if (!beamStart || (node.select_node("notations/ornaments/tremolo[@type='start']"))) return;
    if (m_elementStackMap.at(layer).size() > 0 && m_elementStackMap.at(layer).back()->Is(BEAM)) {
        LogDebug("MusicXML import: Adding a beam to a beam");
        if (!node.child("grace")) {
            if (m_beamId == BeamId::AheadOfNote) Object::GenerateHashID();
            return;
        }
    }

    const uint32_t idCounter = Object::GetIDCounter();
    Beam *beam = new Beam();
    if (m_beamId != BeamId::AheadOfNote) {
        // its id comes after the note's, or from it (BeamIdTaken)
        Object::SetIDCounter(idCounter);
        if (!beamStart.attribute("id")) m_beamWithNoId = beam;
    }
    if (beamStart.attribute("id")) beam->SetID(beamStart.attribute("id").as_string());
    if (beamStart.attribute("fan")) beam->SetForm(ConvertBeamFanToForm(beamStart.attribute("fan").as_string()));
    const std::vector<LayerElement *> &stack = m_elementStackMap.at(layer);
    Object *holder = stack.empty() ? static_cast<Object *>(layer) : stack.back();
    const int before = holder->GetChildCount();
    this->AddLayerElement(layer, beam);
    if (m_beamId != BeamId::AheadOfNote) {
        for (int i = before; i < holder->GetChildCount(); ++i) {
            if (holder->GetChild(i)->Is(SPACE)) m_gapBeforeBeam.push_back(holder->GetChild(i));
        }
        Object::SetIDCounter(idCounter);
    }
    m_elementStackMap.at(layer).push_back(beam);
    m_openBeams.push_back({ beam, m_beamEnd });
}

void MusicXmlInput::ReadMusicXmlTies(const pugi::xml_node &node, Layer *layer, Note *note, const Measure *measure,
    const std::string &measureNum, int position, int onset, int duration)
{
    pugi::xpath_node_set xmlTies = node.select_nodes("notations/tied");
    // Where an arc attached to this note alone ends: a short way on, before its layer's next note
    const auto shortArcEnd = [&]() -> data_MEASUREBEAT {
        double tstamp = std::min(static_cast<double>(m_layerEndTimes[layer].m_time), m_durTotal + 2.0);
        tstamp = std::max(tstamp, m_durTotal + 1.25);
        return { 0, tstamp * (double)m_meterUnit / (4.0 * m_ppq) + 1 };
    };
    // The tie this note starts, of its <tied> elements read so far, and its number
    Tie *startedOnIt = NULL;
    std::string startedNumber;
    for (pugi::xpath_node_set::const_iterator it = xmlTies.begin(); it != xmlTies.end(); ++it) {
        pugi::xml_node xmlTie = (*it).node();
        std::string tieType = xmlTie.attribute("type").as_string();

        if (tieType.empty()) {
            continue;
        }
        else if (tieType == "stop") {
            // A stop after this note's own start, of the same tie (the same number, or neither has one): MusicXML 4.0's
            // tie "visually attached to only one note", "first type="start" then type="stop"" ("ties into or out of
            // repeated sections or codas"; a let-ring is the undamped one). It joins no note: an arc to no note, as the
            // Humdrum reader makes one. It was taken for a start no stop ends: left out, and since this patch joined to
            // the next note of its pitch, as MuseScore 4.6.5 plays it (MuseNote W439, root cause RC485). A stop before
            // the start ends the tie into the note, and the start ties it on: a chain's middle note; and so does a stop
            // of another tie after it, by its number ("available for use in more complex tied notation situations":
            // Chaka Khan's middle notes write their start, number 2, before the stop of the tie into them, number 1)
            if (startedOnIt && (startedNumber == xmlTie.attribute("number").as_string())) {
                const auto own = std::find_if(m_tieStack.begin(), m_tieStack.end(),
                    [startedOnIt](const musicxml::OpenTie &open) { return open.m_tie == startedOnIt; });
                assert(own != m_tieStack.end());
                startedOnIt->SetTstamp2(shortArcEnd());
                m_tieStack.erase(own);
                startedOnIt = NULL;
                continue;
            }
            // the open tie of this pitch this note ends (EndsAt), one of this note's own voice first
            auto open = m_tieStack.end();
            for (auto it = m_tieStack.begin(); it != m_tieStack.end(); ++it) {
                if (!note->IsEnharmonicWith(it->m_note) || !EndsAt(*it, layer->GetN(), position, measure, onset)) continue;
                if ((open == m_tieStack.end()) || (it->m_layerNum == layer->GetN())) open = it;
            }
            if (open != m_tieStack.end()) {
                this->EndTie(open->m_tie, note);
                m_tieStack.erase(open);
            }
            else {
                this->CloseTie(note, layer->GetN(), position, onset);
            }
        }
        // if we have start attribute - start new tie
        else if (tieType == "start") {
            Tie *tie = new Tie();
            // color
            tie->SetColor(xmlTie.attribute("color").as_string());
            // placement and orientation
            tie->SetCurvedir(InferCurvedir(xmlTie));
            tie->SetLform(tie->AttLineRendBase::StrToLineform(xmlTie.attribute("line-type").as_string()));
            if (xmlTie.attribute("id")) tie->SetID(xmlTie.attribute("id").as_string());
            // add it to the stack
            m_controlElements.push_back({ measure, tie });
            this->OpenTie(note, tie, layer->GetN(), position, measure, onset + duration);
            startedOnIt = tie;
            startedNumber = xmlTie.attribute("number").as_string();
        }
        // or add lv element if let-ring attribute present
        else if (tieType == "let-ring") {
            Lv *lv = new Lv();
            // color
            lv->SetColor(xmlTie.attribute("color").as_string());
            // placement and orientation
            lv->SetCurvedir(InferCurvedir(xmlTie));
            lv->SetLform(lv->AttLineRendBase::StrToLineform(xmlTie.attribute("line-type").as_string()));
            if (xmlTie.attribute("id")) lv->SetID(xmlTie.attribute("id").as_string());
            // add it to the stack
            m_controlElements.push_back({ measure, lv });
            // set startid to the current note and set second timestamp (endpoint) right away, since we're going to link
            // <lv> not to another element, but to timestamp
            lv->SetStartid("#" + note->GetID());
            lv->SetTstamp2(shortArcEnd());
        }
    }
}

Clef *MusicXmlInput::ConvertClef(const pugi::xml_node &clef, const Object *owner, const std::string &name)
{
    pugi::xml_node clefSign = clef.child("sign");
    // (MusicXML 4.0: "When the none sign is used, notes should be displayed as if in treble clef": that clef, not shown.
    // It was no clef: the notes after it stood by the clef before it. Made where 6.2.0 made none, it takes no id of the
    // sequence: MuseNote RC473's rule)
    if (std::string(clefSign.text().as_string()) == "none") {
        Clef *unshown = NewBesideSequence<Clef>(owner, name);
        unshown->SetShape(CLEFSHAPE_G);
        unshown->SetLine(2);
        unshown->SetVisible(BOOLEAN_false);
        if (clef.attribute("id")) unshown->SetID(clef.attribute("id").as_string());
        return unshown;
    }
    if (clefSign) {
        Clef *meiClef = new Clef();
        meiClef->SetColor(clef.attribute("color").as_string());
        meiClef->SetVisible(ConvertWordToBool(clef.attribute("print-object").as_string()));
        if (clef.attribute("id")) {
            meiClef->SetID(clef.attribute("id").as_string());
        }
        meiClef->SetShape(meiClef->AttClefShape::StrToClefshape(GetContent(clefSign).substr(0, 4)));

        // clef line
        pugi::xml_node clefLine = clef.child("line");
        if (clefLine.text()) {
            if (meiClef->GetShape() != CLEFSHAPE_perc) {
                meiClef->SetLine(clefLine.text().as_int());
            }
        }
        else {
            switch (meiClef->GetShape()) {
                case CLEFSHAPE_C: meiClef->SetLine(3); break;
                case CLEFSHAPE_F: meiClef->SetLine(4); break;
                case CLEFSHAPE_G: meiClef->SetLine(2); break;
                case CLEFSHAPE_TAB: meiClef->SetLine(5); break;
                default: break;
            }
        }

        // clef octave change
        pugi::xml_node clefOctaveChange = clef.child("clef-octave-change");
        if (clefOctaveChange) {
            short int change = clefOctaveChange.text().as_int();
            switch (abs(change)) {
                case 1: meiClef->SetDis(OCTAVE_DIS_8); break;
                case 2: meiClef->SetDis(OCTAVE_DIS_15); break;
                case 3: meiClef->SetDis(OCTAVE_DIS_22); break;
                default: break;
            }
            if (change < 0) {
                meiClef->SetDisPlace(STAFFREL_basic_below);
            }
            else if (change > 0) {
                meiClef->SetDisPlace(STAFFREL_basic_above);
            }
        }
        return meiClef;
    }

    return NULL;
}

KeySig *MusicXmlInput::ConvertKey(const pugi::xml_node &key)
{
    KeySig *keySig = new KeySig();
    keySig->SetVisible(ConvertWordToBool(key.attribute("print-object").as_string()));
    if (key.attribute("id")) {
        keySig->SetID(key.attribute("id").as_string());
    }
    if (key.child("fifths")) {
        // (a short int, it took a number past one for another: 99999999999 sharps were one flat. MuseNote RC360)
        const long long fifths = ToInt(key.child("fifths").text().as_string()).value_or(0);
        std::string keySigStr;
        if (fifths < 0) {
            keySigStr = std::to_string(-fifths) + "f";
        }
        else if (fifths > 0) {
            keySigStr = std::to_string(fifths) + "s";
        }
        else {
            keySigStr = "0";
        }
        keySig->SetSig(keySig->AttKeySigLog::StrToKeysignature(keySigStr));

        if (key.child("cancel")) {
            keySig->SetCancelaccid(CANCELACCID_before);
        }
        if (key.child("mode")) {
            const std::string xmlMode = key.child("mode").text().as_string();
            if (std::strncmp(xmlMode.c_str(), "none", 4)) {
                keySig->SetMode(keySig->AttKeySigAnl::StrToMode(xmlMode));
            }
        }
    }
    else if (key.child("key-step")) {
        for (pugi::xml_node keyStep : key.children("key-step")) {
            KeyAccid *keyAccid = new KeyAccid();
            keyAccid->SetPname(ConvertStepToPitchName(keyStep.text().as_string()));
            if (std::strncmp(keyStep.next_sibling().name(), "key-alter", 9) == 0) {
                data_ACCIDENTAL_GESTURAL accidValue = ConvertAlterToAccid(keyStep.next_sibling().text().as_float());
                keyAccid->SetAccid(Att::AccidentalGesturalToWritten(accidValue));
                if (std::strncmp(keyStep.next_sibling().next_sibling().name(), "key-accidental", 14) == 0) {
                    keyAccid->SetAccid(
                        this->ConvertAccidentalToAccid(keyStep.next_sibling().next_sibling().text().as_string()));
                    keyAccid->SetGlyphName(keyStep.next_sibling().next_sibling().attribute("smufl").as_string());
                }
                else if (!keyAccid->HasAccid()) {
                    LogWarning("MusicXML import: Could not properly set keyAccid");
                }
            }
            keySig->AddChild(keyAccid);
        }
    }

    // adjust the accidentals map to this key signature
    this->ResetAccidentals(keySig);
    m_currentKeySig = keySig;

    return keySig;
}

Object *MusicXmlInput::BarReadFor(Section *section, Measure *measure) const
{
    assert(section);

    // The parts are read in the order of the <part-list>. The first one read makes the score's bars, each after the
    // last; a later one's go into them (AddMeasure), and what it says before a bar's music stands before that bar
    const int index = m_measureCounts.at(measure);
    const ArrayOfObjects &children = section->GetChildren();
    for (auto child = children.rbegin(); child != children.rend(); ++child) {
        if (!(*child)->Is(MEASURE)) continue;
        const int count = m_measureCounts.at(vrv_cast<Measure *>(*child));
        if (count <= index) return (count == index) ? *child : NULL;
    }
    return NULL;
}

ScoreDef *MusicXmlInput::GetOrCreateLastScoreDef(Section *section, Measure *measure)
{
    assert(section);
    assert(measure);

    // (6.2.0 kept one ScoreDef after the last bar for all that is read before the next is added. That one takes an id
    // of the sequence, as it did; any other is made beside it, so no later note has another id: MuseNote RC473)
    const int bars = section->GetChildCount(MEASURE);
    const bool takesId = (bars == 0) || (bars != m_barsOfLastScoreDef);
    m_barsOfLastScoreDef = bars;

    // return the ScoreDef that stands before the bar (none stands there yet: after the last measure in the section)
    // if not found, create it. (All that a part changes in bars another part had made stood in one ScoreDef after the
    // last of them, the meter signs of several bars in it, and handing those to their staves ended the process:
    // MuseNote RC614)
    Object *bar = this->BarReadFor(section, measure);
    Object *before = bar ? section->GetPrevious(bar) : section->GetLast();
    for (; (bars > 0) && before && !before->Is(MEASURE); before = section->GetPrevious(before)) {
        if (!before->Is(SCOREDEF)) continue;
        if (takesId) Object::GenerateHashID();
        return vrv_cast<ScoreDef *>(before);
    }
    ScoreDef *scoreDef = takesId ? new ScoreDef() : NewBesideSequence<ScoreDef>(measure, "scoreDef");
    AddBefore(section, bar, scoreDef);
    return scoreDef;
}

void MusicXmlInput::RecordStaffChanges(pugi::xml_node node, const Measure *measure, int index, bool firstOfBar)
{
    assert(measure);

    // The part's staves, by their @n, in the part's order
    std::vector<int> staves;
    for (const Object *child : measure->GetChildren()) {
        if (child->Is(STAFF)) staves.push_back(vrv_cast<const Staff *>(child)->GetN());
    }
    // A key, meter or transposition with a number is its staff's alone, one without each staff's of the part; the
    // first a staff has in the bar is read, as the first part's is. A key or meter from the bar's first <attributes>
    // that says one, a transposition from any (MuseNote RC263: after a part's first, it was read nowhere)
    auto record = [&](pugi::xml_node change, pugi::xml_node musicxml::StaffChange::*field) {
        const int number = change.attribute("number").as_int();
        for (int i = 0; i < (int)staves.size(); ++i) {
            if ((number > 0) && (number != i + 1)) continue;
            pugi::xml_node &kept = m_staffChanges[index][staves.at(i)].*field;
            if (!kept) kept = change;
        }
    };
    if (firstOfBar) {
        for (pugi::xml_node key : node.children("key")) record(key, &musicxml::StaffChange::m_key);
        for (pugi::xml_node time : node.children("time")) record(time, &musicxml::StaffChange::m_time);
    }
    for (pugi::xml_node transpose : node.children("transpose")) {
        record(transpose, &musicxml::StaffChange::m_transpose);
    }
}

// A <transpose>'s steps and semitones, its octave change taken in, as readTranspose reads a part's first
static std::pair<int, int> TranspositionOf(pugi::xml_node transpose)
{
    const int octave = transpose.child("octave-change").text().as_int();
    return { transpose.child("diatonic").text().as_int() + 7 * octave,
        transpose.child("chromatic").text().as_int() + 12 * octave };
}

void MusicXmlInput::ResolveStaffChanges(Section *section, int staffCount)
{
    assert(section);

    if (m_staffChanges.empty()) return;

    // Two keys or meters are alike when they say the same: their elements, the meter's symbol, and whether shown
    auto alike = [](pugi::xml_node a, pugi::xml_node b) {
        for (const char *name : { "print-object", "symbol" }) {
            if (std::string(a.attribute(name).as_string()) != b.attribute(name).as_string()) return false;
        }
        pugi::xml_node x = a.first_child();
        pugi::xml_node y = b.first_child();
        for (; x && y; x = x.next_sibling(), y = y.next_sibling()) {
            if (std::string(x.name()) != y.name()) return false;
            if (std::string(x.text().as_string()) != y.text().as_string()) return false;
        }
        return !x && !y;
    };

    // The bar of each count, as the first part made it (a later part's staves were moved into it)
    std::map<int, Measure *> measureOf;
    for (Object *child : section->GetChildren()) {
        if (!child->Is(MEASURE)) continue;
        Measure *measure = vrv_cast<Measure *>(child);
        const auto count = m_measureCounts.find(measure);
        if (count != m_measureCounts.end()) measureOf.emplace(count->second, measure);
    }

    // The scoreDef before the bar of count [index]: the first part's score-wide one, the one standing there, or one
    // made there (none where no part has the bar)
    auto scoreDefBefore = [&](int index, const musicxml::ScoreWideChange *first) -> ScoreDef * {
        const auto measure = measureOf.find(index);
        if (measure == measureOf.end()) return NULL;
        ScoreDef *scoreDef = first ? first->m_scoreDef : NULL;
        if (!scoreDef) {
            Object *previous = section->GetPrevious(measure->second);
            if (previous && previous->Is(SCOREDEF)) scoreDef = vrv_cast<ScoreDef *>(previous);
        }
        if (!scoreDef) {
            scoreDef = new ScoreDef();
            section->InsertBefore(measure->second, scoreDef);
        }
        return scoreDef;
    };
    // The staffDef of staff [n] in [scoreDef]'s staffGrp, each made where there is none
    auto staffDefOf = [](ScoreDef *scoreDef, int n) -> StaffDef * {
        StaffGrp *staffGrp = vrv_cast<StaffGrp *>(scoreDef->GetFirst(STAFFGRP));
        if (!staffGrp) {
            staffGrp = new StaffGrp();
            scoreDef->AddChild(staffGrp);
        }
        StaffDef *staffDef = NULL;
        for (Object *child : staffGrp->GetChildren()) {
            if (child->Is(STAFFDEF) && (vrv_cast<StaffDef *>(child)->GetN() == n)) {
                staffDef = vrv_cast<StaffDef *>(child);
            }
        }
        if (!staffDef) {
            staffDef = new StaffDef();
            staffDef->SetN(n);
            staffGrp->AddChild(staffDef);
        }
        return staffDef;
    };
    // Each staff's transposition in effect: its first, taken when its first change is met, then each it changes to
    std::map<int, std::pair<int, int>> transpositions;

    // (ConvertKey and ReadMusicXMLMeterSig keep what they read for the bars read after: there are none now)
    KeySig *const currentKeySig = m_currentKeySig;
    const std::vector<int> meterCount = m_meterCount;
    const int meterUnit = m_meterUnit;

    for (const auto &[index, staves] : m_staffChanges) {
        const auto scoreWide = m_scoreWideChanges.find(index);
        const musicxml::ScoreWideChange *first = (scoreWide != m_scoreWideChanges.end()) ? &scoreWide->second : NULL;
        for (const bool isKey : { true, false }) {
            // Every staff's change, all alike: score-wide, as it was read from the file's first <part>
            bool any = false;
            bool everyStaffAlike = true;
            pugi::xml_node shared;
            for (int n = 1; n <= staffCount; ++n) {
                const auto staff = staves.find(n);
                const pugi::xml_node change = (staff == staves.end())
                    ? pugi::xml_node()
                    : (isKey ? staff->second.m_key : staff->second.m_time);
                if (change) any = true;
                if (!change || (shared && !alike(shared, change))) everyStaffAlike = false;
                if (!shared) shared = change;
            }
            if (!any || (everyStaffAlike && first)) continue;

            // Else each staff's own, in a staffDef of the bar's scoreDef. The first part's score-wide object goes
            // to the first of its staves it was read for (a copy to the others), so a staff that does not change
            // keeps its key or meter
            ScoreDef *scoreDef = scoreDefBefore(index, first);
            if (!scoreDef) {
                LogWarning("MusicXML import: a key or meter change in bar %d, which no part has", index + 1);
                continue;
            }
            // (That <part> is not read where it has no id or is not listed: the change is every staff's all the same.
            // It was lost: MuseNote RC614)
            if (everyStaffAlike) {
                if (isKey) {
                    scoreDef->AddChild(this->ConvertKey(shared));
                }
                else {
                    this->ReadMusicXMLMeterSig(shared, scoreDef);
                }
                continue;
            }
            Object *firstObject = first ? (isKey ? static_cast<Object *>(first->m_keySig) : first->m_meter) : NULL;
            const pugi::xml_node firstNode = first ? (isKey ? first->m_key : first->m_time) : pugi::xml_node();
            bool moved = false;
            for (const auto &[n, staffChange] : staves) {
                const pugi::xml_node change = isKey ? staffChange.m_key : staffChange.m_time;
                if (!change) continue;
                StaffDef *staffDef = staffDefOf(scoreDef, n);
                if (firstObject && (change == firstNode)) {
                    if (!moved) {
                        staffDef->AddChild(scoreDef->DetachChild(scoreDef->GetChildIndex(firstObject)));
                        moved = true;
                    }
                    else {
                        staffDef->AddChild(firstObject->Clone());
                    }
                }
                else if (isKey) {
                    staffDef->AddChild(this->ConvertKey(change));
                }
                else {
                    this->ReadMusicXMLMeterSig(change, staffDef);
                }
            }
        }

        // A change of transposition, each staff's own, written where it differs from the one in effect (a part's
        // <attributes> may say it again): in a staffDef of the bar's scoreDef, as a key of a staff's own is. It was
        // read nowhere, and the part played on at its first transposition (MuseNote RC263)
        for (const auto &[n, staffChange] : staves) {
            if (!staffChange.m_transpose) continue;
            const std::pair<int, int> transposition = TranspositionOf(staffChange.m_transpose);
            auto inEffect = transpositions.find(n);
            if (inEffect == transpositions.end()) {
                const ScoreDef *firstScoreDef = m_doc->GetFirstScoreDef();
                const StaffDef *initial = firstScoreDef ? firstScoreDef->GetStaffDef(n) : NULL;
                const int diat = (initial && initial->HasTransDiat()) ? initial->GetTransDiat() : 0;
                const int semi = (initial && initial->HasTransSemi()) ? initial->GetTransSemi() : 0;
                inEffect = transpositions.emplace(n, std::make_pair(diat, semi)).first;
            }
            if (inEffect->second == transposition) continue;
            ScoreDef *scoreDef = scoreDefBefore(index, first);
            if (!scoreDef) {
                LogWarning("MusicXML import: a transposition change in bar %d, which no part has", index + 1);
                continue;
            }
            StaffDef *staffDef = staffDefOf(scoreDef, n);
            staffDef->SetTransDiat(transposition.first);
            staffDef->SetTransSemi(transposition.second);
            inEffect->second = transposition;
        }
    }

    m_currentKeySig = currentKeySig;
    m_meterCount = meterCount;
    m_meterUnit = meterUnit;
}

void MusicXmlInput::ResetAccidentals(const KeySig *keySig)
{
    // inspired by KeySig::FillMap() but without the octave repetitions
    m_currentAccids.clear();
    for (int i = PITCHNAME_c; i <= PITCHNAME_b; i++) {
        m_currentAccids[static_cast<data_PITCHNAME>(i)] = { musicxml::Accidental() };
    }

    if (!keySig) return;

    const ListOfConstObjects &childList = keySig->GetList(); // make sure it's initialized
    if (!childList.empty()) {
        for (const Object *child : childList) {
            const KeyAccid *keyAccid = vrv_cast<const KeyAccid *>(child);
            assert(keyAccid);
            m_currentAccids[keyAccid->GetPname()]
                = { musicxml::Accidental(keyAccid->GetAccid(), keyAccid->GetGlyphName(), keyAccid->GetGlyphAuth()) };
        }
        return;
    }

    data_ACCIDENTAL_WRITTEN accidType = keySig->GetAccidType();
    for (int i = 0; i < keySig->GetAccidCount(true); ++i) {
        m_currentAccids[KeySig::GetAccidPnameAt(accidType, i)] = { musicxml::Accidental(accidType, "", "") };
    }
}

beamRend_FORM MusicXmlInput::ConvertBeamFanToForm(const std::string &value)
{
    if (value == "accel") return beamRend_FORM_acc;
    if (value == "none") return beamRend_FORM_norm;
    if (value == "rit") return beamRend_FORM_rit;

    return beamRend_FORM_NONE;
}

curvature_CURVEDIR MusicXmlInput::CombineCurvedir(curvature_CURVEDIR startDir, curvature_CURVEDIR stopDir)
{
    if (startDir == curvature_CURVEDIR_NONE) {
        return stopDir;
    }
    else if ((startDir != stopDir) && (stopDir != curvature_CURVEDIR_NONE)) {
        return curvature_CURVEDIR_mixed;
    }
    else {
        return startDir;
    }
}

//////////////////////////////////////////////////////////////////////////////
// String to attribute converters

data_ACCIDENTAL_WRITTEN MusicXmlInput::ConvertAccidentalToAccid(const std::string &value)
{
    static const std::map<std::string, data_ACCIDENTAL_WRITTEN> Accidental2Accid{ //
        { "sharp", ACCIDENTAL_WRITTEN_s }, //
        { "natural", ACCIDENTAL_WRITTEN_n }, //
        { "flat", ACCIDENTAL_WRITTEN_f }, //
        { "double-sharp", ACCIDENTAL_WRITTEN_x }, //
        { "sharp-sharp", ACCIDENTAL_WRITTEN_ss }, //
        { "flat-flat", ACCIDENTAL_WRITTEN_ff }, //
        { "natural-sharp", ACCIDENTAL_WRITTEN_ns }, //
        { "natural-flat", ACCIDENTAL_WRITTEN_nf }, //
        { "quarter-flat", ACCIDENTAL_WRITTEN_1qf }, //
        { "quarter-sharp", ACCIDENTAL_WRITTEN_1qs }, //
        { "three-quarters-flat", ACCIDENTAL_WRITTEN_3qf }, //
        { "three-quarters-sharp", ACCIDENTAL_WRITTEN_3qs }, //
        { "sharp-down", ACCIDENTAL_WRITTEN_sd }, //
        { "sharp-up", ACCIDENTAL_WRITTEN_su }, //
        { "natural-down", ACCIDENTAL_WRITTEN_nd }, //
        { "natural-up", ACCIDENTAL_WRITTEN_nu }, //
        { "flat-down", ACCIDENTAL_WRITTEN_fd }, //
        { "flat-up", ACCIDENTAL_WRITTEN_fu }, //
        { "double-sharp-down", ACCIDENTAL_WRITTEN_xd }, //
        { "double-sharp-up", ACCIDENTAL_WRITTEN_xu }, //
        { "flat-flat-down", ACCIDENTAL_WRITTEN_ffd }, //
        { "flat-flat-up", ACCIDENTAL_WRITTEN_ffu }, //
        { "triple-sharp", ACCIDENTAL_WRITTEN_ts }, //
        { "triple-flat", ACCIDENTAL_WRITTEN_tf }, //
        { "slash-quarter-sharp", ACCIDENTAL_WRITTEN_bms }, //
        { "slash-sharp", ACCIDENTAL_WRITTEN_ks }, //
        { "slash-flat", ACCIDENTAL_WRITTEN_bf }, //
        { "double-slash-flat", ACCIDENTAL_WRITTEN_bmf }, //
        { "sori", ACCIDENTAL_WRITTEN_sori }, //
        { "koron", ACCIDENTAL_WRITTEN_koron }, //
        { "other", ACCIDENTAL_WRITTEN_NONE }
    };

    const auto result = Accidental2Accid.find(value);
    if (result != Accidental2Accid.end()) {
        return result->second;
    }

    LogWarning("MusicXML import: Unsupported accidental value '%s'", value.c_str());
    return ACCIDENTAL_WRITTEN_NONE;
}

data_ACCIDENTAL_GESTURAL MusicXmlInput::ConvertAlterToAccid(const float value)
{
    static const std::map<float, data_ACCIDENTAL_GESTURAL> Alter2Accid{
        { -3, ACCIDENTAL_GESTURAL_tf }, //
        { -2.5, ACCIDENTAL_GESTURAL_ffd }, //
        { -2, ACCIDENTAL_GESTURAL_ff }, //
        { -1.5, ACCIDENTAL_GESTURAL_fd }, //
        { -1, ACCIDENTAL_GESTURAL_f }, //
        { -0.5, ACCIDENTAL_GESTURAL_fu }, //
        { 0, ACCIDENTAL_GESTURAL_n }, //
        { 0.5, ACCIDENTAL_GESTURAL_sd }, //
        { 1, ACCIDENTAL_GESTURAL_s }, //
        { 1.5, ACCIDENTAL_GESTURAL_su }, //
        { 2, ACCIDENTAL_GESTURAL_ss }, //
        { 2.5, ACCIDENTAL_GESTURAL_xu }, //
        { 3, ACCIDENTAL_GESTURAL_ts } // (MuseNote RC547: upstream has a second 2 here)
    };

    const auto result = Alter2Accid.find(value);
    if (result != Alter2Accid.end()) {
        return result->second;
    }

    return ACCIDENTAL_GESTURAL_NONE;
}

data_ARTICULATION MusicXmlInput::ConvertArticulations(const std::string &value)
{
    static const std::map<std::string, data_ARTICULATION> Articulations2Id{
        // articulations
        { "accent", ARTICULATION_acc }, //
        { "detached-legato", ARTICULATION_stacc }, //
        { "doit", ARTICULATION_doit }, //
        { "falloff", ARTICULATION_fall }, //
        { "plop", ARTICULATION_plop }, //
        { "scoop", ARTICULATION_scoop }, //
        { "soft-accent", ARTICULATION_acc_soft }, //
        { "spiccato", ARTICULATION_spicc }, //
        { "staccatissimo", ARTICULATION_stacciss }, //
        { "staccato", ARTICULATION_stacc }, //
        { "strong-accent", ARTICULATION_marc }, //
        { "tenuto", ARTICULATION_ten }, //
        // technical
        { "bend", ARTICULATION_bend }, //
        { "double-tongue", ARTICULATION_dbltongue }, //
        { "down-bow", ARTICULATION_dnbow }, //
        { "fingernails", ARTICULATION_fingernail }, //
        { "harmonic", ARTICULATION_harm }, //
        { "heel", ARTICULATION_heel }, //
        { "open-string", ARTICULATION_open }, //
        { "snap-pizzicato", ARTICULATION_snap }, //
        { "stopped", ARTICULATION_stop }, //
        { "toe", ARTICULATION_toe }, //
        { "triple-tongue", ARTICULATION_trpltongue }, //
        { "up-bow", ARTICULATION_upbow } //
    };

    const auto result = Articulations2Id.find(value);
    if (result != Articulations2Id.end()) {
        return result->second;
    }

    return ARTICULATION_NONE;
}

data_BARRENDITION MusicXmlInput::ConvertStyleToRend(const std::string &value, const bool repeat)
{
    if (value == "dashed") return BARRENDITION_dashed;
    if (value == "dotted") return BARRENDITION_dotted;
    if (value == "light-light") return BARRENDITION_dbl;
    if (value == "heavy-heavy") return BARRENDITION_dblheavy;
    if ((value == "light-heavy") && !repeat) return BARRENDITION_end;
    if (value == "heavy") return BARRENDITION_heavy;
    if (value == "none") return BARRENDITION_invis;
    if ((value == "heavy-light") && repeat) return BARRENDITION_rptstart;
    // if (value == "") return BARRENDITION_rptboth;
    if ((value == "light-heavy") && repeat) return BARRENDITION_rptend;
    if (value == "regular") return BARRENDITION_single;
    if (value == "short") return BARRENDITION_single;
    if (value == "tick") return BARRENDITION_single;
    LogWarning("MusicXML import: Unsupported bar-style '%s'", value.c_str());
    return BARRENDITION_NONE;
}

data_BOOLEAN MusicXmlInput::ConvertWordToBool(const std::string &value)
{
    if (value == "yes") return BOOLEAN_true;
    if (value == "no") return BOOLEAN_false;

    return BOOLEAN_NONE;
}

data_DURATION MusicXmlInput::ConvertTypeToDur(const std::string &value)
{
    static const std::map<std::string, data_DURATION> Type2Dur{
        { "maxima", DURATION_maxima }, // this is a mensural MEI value
        { "long", DURATION_long }, // mensural MEI value longa isn't supported
        { "breve", DURATION_breve }, //
        { "whole", DURATION_1 }, //
        { "half", DURATION_2 }, //
        { "quarter", DURATION_4 }, //
        { "eighth", DURATION_8 }, //
        { "16th", DURATION_16 }, //
        { "32nd", DURATION_32 }, //
        { "64th", DURATION_64 }, //
        { "128th", DURATION_128 }, //
        { "256th", DURATION_256 }, //
        { "512th", DURATION_512 }, //
        { "1024th", DURATION_1024 } //
    };

    const auto result = Type2Dur.find(value);
    if (result != Type2Dur.end()) {
        return result->second;
    }

    LogWarning("MusicXML import: Unsupported note-type-value '%s'", value.c_str());
    return DURATION_NONE;
}

repeatMarkLog_FUNC MusicXmlInput::ConvertJumpType(const std::string &value)
{
    static const std::map<std::string, repeatMarkLog_FUNC> Name2Jump{
        { "coda", repeatMarkLog_FUNC_coda }, //
        { "segno", repeatMarkLog_FUNC_segno }, //
    };

    const auto result = Name2Jump.find(value);
    if (result != Name2Jump.end()) {
        return result->second;
    }

    return repeatMarkLog_FUNC_NONE;
}

data_TEXTRENDITION MusicXmlInput::ConvertEnclosure(const std::string &value)
{
    static const std::map<std::string, data_TEXTRENDITION> Enclosure2Id{
        { "rectangle", TEXTRENDITION_box }, //
        { "square", TEXTRENDITION_box }, //
        { "oval", TEXTRENDITION_circle }, //
        { "circle", TEXTRENDITION_circle }, //
        { "triangle", TEXTRENDITION_tbox }, //
        { "diamond", TEXTRENDITION_dbox }, //
        { "none", TEXTRENDITION_none } //
    };

    const auto result = Enclosure2Id.find(value);
    if (result != Enclosure2Id.end()) {
        return result->second;
    }

    return TEXTRENDITION_NONE;
}

std::u32string MusicXmlInput::ConvertTypeToVerovioText(const std::string &value)
{
    static const std::map<std::string, std::u32string> Type2VerovioText{
        { "breve", U"\xECA0" }, //
        { "whole", U"\xECA2" }, //
        { "half", U"\xECA3" }, //
        { "quarter", U"\xECA5" }, //
        { "eighth", U"\xECA7" }, //
        { "16th", U"\xECA9" }, //
        { "32nd", U"\xECAB" }, //
        { "64th", U"\xECAD" }, //
        { "128th", U"\xECAF" }, //
        { "256th", U"\xECB1" }, //
        { "512th", U"\xECB3" }, //
        { "1024th", U"\xECB5" } //
    };

    const auto result = Type2VerovioText.find(value);
    if (result != Type2VerovioText.end()) {
        return result->second;
    }

    LogWarning("MusicXML import: Unsupported type '%s'", value.c_str());
    return std::u32string();
}

data_HEADSHAPE MusicXmlInput::ConvertNotehead(const std::string &value)
{
    static const std::map<std::string, data_HEADSHAPE_list> Notehead2Id{
        { "slash", HEADSHAPE_list_slash }, //
        { "triangle", HEADSHAPE_list_isotriangle }, //
        { "diamond", HEADSHAPE_list_diamond }, //
        { "square", HEADSHAPE_list_square }, //
        { "cross", HEADSHAPE_list_plus }, //
        { "x", HEADSHAPE_list_x }, //
        { "inverted triangle", HEADSHAPE_list_slash }, //
        { "arrow down", HEADSHAPE_list_slash }, //
        { "arrow up", HEADSHAPE_list_slash }, //
        { "circle dot", HEADSHAPE_list_circle } //
    };

    data_HEADSHAPE hs;
    // MEI has no circle-x list value. U+E0B3 (noteheadCircleX) is the glyph Verovio actually draws.
    if (value == "circle-x") {
        hs.SetHexnum(SMUFL_E0B3_noteheadCircleX);
        return hs;
    }

    const auto result = Notehead2Id.find(value);
    if (result != Notehead2Id.end()) {
        hs.SetHeadShapeList(result->second);
    }
    return hs;
}

data_LINESTARTENDSYMBOL MusicXmlInput::ConvertLineEndSymbol(const std::string &value)
{
    static const std::map<std::string, data_LINESTARTENDSYMBOL> LineEndSymbol2Id{
        { "up", LINESTARTENDSYMBOL_angleup }, //
        { "down", LINESTARTENDSYMBOL_angledown }, //
        { "arrow", LINESTARTENDSYMBOL_arrow }, //
        { "Hauptstimme", LINESTARTENDSYMBOL_H }, //
        { "Nebenstimme", LINESTARTENDSYMBOL_N }, //
        { "none", LINESTARTENDSYMBOL_none }, //
        { "plain", LINESTARTENDSYMBOL_NONE } //
    };

    const auto result = LineEndSymbol2Id.find(value);
    if (result != LineEndSymbol2Id.end()) {
        return result->second;
    }

    return LINESTARTENDSYMBOL_NONE;
}

data_MIDIVALUE MusicXmlInput::ConvertDynamicsToMidiVal(const float dynamics)
{
    if (dynamics > 0.0) {
        int mididynam = int(dynamics * 90.0 / 100.0 + 0.5);
        return std::max(1, std::min(127, mididynam));
    }
    return 0;
}

data_PITCHNAME MusicXmlInput::ConvertStepToPitchName(const std::string &value)
{
    static const std::map<std::string, data_PITCHNAME> Step2PitchName{
        { "C", PITCHNAME_c }, //
        { "D", PITCHNAME_d }, //
        { "E", PITCHNAME_e }, //
        { "F", PITCHNAME_f }, //
        { "G", PITCHNAME_g }, //
        { "A", PITCHNAME_a }, //
        { "B", PITCHNAME_b } //
    };

    const auto result = Step2PitchName.find(value);
    if (result != Step2PitchName.end()) {
        return result->second;
    }

    LogWarning("MusicXML import: Unsupported step value '%s'", value.c_str());
    return PITCHNAME_NONE;
}

curvature_CURVEDIR MusicXmlInput::InferCurvedir(const pugi::xml_node slurOrTie)
{
    const std::string orientation = slurOrTie.attribute("orientation").as_string();
    if (orientation == "over") return curvature_CURVEDIR_above;
    if (orientation == "under") return curvature_CURVEDIR_below;

    const std::string placement = slurOrTie.attribute("placement").as_string();
    if (placement == "above") return curvature_CURVEDIR_above;
    if (placement == "below") return curvature_CURVEDIR_below;

    return curvature_CURVEDIR_NONE;
}

fermataVis_SHAPE MusicXmlInput::ConvertFermataShape(const std::string &value)
{
    static const std::map<std::string, fermataVis_SHAPE> FermataShape2Id{
        { "normal", fermataVis_SHAPE_curved }, //
        { "angled", fermataVis_SHAPE_angular }, //
        { "square", fermataVis_SHAPE_square }, //
        { "double-angled", fermataVis_SHAPE_angular }, //
        { "double-square", fermataVis_SHAPE_square } //
    };

    const auto result = FermataShape2Id.find(value);
    if (result != FermataShape2Id.end()) {
        return result->second;
    }

    return fermataVis_SHAPE_NONE;
}

pedalLog_DIR MusicXmlInput::ConvertPedalTypeToDir(const std::string &value)
{
    static const std::map<std::string, pedalLog_DIR> PedalType2Dir{
        { "start", pedalLog_DIR_down }, //
        { "stop", pedalLog_DIR_up }, //
        { "sostenuto", pedalLog_DIR_down }, //
        { "change", pedalLog_DIR_bounce } //
    };

    const auto result = PedalType2Dir.find(value);
    if (result != PedalType2Dir.end()) {
        return result->second;
    }

    LogWarning("MusicXML import: Unsupported type '%s' for pedal", value.c_str());
    return pedalLog_DIR_NONE;
}

sylLog_CON MusicXmlInput::ConvertElisionToCon(const pugi::xml_node elision)
{
    // The content of <elision> is printed between the two syllables it joins
    static const std::map<std::string, sylLog_CON> Elision2Con{
        { "\u00A0", sylLog_CON_s }, // no-break space
        { "-", sylLog_CON_d }, // hyphen-minus
        { "\u2010", sylLog_CON_d }, // hyphen
        { "_", sylLog_CON_u }, // low line
        { "~", sylLog_CON_t }, // tilde - not rendered
        { "\u02DC", sylLog_CON_t }, // small tilde - not rendered
        { "^", sylLog_CON_c }, // circumflex accent - not rendered
        { "\u02C6", sylLog_CON_c }, // modifier letter circumflex accent - not rendered
        { "\u02C7", sylLog_CON_v }, // caron - not rendered
        { "\u2040", sylLog_CON_i }, // character tie - not rendered
        { "\u2054", sylLog_CON_i }, // inverted undertie - not rendered
        { "\u203F", sylLog_CON_b } // undertie
    };

    static const std::map<std::string, sylLog_CON> Smufl2Con{
        { "lyricsHyphenBaseline", sylLog_CON_d }, //
        { "lyricsHyphenBaselineNonBreaking", sylLog_CON_d }, //
        { "lyricsElisionNarrow", sylLog_CON_b }, //
        { "lyricsElision", sylLog_CON_b }, //
        { "lyricsElisionWide", sylLog_CON_b } //
    };

    const std::string value = elision.text().as_string();

    // If there's no content, check for a @smufl attribute
    if (value.empty()) {
        const std::string glyph = elision.attribute("smufl").as_string();
        if (glyph.empty()) return sylLog_CON_b;

        const auto glyphResult = Smufl2Con.find(glyph);
        if (glyphResult != Smufl2Con.end()) {
            return glyphResult->second;
        }

        LogWarning("MusicXML import: Unsupported elision glyph '%s'", glyph.c_str());
        return sylLog_CON_b;
    }

    const auto result = Elision2Con.find(value);
    if (result != Elision2Con.end()) {
        return result->second;
    }

    LogWarning("MusicXML import: Unsupported elision symbol '%s'", value.c_str());
    return sylLog_CON_b;
}

tupletVis_NUMFORMAT MusicXmlInput::ConvertTupletNumberValue(const std::string &value)
{
    if (value == "actual") return tupletVis_NUMFORMAT_count;
    if (value == "both") return tupletVis_NUMFORMAT_ratio;
    return tupletVis_NUMFORMAT_NONE;
}

std::string MusicXmlInput::ConvertAlterToSymbol(const std::string &value, bool plusMinus)
{
    static const std::map<std::string, std::string> Alter2Symbol{
        { "-2", "𝄫" }, //
        { "-1", "♭" }, //
        { "0", "♮" }, //
        { "1", "♯" }, //
        { "2", "𝄪" } //
    };

    static const std::map<std::string, std::string> Alter2PlusMinus{
        { "-2", "--" }, //
        { "-1", "-" }, //
        { "0", "" }, //
        { "1", "+" }, //
        { "2", "++" } //
    };

    if (plusMinus) {
        const auto result = Alter2PlusMinus.find(value);
        if (result != Alter2PlusMinus.end()) {
            return result->second;
        }
    }
    else {
        const auto result = Alter2Symbol.find(value);
        if (result != Alter2Symbol.end()) {
            return result->second;
        }
    }

    return std::string();
}

std::string MusicXmlInput::ConvertKindToSymbol(const std::string &value)
{
    static const std::map<std::string, std::string> Kind2Symbol{
        { "major", "" }, // Use no symbol to avoid ambiguity of "C△".
        { "minor", "-" }, //
        { "augmented", "+" }, //
        { "diminished", "°" }, //
        { "dominant", "7" }, //
        { "major-seventh", "△7" }, //
        { "minor-seventh", "-7" }, //
        { "diminished-seventh", "°7" }, //
        { "augmented-seventh", "+7" }, //
        { "half-diminished", "ø" }, //
        { "major-minor", "-△7" }, //
        { "major-sixth", "6" }, //
        { "minor-sixth", "-6" }, //
        { "dominant-ninth", "9" }, //
        { "major-ninth", "△9" }, //
        { "minor-ninth", "-9" }, //
        { "dominant-11th", "11" }, //
        { "major-11th", "△11" }, //
        { "minor-11th", "-11" }, //
        { "dominant-13th", "13" }, //
        { "major-13th", "△13" }, //
        { "minor-13th", "-13" }, //
        { "suspended-second", "sus2" }, //
        { "suspended-fourth", "sus4" }, //
        // Skipping "functional sixths": Neapolitan, Italian, French, German.
        // Skipping pedal (pedal-point bass)
        { "power", "5" } //
        // Skipping Tristan
    };

    const auto result = Kind2Symbol.find(value);
    if (result != Kind2Symbol.end()) {
        return result->second;
    }

    return std::string();
}

std::string MusicXmlInput::ConvertKindToText(const std::string &value)
{
    static const std::map<std::string, std::string> Kind2Text{
        { "major", "" }, //
        { "minor", "m" }, //
        { "augmented", "aug" }, //
        { "diminished", "dim" }, //
        { "dominant", "7" }, //
        { "major-seventh", "Maj7" }, //
        { "minor-seventh", "m7" }, //
        { "diminished-seventh", "dim7" }, //
        { "augmented-seventh", "aug7" }, //
        { "half-diminished", "m7♭5" }, //
        { "major-minor", "mMaj7" }, //
        { "major-sixth", "6" }, //
        { "minor-sixth", "m6" }, //
        { "dominant-ninth", "9" }, //
        { "major-ninth", "Maj9" }, //
        { "minor-ninth", "m9" }, //
        { "dominant-11th", "11" }, //
        { "major-11th", "Maj11" }, //
        { "minor-11th", "m11" }, //
        { "dominant-13th", "13" }, //
        { "major-13th", "Maj13" }, //
        { "minor-13th", "m13" }, //
        { "suspended-second", "sus2" }, //
        { "suspended-fourth", "sus4" }, //
        // Skipping "functional sixths": Neapolitan, Italian, French, German.
        // Skipping pedal (pedal-point bass)
        { "power", "5" } //
        // Skipping Tristan
    };

    const auto result = Kind2Text.find(value);
    if (result != Kind2Text.end()) {
        return result->second;
    }

    return std::string();
}

std::string MusicXmlInput::ConvertDegreeToText(pugi::xml_node harmony)
{
    // Maps <kind> values to the first interval that can get an "add" prefix
    static const std::map<std::string, int> Kind2FirstAddable{
        { "major", 9 }, //
        { "minor", 9 }, //
        { "augmented", 9 }, //
        { "diminished", 9 }, //
        { "dominant", 11 }, //
        { "major-seventh", 11 }, //
        { "minor-seventh", 11 }, //
        { "diminished-seventh", 11 }, //
        { "augmented-seventh", 11 }, //
        { "half-diminished", 11 }, //
        { "major-minor", 11 }, //
        { "major-sixth", 11 }, //
        { "minor-sixth", 11 },

        // Skipping "dominant-ninth", "major-ninth" and "minor-ninth". An
        // additional 13 would not get an "add", implying to omit the 11, as the
        // 11 is regularly omitted anyway. Compare:
        //   https://music.stackexchange.com/questions/3732/

        // Skipping "dominant-11th", "major-11th" and "minor-11th".
        // 13 would no longer get an "add".

        // Skipping "dominant-13th", "major-13th" and "minor-13th". Nothing to
        // add anyway.

        { "suspended-second", 11 }, //
        { "suspended-fourth", 9 }, //

        // Skipping "functional sixths": Neapolitan, Italian, French, German.
        // Skipping pedal (pedal-point bass)

        { "power", 7 } //

        // Skipping Tristan
    };

    std::string degreeText = "";

    for (pugi::xml_node degree : harmony.children("degree")) {
        // A degree kept from printing (MusicXML: "when it has already taken into account in the text attribute of the
        // kind element") is not printed again: Dolet's files spell "7sus" and keep its added 7 so (MuseNote RC232).
        if (std::string(degree.attribute("print-object").value()) == "no") continue;

        if (degreeText == "") {
            degreeText = "(";
        }

        pugi::xml_node typeNode = degree.child("degree-type");
        const std::string type = typeNode.text().as_string();
        pugi::xml_node valueNode = degree.child("degree-value");
        if (!valueNode) {
            // <degree-value> is required. Signal something is missing.
            degreeText += "?";
            continue;
        }
        const std::string degreeValue = valueNode.text().as_string();

        if (typeNode.attribute("text")) {
            degreeText += typeNode.attribute("text").as_string();
        }
        else {
            if (type == "subtract") {
                degreeText += "no";
            }
            else if (type == "add") {
                const std::string kind = harmony.child("kind").text().as_string();
                const auto result = Kind2FirstAddable.find(kind);

                if (result != Kind2FirstAddable.end()) {
                    int firstAddable = result->second;
                    if (ToInt(degreeValue).value_or(0) >= firstAddable) {
                        degreeText += "add";
                    }
                }
            }
        }

        pugi::xml_node alterNode = degree.child("degree-alter");
        const std::string alter = alterNode.text().as_string();
        // degree-alter value of 0 is not rendered as natural, it's omitted.
        // (<degree-alter> is a required element, so assume it's there.)
        if (alter != "0") {
            const std::string plusMinus = alterNode.attribute("plus-minus").as_string();
            degreeText += ConvertAlterToSymbol(alter, plusMinus == "yes");
        }
        degreeText += degreeValue;
    }

    if (degreeText != "") {
        degreeText += ")";
    }

    return degreeText;
}

std::string MusicXmlInput::ConvertFigureGlyph(const std::string &value)
{
    static const std::map<std::string, std::string> FigureGlyphMap{
        { "sharp", "♯" }, //
        { "flat", "♭" }, //
        { "natural", "♮" }, //
        { "double-sharp", "𝄪" }, //
        { "flat-flat", "𝄫" }, //
        { "sharp-sharp", "♯♯" }, //
        { "backslash", "\xE2\x83\xA5" }, // utf-8 byte encoding for non-spacing backslash U+20E5
        { "slash", "\xCC\xB8" }, // utf-8 byte encoding for non-spacing slash U+0338
        { "cross", "+" } //
    };

    const auto result = FigureGlyphMap.find(value);
    if (result != FigureGlyphMap.end()) {
        return result->second;
    }

    return std::string();
}

bool MusicXmlInput::MeasureInExistingSection(const Measure *measure) const
{
    for (const auto &section : m_sections) {
        for (Measure *sectionMeasure : section.second) {
            if (sectionMeasure->GetID() == measure->GetID()) return true;
        }
    }
    return false;
}

void MusicXmlInput::SetFermataExternalSymbols(Fermata *fermata, const std::string &shape)
{
    // When MEI adds support for all of these shapes, this can be merged with ConvertFermataShape()
    static const std::map<std::string, std::string> fermataExtSymbolsAbove = { { "double-angled", "U+E4C2" },
        { "double-square", "U+E4C8" }, { "double-dot", "U+E4CA" }, { "half-curve", "U+E4CC" }, { "curlew", "U+E4D6" } };
    static const std::map<std::string, std::string> fermataExtSymbolsBelow = { { "double-angled", "U+E4C3" },
        { "double-square", "U+E4C9" }, { "double-dot", "U+E4CB" }, { "half-curve", "U+E4CD" }, { "curlew", "U+E4D6" } };

    if (const auto result = fermataExtSymbolsBelow.find(shape);
        (fermata->GetForm() == fermataVis_FORM_inv) && (result != fermataExtSymbolsBelow.end())) {
        AttModule::SetExternalsymbols(fermata, "glyph.num", result->second);
        AttModule::SetExternalsymbols(fermata, "glyph.auth", "smufl");
    }
    else if (const auto result = fermataExtSymbolsAbove.find(shape); result != fermataExtSymbolsAbove.end()) {
        AttModule::SetExternalsymbols(fermata, "glyph.num", result->second);
        AttModule::SetExternalsymbols(fermata, "glyph.auth", "smufl");
    }
}

void MusicXmlInput::ShapeFermata(Fermata *fermata, pugi::xml_node node)
{
    assert(fermata);

    // color
    fermata->SetColor(node.attribute("color").as_string());
    // shape
    fermata->SetShape(ConvertFermataShape(node.text().as_string()));
    // form and place
    if (HasAttributeWithValue(node, "type", "inverted")) {
        fermata->SetForm(fermataVis_FORM_inv);
        fermata->SetPlace(STAFFREL_below);
    }
    else if (HasAttributeWithValue(node, "type", "upright")) {
        fermata->SetForm(fermataVis_FORM_norm);
        fermata->SetPlace(STAFFREL_above);
    }
    this->SetFermataExternalSymbols(fermata, node.text().as_string());
}

bool MusicXmlInput::IsMultirestMeasure(int index) const
{
    for (const auto &multiRest : m_multiRests) {
        if (index <= multiRest.first) return false;
        if (index <= multiRest.second) return true;
    }
    return false;
}

std::pair<std::vector<int>, int> MusicXmlInput::GetMeterSigGrpValues(const pugi::xml_node &node, MeterSigGrp *parent)
{
    pugi::xpath_node_set beats = node.select_nodes("beats");
    pugi::xpath_node_set beat_type = node.select_nodes("beat-type");
    int maxUnit = 0;
    std::vector<int> meterCounts;
    for (auto iter1 = beats.begin(), iter2 = beat_type.begin(); (iter1 != beats.end()) && (iter2 != beat_type.end());
        ++iter1, ++iter2) {
        // Process current beat/beat-type combination and add it to the meterSigGrp
        MeterSig *meterSig = new MeterSig();
        data_METERCOUNT_pair count = meterSig->AttMeterSigLog::StrToMetercountPair(iter1->node().text().as_string());
        meterSig->SetCount(count);
        int currentUnit = iter2->node().text().as_int();
        meterSig->SetUnit(currentUnit);
        parent->AddChild(meterSig);
        // (one over 0 has no length: nothing is counted by it. It was divided by: MuseNote RC653)
        if (currentUnit <= 0) continue;
        std::vector<int> currentCount;
        std::tie(currentCount, std::ignore) = meterSig->GetCount();
        // Process meterCount and meterUnit based on current/previous beats
        if (maxUnit == 0) maxUnit = currentUnit;
        if (maxUnit == currentUnit) {
            meterCounts.insert(meterCounts.end(), currentCount.begin(), currentCount.end());
        }
        else if (maxUnit > currentUnit) {
            int ratio = maxUnit / currentUnit;
            std::transform(currentCount.begin(), currentCount.end(), currentCount.begin(),
                [&ratio](int elem) -> int { return elem * ratio; });
            meterCounts.insert(meterCounts.end(), currentCount.begin(), currentCount.end());
        }
        else if (maxUnit < currentUnit) {
            int ratio = currentUnit / maxUnit;
            std::transform(meterCounts.begin(), meterCounts.end(), meterCounts.begin(),
                [&ratio](int elem) -> int { return elem * ratio; });
            meterCounts.insert(meterCounts.end(), currentCount.begin(), currentCount.end());
            maxUnit = currentUnit;
        }
    }

    return { meterCounts, maxUnit };
}

int MusicXmlInput::GetMrestMeasuresCountBeforeIndex(int index) const
{
    int count = 0;
    for (const auto &multiRest : m_multiRests) {
        if (index <= multiRest.first) break;
        count += multiRest.second - multiRest.first;
    }
    return count;
}

std::string MusicXmlInput::GetOrnamentGlyphNumber(int attributes) const
{
    static std::map<int, std::string> precomposedNames = {
        { APPR_Above | FORM_Inverted, "U+E5C6" }, { APPR_Below | FORM_Inverted, "U+E5B5" },
        { APPR_Above | FORM_Normal, "U+E5C7" }, { APPR_Below | FORM_Normal, "U+E5B8" },
        { FORM_Inverted | DEP_Above, "U+E5BB" }, { FORM_Inverted | DEP_Below, "U+E5C8" }

        // these values need to be matched with proper SMuFL codes first
        /*, { FORM_Normal | DEP_Above, "U+????" },
        { FORM_Normal | DEP_Below, "U+????" }, { APPR_Above | FORM_Normal | DEP_Above, "U+????" },
        { APPR_Above | FORM_Normal | DEP_Above, "U+????" }, { APPR_Above | FORM_Normal | DEP_Below, "U+????" },
        { APPR_Below | FORM_Normal | DEP_Above, "U+????" }, { APPR_Below | FORM_Normal | DEP_Below, "U+????" },
        { APPR_Above | FORM_Inverted | DEP_Above, "U+????" }, { APPR_Above | FORM_Inverted | DEP_Below, "U+????" },
        { APPR_Below | FORM_Inverted | DEP_Above, "U+????" }, { APPR_Below | FORM_Inverted | DEP_Below, "U+????" }*/
    };

    return precomposedNames.end() != precomposedNames.find(attributes) ? precomposedNames[attributes] : "";
}

void MusicXmlInput::SetChordStaff(Layer *layer)
{
    // if all notes in the chord have @staff attribute set one for the chord as well
    Chord *chord = vrv_cast<Chord *>(m_elementStackMap.at(layer).back());
    if (!chord) return;

    const ArrayOfObjects &children = chord->GetChildren();
    auto it = find_if(children.begin(), children.end(), [](Object *object) {
        if (!object->Is(NOTE)) return false;
        Note *note = vrv_cast<Note *>(object);
        return !note->HasStaff();
    });
    if (it != chord->GetChildren().end()) return;

    // if all notes have @staff attribute, but it's not the same staff at least of one note - leave it as is
    const auto chordStaff = vrv_cast<Note *>(chord->GetFirst(NOTE))->GetStaff();
    it = find_if(children.begin(), children.end(), [&chordStaff](Object *object) {
        if (!object->Is(NOTE)) return false;
        Note *note = vrv_cast<Note *>(object);
        return (chordStaff != note->GetStaff());
    });
    if (it != chord->GetChildren().end()) return;

    // Now that we're sure that cross-staff is the same for all notes, we can set it to chord and clear of notes
    chord->SetStaff(chordStaff);
    for_each(children.begin(), children.end(), [](Object *object) {
        if (!object->Is(NOTE)) return;
        Note *note = vrv_cast<Note *>(object);
        note->ResetStaffIdent();
    });
}

int MusicXmlInput::PitchToMidi(const std::string &step, int alter, int octave)
{
    if (step.empty() || step[0] < 'A' || step[0] > 'G') return 0;

    // Distance in semitones from the octave's starting C to the given step
    //                                 A   B  C  D  E  F  G
    static const int octaveStart[] = { 9, 11, 0, 2, 4, 5, 7 };
    const int semitones = octave * 12 + octaveStart[step[0] - 'A'] + alter; // semitones from C0
    return semitones + 12; // MIDI note C4 = 60
}

void MusicXmlInput::MidiToPitch(int midi, std::string &step, int &alter, int &octave)
{
    const int semitones = midi - 12; // C0 = 0

    // 12 notes in an octave.  Ignore enharmonics, prefer B flat over A sharp.
    static const std::pair<const char *, int> octaveNotes[] = { { "C", 0 }, { "C", 1 }, { "D", 0 }, { "D", 1 },
        { "E", 0 }, { "F", 0 }, { "F", 1 }, { "G", 0 }, { "G", 1 }, { "A", 0 }, { "B", -1 }, { "B", 0 } };
    static_assert(sizeof(octaveNotes) / sizeof(octaveNotes[0]) == 12);

    octave = semitones / 12;
    step = octaveNotes[semitones % 12].first;
    alter = octaveNotes[semitones % 12].second;
}

//----------------------------------------------------------------------------
// The signs of the sounds a page would not show
//----------------------------------------------------------------------------

// A note with no <accidental> is given the sound its <alter> says (ReadMusicXmlNote), and nothing is drawn for it:
// its page reads another note than the one that is heard. WriteSignsOfSound writes, on the accidental object every
// pitched note already has, the sign a reader of the page expects. Bar by bar; in a bar staff by staff; on a staff
// voice by voice, each from left to right, the notes of a chord in their order. A line (a staff, a voice, a pitch name,
// an octave) reads as its staff's own key at the start of a bar, and as the last sign written on it after that. A note
// whose line reads otherwise than it sounds gets the sign of its sound, and the sign then holds for the rest of the
// bar: the first note gets it, later ones are covered, one that goes back gets its own. Besides:
//  - a note a drawn tie holds (from a note of its line and its sound) reads as that note, unless a sign before it on
//    its line in its bar says another sound;
//  - a note that sounds as its own voice reads it gets its sign when another voice of its staff shows a sign of
//    another sound on its line in the bar, unless a tie holds it;
//  - two notes of a chord that sound otherwise on one line each get their sign, unless a note of the chord on the
//    line shows that sound already;
//  - a note that is not printed, has not exactly one accidental object, or sounds as no sign says (a quarter tone),
//    is left as it is.
// No object is built or removed: no id moves, and no sound changes.

namespace {

// A written sign the engine reads no sound from (a quarter tone): a sign all the same, which says no sound a note can
// have.
constexpr int kUnknownSign = 1 << 20;

std::optional<int> AlterOfWritten(data_ACCIDENTAL_WRITTEN accid)
{
    switch (accid) {
        case ACCIDENTAL_WRITTEN_n: return 0;
        case ACCIDENTAL_WRITTEN_s: return 1;
        case ACCIDENTAL_WRITTEN_f: return -1;
        case ACCIDENTAL_WRITTEN_ss:
        case ACCIDENTAL_WRITTEN_x: return 2;
        case ACCIDENTAL_WRITTEN_ff: return -2;
        case ACCIDENTAL_WRITTEN_ts: return 3; // (three, here and below: MuseNote RC547)
        case ACCIDENTAL_WRITTEN_tf: return -3;
        default: return std::nullopt;
    }
}

std::optional<int> AlterOfGestural(data_ACCIDENTAL_GESTURAL accid)
{
    switch (accid) {
        case ACCIDENTAL_GESTURAL_n: return 0;
        case ACCIDENTAL_GESTURAL_s: return 1;
        case ACCIDENTAL_GESTURAL_f: return -1;
        case ACCIDENTAL_GESTURAL_ss: return 2;
        case ACCIDENTAL_GESTURAL_ff: return -2;
        case ACCIDENTAL_GESTURAL_ts: return 3;
        case ACCIDENTAL_GESTURAL_tf: return -3;
        default: return std::nullopt;
    }
}

// The sign of a sound: a double sharp is written x (ss written is drawn as two sharps)
data_ACCIDENTAL_WRITTEN SignOf(int alter)
{
    switch (alter) {
        case 0: return ACCIDENTAL_WRITTEN_n;
        case 1: return ACCIDENTAL_WRITTEN_s;
        case -1: return ACCIDENTAL_WRITTEN_f;
        case 2: return ACCIDENTAL_WRITTEN_x;
        case -2: return ACCIDENTAL_WRITTEN_ff;
        case 3: return ACCIDENTAL_WRITTEN_ts;
        case -3: return ACCIDENTAL_WRITTEN_tf;
        default: return ACCIDENTAL_WRITTEN_NONE;
    }
}

using KeyAlters = std::map<data_PITCHNAME, int>;

// What a key signature does to each pitch name: its own key accidentals, or its count of sharps or flats, where every
// one after the seventh alters a step a second time. A count the engine cannot draw is no key.
KeyAlters KeyOf(const KeySig *keySig)
{
    KeyAlters alters;
    bool own = false;
    for (const Object *child : keySig->GetChildren()) {
        if (!child->Is(KEYACCID)) continue;
        const KeyAccid *keyAccid = vrv_cast<const KeyAccid *>(child);
        if (!keyAccid->HasPname()) continue;
        own = true;
        // (one with no sign, or a sign that says no sound, alters nothing)
        alters[keyAccid->GetPname()] = AlterOfWritten(keyAccid->GetAccid()).value_or(0);
    }
    if (own || !keySig->HasSig()) return alters;
    const int count = keySig->GetSig().first;
    const data_ACCIDENTAL_WRITTEN type = keySig->GetSig().second;
    if (count <= 0 || count > 12 || (type != ACCIDENTAL_WRITTEN_s && type != ACCIDENTAL_WRITTEN_f)) return alters;
    for (int i = 0; i < 7; ++i) {
        const int times = count / 7 + ((i < count % 7) ? 1 : 0);
        if (times > 0) alters[KeySig::GetAccidPnameAt(type, i)] = (type == ACCIDENTAL_WRITTEN_s) ? times : -times;
    }
    return alters;
}

// The key a score or staff definition says by itself (a key signature of its own), or none
std::optional<KeyAlters> OwnKeyOf(const Object *def)
{
    for (const Object *child : def->GetChildren()) {
        if (child->Is(KEYSIG)) return KeyOf(vrv_cast<const KeySig *>(child));
    }
    return std::nullopt;
}

// One note of the page, as a reader of it meets it
struct PageNote {
    Note *note;
    data_PITCHNAME pname;
    int oct;
    int staff;
    std::string voice;
    const Chord *chord;
    bool printed;
    // Its accidental object written as an element, when it has exactly one and none written on the note itself
    Accid *signable;
    // The written sign (kUnknownSign for one that says no sound), and the sound: its sounding accidental, or else its
    // written sign, or else a natural (none for a sound with no sign)
    std::optional<int> written;
    std::optional<int> sound;
    int staffKeyAlter;
};

using Row = std::vector<PageNote *>;

} // namespace

bool MusicXmlInput::ValueOfItsTicks(const pugi::xml_node &node, Layer *layer, const std::string &typeStr, int dots,
    int ticks, data_DURATION &duration, int &valueDots)
{
    if (typeStr.empty() || (ticks <= 0) || (m_ppq <= 0) || node.child("grace") || node.child("time-modification")) {
        return false;
    }
    if (this->IsInStack(TUPLET, layer) || this->IsInStack(FTREM, layer)
        || node.select_node("notations/ornaments/tremolo[@type='start' or @type='stop']")) {
        return false;
    }
    const Fraction written = WithDots(ConvertTypeToDur(typeStr), dots);
    const Fraction played(ticks, 4 * m_ppq);
    if (written == played) return false;
    for (int value = DURATION_long; value <= DURATION_2048; ++value) {
        for (int k = 0; k <= 2; ++k) {
            if (Fraction(static_cast<data_DURATION>(value)) * Fraction((1 << (k + 1)) - 1, 1 << k) == played) {
                duration = static_cast<data_DURATION>(value);
                valueDots = k;
                return true;
            }
        }
    }
    return false;
}

bool MusicXmlInput::TicksFillTheBar(int ticks) const
{
    int steps = 0;
    for (const int count : m_meterCount) steps += count;
    // (a rest whose time cannot be measured against a meter keeps the whole-bar reading)
    if ((ticks <= 0) || (m_ppq <= 0) || (steps <= 0) || (m_meterUnit <= 0)) return true;
    return Fraction(ticks, 4 * m_ppq) == Fraction(steps, m_meterUnit);
}

int MusicXmlInput::MeasuresSince(int count, Measure *measure) const
{
    return m_measuresOfPage.at(m_measureCounts.at(measure)) - m_measuresOfPage.at(count);
}

int MusicXmlInput::TicksOfTheBar() const
{
    // (in fractions, whose terms stay within an int whatever meter the file says)
    const Fraction steps = std::accumulate(m_meterCount.begin(), m_meterCount.end(), Fraction(0));
    if ((m_ppq <= 0) || (steps <= 0) || (m_meterUnit <= 0)) return 0;
    return NearestTick(steps * Fraction(4, m_meterUnit) * m_ppq);
}

Fraction MusicXmlInput::LengthOf(
    const pugi::xml_node &node, Layer *layer, const std::string &typeStr, int dots, int ticks)
{
    data_DURATION value = DURATION_NONE;
    int valueDots = 0;
    if (typeStr.empty() || (ticks < 0) || (m_ppq <= 0) || node.child("grace")
        || this->ValueOfItsTicks(node, layer, typeStr, dots, ticks, value, valueDots)) {
        return ticks;
    }
    Fraction written = WithDots(ConvertTypeToDur(typeStr), dots) * Fraction(4) * Fraction(m_ppq);
    const auto [num, numbase] = this->RatioOf(node, false);
    if ((num > 0) && (numbase > 0)) written = written * Fraction(numbase, num);
    return IsWithinATick(written, ticks) ? written : Fraction(ticks);
}

void MusicXmlInput::SetPlace(const Fraction &place)
{
    m_place = place;
    m_durTotal = NearestTick(place);
}

void MusicXmlInput::MoveCursor(const Fraction &ticks)
{
    // (the file's count is added up as the places are, in Fractions: numbers gone wrong in the file stop at the largest
    // there is, and none turns negative)
    const Fraction rounding = m_place - m_count;
    m_count = NearestTick(Fraction(m_count) + ticks);
    // A <forward> that makes up for the rounding only moves the file's count: one that takes it no further than the
    // music is, or, where the count is past that already, one of no written value and no longer than the rounding
    if ((ticks > 0)
        && ((rounding > 0) ? (Fraction(m_count) < m_place + 1)
                           : ((ticks < Fraction(1) - rounding) && !IsSumOfValues(ticks / Fraction(m_ppq))))) {
        return;
    }
    // Its writer knows the exact places and rounds the move (MuseScore: 28 notes of 69 for 68 4/7, then 1920 back). So
    // the place it comes to is the one within a tick of it where a note begins or ends; or else, for a writer that adds
    // up what it wrote, the one where its count was the same
    Fraction place = m_place + ticks;
    std::optional<Fraction> nearest;
    for (const auto &[count, known] : m_places) {
        if (!IsWithinATick(known, place)) continue;
        const auto off = [&place](const Fraction &it) { return (it < place) ? place - it : it - place; };
        if (!nearest || (off(known) < off(*nearest))) nearest = known;
    }
    if (nearest) {
        place = *nearest;
    }
    else if ((rounding != 0) && m_places.contains(m_count)) {
        place = m_places.at(m_count);
    }
    // (none goes further back than the bar's beginning, MuseNote RC591)
    if (place < 0) {
        place = 0;
        m_count = 0;
    }
    this->SetPlace(place);
}

void MusicXmlInput::WriteItsTicks(Rest *rest, Layer *layer, int ticks)
{
    if ((ticks <= 0) || (m_ppq <= 0)) return;
    // what is written for its ticks where it stands, in the tuplets open around it
    const Fraction written = Fraction(ticks, 4 * m_ppq) * this->OpenTupletRatio(layer);
    for (int value = DURATION_long; value <= DURATION_2048; ++value) {
        for (int k = 0; k <= 2; ++k) {
            if (Fraction(static_cast<data_DURATION>(value)) * Fraction((1 << (k + 1)) - 1, 1 << k) == written) {
                rest->SetDur(static_cast<data_DURATION>(value));
                if (k > 0) rest->SetDots(k);
                return;
            }
        }
    }
    // No value makes them: the longest under them, in a tuplet that shows nothing for the ratio left (as for a
    // note timed by a ratio no bracket shows)
    int value = DURATION_long;
    while ((value < DURATION_2048) && (Fraction(static_cast<data_DURATION>(value)) > written)) ++value;
    rest->SetDur(static_cast<data_DURATION>(value));
    const Fraction ratio = Fraction(static_cast<data_DURATION>(value)) / written;
    m_unbracketedRatios.push_back({ rest, ratio.GetNumerator(), ratio.GetDenominator() });
}

bool MusicXmlInput::FillsItsBarOtherwise(
    const pugi::xml_node &node, Layer *layer, const std::string &typeStr, int dots, int ticks)
{
    // A bar of slashes is built of several objects, a rest of one: a rest whose bar shows slashes stays a rest (the
    // build order, which is the ids, is kept)
    if (m_slash || typeStr.empty() || (ticks <= 0) || (m_ppq <= 0) || (m_durTotal != 0)) return false;
    if (node.child("grace") || node.child("time-modification") || node.child("chord")) return false;
    if (this->IsInStack(TUPLET, layer)) return false;
    int steps = 0;
    for (const int count : m_meterCount) steps += count;
    if ((steps <= 0) || (m_meterUnit <= 0)) return false;
    const Fraction played(ticks, 4 * m_ppq);
    if (played != Fraction(steps, m_meterUnit)) return false;
    const Fraction written = WithDots(ConvertTypeToDur(typeStr), dots);
    return written != played;
}

std::pair<int, int> MusicXmlInput::RatioOf(const pugi::xml_node &node, bool inTremolo) const
{
    const pugi::xml_node timeModification = node.child("time-modification");
    int num = timeModification.child("actual-notes").text().as_int();
    int numbase = timeModification.child("normal-notes").text().as_int();
    if (!inTremolo || (num <= 0) || (numbase <= 0) || (m_ppq <= 0)) return { num, numbase };
    // A file that leaves the tremolo's half out says so: with its ratio the note's ticks make half its written value
    const int dots = static_cast<int>(node.select_nodes("dot").size());
    const Fraction written = WithDots(ConvertTypeToDur(node.child("type").text().as_string()), dots);
    const Fraction played = Fraction(node.child("duration").text().as_int(), 4 * m_ppq) * Fraction(num, numbase);
    if (played < written * Fraction(3, 4)) return { num, numbase };
    ((num % 2) == 0) ? num /= 2 : numbase *= 2;
    return { num, numbase };
}

void MusicXmlInput::KeepUnbracketedRatio(const pugi::xml_node &node, Layer *layer, LayerElement *element)
{
    if (!element || node.child("grace")) return;
    // (a two-note tremolo holds its notes alone: what they are timed by besides goes around it, once)
    const std::vector<LayerElement *> &stack = m_elementStackMap.at(layer);
    const auto fTrem = std::find_if(stack.begin(), stack.end(), [](LayerElement *open) { return open->Is(FTREM); });
    if (fTrem != stack.end()) {
        element = *fTrem;
        if (!m_unbracketedRatios.empty() && (m_unbracketedRatios.back().m_element == element)) return;
    }
    const auto [num, numbase] = this->RatioOf(node, fTrem != stack.end());
    if ((num <= 0) || (numbase <= 0)) return;
    if (!this->IsInStack(TUPLET, layer)) {
        if (num != numbase) m_unbracketedRatios.push_back({ element, num, numbase });
        return;
    }
    // Open tuplets give their notes the product of their ratios (MEI's rule); a time-modification that is not that
    // product is a level no bracket shows, the ratio left over
    const Fraction leftOver = Fraction(num, numbase) / this->OpenTupletRatio(layer);
    if (leftOver == Fraction(1)) return;
    m_unbracketedRatios.push_back({ element, leftOver.GetNumerator(), leftOver.GetDenominator() });
}

namespace {

    // A tuplet that shows neither bracket nor number, [num] in the time of [numbase]
    Tuplet *UnseenTuplet(int num, int numbase)
    {
        Tuplet *tuplet = new Tuplet();
        tuplet->SetNum(num);
        tuplet->SetNumbase(numbase);
        tuplet->SetBracketVisible(BOOLEAN_false);
        tuplet->SetNumVisible(BOOLEAN_false);
        return tuplet;
    }

} // namespace

void MusicXmlInput::WriteExactTime()
{
    for (const musicxml::InexactGap &gap : m_inexactGaps) {
        if (gap.m_spaces.empty()) continue;
        // The import's spaces, side by side in one parent; when something after them changed that, the gap is left
        Object *parent = gap.m_spaces.front()->GetParent();
        const int first = parent ? parent->GetChildIndex(gap.m_spaces.front()) : -1;
        bool together = (first >= 0);
        for (size_t i = 1; together && (i < gap.m_spaces.size()); ++i) {
            together = (gap.m_spaces.at(i)->GetParent() == parent)
                && (parent->GetChildIndex(gap.m_spaces.at(i)) == first + static_cast<int>(i));
        }
        if (!together || IsNoGapOfMusic(gap.m_ticks, gap.m_ppq)) {
            LogWarning("MusicXML import: a gap of %d ticks (%d a quarter) is left as the import wrote it",
                NearestTick(gap.m_ticks), gap.m_ppq);
            continue;
        }
        // Its time, in whole notes (the engine's measure of a written value). Where it stands, what is written for it
        // is that time times the open tuplets' num / numbase (their ratios multiply, MEI's rule); when that is a sum
        // of written values, they are written. Else they go into a tuplet that shows nothing, a level of its own
        // inside the open ones: what is written is p / (2^k r), r odd, so r in the time of the largest power of two
        // below r, and what is written inside is that times r over it.
        const Fraction time = gap.m_ticks / Fraction(4 * gap.m_ppq);
        Fraction left = time * gap.m_scale;
        int num = left.GetDenominator();
        while ((num % 2) == 0) num /= 2;
        int numbase = 1;
        while (numbase * 2 < num) numbase *= 2;
        left = left * Fraction(num) / Fraction(numbase);
        const Fraction soundsPerWritten = Fraction(numbase) / Fraction(num) / gap.m_scale;
        std::vector<data_DURATION> pieces;
        while (left > Fraction(0)) {
            // the longest written value that fits, a half at most, as the import writes spaces
            int duration = DURATION_2;
            while ((duration < DURATION_2048) && (Fraction(static_cast<data_DURATION>(duration)) > left)) ++duration;
            const Fraction piece(static_cast<data_DURATION>(duration));
            if (piece > left) break; // past what the engine writes: what is left is lost, and said below
            pieces.push_back(static_cast<data_DURATION>(duration));
            left = left - piece;
        }
        if (left != Fraction(0)) {
            LogWarning("MusicXML import: a gap of %d ticks (%d a quarter) cannot be written exactly",
                NearestTick(gap.m_ticks), gap.m_ppq);
        }

        // The pieces go into a tuplet that shows nothing (r in the time of that power), or, when r is 1, where the
        // import's spaces stood
        Object *holder = parent;
        int at = first;
        for (int i = static_cast<int>(gap.m_spaces.size()) - 1; i >= 0; --i) parent->DetachChild(first + i);
        if (num > 1) {
            Tuplet *tuplet = UnseenTuplet(num, numbase);
            parent->InsertChild(tuplet, first);
            holder = tuplet;
            at = 0;
        }
        int ticksLeft = NearestTick(gap.m_ticks);
        for (size_t i = 0; i < pieces.size(); ++i) {
            // the import's own spaces first (their ids), new ones past them
            Space *space = (i < gap.m_spaces.size()) ? vrv_cast<Space *>(gap.m_spaces.at(i)) : new Space();
            space->SetDur(pieces.at(i));
            space->ResetAugmentDots();
            const Fraction sounding = Fraction(pieces.at(i)) * soundsPerWritten * Fraction(4 * gap.m_ppq);
            const int ticks = (i + 1 == pieces.size()) ? ticksLeft : sounding.GetNumerator() / sounding.GetDenominator();
            space->SetDurPpq(ticks);
            ticksLeft -= ticks;
            holder->InsertChild(space, at + static_cast<int>(i));
        }
        for (size_t i = pieces.size(); i < gap.m_spaces.size(); ++i) delete gap.m_spaces.at(i);
    }

    // Each note, chord or rest timed by a ratio no bracket shows goes into a tuplet that shows none; neighbours of one
    // ratio share one
    Tuplet *previous = nullptr;
    for (const musicxml::UnbracketedRatio &ratio : m_unbracketedRatios) {
        Object *parent = ratio.m_element->GetParent();
        const int index = parent ? parent->GetChildIndex(ratio.m_element) : -1;
        if (index < 0) continue;
        const Object *before = (index > 0) ? parent->GetChild(index - 1) : nullptr;
        if (previous && (before == previous) && (previous->GetNum() == ratio.m_num)
            && (previous->GetNumbase() == ratio.m_numbase)) {
            parent->DetachChild(index);
            previous->AddChild(ratio.m_element);
            continue;
        }
        Tuplet *tuplet = UnseenTuplet(ratio.m_num, ratio.m_numbase);
        parent->DetachChild(index);
        parent->InsertChild(tuplet, index);
        tuplet->AddChild(ratio.m_element);
        previous = tuplet;
    }

    // A grace rest takes no time in the file, and MEI has no rest without one: it is left out, and said
    for (LayerElement *rest : m_graceRests) {
        Object *parent = rest->GetParent();
        if (!parent) continue;
        LogWarning("MusicXML import: a grace rest takes no time and is left out");
        parent->DeleteChild(rest);
    }
}

void MusicXmlInput::WriteSignsOfSound()
{
    // The page, read once
    std::vector<std::unique_ptr<PageNote>> notes;
    std::vector<Row> rows; // the notes of each staff of each bar, in the order of reading
    std::map<std::string, PageNote *> noteById;
    KeyAlters defKey; // the score's own, for each staff
    std::map<int, KeyAlters> staffKey;

    auto readBar = [&](Measure *measure) {
        for (Object *staffObject : measure->GetChildren()) {
            if (!staffObject->Is(STAFF)) continue;
            Staff *staff = vrv_cast<Staff *>(staffObject);
            const int staffN = staff->HasN() ? staff->GetN() : 1;
            std::vector<const Object *> layers;
            for (const Object *child : staff->GetChildren()) {
                if (child->Is(LAYER)) layers.push_back(child);
            }
            Row &row = rows.emplace_back();
            ListOfObjects elements;
            ClassIdsComparison isNoteOrKey({ NOTE, KEYSIG });
            staff->FindAllDescendantsByComparison(&elements, &isNoteOrKey);
            for (Object *element : elements) {
                const Object *layer = NULL;
                const Chord *chord = NULL;
                for (const Object *p = element->GetParent(); p && p != staff; p = p->GetParent()) {
                    if (!layer && p->Is(LAYER)) layer = p;
                    if (!chord && p->Is(CHORD)) chord = vrv_cast<const Chord *>(p);
                }
                if (element->Is(KEYSIG)) {
                    // (one in a layer holds from where it stands; not one beside the layers)
                    if (layer) staffKey[staffN] = KeyOf(vrv_cast<const KeySig *>(element));
                    continue;
                }
                Note *note = vrv_cast<Note *>(element);
                if (!note->HasPname()) continue;
                std::string voice;
                if (layer) {
                    const Layer *l = vrv_cast<const Layer *>(layer);
                    const auto place = std::find(layers.begin(), layers.end(), layer);
                    voice = l->HasN() ? std::to_string(l->GetN())
                        : (place == layers.end()) ? ""
                                                  : std::to_string(place - layers.begin() + 1);
                }
                // The note's accidental objects: one written as the note's own attributes, and those written as
                // elements
                const Accid *own = NULL;
                std::vector<Accid *> elementAccids;
                for (Object *child : note->GetChildren()) {
                    if (!child->Is(ACCID)) continue;
                    Accid *accid = vrv_cast<Accid *>(child);
                    if (accid->IsAttribute()) {
                        if (!own) own = accid;
                    }
                    else {
                        elementAccids.push_back(accid);
                    }
                }
                const bool ownSays = own && (own->HasAccid() || own->HasAccidGes());
                const Accid *first = elementAccids.empty() ? NULL : elementAccids.front();
                const Accid *writtenBy = (own && own->HasAccid()) ? own : (first && first->HasAccid()) ? first : NULL;
                const Accid *soundBy
                    = (own && own->HasAccidGes()) ? own : (first && first->HasAccidGes()) ? first : NULL;
                std::optional<int> written;
                if (writtenBy) written = AlterOfWritten(writtenBy->GetAccid()).value_or(kUnknownSign);
                std::optional<int> sound = soundBy ? AlterOfGestural(soundBy->GetAccidGes())
                    : writtenBy                    ? AlterOfWritten(writtenBy->GetAccid())
                                                   : std::optional<int>(0);
                const bool printed = (note->GetVisible() != BOOLEAN_false)
                    && !(chord && chord->GetVisible() == BOOLEAN_false);
                const auto keyIter = staffKey.find(staffN);
                const KeyAlters &key = (keyIter != staffKey.end()) ? keyIter->second : defKey;
                const auto alterIter = key.find(note->GetPname());
                auto pageNote = std::make_unique<PageNote>(PageNote{ note, note->GetPname(),
                    note->HasOct() ? note->GetOct() : 4, staffN, voice, chord, printed,
                    (elementAccids.size() == 1 && !ownSays && printed) ? elementAccids.front() : NULL, written,
                    sound, (alterIter != key.end()) ? alterIter->second : 0 });
                row.push_back(pageNote.get());
                noteById[note->GetID()] = pageNote.get();
                notes.push_back(std::move(pageNote));
            }
        }
    };

    std::function<void(Object *)> visit = [&](Object *object) {
        if (object->Is(SCOREDEF)) {
            if (const std::optional<KeyAlters> key = OwnKeyOf(object)) {
                defKey = *key;
                staffKey.clear();
            }
            for (Object *child : object->GetChildren()) visit(child);
        }
        else if (object->Is(STAFFDEF)) {
            if (const std::optional<KeyAlters> key = OwnKeyOf(object)) {
                const StaffDef *staffDef = vrv_cast<const StaffDef *>(object);
                staffKey[staffDef->HasN() ? staffDef->GetN() : 1] = *key;
            }
        }
        else if (object->Is(MEASURE)) {
            readBar(vrv_cast<Measure *>(object));
        }
        else {
            // (the score's own definition is no child of it, and stands before its sections)
            if (object->Is(SCORE)) {
                if (ScoreDef *scoreDef = vrv_cast<Score *>(object)->GetScoreDef()) visit(scoreDef);
            }
            for (Object *child : object->GetChildren()) visit(child);
        }
    };
    visit(m_doc);

    // The notes the drawn ties that end on a note come from, in the order the ties are written
    std::map<const PageNote *, std::vector<const PageNote *>> tiedFrom;
    for (Object *object : m_doc->FindAllDescendantsByType(TIE)) {
        const Tie *tie = vrv_cast<const Tie *>(object);
        auto idOf = [](const std::string &uri) { return (!uri.empty() && uri[0] == '#') ? uri.substr(1) : uri; };
        const auto start = noteById.find(idOf(tie->GetStartid()));
        const auto end = noteById.find(idOf(tie->GetEndid()));
        if (start == noteById.end() || end == noteById.end()) continue;
        tiedFrom[end->second].push_back(start->second);
    }

    int signsWritten = 0;
    int leftAlone = 0;
    for (const Row &row : rows) {
        std::map<const PageNote *, std::optional<int>> shown;
        for (const PageNote *n : row) shown[n] = n->written;

        // The lines of a chord on which two sounds stand, of the notes that are printed (a hidden note shows no
        // sound)
        using ChordLine = std::tuple<const Chord *, data_PITCHNAME, int>;
        std::map<ChordLine, std::vector<const PageNote *>> chordLines;
        for (const PageNote *n : row) {
            if (n->chord && n->printed) chordLines[{ n->chord, n->pname, n->oct }].push_back(n);
        }
        std::set<ChordLine> twoSounds;
        for (const auto &[line, lineNotes] : chordLines) {
            std::set<std::optional<int>> sounds;
            for (const PageNote *n : lineNotes) sounds.insert(n->sound);
            if (sounds.size() > 1) twoSounds.insert(line);
        }

        // A note a tie holds: from a note of its line (not itself) and of its sound
        auto tied = [&](const PageNote *n) {
            const auto iter = tiedFrom.find(n);
            if (iter == tiedFrom.end()) return false;
            return std::any_of(iter->second.begin(), iter->second.end(), [&](const PageNote *from) {
                return from != n && from->pname == n->pname && from->oct == n->oct && from->sound == n->sound;
            });
        };

        // Signs only get added: the bar is read again until none is. The notes left alone are those of the last
        // reading.
        std::set<const PageNote *> leftAloneHere;
        bool added = true;
        while (added) {
            added = false;
            leftAloneHere.clear();
            // The signs shown on each line, voice by voice
            std::map<std::pair<data_PITCHNAME, int>, std::map<std::string, std::set<int>>> onLine;
            for (const PageNote *n : row) {
                if (shown[n]) onLine[{ n->pname, n->oct }][n->voice].insert(*shown[n]);
            }
            // What each line reads, for each voice
            std::map<std::tuple<int, std::string, data_PITCHNAME, int>, int> read;
            for (const PageNote *n : row) {
                const std::tuple<int, std::string, data_PITCHNAME, int> line{ n->staff, n->voice, n->pname, n->oct };
                if (shown[n]) {
                    // A written sign is read first, a tied note's included
                    read[line] = *shown[n];
                    continue;
                }
                const std::optional<int> heard = n->sound;
                const auto readIter = read.find(line);
                const std::optional<int> reading
                    = (readIter != read.end()) ? std::optional<int>(readIter->second) : std::nullopt;
                const bool isTied = tied(n);
                // Its own voice reads it otherwise than it sounds
                const bool ownVoice = isTied ? (reading && reading != heard) : (reading.value_or(n->staffKeyAlter) != heard);
                // Another voice shows another sound on its line; not for a tied note, which reads as its tie
                bool clash = false;
                if (!isTied) {
                    const auto lineIter = onLine.find({ n->pname, n->oct });
                    if (lineIter != onLine.end()) {
                        for (const auto &[voice, signs] : lineIter->second) {
                            if (voice == n->voice) continue;
                            for (int x : signs) {
                                if (std::optional<int>(x) != heard) clash = true;
                            }
                        }
                    }
                }
                // Two sounds on its line in its chord, and no other note of the chord on the line shows its sound
                bool chordSign = false;
                if (n->chord) {
                    const ChordLine key{ n->chord, n->pname, n->oct };
                    if (twoSounds.count(key)) {
                        const std::vector<const PageNote *> &others = chordLines[key];
                        chordSign = std::none_of(others.begin(), others.end(),
                            [&](const PageNote *x) { return x != n && shown[x] == heard; });
                    }
                }
                if (!(ownVoice || clash || chordSign)) continue;
                const data_ACCIDENTAL_WRITTEN sign = heard ? SignOf(*heard) : ACCIDENTAL_WRITTEN_NONE;
                if (sign == ACCIDENTAL_WRITTEN_NONE || !n->signable) {
                    leftAloneHere.insert(n);
                    continue;
                }
                shown[n] = heard;
                read[line] = *heard;
                added = true;
            }
        }
        leftAlone += (int)leftAloneHere.size();

        for (const PageNote *n : row) {
            if (n->written || !shown[n]) continue;
            // On the accidental object that is there: the sign, the sound left as it is (a natural, which has
            // none, is written out), and the glyph the importer carried taken off (kept, it would be drawn in
            // place of the sign, the wrong one once transposed)
            Accid *accid = n->signable;
            accid->SetAccid(SignOf(*shown[n]));
            if (!accid->HasAccidGes()) accid->SetAccidGes(ACCIDENTAL_GESTURAL_n);
            accid->SetGlyphAuth("");
            accid->SetGlyphName("");
            ++signsWritten;
        }
    }

    if (signsWritten > 0) {
        LogInfo("MusicXML import: %d signs written for notes whose page did not show their sound", signsWritten);
    }
    if (leftAlone > 0) {
        LogWarning("MusicXML import: %d notes that sound otherwise than their page reads are left without a sign",
            leftAlone);
    }
}

#endif // NO_MUSICXML_SUPPORT

} // namespace vrv
