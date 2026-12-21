/////////////////////////////////////////////////////////////////////////////
// Name:        adjustsylspacingfunctor.cpp
// Author:      David Bauer
// Created:     2023
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#include "adjustsylspacingfunctor.h"

#include <algorithm>
#include <climits>

//----------------------------------------------------------------------------

#include "doc.h"
#include "label.h"
#include "labelabbr.h"
#include "layer.h"
#include "measure.h"
#include "staff.h"
#include "syl.h"
#include "system.h"
#include "verse.h"

//----------------------------------------------------------------------------

namespace vrv {

//----------------------------------------------------------------------------
// AdjustSylSpacingFunctor
//----------------------------------------------------------------------------

AdjustSylSpacingFunctor::AdjustSylSpacingFunctor(Doc *doc) : DocFunctor(doc)
{
    m_previousVerse = NULL;
    m_lastSyl = NULL;
    m_line = std::make_tuple(0, false, 0);
    m_previousVerseFirst = false;
    m_previousVerseMoveBack = 0;
    m_countLines = false;
    m_freeSpace = 0;
    m_staffSize = 100;
}

int AdjustSylSpacingFunctor::AdjustPreviousVersePosition(int &overlap)
{
    const int previousX = m_previousVerse->GetDrawingXRel();
    const int nextFreeSpace = m_previousVerse->AdjustPosition(overlap, m_freeSpace, m_doc);
    const int shift = m_previousVerse->GetDrawingXRel() - previousX;
    for (Verse *verse : m_simultaneousVerses) {
        verse->SetDrawingXRel(verse->GetDrawingXRel() + shift);
    }
    m_previousVerseMoveBack = std::max(0, -shift);
    return nextFreeSpace;
}

void AdjustSylSpacingFunctor::KeepFirstVerse(const Syl *nextSyl, const Alignment *nextAlignment, int space)
{
    // A measure's first verse moved back into the measures before it: a line it is the first verse of, where it never
    // moves back, may take room for it (MuseNote RC239)
    if (!m_countLines || !m_previousVerseFirst || (m_previousVerseMoveBack == 0)) return;
    Measure *measure = vrv_cast<Measure *>(m_previousVerse->GetFirstAncestor(MEASURE));
    assert(measure);
    // The room given it is in its own measure (AdjustVerse, VisitSystemEnd)
    const Alignment *end = m_previousMeasures.empty() ? nextAlignment : measure->GetRightBarLine()->GetAlignment();
    m_firstVerses.push_back({ measure, m_previousVerse->GetAlignment(), end, m_lastSyl, nextSyl,
        std::vector<const Measure *>(m_previousMeasures.begin(), m_previousMeasures.end()), space,
        m_previousVerseMoveBack });
}

void AdjustSylSpacingFunctor::RecordSylRooms() const
{
    for (const FirstVerse &first : m_firstVerses) {
        // The last verse of the system, more than its own measure before its end, is given no room there, moved back or
        // not (VisitSystemEnd)
        if (!first.nextSyl && (first.measures.size() > 1)) continue;
        // What the verse keeps clear of, from its own measure's start, as AdjustVerse and VisitSystemEnd measure it
        int nextLeft = 0;
        for (const Measure *measure : first.measures) {
            nextLeft += measure->GetWidth();
        }
        if (first.nextSyl) {
            const Measure *nextMeasure = vrv_cast<const Measure *>(first.nextSyl->GetFirstAncestor(MEASURE));
            assert(nextMeasure);
            nextLeft += first.nextSyl->GetContentLeft() - nextMeasure->GetDrawingX();
        }
        else {
            const Measure *lastMeasure = first.measures.back();
            nextLeft += lastMeasure->GetRightBarLine()->GetAlignment()->GetXRel() - lastMeasure->GetWidth();
        }
        const int overlap = first.lastSyl->GetContentRight() - first.measure->GetDrawingX() + first.space - nextLeft;
        // Not moved back, the verse is that much further right: it takes what the layout has not
        const int room = first.moveBack + overlap;
        if (room > 0) first.measure->SetDrawingSylRoom(m_line, { first.start->GetXRel(), first.end->GetXRel(), room });
    }
}

FunctorCode AdjustSylSpacingFunctor::VisitMeasureEnd(Measure *measure)
{
    // Every voice's verses of the measure, spaced in the order of their alignments (MuseNote RC205: a voice's verses
    // spaced alone ran into another voice's on the same line)
    std::stable_sort(m_measureVerses.begin(), m_measureVerses.end(), [](const Verse *verse1, const Verse *verse2) {
        const int x1 = verse1->GetAlignment() ? verse1->GetAlignment()->GetXRel() : 0;
        const int x2 = verse2->GetAlignment() ? verse2->GetAlignment()->GetXRel() : 0;
        return (x1 < x2);
    });
    for (Verse *verse : m_measureVerses) {
        this->AdjustVerse(verse);
    }
    m_measureVerses.clear();

    // At the end of the measure - pass it along for overlapping verses, with the measures ended before it since the
    // previous verse (MuseNote RC239)
    m_previousMeasures.push_back(measure);

    // Adjust the position of the alignment according to what we have collected for this verse
    measure->m_measureAligner.AdjustProportionally(m_overlappingSyl);
    m_overlappingSyl.clear();

    return FUNCTOR_CONTINUE;
}

FunctorCode AdjustSylSpacingFunctor::VisitStaff(Staff *staff)
{
    // Set the staff size for this pass
    m_staffSize = staff->m_drawingStaffSize;

    return FUNCTOR_CONTINUE;
}

FunctorCode AdjustSylSpacingFunctor::VisitSystem(System *system)
{
    // reset it
    m_overlappingSyl.clear();
    m_previousVerse = NULL;
    m_simultaneousVerses.clear();
    m_previousMeasures.clear();
    m_previousVerseFirst = false;
    m_systemLayers.clear();
    m_measureVerses.clear();
    m_freeSpace = 0;
    m_staffSize = 100;

    return FUNCTOR_CONTINUE;
}

FunctorCode AdjustSylSpacingFunctor::VisitSystemEnd(System *system)
{
    if (m_previousMeasures.empty()) {
        return FUNCTOR_CONTINUE;
    }
    Measure *lastMeasure = m_previousMeasures.back();

    // Here we also need to handle the last syl of the measure - we check the alignment with the right barline, across
    // the measures after the previous verse's own (MuseNote RC239: the last measure's alone)
    if (m_previousVerse && m_lastSyl) {
        assert(m_previousMeasures.front() == m_previousVerse->GetFirstAncestor(MEASURE));
        int xShift = 0;
        for (size_t i = 0; i + 1 < m_previousMeasures.size(); ++i) {
            xShift += m_previousMeasures.at(i)->GetWidth();
        }
        int overlap
            = m_lastSyl->GetContentRight() - (xShift + lastMeasure->GetRightBarLine()->GetAlignment()->GetXRel());
        this->AdjustPreviousVersePosition(overlap);
        this->KeepFirstVerse(NULL, NULL, 0);

        // If the previous verse was not in the previous measure (but before), ignore the overlap because it is
        // not likely to go over the whole following measure
        if ((m_previousMeasures.size() == 1) && (overlap > 0)) {
            m_overlappingSyl.push_back(std::make_tuple(
                m_previousVerse->GetAlignment(), lastMeasure->GetRightBarLine()->GetAlignment(), overlap));
        }
    }

    // Adjust the position of the alignment according to what we have collected for this verse
    lastMeasure->m_measureAligner.AdjustProportionally(m_overlappingSyl);
    m_overlappingSyl.clear();

    return FUNCTOR_CONTINUE;
}

FunctorCode AdjustSylSpacingFunctor::VisitVerse(Verse *verse)
{
    // Spaced at the end of the measure, with the other voices' verses (MuseNote RC205)
    m_measureVerses.push_back(verse);

    return FUNCTOR_CONTINUE;
}

void AdjustSylSpacingFunctor::AdjustVerse(Verse *verse)
{
    const Layer *layer = vrv_cast<const Layer *>(verse->GetFirstAncestor(LAYER));
    assert(layer);

    /****** find label / labelAbbr */

    // The abbreviations are tracked for each voice
    LabelAbbr *&currentLabelAbbr = m_currentLabelAbbrs[layer->GetN()];

    // If we have a <label>, reset the previous abbreviation
    if (verse->FindDescendantByType(LABEL)) {
        currentLabelAbbr = NULL;
    }

    bool newLabelAbbr = false;
    verse->SetDrawingLabelAbbr(NULL);
    // Find the labelAbbr (if none previously given)
    if (currentLabelAbbr == NULL) {
        currentLabelAbbr = vrv_cast<LabelAbbr *>(verse->FindDescendantByType(LABELABBR));
        // Keep indication that this is a new abbreviation and that it should not be displayed on this verse
        newLabelAbbr = true;
    }

    /*******/

    ListOfObjects syls = verse->FindAllDescendantsByType(SYL);

    int shift = m_doc->GetDrawingUnit(m_staffSize);
    Syl::AdjustToLyricSize(m_doc, shift);

    int previousSylShift = 0;

    verse->SetDrawingXRel(-1 * shift);

    ListOfObjects::iterator iter = syls.begin();
    while (iter != syls.end()) {
        if ((*iter)->HasContentHorizontalBB()) {
            Syl *syl = vrv_cast<Syl *>(*iter);
            assert(syl);
            syl->SetDrawingXRel(previousSylShift);
            previousSylShift += syl->GetContentX2() + syl->CalcConnectorSpacing(m_doc, m_staffSize);
            ++iter;
        }
        else {
            iter = syls.erase(iter);
        }
    }

    if (syls.empty()) return;

    Syl *firstSyl = vrv_cast<Syl *>(syls.front());
    assert(firstSyl);
    // We keep a pointer to the last syl because we move it (when more than one) and the verse content bounding box is
    // not updated
    Syl *lastSyl = vrv_cast<Syl *>(syls.back());
    assert(lastSyl);

    // The abbreviation is shown on each voice's first verse of the system
    if (m_systemLayers.insert(layer->GetN()).second && !newLabelAbbr && currentLabelAbbr) {
        verse->SetDrawingLabelAbbr(currentLabelAbbr);
    }

    // Not much to do when we hit the first syllable of the system
    if (m_previousVerse == NULL) {
        m_previousVerse = verse;
        m_simultaneousVerses.clear();
        m_lastSyl = lastSyl;

        // No free space because we never move the first one back
        m_freeSpace = 0;
        // On the layout the lines are counted on, a measure is counted as it stands within a line, and what a line's
        // first verses take on it apart (RecordSylRooms). There the layout's first verse, beginning after its first
        // measure, has the measures before it to move back into, as after a verse far before it: a measure is counted
        // alike wherever the layout starts, at the score's beginning or at a window's. Not moved back, it widened its
        // measure in the one and not in the other (MuseNote RC470)
        if (m_countLines) {
            for (const Measure *measure : m_previousMeasures) {
                m_freeSpace += measure->GetWidth();
            }
            m_freeSpace = std::min(m_freeSpace, Verse::GetMaxMoveBack(m_doc));
        }
        // The first verse of its measure, and of the line (MuseNote RC239)
        m_previousVerseFirst = true;
        Measure *measure = vrv_cast<Measure *>(verse->GetFirstAncestor(MEASURE));
        assert(measure);
        measure->AddDrawingSylLine(m_line);
        m_previousMeasures.clear();
        return;
    }

    // Verses of two voices at one alignment are not spaced against each other: the one reaching furthest right is the
    // previous, and the others move with it (upstream e5f1b2456). Spaced, they would ask the measure for room from
    // their alignment to itself, which widens it and leaves them as they are.
    if (m_previousMeasures.empty() && (verse->GetAlignment() == m_previousVerse->GetAlignment())
        && (layer != m_previousVerse->GetFirstAncestor(LAYER))) {
        if (lastSyl->GetContentRight() > m_lastSyl->GetContentRight()) {
            m_simultaneousVerses.push_back(m_previousVerse);
            m_previousVerse = verse;
            m_lastSyl = lastSyl;
        }
        else {
            m_simultaneousVerses.push_back(verse);
        }
        return;
    }

    int xShift = 0;

    // We have a previous syllable from a previous measure - we need to add the measures' widths because the measures
    // are not aligned yet: every measure ended since the previous verse, its own first (MuseNote RC239: the last one's
    // alone, as if the previous verse stood in it)
    for (const Measure *measure : m_previousMeasures) {
        xShift += measure->GetWidth();
    }

    int space = m_lastSyl->CalcConnectorSpacing(m_doc, m_staffSize);

    // Check that we also include the space for the label if the verse has a new label
    Label *label = vrv_cast<Label *>(verse->FindDescendantByType(LABEL));
    if (label) {
        space += (label->GetContentX2() - label->GetContentX1()) + m_doc->GetDrawingDoubleUnit(m_staffSize);
    }

    // Use the syl because the content bounding box of the verse might be invalid at this stage
    int overlap = m_lastSyl->GetContentRight() - (firstSyl->GetContentLeft() + xShift) + space;

    int nextFreeSpace = this->AdjustPreviousVersePosition(overlap);
    this->KeepFirstVerse(firstSyl, verse->GetAlignment(), space);

    if (overlap > 0) {
        // We are adjusting syl in two different measures - move only the right barline of the first measure: the
        // previous verse's own (MuseNote RC239: the measure ended last, from an alignment of another)
        if (!m_previousMeasures.empty()) {
            Measure *previousVerseMeasure = m_previousMeasures.front();
            assert(previousVerseMeasure == m_previousVerse->GetFirstAncestor(MEASURE));
            m_overlappingSyl.push_back(std::make_tuple(
                m_previousVerse->GetAlignment(), previousVerseMeasure->GetRightBarLine()->GetAlignment(), overlap));
            // Do it now
            previousVerseMeasure->m_measureAligner.AdjustProportionally(m_overlappingSyl);
            m_overlappingSyl.clear();
        }
        else {
            // Normal case, both in the same measure
            m_overlappingSyl.push_back(
                std::make_tuple(m_previousVerse->GetAlignment(), verse->GetAlignment(), overlap));
        }
    }

    // The first verse of its measure (a measure ended since the previous verse) (MuseNote RC239)
    m_previousVerseFirst = !m_previousMeasures.empty();
    if (m_previousVerseFirst) {
        Measure *measure = vrv_cast<Measure *>(verse->GetFirstAncestor(MEASURE));
        assert(measure);
        measure->AddDrawingSylLine(m_line);
    }
    m_previousVerse = verse;
    m_simultaneousVerses.clear();
    m_lastSyl = lastSyl;
    m_freeSpace = nextFreeSpace;
    m_previousMeasures.clear();
}

//----------------------------------------------------------------------------
// RecordSylSpacingFunctor (MuseNote RC92)
//----------------------------------------------------------------------------

FunctorCode RecordSylSpacingFunctor::VisitMeasureEnd(Measure *measure)
{
    m_measureEnds.emplace_back(m_place++, measure);
    return FUNCTOR_CONTINUE;
}

FunctorCode RecordSylSpacingFunctor::VisitStaff(Staff *staff)
{
    m_staffN = staff->GetN();
    m_staves[m_staffN].emplace_back(m_place++, staff);
    return FUNCTOR_CONTINUE;
}

FunctorCode RecordSylSpacingFunctor::VisitSystem(System *system)
{
    m_systems.emplace_back(m_place++, system);
    return FUNCTOR_CONTINUE;
}

FunctorCode RecordSylSpacingFunctor::VisitSystemEnd(System *system)
{
    m_systemEnds.emplace_back(m_place++, system);
    return FUNCTOR_CONTINUE;
}

FunctorCode RecordSylSpacingFunctor::VisitVerse(Verse *verse)
{
    m_verses[{ m_staffN, verse->GetPlace() == STAFFREL_above, verse->GetN() }].emplace_back(m_place++, verse);
    return FUNCTOR_CONTINUE;
}

std::vector<RecordSylSpacingFunctor::Line> RecordSylSpacingFunctor::GetLines() const
{
    std::vector<Line> lines;
    for (const auto &[line, met] : m_verses) {
        lines.push_back(line);
    }
    return lines;
}

void RecordSylSpacingFunctor::Replay(const Line &line, AdjustSylSpacingFunctor &functor) const
{
    static const Met<Staff> noStaves;
    static const Met<Verse> noVerses;
    const auto staves = m_staves.find(std::get<0>(line));
    const auto verses = m_verses.find(line);
    const Met<Staff> &staffMet = (staves != m_staves.end()) ? staves->second : noStaves;
    const Met<Verse> &verseMet = (verses != m_verses.end()) ? verses->second : noVerses;
    // The five lists, each in the order of the walk, merged by their places in it
    size_t system = 0, measureEnd = 0, systemEnd = 0, staff = 0, verse = 0;
    const auto placeOf = [](const auto &met, size_t i) { return (i < met.size()) ? met[i].first : INT_MAX; };
    while (true) {
        const int next = std::min({ placeOf(m_systems, system), placeOf(m_measureEnds, measureEnd),
            placeOf(m_systemEnds, systemEnd), placeOf(staffMet, staff), placeOf(verseMet, verse) });
        if (next == INT_MAX) break;
        if (next == placeOf(m_systems, system)) {
            functor.VisitSystem(m_systems[system++].second);
        }
        else if (next == placeOf(m_measureEnds, measureEnd)) {
            functor.VisitMeasureEnd(m_measureEnds[measureEnd++].second);
        }
        else if (next == placeOf(m_systemEnds, systemEnd)) {
            functor.VisitSystemEnd(m_systemEnds[systemEnd++].second);
        }
        else if (next == placeOf(staffMet, staff)) {
            functor.VisitStaff(staffMet[staff++].second);
        }
        else {
            functor.VisitVerse(verseMet[verse++].second);
        }
    }
}

} // namespace vrv
