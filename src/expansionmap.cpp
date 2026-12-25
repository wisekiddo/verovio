/////////////////////////////////////////////////////////////////////////////
// Name:        expansionmap.cpp
// Author:      Werner Goebl
// Created:     2019
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#include "expansionmap.h"

//----------------------------------------------------------------------------

#include <algorithm>
#include <cassert>
#include <cctype>
#include <climits>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <iostream>

//----------------------------------------------------------------------------

#include "alignfunctor.h"
#include "clef.h"
#include "dir.h"
#include "editorial.h"
#include "functor.h"
#include "ending.h"
#include "comparison.h"
#include "expansion.h"
#include "keysig.h"
#include "layer.h"
#include "layerelement.h"
#include "lem.h"
#include "linkinginterface.h"
#include "measure.h"
#include "metersig.h"
#include "metersiggrp.h"
#include "plistinterface.h"
#include "preparedatafunctor.h"
#include "rdg.h"
#include "repeatmark.h"
#include "score.h"
#include "scoredef.h"
#include "section.h"
#include "staff.h"
#include "staffdef.h"
#include "staffgrp.h"
#include "timeinterface.h"
#include "timestamp.h"
#include "vrv.h"

namespace vrv {

//----------------------------------------------------------------------------
// OrderOfPlay
//----------------------------------------------------------------------------

bool OrderOfPlay::Add(const std::string &ref)
{
    // (each reference plays one element at the least)
    if (m_refs.size() > s_maxCost) return false;
    m_refs.push_back(ref);
    return true;
}

//----------------------------------------------------------------------------
// ExpansionMap
//----------------------------------------------------------------------------

ExpansionMap::ExpansionMap()
{
    this->Reset();
}

ExpansionMap::~ExpansionMap()
{
    // (what an expansion stopped before its written ids were cleared had removed)
    for (Object *removed : m_removed) delete removed;
}

void ExpansionMap::Reset()
{
    m_groupOf.clear();
    m_groups.clear();
    m_isProcessed = false;
    m_isRefused = false;
    m_playedOn.clear();
    this->ClearWrittenContexts();
}

namespace {

    // An element as what it says: its kind and its attributes, its id left out (two that say the same are the same)
    std::string ValueOf(const Object *object)
    {
        if (!object) return "";
        ArrayOfStrAttr attributes;
        object->GetAttributes(&attributes);
        std::sort(attributes.begin(), attributes.end());
        std::string value = object->GetClassName();
        for (const auto &[name, text] : attributes) {
            if (name != "xml:id") value += " " + name + "=" + text;
        }
        return value;
    }

    // A staff's transposition as a staffDef last said it: none is 0 and 0
    std::pair<int, int> TranspositionOf(const Object *object)
    {
        const StaffDef *staffDef = object ? vrv_cast<const StaffDef *>(object) : NULL;
        if (!staffDef) return { 0, 0 };
        return { staffDef->HasTransSemi() ? staffDef->GetTransSemi() : 0,
            staffDef->HasTransDiat() ? staffDef->GetTransDiat() : 0 };
    }

    // What a score definition [object] says, into [context]: its time signature and key, and its staffDefs' clefs
    // and transpositions. A clef, key or time signature written in a layer says it from where it stands
    void ApplyDefinitions(const Object *object, WrittenContext &context)
    {
        if (object->Is({ SCOREDEF, STAFFDEF })) {
            const ScoreDefElement *def = vrv_cast<const ScoreDefElement *>(object);
            if (def->HasMeterSigInfo()) context.meterSig = def->GetMeterSig();
            if (def->HasKeySigInfo()) context.keySig = def->GetKeySig();
            if (object->Is(STAFFDEF)) {
                const StaffDef *staffDef = vrv_cast<const StaffDef *>(object);
                if (def->HasClefInfo()) context.clefs[staffDef->GetN()] = def->GetClef();
                if (staffDef->HasTransSemi() || staffDef->HasTransDiat()) {
                    context.transpositions[staffDef->GetN()] = staffDef;
                }
            }
            for (const Object *child : object->GetChildren()) {
                if (child->Is({ STAFFGRP, STAFFDEF })) ApplyDefinitions(child, context);
            }
        }
        else if (object->Is(STAFFGRP)) {
            for (const Object *child : object->GetChildren()) ApplyDefinitions(child, context);
        }
        else if (object->Is({ CLEF, KEYSIG, METERSIG }) && !object->GetFirstAncestor(SCOREDEF)
            && !object->GetFirstAncestor(STAFFDEF)) {
            if (object->Is(KEYSIG)) context.keySig = object;
            if (object->Is(METERSIG)) context.meterSig = object;
            const Staff *staff = vrv_cast<const Staff *>(object->GetFirstAncestor(STAFF));
            if (object->Is(CLEF) && staff) context.clefs[staff->GetN()] = object;
        }
    }

    // A copy of [object], its own as [id] and its descendants' as [id]-1, [id]-2... in order
    Object *CopyAs(const Object *object, const std::string &id)
    {
        Object *copy = object->Clone();
        copy->CloneReset();
        copy->SetID(id);
        return copy;
    }

    /** Each object a walk meets, by its id */
    class RecordIdsFunctor : public Functor {
    public:
        explicit RecordIdsFunctor(std::map<std::string, std::vector<Object *>> &ids) : m_ids(ids) {}
        bool ImplementsEndInterface() const override { return false; }
        FunctorCode VisitObject(Object *object) override
        {
            m_ids[object->GetID()].push_back(object);
            return FUNCTOR_CONTINUE;
        }

    private:
        std::map<std::string, std::vector<Object *>> &m_ids;
    };

} // namespace

void ExpansionMap::RecordWrittenIds(Object *root)
{
    this->ClearWrittenIds();
    // every object, and those a walk that passes over what is hidden meets (as FindDescendantByID's walk does)
    RecordIdsFunctor every(m_writtenIds);
    every.SetVisibleOnly(false);
    root->Process(every);
    RecordIdsFunctor shown(m_shownIds);
    root->Process(shown);
}

void ExpansionMap::ClearWrittenIds()
{
    m_writtenIds.clear();
    m_shownIds.clear();
    m_idsHeldTwice.clear();
    // What Expand removed, now that no record points into it (MuseNote RC260)
    for (Object *removed : m_removed) delete removed;
    m_removed.clear();
}

void ExpansionMap::RecordMade(Object *object)
{
    // (only while the document's ids are recorded; as made, not as met by a walk of what is shown: such an id is
    // looked for as before)
    if (m_writtenIds.empty()) return;
    m_writtenIds[object->GetID()].push_back(object);
    for (Object *child : object->GetChildren()) this->RecordMade(child);
}

Object *ExpansionMap::FindWritten(Object *parent, const std::string &id, bool says)
{
    // No object has it: nothing is found (every object of the document is recorded, and every one Expand makes)
    const auto written = m_writtenIds.find(id);
    if (written == m_writtenIds.end()) return NULL;
    // One object has it, which a walk of what is shown met: found where it stands under [parent]. (An id held twice,
    // which no document should do, one under something hidden, or one Expand made: looked for as before)
    if (says && (written->second.size() > 1) && m_idsHeldTwice.insert(id).second) {
        LogWarning("ExpansionMap::Expand: the id '%s' is held by %d elements", id.c_str(), (int)written->second.size());
    }
    const auto shown = m_shownIds.find(id);
    if ((written->second.size() != 1) || (shown == m_shownIds.end()) || (shown->second.size() != 1)) {
        return parent->FindDescendantByID(id);
    }
    Object *object = shown->second.front();
    for (const Object *up = object->GetParent(); up; up = up->GetParent()) {
        if (up == parent) return object;
    }
    return NULL;
}

void ExpansionMap::ClearWrittenContexts()
{
    m_startContexts.clear();
    m_endContexts.clear();
    m_copyOf.clear();
}

void ExpansionMap::RecordWrittenContexts(const Object *root)
{
    this->ClearWrittenContexts();
    WrittenContext context;
    // (a score's own first score definition stands apart from its children)
    if (root->Is(SCORE)) {
        const ScoreDef *first = vrv_cast<const Score *>(root)->GetScoreDef();
        if (first) ApplyDefinitions(first, context);
    }
    this->RecordWrittenContexts(root, context);
}

void ExpansionMap::RecordWrittenContexts(const Object *object, WrittenContext &context)
{
    const bool part = object->Is({ SECTION, ENDING, MEASURE }) || object->IsEditorialElement();
    if (part) m_startContexts[object->GetID()] = context;
    if (object->Is({ SCOREDEF, STAFFDEF, STAFFGRP })) {
        ApplyDefinitions(object, context);
        return;
    }
    ApplyDefinitions(object, context);
    for (const Object *child : object->GetChildren()) this->RecordWrittenContexts(child, context);
    if (part) m_endContexts[object->GetID()] = context;
}

void ExpansionMap::RestateWrittenContext(Object *previous, Object *part)
{
    // The order places a copy of a part (or the part itself) after what was played before it. What the score
    // definitions in effect there say is what the bar before it in the play ended with, and not the part's own when
    // it was written after another bar: a time signature written before the part, or at the score's start, was lost
    // on its later passes (MuseNote RC58). What of its own differs is said again just before it
    if (!previous || !part || previous->Is(EXPANSION) || !part->GetParent()) return;
    const auto writtenOf = [this](const Object *object) {
        const auto copy = m_copyOf.find(object->GetID());
        return (copy != m_copyOf.end()) ? copy->second : object->GetID();
    };
    const auto end = m_endContexts.find(writtenOf(previous));
    const auto start = m_startContexts.find(writtenOf(part));
    if ((end == m_endContexts.end()) || (start == m_startContexts.end())) return;
    WrittenContext inEffect = end->second;
    Object *parent = part->GetParent();
    // and what the score definitions standing between them say (one written just before the part, the first time)
    if (previous->GetParent() == parent) {
        for (int i = previous->GetIdx() + 1; i < part->GetIdx(); ++i) {
            const Object *between = parent->GetChild(i);
            if (between->Is({ SCOREDEF, STAFFDEF })) ApplyDefinitions(between, inEffect);
        }
    }
    const WrittenContext &own = start->second;
    const std::string id = part->GetID() + "-def";
    ScoreDef *restated = NULL;
    int ids = 0;
    const auto add = [&](Object *parentOf, const Object *element) {
        if (!restated) {
            restated = new ScoreDef();
            restated->SetID(id);
        }
        Object *copy = CopyAs(element, id + "-" + std::to_string(++ids));
        (parentOf ? parentOf : restated)->AddChild(copy);
        return copy;
    };
    if (own.meterSig && (ValueOf(own.meterSig) != ValueOf(inEffect.meterSig))) add(NULL, own.meterSig);
    if (own.keySig && (ValueOf(own.keySig) != ValueOf(inEffect.keySig))) add(NULL, own.keySig);
    std::map<int, StaffDef *> staffDefs;
    StaffGrp *staffGrp = NULL;
    const auto staffDefOf = [&](int n) {
        auto found = staffDefs.find(n);
        if (found != staffDefs.end()) return found->second;
        if (!restated) {
            restated = new ScoreDef();
            restated->SetID(id);
        }
        if (!staffGrp) {
            staffGrp = new StaffGrp();
            staffGrp->SetID(id + "-" + std::to_string(++ids));
            restated->AddChild(staffGrp);
        }
        StaffDef *staffDef = new StaffDef();
        staffDef->SetID(id + "-" + std::to_string(++ids));
        staffDef->SetN(n);
        staffGrp->AddChild(staffDef);
        staffDefs[n] = staffDef;
        return staffDef;
    };
    for (const auto &[n, clef] : own.clefs) {
        const auto there = inEffect.clefs.find(n);
        if ((there != inEffect.clefs.end()) && (ValueOf(there->second) == ValueOf(clef))) continue;
        add(staffDefOf(n), clef);
    }
    std::set<int> transposed;
    for (const auto &[n, staffDef] : own.transpositions) transposed.insert(n);
    for (const auto &[n, staffDef] : inEffect.transpositions) transposed.insert(n);
    for (const int n : transposed) {
        const auto ownIter = own.transpositions.find(n);
        const auto thereIter = inEffect.transpositions.find(n);
        const std::pair<int, int> wanted = TranspositionOf((ownIter != own.transpositions.end()) ? ownIter->second : NULL);
        const std::pair<int, int> there
            = TranspositionOf((thereIter != inEffect.transpositions.end()) ? thereIter->second : NULL);
        if (wanted == there) continue;
        StaffDef *staffDef = staffDefOf(n);
        staffDef->SetTransSemi(wanted.first);
        staffDef->SetTransDiat(wanted.second);
    }
    if (restated) {
        parent->InsertBefore(part, restated);
        this->RecordMade(restated);
    }
}

//----------------------------------------------------------------------------
// ExpansionMap::Copier
//----------------------------------------------------------------------------

/**
 * What Expand does with each step of the walk (Walk): where an order's scope was played already, a new container for
 * what it plays, and each part it plays put in its place: the part itself, moved there, or a copy. Once the order it
 * began with ends, what was not played is removed, where it is asked to be. (The walk and the copy were one function:
 * MuseNote RC306)
 */
class ExpansionMap::Copier : public OrderOfPlayVisitor {
public:
    Copier(ExpansionMap &map, std::set<std::string> &existingList, Object *prevSect, xsdAnyURI_List &deletionList,
        bool deleteList)
        : m_prevSect(prevSect)
        , m_map(map)
        , m_existingList(existingList)
        , m_deletionList(deletionList)
        , m_deleteList(deleteList)
    {
    }

    bool Begin(Expansion *expansion, Object *parent) override;
    void Play(Object *currSect, Object *parent) override;
    void End(Expansion *expansion, Object *parent) override;

    /** What was played last */
    Object *m_prevSect;

private:
    ExpansionMap &m_map;
    /** The xml:id strings of elements already in the document */
    std::set<std::string> &m_existingList;
    /** The xml:id strings of elements not cloned, to be deleted at the end */
    xsdAnyURI_List &m_deletionList;
    const bool m_deleteList;
    /** Where each order begun puts what it plays: the container made for it, or none (where it stands) */
    std::vector<Object *> m_insertHere;
};

bool ExpansionMap::Copier::Begin(Expansion *expansion, Object *parent)
{
    assert(m_prevSect);
    assert(m_prevSect->GetParent());

    Object *insertHere = nullptr; // cloned parent container

    // If expansion parent already exists, create a new empty such element
    if (m_existingList.contains(parent->GetID())) {
        Object *newContainer;
        // check type of expansion parent
        if (parent->Is(SECTION)) {
            newContainer = static_cast<Object *>(new Section());
        }
        else if (parent->Is(ENDING)) {
            newContainer = static_cast<Object *>(new Ending());
        }
        else if (parent->Is(LEM)) {
            newContainer = static_cast<Object *>(new Lem());
        }
        else if (parent->Is(RDG)) {
            newContainer = static_cast<Object *>(new Rdg());
        }
        else {
            LogWarning(
                "ExpansionMap::Expand: Expansion element %s has unsupported parent type.", expansion->GetID().c_str());
            return false;
        }

        assert(parent->GetParent());
        // The part of the parent's parent that prevSect stands in, by prevSect's ancestors. (GetDirectChild searched
        // all of the parent's parent first, which grows with every copy: MuseNote RC93)
        Object *referenceChild = m_prevSect;
        while (referenceChild && (referenceChild->GetParent() != parent->GetParent())) {
            referenceChild = referenceChild->GetParent();
        }
        assert(referenceChild);
        parent->GetParent()->InsertAfter(referenceChild, newContainer);
        m_map.GeneratePredictableIDs(parent, newContainer);
        // A copy of the container, recorded as each copy of a part is: the next is named after it, and it leads back
        // to the container as written. (Its name counted the copies recorded, which it was never one of: every new
        // container of a part was named the same, 30 sections "R-rend2" in an order four levels deep. MuseNote RC204)
        m_map.AddExpandedIDToExpansionMap(parent->GetID(), newContainer->GetID());
        m_map.RecordMade(newContainer);
        LogDebug("Creating new container <%s> for expansion element %s", newContainer->GetClassName().c_str(),
            newContainer->GetID().c_str());

        insertHere = newContainer;
    }
    else {
        m_existingList.insert(parent->GetID());
    }

    // find and add all relevant (and new) expansion sibling ids to deletionList
    for (Object *siblings : parent->GetChildren()) {
        if (siblings->Is({ SECTION, ENDING, LEM, RDG })
            && std::count(m_deletionList.begin(), m_deletionList.end(), siblings->GetID()) == 0) {
            m_deletionList.push_back(siblings->GetID());
        }
    }

    m_insertHere.push_back(insertHere);
    return true;
}

void ExpansionMap::Copier::Play(Object *currSect, Object *parent)
{
    const std::string id = currSect->GetID();
    Object *insertHere = m_insertHere.back();
    // What was played last; or, where that stands inside an ending this part is not of, the ending (a part of an
    // ending is a section inside it: MuseNote RC62)
    Object *after = m_prevSect;
    while (after->GetParent() && after->GetParent()->Is(ENDING) && (after->GetParent() != currSect->GetParent())) {
        after = after->GetParent();
    }
    // id already in existingList or currSect is not in expansion parent, clone object, update ids, insert it
    if (m_existingList.contains(id) || (insertHere != NULL && currSect->GetParent() != insertHere)) {

        // clone current section/ending/rdg/lem and rename it, adding -"rend2" for the first repetition etc.
        Object *clonedObject = currSect->Clone();
        clonedObject->CloneReset();
        m_map.GeneratePredictableIDs(currSect, clonedObject);

        // get IDs of old and new sections and add them to m_map
        std::vector<std::string> oldIds;
        oldIds.push_back(currSect->GetID());
        m_map.GetIDList(currSect, oldIds);
        std::vector<std::string> clonedIds;
        clonedIds.push_back(clonedObject->GetID());
        m_map.GetIDList(clonedObject, clonedIds);
        for (int i = 0; (i < (int)oldIds.size()) && (i < (int)clonedIds.size()); ++i) {
            m_map.AddExpandedIDToExpansionMap(oldIds.at(i), clonedIds.at(i));
        }

        // go through cloned objects, find TimePointing/SpanningInterface, PListInterface, LinkingInterface
        m_map.UpdateIDs(clonedObject);
        m_map.RecordMade(clonedObject);

        LogDebug("Cloning element in @plist: %s", clonedObject->GetID().c_str());

        if (insertHere != NULL) {
            insertHere->AddChild(clonedObject); // add to new container, if it exists
        }
        else {
            after->GetParent()->InsertAfter(after, clonedObject); // or add after previous section
        }
        // played under its own score definitions (MuseNote RC58)
        m_map.m_copyOf[clonedObject->GetID()] = currSect->GetID();
        m_map.RestateWrittenContext(m_prevSect, clonedObject);

        m_prevSect = clonedObject;
        m_existingList.insert(clonedObject->GetID());
    }
    else { // add to existingList, remember previous element, re-order if necessary

        // A part of an ending is put in its place with its ending, the first time any of its parts is played; where
        // another of them was played before, by itself, taken out of it. (It stayed where it is written, also where the
        // order plays it after something written further on: MuseNote RC393)
        Object *moved = currSect;
        Object *ending = currSect->GetParent();
        if (ending->Is(ENDING) && (ending != parent) && (after->GetParent() != ending)) {
            if (m_existingList.contains(ending->GetID())) {
                ending->DetachChild(currSect->GetIdx());
                after->GetParent()->InsertAfter(after, currSect);
            }
            else {
                moved = ending;
            }
        }

        bool moveCurrentElement = false;
        int prevIdx = after->GetIdx();
        int childCount = after->GetParent()->GetChildCount();
        int currIdx = moved->GetIdx();

        // check re-order when within same parent
        if (moved->GetParent()->GetID() == after->GetParent()->GetID()) {
            // If prevSect has a next element and if it is different than the currSect or has no next element,
            // move it to after the currSect. What plays nothing (a system or page break, a score definition)
            // is looked past: the very next element was taken, and a break after prevSect left a
            // part written ahead of its turn where it stands, played out of the order (MuseNote RC139)
            Object *nextElement = NULL;
            for (int i = prevIdx + 1; (i < childCount) && !nextElement; ++i) {
                Object *child = after->GetParent()->GetChild(i);
                if (!child->Is({ SB, PB, SCOREDEF })) nextElement = child;
            }
            if (nextElement) {
                if (nextElement->Is({ SECTION, ENDING, LEM, RDG }) && nextElement != moved) {
                    moveCurrentElement = true;
                }
            }
            else {
                moveCurrentElement = true;
            }
        }

        // move prevSect to after currSect
        if (moveCurrentElement && currIdx < prevIdx && prevIdx < childCount) {
            LogDebug("Re-ordering element %s to after %s", moved->GetID().c_str(), after->GetID().c_str());
            moved->GetParent()->RotateChildren(currIdx, currIdx + 1, prevIdx + 1);
        }
        else {
            LogDebug("Leaving existing element %s", currSect->GetID().c_str());
        }
        // played under its own score definitions (MuseNote RC58)
        m_map.RestateWrittenContext(m_prevSect, currSect);

        m_prevSect = currSect;
        m_existingList.insert(id);
        // An ending a part stands inside is played with it, not removed as unplayed (MuseNote RC62). Of its other parts,
        // one the order never plays is (RC393)
        for (Object *up = currSect->GetParent(); up && (up != parent); up = up->GetParent()) {
            m_existingList.insert(up->GetID());
            if (!up->Is(ENDING)) continue;
            for (const Object *part : up->GetChildren()) {
                if (part->Is(SECTION)
                    && (std::count(m_deletionList.begin(), m_deletionList.end(), part->GetID()) == 0)) {
                    m_deletionList.push_back(part->GetID());
                }
            }
        }
    }
}

void ExpansionMap::Copier::End(Expansion *, Object *parent)
{
    m_insertHere.pop_back();
    // at the very end, remove unused sections from structure if not in existingList
    if (!m_insertHere.empty() || !m_deleteList) return;
    for (std::string del : m_deletionList) {
        if (!m_existingList.contains(del)) {
            Object *currSect = m_map.FindWritten(parent, del, true); // find section pointer for id string
            // Removed already, with a section that holds it and was not played either (it was read)
            if (!currSect) continue;

            int idx = currSect->GetIdx();
            LogDebug("ExpansionMap::Expand: Removing unused section/ending/rdg/lem with id %s", del.c_str());
            // Kept, and freed when the written ids are cleared: they point into it until every expansion has run.
            // (Dropped where it was detached, it was never freed: MuseNote RC260)
            m_map.m_removed.push_back(currSect->GetParent()->DetachChild(idx));
        }
    }
}

//----------------------------------------------------------------------------
// ExpansionMap: the walk of an order of play
//----------------------------------------------------------------------------

void ExpansionMap::Walk(Expansion *expansion, OrderOfPlayVisitor &visitor, bool says)
{
    assert(expansion);
    Object *parent = expansion->GetParent();
    assert(parent);

    xsdAnyURI_List expansionPlist = expansion->GetPlist();
    if (expansionPlist.empty()) {
        if (says) {
            LogWarning("ExpansionMap::Expand: Expansion element %s has empty @plist. Nothing expanded.",
                expansion->GetID().c_str());
        }
        return;
    }

    // The order's scope: its parent, or, where that is an editorial element holding none of the parts it names (an
    // <orig> or <reg> of a <choice> of orders: Humdrum's alternative lists), the nearest ancestor that holds them. (Its
    // parts were looked for under the <orig>, and stand beside the <choice>: the order was not followed, and the score
    // played its bars once. MuseNote RC98)
    const auto holdsANamedPart = [this, &expansionPlist, says](Object *scope) {
        for (const std::string &ref : expansionPlist) {
            if (this->FindWritten(scope, (ref.rfind("#", 0) == 0) ? ref.substr(1) : ref, says)) return true;
        }
        return false;
    };
    while (parent->IsEditorialElement() && parent->GetParent() && !holdsANamedPart(parent)) {
        parent = parent->GetParent();
    }

    if (!visitor.Begin(expansion, parent)) return;

    // iterate over expansion plist
    for (std::string id : expansionPlist) {
        if (!visitor.GoesOn()) break;
        if (says) LogDebug("Looking for element in @plist: %s", id.c_str());
        if (id.rfind("#", 0) == 0) id = id.substr(1, id.size() - 1); // remove leading hash from id
        Object *currSect = this->FindWritten(parent, id, says); // find section pointer for id string
        if (currSect == NULL) {
            // Warn about referenced element not found and continue
            if (says) LogWarning("ExpansionMap::Expand: Element referenced in @plist not found: %s", id.c_str());
            continue;
        }
        // An order plays sections, endings, measures and what an edition marks of them (a reading, a choice and
        // what it chooses between, an addition...), and nothing inside a measure: anything else is passed over as
        // an element that is not there. (A layer named again after a section was put into the section, where the
        // timemap ended the process)
        if (!(currSect->Is({ SECTION, ENDING, MEASURE, EXPANSION }) || currSect->IsEditorialElement())
            || currSect->GetFirstAncestor(MEASURE)) {
            if (says) LogWarning("ExpansionMap::Expand: Element referenced in @plist is not played: %s", id.c_str());
            continue;
        }
        if (currSect->Is(EXPANSION)) { // if id is itself an expansion, resolve it recursively
            Expansion *currExpansion = vrv_cast<Expansion *>(currSect);
            assert(currExpansion);
            // An expansion that names itself, or one that is being expanded, has no end: it is passed over as an
            // element that is not there. (It was followed until the stack ran out)
            if ((currExpansion == expansion)
                || (std::find(m_expanding.begin(), m_expanding.end(), currExpansion) != m_expanding.end())) {
                if (says) LogWarning("ExpansionMap::Expand: Expansion in @plist named within itself: %s", id.c_str());
                continue;
            }
            m_expanding.push_back(expansion);
            this->Walk(currExpansion, visitor, says);
            m_expanding.pop_back();
        }
        else {
            visitor.Play(currSect, parent);
        }
    }
    visitor.End(expansion, parent);
}

Object *ExpansionMap::Expand(Expansion *expansion, std::set<std::string> &existingList, Object *prevSect,
    xsdAnyURI_List &deletionList, bool deleteList)
{
    Copier copier(*this, existingList, prevSect, deletionList, deleteList);
    this->Walk(expansion, copier, true);
    return copier.m_prevSect;
}

namespace {

    /**
     * The measures an order of play plays, in its order (each part's in score order), as it is walked: none once
     * walking it costs more than OrderOfPlay follows, each order begun and each part played one step, each measure one
     */
    class PlayedMeasures : public OrderOfPlayVisitor {
    public:
        bool Begin(Expansion *, Object *) override { return this->Takes(1); }
        void Play(Object *part, Object *) override
        {
            if (!this->Takes(1)) return;
            auto known = m_measuresOf.find(part);
            if (known == m_measuresOf.end()) {
                std::vector<const Measure *> measures;
                if (part->Is(MEASURE)) {
                    measures.push_back(vrv_cast<const Measure *>(part));
                }
                else {
                    for (const Object *measure : part->FindAllDescendantsByType(MEASURE)) {
                        measures.push_back(vrv_cast<const Measure *>(measure));
                    }
                }
                known = m_measuresOf.emplace(part, std::move(measures)).first;
            }
            if (!this->Takes(known->second.size())) return;
            m_played.insert(m_played.end(), known->second.begin(), known->second.end());
        }
        void End(Expansion *, Object *) override {}
        bool GoesOn() const override { return !m_isPast; }

        /** What was played: none where it is more than is followed */
        std::vector<const Measure *> GetPlayed() const
        {
            return m_isPast ? std::vector<const Measure *>() : m_played;
        }

    private:
        bool Takes(size_t steps)
        {
            m_steps += steps;
            m_isPast = m_isPast || (m_steps > OrderOfPlay::s_maxCost);
            return !m_isPast;
        }

        /** Each part's measures, as first played (a part played again is not looked through again) */
        std::map<const Object *, std::vector<const Measure *>> m_measuresOf;
        std::vector<const Measure *> m_played;
        size_t m_steps = 0;
        bool m_isPast = false;
    };

} // namespace

std::vector<const Measure *> ExpansionMap::MeasuresPlayed(Expansion *expansion)
{
    PlayedMeasures played;
    this->Walk(expansion, played, false);
    return played.GetPlayed();
}

void ExpansionMap::RecordPlayedOn(
    const std::vector<const Measure *> &written, const std::vector<std::vector<const Measure *>> &plays)
{
    m_playedOn.clear();
    std::map<const Measure *, int> placeOf;
    for (const Measure *measure : written) placeOf.emplace(measure, (int)placeOf.size());
    // Each place: whether it is played, and whether the play goes from it straight into the next place
    std::vector<bool> isPlayed(written.size(), false);
    std::vector<bool> goesOn(written.size(), false);
    for (const std::vector<const Measure *> &play : plays) {
        int previous = -1;
        for (const Measure *measure : play) {
            const auto found = placeOf.find(measure);
            const int place = (found != placeOf.end()) ? found->second : -1;
            if (place >= 0) isPlayed[place] = true;
            if ((previous >= 0) && (place == previous + 1)) goesOn[previous] = true;
            previous = place;
        }
    }
    // From the last place back: each played place reaches as far as the next does, where the play goes on into it
    int reach = -1;
    for (int place = (int)written.size() - 1; place >= 0; --place) {
        reach = !isPlayed[place] ? -1 : (goesOn[place] ? reach : place);
        m_playedOn[written[place]->GetID()] = { place, reach };
    }
}

bool ExpansionMap::IsPlayedOnTo(const Measure *from, const Measure *to) const
{
    if (!from || !to || (from == to)) return true;
    const auto fromIter = m_playedOn.find(from->GetID());
    const auto toIter = m_playedOn.find(to->GetID());
    if ((fromIter == m_playedOn.end()) || (toIter == m_playedOn.end())) return true;
    const auto [fromPlace, fromReach] = fromIter->second;
    const auto [toPlace, toReach] = toIter->second;
    // (nothing the order says: either is never played, or [to] is not written after [from])
    if ((fromReach < 0) || (toReach < 0) || (toPlace <= fromPlace)) return true;
    return (toPlace <= fromReach);
}

bool ExpansionMap::UpdateIDs(Object *object)
{
    for (Object *o : object->GetChildren()) {
        o->IsExpansion(true);
        if (o->HasInterface(INTERFACE_TIME_POINT)) {
            TimePointInterface *interface = o->GetTimePointInterface();
            assert(interface);
            // @startid
            std::string oldStartId = interface->GetStartid();
            if (oldStartId.rfind("#", 0) == 0) oldStartId = oldStartId.substr(1, oldStartId.size() - 1);
            std::string newStartId = this->LastOf(oldStartId);
            if (!newStartId.empty()) interface->SetStartid("#" + newStartId);
        }
        if (o->HasInterface(INTERFACE_TIME_SPANNING)) {
            TimeSpanningInterface *interface = o->GetTimeSpanningInterface();
            assert(interface);
            // @startid
            std::string oldStartId = interface->GetStartid();
            if (oldStartId.rfind("#", 0) == 0) oldStartId = oldStartId.substr(1, oldStartId.size() - 1);
            std::string newStartId = this->LastOf(oldStartId);
            if (!newStartId.empty()) interface->SetStartid("#" + newStartId);
            // @endid
            oldStartId = interface->GetEndid();
            if (oldStartId.rfind("#", 0) == 0) oldStartId = oldStartId.substr(1, oldStartId.size() - 1);
            std::string newEndId = this->LastOf(oldStartId);
            if (!newEndId.empty()) interface->SetEndid("#" + newEndId);
        }
        if (o->HasInterface(INTERFACE_PLIST)) {
            PlistInterface *interface = o->GetPlistInterface(); // @plist
            assert(interface);
            xsdAnyURI_List oldList = interface->GetPlist();
            xsdAnyURI_List newList;
            for (std::string oldRefString : oldList) {
                if (oldRefString.rfind("#", 0) == 0) oldRefString = oldRefString.substr(1, oldRefString.size() - 1);
                newList.push_back("#" + this->LastOf(oldRefString));
            }
            interface->SetPlist(newList);
        }
        else if (o->HasInterface(INTERFACE_LINKING)) {
            LinkingInterface *interface = o->GetLinkingInterface();
            assert(interface);
            // @sameas
            std::string oldIdString = interface->GetSameas();
            if (oldIdString.rfind("#", 0) == 0) oldIdString = oldIdString.substr(1, oldIdString.size() - 1);
            std::string newIdString = this->LastOf(oldIdString);
            if (!newIdString.empty()) interface->SetSameas("#" + newIdString);
            // @next
            oldIdString = interface->GetNext();
            if (oldIdString.rfind("#", 0) == 0) oldIdString = oldIdString.substr(1, oldIdString.size() - 1);
            newIdString = this->LastOf(oldIdString);
            if (!newIdString.empty()) interface->SetNext("#" + newIdString);
            // @prev
            oldIdString = interface->GetPrev();
            if (oldIdString.rfind("#", 0) == 0) oldIdString = oldIdString.substr(1, oldIdString.size() - 1);
            newIdString = this->LastOf(oldIdString);
            if (!newIdString.empty()) interface->SetPrev("#" + newIdString);
            // @copyof
            oldIdString = interface->GetCopyof();
            if (oldIdString.rfind("#", 0) == 0) oldIdString = oldIdString.substr(1, oldIdString.size() - 1);
            newIdString = this->LastOf(oldIdString);
            if (!newIdString.empty()) interface->SetCopyof("#" + newIdString);
            // @synch
            oldIdString = interface->GetSynch();
            if (oldIdString.rfind("#", 0) == 0) oldIdString = oldIdString.substr(1, oldIdString.size() - 1);
            newIdString = this->LastOf(oldIdString);
            if (!newIdString.empty()) interface->SetSynch("#" + newIdString);
            // @corresp is already handle by the Object::Clone and LinkingInterface::AddBackLink
        }
        this->UpdateIDs(o);
    }
    return true;
}

//----------------------------------------------------------------------------
// The spans of the score as played (patch 60; MuseNote's V3_2_0_37, root cause RC18)
//----------------------------------------------------------------------------

namespace {

std::string WithoutHash(const std::string &ref)
{
    return (ref.rfind("#", 0) == 0) ? ref.substr(1) : ref;
}

// Every element with an id under [object], in score order
void CollectWithIds(Object *object, std::vector<Object *> &found)
{
    for (Object *child : object->GetChildren()) {
        if (!child->GetID().empty()) found.push_back(child);
        CollectWithIds(child, found);
    }
}

// What joins notes: it is there in a pass only where they are played one after the other
bool JoinsNotes(const Object *element)
{
    return element->Is({ TIE, GLISS, BEAMSPAN });
}

// The last note, chord or rest of the layer [layerN] of the staff [staffN] in [measure], or of the staff's first layer
// where [layerN] is 0 or not there. Null where the staff has none there.
LayerElement *LastCovered(Measure *measure, int staffN, int layerN)
{
    AttNIntegerComparison isStaff(STAFF, staffN);
    Object *staff = measure->FindDescendantByComparison(&isStaff, 1);
    if (!staff) return NULL;
    Object *layer = NULL;
    if (layerN > 0) {
        AttNIntegerComparison isLayer(LAYER, layerN);
        layer = staff->FindDescendantByComparison(&isLayer, 1);
    }
    if (!layer) layer = staff->GetFirst(LAYER);
    if (!layer) return NULL;
    ClassIdsComparison isTime({ CHORD, NOTE, REST, MREST, MULTIREST, SPACE, MSPACE });
    ListOfObjects elements;
    layer->FindAllDescendantsByComparison(&elements, &isTime);
    for (auto it = elements.rbegin(); it != elements.rend(); ++it) {
        // A chord's note: the chord is what is played
        if ((*it)->Is(NOTE) && (*it)->GetFirstAncestor(CHORD)) continue;
        return vrv_cast<LayerElement *>(*it);
    }
    return NULL;
}

} // namespace

void ExpansionMap::FollowSpansInOrder(Object *root, const std::map<std::string, int> &writtenBars)
{
    // The measures as played, each with the place in the score as written of the measure it is a copy of (-1: none)
    std::vector<Measure *> played;
    for (Object *object : root->FindAllDescendantsByType(MEASURE)) played.push_back(vrv_cast<Measure *>(object));
    const int count = (int)played.size();
    std::vector<int> written(count, -1);
    // Every element by its id with the measure played it is in; the copies of each element of the score as written,
    // by that measure; and the spanning elements
    std::map<std::string, std::pair<Object *, int>> byId;
    std::map<std::string, std::map<int, Object *>> copiesOf;
    std::vector<std::pair<Object *, int>> spans;
    for (int k = 0; k < count; ++k) {
        const auto bar = writtenBars.find(this->FirstOf(played[k]->GetID()));
        if (bar != writtenBars.end()) written[k] = bar->second;
        std::vector<Object *> elements;
        CollectWithIds(played[k], elements);
        for (Object *element : elements) {
            byId[element->GetID()] = { element, k };
            copiesOf[this->FirstOf(element->GetID())].emplace(k, element);
            if (element->HasInterface(INTERFACE_TIME_SPANNING)) spans.push_back({ element, k });
        }
    }

    // Where the play goes from each bar as written; and the notes of each measure played that the score writes an arc
    // into from another bar
    std::set<std::pair<int, int>> goesOn;
    for (int k = 1; k < count; ++k) goesOn.insert({ written[k - 1], written[k] });
    std::map<int, std::vector<const Note *>> arcsInto;
    std::set<std::string> seen;
    for (const auto &[element, k] : spans) {
        if (!element->Is(TIE)) continue;
        const TimeSpanningInterface *tie = element->GetTimeSpanningInterface();
        assert(tie);
        const auto to = byId.find(WithoutHash(tie->GetEndid()));
        if ((to == byId.end()) || !to->second.first->Is(NOTE)) continue;
        // From another bar: its start note's; or, for a tie placed by its time (MEI 5: a tie "must have one of the
        // attributes: startid, tstamp, tstamp.ges or tstamp.real"), its own bar, or the bar before it where it starts at
        // the barline, before the first beat. The Humdrum reader writes the arc into a second ending so, from that
        // ending's barline ("hanging-initial-ending"): it was held only where a note started it, and the Humdrum copy of
        // a song struck that ending's first note again
        bool isFromAnother = false;
        if (tie->HasStartid()) {
            const auto from = byId.find(WithoutHash(tie->GetStartid()));
            if (from == byId.end()) continue;
            isFromAnother = (written[from->second.second] != written[to->second.second]);
        }
        else if (tie->HasTstamp()) {
            isFromAnother = (written[k] != written[to->second.second]) || (tie->GetTstamp() < 1.0);
        }
        if (!isFromAnother) continue;
        const std::string arc = this->FirstOf(to->first);
        if (!seen.insert(arc).second) continue;
        for (const auto &[place, copy] : copiesOf[arc]) arcsInto[place].push_back(vrv_cast<const Note *>(copy));
    }
    // The one of them in the measure played at [place] that has the staff and the pitch of [note], in its layer first
    const auto arcInto = [&arcsInto](int place, const Note *note) {
        const Note *found = NULL;
        for (const Note *other : arcsInto[place]) {
            if (!other->IsUnisonWith(note) || (other->GetAncestorStaff()->GetN() != note->GetAncestorStaff()->GetN())) {
                continue;
            }
            const bool isInLayer = (vrv_cast<const Layer *>(other->GetFirstAncestor(LAYER))->GetN()
                == vrv_cast<const Layer *>(note->GetFirstAncestor(LAYER))->GetN());
            if (isInLayer) return other;
            if (!found) found = other;
        }
        return found;
    };

    std::vector<Object *> outOfPass;
    for (const auto &[element, k] : spans) {
        TimeSpanningInterface *span = element->GetTimeSpanningInterface();
        assert(span);
        // Where it starts: its start's measure, or its own where it starts at a time
        int from = k;
        Object *start = NULL;
        if (span->HasStartid()) {
            const auto found = byId.find(WithoutHash(span->GetStartid()));
            if (found == byId.end()) continue;
            start = found->second.first;
            from = found->second.second;
        }
        // Where it ends in the score as written: the measure of its end, or the count of measures from its own
        int endBar = -1;
        std::string endWritten;
        if (span->HasEndid()) {
            const auto found = byId.find(WithoutHash(span->GetEndid()));
            if (found == byId.end()) continue;
            endWritten = this->FirstOf(found->first);
            endBar = written[found->second.second];
        }
        else if (span->HasTstamp2()) {
            if (written[k] < 0) continue;
            endBar = written[k] + span->GetTstamp2().first;
        }
        else {
            continue;
        }
        const int startBar = written[from];
        if ((startBar < 0) || (endBar < 0)) continue;
        const int low = std::min(startBar, endBar);
        const int high = std::max(startBar, endBar);

        // The play from its start while it stays within the bars it spans, up to its end. Its start played again
        // is the next pass's, with its own copy of it.
        int reached = -1;
        int last = from;
        std::map<int, int> passed; // each measure as written, where the play passed it on the way
        for (int q = from; q < count; ++q) {
            if ((written[q] < low) || (written[q] > high)) break;
            if ((q > from) && (written[q] == startBar)) break;
            passed.emplace(written[q], q);
            last = q;
            if (written[q] == endBar) {
                reached = q;
                break;
            }
        }

        if (reached >= 0) {
            if (span->HasEndid()) {
                const auto copies = copiesOf.find(endWritten);
                if (copies == copiesOf.end()) continue;
                const auto copy = copies->second.find(reached);
                if (copy == copies->second.end()) continue;
                span->SetEndid("#" + copy->second->GetID());
            }
            else {
                span->SetTstamp2({ reached - k, span->GetTstamp2().second });
            }
            // The notes it lists (a beam across bars): the copies played on the way
            if (element->HasInterface(INTERFACE_PLIST)) {
                PlistInterface *plist = element->GetPlistInterface();
                assert(plist);
                xsdAnyURI_List refs;
                for (const std::string &ref : plist->GetPlist()) {
                    refs.push_back(ref);
                    const auto found = byId.find(WithoutHash(ref));
                    if (found == byId.end()) continue;
                    const auto way = passed.find(written[found->second.second]);
                    if (way == passed.end()) continue;
                    const auto copies = copiesOf.find(this->FirstOf(found->first));
                    if (copies == copiesOf.end()) continue;
                    const auto copy = copies->second.find(way->second);
                    if (copy != copies->second.end()) refs.back() = "#" + copy->second->GetID();
                }
                plist->SetPlist(refs);
            }
            continue;
        }

        // Its end is not played in this pass
        if (JoinsNotes(element)) {
            // A tie is held over the jump where the play goes on with a note of its pitch that the score writes an arc
            // into, from the bar written before it: a later ending's first note, a coda's. So MuseScore 4.6 plays it
            // (TieJumpPoint: the note jumped to has an incoming tie). Such an arc itself, never played from its start
            // to its end in any pass, is no tie of the note it is written from. (The note was struck again, which the
            // score holds: MuseNote RC387)
            const Note *note = NULL;
            if (element->Is(TIE) && start && start->Is(NOTE) && (last == from) && goesOn.contains({ startBar, endBar })) {
                note = arcInto(from + 1, vrv_cast<const Note *>(start));
            }
            if (note) {
                span->SetEndid("#" + note->GetID());
            }
            else {
                outOfPass.push_back(element);
            }
            continue;
        }
        // It ends on the last note, chord or rest it covers before the play leaves its bars: on its start's staff and
        // layer, or on the staff it is given
        int staffN = 0;
        int layerN = 0;
        if (start && start->GetFirstAncestor(STAFF)) {
            staffN = vrv_cast<Staff *>(start->GetFirstAncestor(STAFF))->GetN();
            const Object *layer = start->GetFirstAncestor(LAYER);
            if (layer) layerN = vrv_cast<const Layer *>(layer)->GetN();
        }
        else if (!span->GetStaff().empty()) {
            staffN = span->GetStaff().front();
        }
        LayerElement *covered = (staffN > 0) ? LastCovered(played[last], staffN, layerN) : NULL;
        if (!covered) {
            LogWarning("ExpansionMap: %s %s is not played to its end in a pass, and has no note there to end on: it is "
                       "taken out of that pass",
                element->GetClassName().c_str(), element->GetID().c_str());
            outOfPass.push_back(element);
            continue;
        }
        span->SetEndid("#" + covered->GetID());
        span->ResetTimestamp2Log();
    }

    for (Object *element : outOfPass) {
        LogDebug("ExpansionMap: %s %s is not in this pass (its end is not played after its start)",
            element->GetClassName().c_str(), element->GetID().c_str());
        element->GetParent()->DeleteChild(element);
    }
}

bool ExpansionMap::AddExpandedIDToExpansionMap(const std::string &origXmlId, std::string newXmlId)
{
    // The copy joins the group of what it copies (a copy's copy too), or starts one with it. An id already in a group
    // stays in its own
    const auto group = m_groupOf.find(origXmlId);
    if (group != m_groupOf.end()) {
        m_groups[group->second].push_back(newXmlId);
        m_groupOf.emplace(newXmlId, group->second);
    }
    else {
        m_groupOf.emplace(origXmlId, m_groups.size());
        m_groupOf.emplace(newXmlId, m_groups.size());
        m_groups.push_back({ origXmlId, newXmlId });
    }
    return true;
}

std::vector<std::string> ExpansionMap::GetExpansionIDsForElement(const std::string &xmlId) const
{
    const auto group = m_groupOf.find(xmlId);
    if (group != m_groupOf.end()) return m_groups[group->second];
    return { xmlId };
}

std::string ExpansionMap::FirstOf(const std::string &xmlId) const
{
    const auto group = m_groupOf.find(xmlId);
    return (group != m_groupOf.end()) ? m_groups[group->second].front() : xmlId;
}

std::string ExpansionMap::LastOf(const std::string &xmlId) const
{
    const auto group = m_groupOf.find(xmlId);
    return (group != m_groupOf.end()) ? m_groups[group->second].back() : xmlId;
}

size_t ExpansionMap::CountOf(const std::string &xmlId) const
{
    const auto group = m_groupOf.find(xmlId);
    return (group != m_groupOf.end()) ? m_groups[group->second].size() : 1;
}

bool ExpansionMap::HasExpansionMap()
{
    return !m_groupOf.empty();
}

void ExpansionMap::GetIDList(Object *object, std::vector<std::string> &idList)
{
    for (Object *o : object->GetChildren()) {
        idList.push_back(o->GetID());
        this->GetIDList(o, idList);
    }
}

void ExpansionMap::GeneratePredictableIDs(Object *source, Object *target)
{
    target->SetID(
        source->GetID() + "-rend" + std::to_string(this->CountOf(source->GetID()) + 1));

    ArrayOfObjects sourceObjects = source->GetChildren();
    ArrayOfObjects targetObjects = target->GetChildren();
    if (sourceObjects.size() <= 0 || sourceObjects.size() != targetObjects.size()) return;

    unsigned i = 0;
    for (Object *s : sourceObjects) {
        this->GeneratePredictableIDs(s, targetObjects.at(i++));
    }
}

void ExpansionMap::ToJson(std::string &output)
{
    jsonxx::Object expansionmap;
    for (const auto &[id, group] : m_groupOf) {
        const std::vector<std::string> &ids = m_groups[group];
        jsonxx::Array expandedIds;
        for (auto i : ids) expandedIds << i;
        expansionmap << id << expandedIds;
        ;
    }
    output = expansionmap.json();
}

namespace {

    /** What the marks in a measure say of the order of play: its segno's and its coda's labels (none where it has
     * none), its fine, its jumps */
    struct PlayMarks {
        std::string m_segno;
        std::string m_coda;
        // the marks that give them: where they stand in the measure (MuseNote RC281)
        const ControlElement *m_segnoMark = NULL;
        const ControlElement *m_codaMark = NULL;
        bool m_fine = false;
        std::list<int> m_fineTimes; // (the passes a Fine names: MuseNote RC79)
        std::vector<play::JumpInfo> m_jumps;
    };

    /**
     * The marks of [measure] that say something of the order: a repeatMark by its function, and a direction typed
     * as the MusicXML reader types the jumps it reads ("dacapo", "dalsegno", "tocoda", "fine"). MEI has no function
     * for a To Coda: a coda repeatMark whose type's first token is "toCoda" is one (as MuseNote's editor writes it;
     * it was read as a second coda, and a D.S. al Coda made there never went to its coda: MuseNote RC72).
     */
    PlayMarks MarksOf(const Measure *measure)
    {
        PlayMarks marks;
        // A mark's label, or the one the rule takes without one; its times, where it names them (MuseNote RC41)
        const auto labelOf = [](const ControlElement *mark, const std::string &unlabelled) {
            return mark->HasLabel() ? mark->GetLabel() : unlabelled;
        };
        const auto jump = [&marks](play::JumpInfo::JUMPTYPE type, const std::string &label,
                              const std::vector<std::string> &tokens) {
            std::list<int> times{ (type == play::JumpInfo::TOCODA) ? 2 : 1 };
            bool timesGiven = false;
            bool playRepeats = false;
            for (const std::string &token : tokens) {
                if (const auto named = order::TimesOf(token)) {
                    times = *named;
                    timesGiven = true;
                }
                playRepeats = playRepeats || (token == "repeats");
            }
            marks.m_jumps.push_back(play::JumpInfo(type, label, times, timesGiven));
            marks.m_jumps.back().m_playRepeats = playRepeats;
        };
        for (const Object *child : measure->GetChildren()) {
            if (child->Is(REPEATMARK)) {
                const RepeatMark *mark = vrv_cast<const RepeatMark *>(child);
                switch (mark->GetFunc()) {
                    case repeatMarkLog_FUNC_segno:
                        marks.m_segno = labelOf(mark, "segno");
                        marks.m_segnoMark = mark;
                        break;
                    case repeatMarkLog_FUNC_coda: {
                        const std::vector<std::string> tokens = order::TokensOf(mark->GetType());
                        std::string kind = tokens.empty() ? "" : tokens.front();
                        std::transform(kind.begin(), kind.end(), kind.begin(),
                            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                        if (kind == "tocoda") {
                            jump(play::JumpInfo::TOCODA, labelOf(mark, "coda"), tokens);
                        }
                        else {
                            marks.m_coda = labelOf(mark, "coda");
                            marks.m_codaMark = mark;
                        }
                        break;
                    }
                    case repeatMarkLog_FUNC_fine: marks.m_fine = true; break;
                    case repeatMarkLog_FUNC_daCapo:
                    case repeatMarkLog_FUNC_daCapoAlFine:
                    case repeatMarkLog_FUNC_daCapoAlCoda: jump(play::JumpInfo::DACAPO, "", {}); break;
                    case repeatMarkLog_FUNC_dalSegno:
                    case repeatMarkLog_FUNC_dalSegnoAlFine:
                    case repeatMarkLog_FUNC_dalSegnoAlCoda:
                        jump(play::JumpInfo::DALSEGNO, labelOf(mark, "segno"), {});
                        break;
                    default: break;
                }
            }
            else if (child->Is(DIR)) {
                // a direction typed as the MusicXML reader types the jumps and signs it reads: its kind is the first
                // token of its type (a coda or a segno given in words is one too)
                const Dir *dir = vrv_cast<const Dir *>(child);
                const std::vector<std::string> tokens = order::TokensOf(dir->GetType());
                const std::string kind = tokens.empty() ? "" : tokens.front();
                if (kind == "dacapo") jump(play::JumpInfo::DACAPO, "", tokens);
                if (kind == "dalsegno") jump(play::JumpInfo::DALSEGNO, labelOf(dir, "segno"), tokens);
                if (kind == "tocoda") jump(play::JumpInfo::TOCODA, labelOf(dir, "coda"), tokens);
                if (kind == "fine") {
                    marks.m_fine = true;
                    for (const std::string &token : tokens) {
                        if (const auto named = order::TimesOf(token)) marks.m_fineTimes = *named;
                    }
                }
                if (kind == "coda") {
                    marks.m_coda = labelOf(dir, "coda");
                    marks.m_codaMark = dir;
                }
                if (kind == "segno") {
                    marks.m_segno = labelOf(dir, "segno");
                    marks.m_segnoMark = dir;
                }
            }
        }
        return marks;
    }

    /**
     * Where each measure's music ends, and the unit each of its staves counts beats in at its end, as the drawing times
     * them (AlignHorizontallyFunctor; the units as PrepareTimestampsFunctor files the marks by them, MuseNote RC277).
     * The order of play is worked out before the drawing gives any staff a meter (Doc::ExpandExpansions, the readers),
     * so the meters are followed here through the score's definitions as the drawing follows them: a scoreDef's is
     * every staff's, a staffDef's its staff's (ScoreDef::ReplaceDrawingValues), a meterSig of a layer that layer's for
     * the rest of its measure; a meterSigGrp's is its simplified meterSig, an alternating one's first (as RC277 takes
     * it). Each element takes the time the aligner gives it; mensur and proportion are mensural music's, which has no
     * order of play. MuseNote RC281
     */
    class MeasureEndsFunctor : public ConstFunctor {
    public:
        bool ImplementsEndInterface() const override { return true; }

        /**
         * Whether [mark], placed by its @tstamp in [measure], is timed after all of the measure's music, in every
         * layer: at its right barline, where the aligner puts such a time (MuseNote RC5). Its time is its @tstamp: a
         * visual shift (@to) moves where it is drawn, not where it stands (MuseNote RC385)
         */
        bool IsAfterMusic(const ControlElement *mark, const Measure *measure) const
        {
            const TimePointInterface *point = mark->GetTimePointInterface();
            if (!point || point->HasStartid() || !point->HasTstamp()) return false;
            const auto end = m_ends.find(measure);
            if (end == m_ends.end()) return false;
            const auto unit = end->second.m_staffUnits.find(PrepareTimestampsFunctor::TimestampStaffN(mark, measure));
            const Fraction meterUnit = (unit != end->second.m_staffUnits.end()) ? unit->second : end->second.m_lastUnit;
            return (TimestampAttr::GetAlignmentDurationAt(point->GetTstamp() - 1.0, meterUnit) >= end->second.m_music);
        }

        FunctorCode VisitScore(const Score *score) override
        {
            // its own scoreDef, which is not one of its children (PrepareTimestampsFunctor::VisitScore)
            if (const ScoreDef *scoreDef = score->GetScoreDef()) scoreDef->Process(*this);
            return FUNCTOR_CONTINUE;
        }

        FunctorCode VisitScoreDef(const ScoreDef *scoreDef) override
        {
            if (const auto meter = this->OwnMeterOf(scoreDef)) {
                m_scoreDefMeter = *meter;
                m_staffDefMeters.clear();
            }
            return FUNCTOR_CONTINUE;
        }

        FunctorCode VisitStaffDef(const StaffDef *staffDef) override
        {
            if (const auto meter = this->OwnMeterOf(staffDef)) m_staffDefMeters[staffDef->GetN()] = *meter;
            return FUNCTOR_CONTINUE;
        }

        FunctorCode VisitMeasure(const Measure *measure) override
        {
            m_end = &m_ends[measure];
            m_metcon = (measure->GetMetcon() != BOOLEAN_false);
            return FUNCTOR_CONTINUE;
        }

        FunctorCode VisitMeasureEnd(const Measure *measure) override
        {
            m_end = NULL;
            return FUNCTOR_CONTINUE;
        }

        FunctorCode VisitLayer(const Layer *layer) override
        {
            // A layer starts in its staff's meter: its staffDef's, else the last scoreDef's (Layer::GetCurrentMeterSig)
            const Staff *staff = vrv_cast<const Staff *>(layer->GetFirstAncestor(STAFF));
            assert(staff);
            const auto own = m_staffDefMeters.find(staff->GetN());
            m_params = AlignMeterParams();
            m_params.meterSig = (own != m_staffDefMeters.end()) ? own->second : m_scoreDefMeter;
            m_params.metcon = m_metcon;
            m_layerTime = Fraction(0);
            m_inLayer = true;
            return FUNCTOR_CONTINUE;
        }

        FunctorCode VisitLayerEnd(const Layer *layer) override
        {
            m_inLayer = false;
            if (!m_end) return FUNCTOR_CONTINUE;
            const Staff *staff = vrv_cast<const Staff *>(layer->GetFirstAncestor(STAFF));
            assert(staff);
            const Fraction unit = MeterSig::GetAlignmentUnit(m_params.meterSig);
            m_end->m_staffUnits[staff->GetN()] = unit;
            m_end->m_lastUnit = unit;
            return FUNCTOR_CONTINUE;
        }

        FunctorCode VisitLayerElement(const LayerElement *element) override
        {
            // (a definition's elements are no layer's)
            if (!m_inLayer || !m_end) return FUNCTOR_CONTINUE;
            // As AlignHorizontallyFunctor::VisitLayerElement times it: what stands in a chord, a note, a rest or a
            // tablature group takes its time; a beam, a tremolo or a tuplet takes the time of the one it is the same
            // as, and its elements theirs
            if (element->GetFirstAncestor(CHORD, MAX_CHORD_DEPTH) || element->GetFirstAncestor(NOTE, MAX_NOTE_DEPTH)
                || element->GetFirstAncestor(REST, MAX_NOTE_DEPTH)
                || element->GetFirstAncestor(TABGRP, MAX_TABGRP_DEPTH)) {
                return FUNCTOR_CONTINUE;
            }
            if (element->Is({ BEAM, FTREM, TUPLET })) {
                this->Pass(element->GetSameAsContentAlignmentDuration(m_params, true, NOTATIONTYPE_cmn));
                return FUNCTOR_CONTINUE;
            }
            if (element->Is(GRACEGRP)) return FUNCTOR_CONTINUE;
            // a meterSig of the layer's own is its meter from there (one in a meterSigGrp is not)
            if (element->Is(METERSIG) && !(element->GetParent() && element->GetParent()->Is(METERSIGGRP))) {
                m_params.meterSig = vrv_cast<const MeterSig *>(element);
            }
            this->Pass(element->GetAlignmentDuration(m_params, true, NOTATIONTYPE_cmn));
            return FUNCTOR_CONTINUE;
        }

    private:
        /** A measure's: the time its music ends at, each of its staves' units at their layers' end, its last layer's */
        struct End {
            Fraction m_music;
            std::map<int, Fraction> m_staffUnits;
            Fraction m_lastUnit = Fraction(1, 4);
        };

        /**
         * The meter [element], a scoreDef or a staffDef, gives its staves (ScoreDef::ReplaceDrawingValues); none where
         * it gives none. A meterSigGrp's is its simplified meterSig, kept here (NULL for a group with none to give: a
         * meter of nothing given, which the aligner takes as 4/4)
         */
        std::optional<const MeterSig *> OwnMeterOf(const ScoreDefElement *element)
        {
            if (element->HasMeterSigGrpInfo()) {
                m_simplified.emplace_back(element->GetMeterSigGrp()->GetSimplifiedMeterSig());
                return m_simplified.back().get();
            }
            if (element->HasMeterSigInfo()) return element->GetMeterSig();
            return std::nullopt;
        }

        /** The layer's time moved on by [duration], and its measure's music's end (MeasureAligner::SetMaxTime) */
        void Pass(const Fraction &duration)
        {
            m_layerTime = m_layerTime + duration;
            m_end->m_music = std::max(m_end->m_music, m_layerTime);
        }

        std::map<const Measure *, End> m_ends;
        End *m_end = NULL;
        bool m_metcon = true;
        const MeterSig *m_scoreDefMeter = NULL;
        std::map<int, const MeterSig *> m_staffDefMeters;
        std::list<std::unique_ptr<const MeterSig>> m_simplified;
        AlignMeterParams m_params;
        Fraction m_layerTime;
        bool m_inLayer = false;
    };

    /** A measure in score order, the ending it stands in (or none) and the element it is a child of */
    struct PlayedMeasure {
        Measure *m_measure;
        Ending *m_ending;
        Object *m_parent;
    };

    void GatherMeasures(Object *parent, Ending *ending, std::vector<PlayedMeasure> &measures)
    {
        for (Object *child : parent->GetChildren()) {
            if (child->Is(MEASURE)) {
                measures.push_back({ vrv_cast<Measure *>(child), ending, parent });
            }
            else if (child->Is(SECTION)) {
                GatherMeasures(child, ending, measures);
            }
            else if (child->Is(ENDING)) {
                GatherMeasures(child, vrv_cast<Ending *>(child), measures);
            }
        }
    }

    /** Whether [container] holds [measures] and no other measure, section or ending */
    bool HoldsOnly(const Object *container, const std::vector<Measure *> &measures)
    {
        size_t count = 0;
        for (const Object *child : container->GetChildren()) {
            if (child->Is({ SECTION, ENDING })) return false;
            if (child->Is(MEASURE)) ++count;
        }
        return (count == measures.size());
    }

    /**
     * A score's parts, as the order of play is worked out from them: its section (none where it has several, or an
     * ending beside it), its measures, the parts, and the measures its main sections begin with
     */
    struct ScoreParts {
        Section *m_section = NULL;
        std::vector<PlayedMeasure> m_measures;
        play::Sections m_parts;
        std::set<const Object *> m_mainStarts;
    };

    /** The measures [score]'s main sections begin with: its own sections, and those once put into one (kMainSection) */
    std::set<const Object *> MainStartsOf(Score *score)
    {
        std::set<const Object *> starts;
        for (Object *object : score->FindAllDescendantsByType(SECTION)) {
            const std::vector<std::string> tokens = order::TokensOf(vrv_cast<Section *>(object)->GetType());
            if ((object->GetParent() != score)
                && (std::find(tokens.begin(), tokens.end(), order::kMainSection) == tokens.end())) {
                continue;
            }
            if (const Object *first = object->FindDescendantByType(MEASURE)) starts.insert(first);
        }
        return starts;
    }

    /**
     * The parts of [score] that its order of play is worked out from (WriteOrderOfPlayFor), each with no element of
     * its own yet: none where nothing in it says more than "once through", or no order can be worked out. [says]
     * logs where an order cannot be. Nothing is written
     */
    ScoreParts PartsOf(Score *score, const std::map<const Measure *, int> &repeatTimes,
        const std::vector<std::pair<const Measure *, const Measure *>> &playlist, bool says)
    {
        if (score->HasEditorialContent()) {
            if (says) LogWarning("An expansion cannot be generated with editorial content");
            return {};
        }

        // The score's own sections, and the endings beside them (a section inside another is part of it: an order is
        // worked out through them). (A score of more than one, MEI's most common form, was given no order, and an
        // ending beside the section was not seen: the repeats of such a score were never played. MuseNote RC529)
        Section *section = NULL;
        int mains = 0;
        for (Object *child : score->GetChildren()) {
            if (child->Is({ SECTION, ENDING })) ++mains;
            if (child->Is(SECTION)) section = vrv_cast<Section *>(child);
        }
        // A score with no section (nothing after its definition, or an ending that stands alone) has no order to work
        // out. (Only an assert said so: without it the null section was read)
        if (!section) return {};
        if (mains > 1) section = NULL;

        // The order is worked out by the rule every format has (WriteOrderOfPlay), from the score as it stands: its
        // measures in score order, the endings they stand in, their repeat signs and the marks of a jump. (This worked
        // out an order of its own, from repeat signs alone and only for measures that stood directly in the section:
        // an ending was played in every pass, a jump was not taken, and a score whose measures stood in endings or in
        // sections of the section played no repeat at all.)
        std::vector<PlayedMeasure> measures;
        GatherMeasures(score, NULL, measures);
        if (measures.empty()) return {};
        std::set<const Object *> mainStarts = MainStartsOf(score);

        // The parts: a new one where a container (a section, an ending) or a repeat starts, at a segno or a coda, and
        // after a part was closed by a repeat end, a jump or a fine. As the MusicXML reader parts its score.
        play::Sections parts;
        bool isOrdered = !playlist.empty(); // whether anything in the score says more than "once through"
        // Where a stretch of the playlist starts, and where one ends: a part starts at the one and after the other, so
        // that a stretch is played to its last measure and no further. (Parts were begun only where a stretch starts:
        // the music after a stretch's end stayed in its part, and was played with it)
        std::set<const Measure *> listed, listedEnds;
        for (const auto &stretch : playlist) {
            listed.insert(stretch.first);
            listedEnds.insert(stretch.second);
        }
        bool startsPart = true;
        bool startsRepeat = false;
        // whether a repeat is open: from the score's beginning, and from a start to an end
        bool isOpen = true;
        const size_t count = measures.size();
        // Where the music of each measure ends, measured where a segno or a coda may stand after it (MuseNote RC281),
        // in the durations the drawing reads: one not given is its scoreDef's or staffDef's @dur.default
        // (PrepareDurationFunctor, which preparing the document runs again)
        std::optional<MeasureEndsFunctor> ends;
        // the segno and the coda the measure before ends with, by kind
        std::map<std::string, std::string> endedBefore;
        for (size_t i = 0; i < count; ++i) {
            const PlayedMeasure &current = measures[i];
            Measure *measure = current.m_measure;
            PlayMarks marks = MarksOf(measure);
            // MuseNote RC281: a segno or a coda after all of its measure's music, in every layer, stands at its right
            // barline, which is the next measure's start, and a jump returns there: the rule of the MusicXML reader
            // (MusicXmlInput::StartPartsAtTargets). It was this measure's start, a D.S. to it played the measure again.
            // The last measure keeps its own
            std::map<std::string, std::string> endsWith;
            const auto atEnd = [&](const char *kind, std::string &label, const ControlElement *mark) {
                if (!mark || (i + 1 == count)) return;
                if (!ends) {
                    PrepareDurationFunctor prepareDuration;
                    score->Process(prepareDuration);
                    ends.emplace();
                    score->Process(*ends);
                }
                if (!ends->IsAfterMusic(mark, measure)) return;
                endsWith[kind] = label;
                label.clear();
            };
            atEnd("segno", marks.m_segno, marks.m_segnoMark);
            atEnd("coda", marks.m_coda, marks.m_codaMark);
            // the measure before's, at this measure's start. Where it has one of its own of the kind, they are one
            // target if they are named alike; otherwise its own is kept, as a part of the order has one segno and one
            // coda
            for (const auto &[kind, label] : endedBefore) {
                std::string &own = (kind == "segno") ? marks.m_segno : marks.m_coda;
                if (own.empty()) {
                    own = label;
                }
                else if ((own != label) && says) {
                    LogWarning("The %s '%s' after the music of the measure before measure '%s', and that measure's own "
                               "'%s', stand at its start: its own is kept",
                        kind.c_str(), label.c_str(), measure->GetID().c_str(), own.c_str());
                }
            }
            endedBefore = std::move(endsWith);
            const bool isNewContainer = (i == 0) || (measures[i - 1].m_parent != current.m_parent);
            // A main section that begins where no repeat is open begins one: an end in it with no start sign of its own
            // goes back to it, not into the section before (a trio's first part, after the scherzo's repeats)
            const bool isRepeatStart
                = startsRepeat || ExpansionMap::IsRepeatStart(measure) || (!isOpen && mainStarts.contains(measure));
            isOpen = isOpen || isRepeatStart;
            const bool afterListedEnd = (i > 0) && listedEnds.contains(measures[i - 1].m_measure);
            if (startsPart || isNewContainer || isRepeatStart || !marks.m_segno.empty() || !marks.m_coda.empty()
                || listed.contains(measure) || afterListedEnd) {
                play::SectionInfo info(isRepeatStart);
                // Every part of an ending is the ending's (one that a mark or a repeat start divides is played whole
                // in its passes, as one ending written as two brackets is)
                if (current.m_ending) info.merge(play::EndingInfo(current.m_ending->GetN(), "", ""));
                info.m_segnoLabel = marks.m_segno;
                info.m_codaLabel = marks.m_coda;
                parts.push_back({ info, {} });
            }
            parts.back().second.push_back(measure);
            play::SectionInfo &part = parts.back().first;

            // A repeat end on this measure's right, or on the left of the next. (One on the left of the first measure
            // has nothing before it to repeat.)
            const bool isRepeatEnd = ExpansionMap::IsRepeatEnd(measure)
                || ((i + 1 < count) && ExpansionMap::IsPreviousRepeatEnd(measures[i + 1].m_measure));
            startsPart = false;
            if (isRepeatEnd) {
                isOpen = false;
                // (in an ending the rule goes by the endings' numbers, not by this.) Twice, unless the reader knows
                // of more: the score itself has no place for how often
                const auto said = repeatTimes.find(measure);
                int times = (said == repeatTimes.end()) ? 2 : said->second;
                // what the score keeps of the file's repeat: its count, and whether it is taken after a jump (RC41)
                bool afterJump = false;
                for (const std::string &token : order::TokensOf(measure->GetType())) {
                    if (const auto count = order::RepeatOf(token)) times = *count;
                    afterJump = afterJump || (token == order::kAfterJump);
                }
                part.m_repeatInfo = play::RepeatInfo(std::max(times, 1), afterJump);
                startsPart = true;
            }
            part.m_jumps.insert(part.m_jumps.end(), marks.m_jumps.begin(), marks.m_jumps.end());
            if (marks.m_fine) {
                part.m_fineInfo = play::FineInfo(true);
                part.m_fineInfo.m_times = marks.m_fineTimes;
                part.m_fineInfo.m_timesGiven = !marks.m_fineTimes.empty();
            }
            // (the end of an ending needs no word here: what follows it stands in another container)
            if (!marks.m_jumps.empty() || marks.m_fine) startsPart = true;
            startsRepeat = ExpansionMap::IsNextRepeatStart(measure);

            isOrdered = isOrdered || isRepeatEnd || current.m_ending || !marks.m_jumps.empty();
        }
        // Nothing to follow: the score is left as it stands
        if (!isOrdered) return {};
        return { section, std::move(measures), std::move(parts), std::move(mainStarts) };
    }

} // namespace

void ExpansionMap::GenerateExpansionFor(Score *score)
{
    m_isProcessed = true;
    WriteOrderOfPlayFor(score, {}, {});
}

void WriteOrderOfPlayFor(Score *score, const std::map<const Measure *, int> &repeatTimes,
    const std::vector<std::pair<const Measure *, const Measure *>> &playlist)
{
    auto [section, measures, parts, mainStarts] = PartsOf(score, repeatTimes, playlist, true);
    if (parts.empty()) return;

    // MEI 5.1: an <expansion> stands in a section (not in a score), and names what that one holds
    if (!section) {
        section = new Section();
        section->MoveChildrenFrom(score, -1, true);
        score->ClearRelinquishedChildren();
        score->AddChild(section);
    }

    // Each part gets the element the order names: the ending or the section that holds just its measures, where
    // that is a child of the score's section; otherwise a new section there, with its measures and what stands
    // before each of them (a change of key, a break).
    for (auto &[info, partMeasures] : parts) {
        Object *parent = partMeasures.front()->GetParent();
        if ((parent != section) && (parent->GetParent() == section) && HoldsOnly(parent, partMeasures)
            && (parent->Is(ENDING) == (info.m_classId == ENDING))) {
            info.m_target = parent;
            continue;
        }
        // A part of an ending it does not fill (a sign or a repeat sign inside the ending divides it) stays in the
        // ending, a section of its own there: the bracket is drawn over all the ending's bars. (It was moved out, into
        // a new section before the ending, and the bracket stopped at the sign: MuseNote RC62)
        Object *ending = partMeasures.front()->GetFirstAncestor(ENDING);
        const bool inEnding = ending && (ending->GetParent() == section)
            && std::all_of(partMeasures.begin(), partMeasures.end(),
                [ending](const Measure *measure) { return measure->GetFirstAncestor(ENDING) == ending; });
        if (inEnding && parent->Is(SECTION) && (parent->GetParent() == ending) && HoldsOnly(parent, partMeasures)) {
            info.m_target = parent;
            continue;
        }
        Object *holder = inEnding ? ending : section;
        Object *top = partMeasures.front();
        while (top->GetParent() != holder) top = top->GetParent();
        Section *target = new Section();
        if (top->Is(MEASURE)) {
            // ahead of what stands before the measure, which goes with it
            Object *first = top;
            for (Object *before = holder->GetPrevious(first); before && !before->Is({ MEASURE, SECTION, ENDING, EXPANSION });
                before = holder->GetPrevious(first)) {
                first = before;
            }
            holder->InsertBefore(first, target);
        }
        else {
            holder->InsertBefore(top, target);
        }
        for (Measure *measure : partMeasures) {
            Object *from = measure->GetParent();
            std::list<Object *> moved{ measure };
            for (Object *before = from->GetPrevious(measure);
                before && !before->Is({ MEASURE, SECTION, ENDING, EXPANSION }); before = from->GetPrevious(before)) {
                moved.push_front(before);
            }
            for (Object *object : moved) {
                from->DetachChild(from->GetChildIndex(object));
                target->AddChild(object);
            }
        }
        info.m_target = target;
    }
    // Several main sections say so still, now that they stand in one: the order may be worked out again from the score
    // written out here (an edit of its repeats takes the written one out)
    if (mainStarts.size() > 1) {
        for (auto &[info, partMeasures] : parts) {
            SystemElement *target = vrv_cast<SystemElement *>(info.m_target);
            if (!mainStarts.contains(partMeasures.front())) continue;
            const std::vector<std::string> tokens = order::TokensOf(target->GetType());
            if (std::find(tokens.begin(), tokens.end(), order::kMainSection) != tokens.end()) continue;
            target->SetType(tokens.empty() ? order::kMainSection : target->GetType() + " " + order::kMainSection);
        }
    }

    xsdAnyURI_List order;
    if (playlist.empty()) {
        order = WriteOrderOfPlay(parts);
    }
    else {
        // Each stretch of the playlist in its turn, by the rule: its repeats, endings and jumps are its own
        std::map<const Measure *, size_t> position;
        for (size_t i = 0; i < measures.size(); ++i) position[measures[i].m_measure] = i;
        for (const auto &[first, last] : playlist) {
            if (!position.contains(first) || !position.contains(last)) continue;
            play::Sections stretch;
            for (const auto &part : parts) {
                const size_t at = position.at(part.second.front());
                if ((at >= position.at(first)) && (at <= position.at(last))) stretch.push_back(part);
            }
            const xsdAnyURI_List refs = WriteOrderOfPlay(stretch);
            order.insert(order.end(), refs.begin(), refs.end());
            // (no more than can be followed: Doc::ExpandExpansions counts what it costs, and refuses past its limit)
            if (order.size() > 100000) break;
        }
    }
    if (order.empty()) return;
    Expansion *expansion = new Expansion();
    expansion->GetPlistInterface()->SetPlist(order);
    section->InsertChild(expansion, 0);
}

std::vector<const Measure *> MeasuresInOrderOfPlay(Score *score)
{
    // the parts the order is written for, each with no element of its own: the score is left as it stands
    play::Sections parts = PartsOf(score, {}, {}, false).m_parts;
    const std::vector<size_t> order = OrderOfPlayOf(parts, false);
    // (none where it is more than is followed, as it is refused: Doc::ExpandExpansions)
    if (order.size() > OrderOfPlay::s_maxCost) return {};
    std::vector<const Measure *> played;
    for (const size_t part : order) {
        const std::vector<Measure *> &measures = parts[part].second;
        if (played.size() + measures.size() > OrderOfPlay::s_maxCost) return {};
        played.insert(played.end(), measures.begin(), measures.end());
    }
    return played;
}

//----------------------------------------------------------------------------
// The order of play
//----------------------------------------------------------------------------

// Every number [str] names, and every range, whatever stands between them: "1, 2", "1.2.", "2.3.", "1-5", "1–5" (an en
// dash), as the files write the passes of an ending. (A list was read only when commas stood between its numbers:
// "1.2." was the first pass alone, "1-5" passes 1 and -5. MuseNote plan V3_2_0_42, root cause RC26.) A range past any
// sense is its first number, as the ABC reader reads one; a number an int does not hold names nothing.
std::list<int> parseInts(const std::string &str)
{
    static const std::string enDash = "\xE2\x80\x93";
    std::list<int> result;
    bool isRange = false; // a dash after a number, spaces aside: the next number ends a range
    for (size_t i = 0; i < str.size();) {
        if (std::isdigit(static_cast<unsigned char>(str[i]))) {
            long long value = 0;
            for (; (i < str.size()) && std::isdigit(static_cast<unsigned char>(str[i])); ++i) {
                if (value <= INT_MAX) value = value * 10 + (str[i] - '0');
            }
            if (value <= INT_MAX) {
                const int number = static_cast<int>(value);
                if (!isRange) {
                    result.push_back(number);
                }
                else if ((result.back() >= 1) && (number > result.back()) && (number - result.back() <= 32)) {
                    for (int n = result.back() + 1; n <= number; ++n) result.push_back(n);
                }
            }
            isRange = false;
        }
        else if (str[i] == '-' || str.compare(i, enDash.size(), enDash) == 0) {
            isRange = !result.empty();
            i += (str[i] == '-') ? 1 : enDash.size();
        }
        else {
            if (str[i] != ' ') isRange = false;
            ++i;
        }
    }
    return result;
}

namespace order {

    std::string TimesToken(const std::list<int> &times)
    {
        std::string token = "times-";
        for (int time : times) token += ((token.size() > 6) ? "." : "") + std::to_string(time);
        return token;
    }

    std::string RepeatToken(int times)
    {
        return "repeat-" + std::to_string(times);
    }

    std::vector<std::string> TokensOf(const std::string &type)
    {
        std::vector<std::string> tokens;
        std::istringstream words(type);
        for (std::string token; words >> token;) tokens.push_back(token);
        return tokens;
    }

    std::optional<std::list<int>> TimesOf(const std::string &token)
    {
        if (token.rfind("times-", 0) != 0) return std::nullopt;
        return parseInts(token.substr(6));
    }

    std::optional<int> RepeatOf(const std::string &token)
    {
        if (token.rfind("repeat-", 0) != 0) return std::nullopt;
        const std::list<int> count = parseInts(token.substr(7));
        if (count.size() != 1) return std::nullopt;
        return count.front();
    }

} // namespace order

xsdAnyURI_List WriteOrderOfPlay(play::Sections &sections)
{
    xsdAnyURI_List order;
    for (const size_t part : OrderOfPlayOf(sections, true)) {
        order.push_back("#" + sections[part].first.m_target->GetID());
    }
    return order;
}

namespace {

    // The order of play of [sections] by their signs (OrderOfPlayOf). [unplayed] is the parts of endings that order never
    // plays, once it is known: to an ending that begins with one, and to no other, the play goes back from the ending
    // before it with no repeat sign there.
    std::vector<size_t> FollowSigns(play::Sections &sections, const std::set<size_t> &unplayed, bool says);

} // namespace

std::vector<size_t> OrderOfPlayOf(play::Sections &sections, bool says)
{
    // MusicXML 4.0 goes back where a <repeat direction="backward"> or a jump says so, and an ending's number may name a
    // time that "a larger dal segno or da capo repeat" brings. (The play went back for any later ending, sign or not: a
    // second ending that is the D.S. al Fine's was played in the middle of the song, and the first one's bars twice.
    // MuseNote RC384, from RC27's leave for files with the sign left out)
    play::Sections bySigns = sections;
    std::vector<size_t> order = FollowSigns(bySigns, {}, says);
    if (order.size() > OrderOfPlay::s_maxCost) return order;
    // What that order never plays of the endings: one it never comes to, nothing in the score brings the play to, and the
    // sign before it is left out
    std::set<size_t> unplayed;
    for (size_t i = 0; i < sections.size(); ++i) {
        if (sections[i].first.m_classId == ENDING) unplayed.insert(i);
    }
    for (const size_t part : order) unplayed.erase(part);
    if (unplayed.empty()) {
        sections = bySigns;
        return order;
    }
    const std::vector<size_t> withThem = FollowSigns(sections, unplayed, false);
    if (says) {
        for (const size_t part : unplayed) {
            if (std::find(withThem.begin(), withThem.end(), part) == withThem.end()) continue;
            // (a part after the ending's first says nothing of its own)
            if ((part > 0) && (sections[part - 1].first.m_classId == ENDING)
                && (parseInts(sections[part - 1].first.m_endingInfo.m_number)
                    == parseInts(sections[part].first.m_endingInfo.m_number))) {
                continue;
            }
            // (a measure with no number, which MEI allows and the ABC reader writes, by its place in the score)
            std::string where = sections[part].second.front()->GetN();
            if (where.empty()) {
                size_t place = 1;
                for (size_t i = 0; i < part; ++i) place += sections[i].second.size();
                where = StringFormat("%zu (counted: it has no number)", place);
            }
            LogWarning("Order of play: no repeat sign and no jump brings the play to the ending in measure %s; it is "
                       "played after the one before it, from the start of their repeat",
                where.c_str());
        }
    }
    return withThem;
}

namespace {

std::vector<size_t> FollowSigns(play::Sections &sections, const std::set<size_t> &unplayed, bool says)
{
    // The order is gathered here and given to the expansion once, and no more of it is written than can be
    // followed. (Each reference was added to the expansion's own list, which is copied whole for every one, and
    // the cost was counted when all of the order stood there: 60 measures each marked to be played 100 times took
    // two minutes and more to load, 100 of them a quarter of an hour)
    std::vector<size_t> order;
    bool isFollowed = true;

    // iterate on sections to create expansion
    // prepopulate the labels map because there are forward jumps (tocoda)
    bool jumpBack = false;
    // whether the jump the play came back by plays the repeats again (MuseNote RC75), and the one [sent] says
    bool repeatsAfterJump = false;
    bool sentRepeats = false;
    // the parts whose D.C. or D.S. the endings' loop has taken (each is taken once: MuseNote RC74), but for one that is its
    // ending's way back, taken once for each time the ending is played: the endings a jump sent the play back from before
    // the last of them, by their first part, with the number of the one it left and the pass that was, until the play
    // comes to them again (MuseNote RC396)
    std::set<const play::SectionInfo *> jumped;
    std::map<const play::SectionInfo *, std::optional<std::pair<int, int>>> sentBackFrom;
    auto iter = sections.begin();
    auto rptIter = iter;
    auto secIter = iter;
    auto endIter = iter;
    std::map<std::string, decltype(iter)> segnos, codas;
    for (auto it = sections.begin(); it != sections.end(); ++it) {
        if (!it->first.m_segnoLabel.empty()) segnos.insert({ it->first.m_segnoLabel, it });
        if (!it->first.m_codaLabel.empty()) codas.insert({ it->first.m_codaLabel, it });
    }
    // The pass of the repeat being played, and whether what stands at [it] is played in it: an ending is played in
    // the passes its number names, in a repeat as anywhere. (The bars of a repeat were played again whole, an ending
    // among them too: where plain bars stand between a first ending and the bar with its repeat sign, the ending
    // numbered 1 was played on pass 2 as well. 257 of MuseNote's songs are written so.) An ending with no number
    // names no pass and is played as before.
    int pass = 1;
    const auto isPlayed = [&pass, &rptIter](decltype(iter) it) {
        // (an ending the repeat itself starts in is that repeat's own music)
        if ((it->first.m_classId != ENDING) || (it == rptIter)) return true;
        const std::list<int> numbers = parseInts(it->first.m_endingInfo.m_number);
        return numbers.empty() || (std::find(numbers.begin(), numbers.end(), pass) != numbers.end());
    };
    const auto isTime = [](const play::JumpInfo &jump, int time) {
        return std::find(jump.m_times.begin(), jump.m_times.end(), time) != jump.m_times.end();
    };
    // Where [jump] sends the play: the beginning, or the segno or the coda it names (none where it is not found). A
    // jump naming its target by no label of its own (the kind's default: its words, "D.S.", name none) goes to the
    // first target of its kind where none has that label (MuseNote RC42: a D.S. in words, its segno given by a sound
    // labelled by its bar, "34"; MuseScore's importer labels every segno alike). One naming another is not taken.
    const auto targetOf
        = [&sections, &segnos, &codas, says](const play::JumpInfo &jump) -> std::optional<decltype(iter)> {
        if (jump.m_jump == play::JumpInfo::DACAPO) return sections.begin();
        const bool toSegno = (jump.m_jump == play::JumpInfo::DALSEGNO);
        const auto &labels = toSegno ? segnos : codas;
        if (!labels.contains(jump.m_label)) {
            if (jump.m_label == (toSegno ? "segno" : "coda")) {
                for (auto it = sections.begin(); it != sections.end(); ++it) {
                    if (!(toSegno ? it->first.m_segnoLabel : it->first.m_codaLabel).empty()) return it;
                }
            }
            if (says) LogWarning("Order of play: Segno/Coda label '%s' not found", jump.m_label.c_str());
            return std::nullopt;
        }
        return labels.at(jump.m_label);
    };
    // A jump that names its times (MusicXML time-only: "which times through the repeated section the sound
    // applies") is taken the time its part is played that it names, every time counted, its repeat's passes too,
    // and when that time comes: in a pass of a repeat, the rest of the pass and of the repeat is not played. (Only
    // the returns to the part were counted: a To Coda "3rd time" in a passage played twice by its repeat and once
    // after the D.S. was never taken, nor a To Coda "2nd time" in a repeat. MuseNote RC35) Where it sends the play,
    // and whether back:
    std::optional<std::pair<decltype(iter), bool>> sent;
    // a Fine that names its times, reached in one of them: the play ends after its part (MuseNote RC79)
    bool fineReached = false;
    const auto add = [&](decltype(iter) it) {
        // (a part more, as OrderOfPlay adds a reference: none once the order costs more than is followed)
        isFollowed = (order.size() <= OrderOfPlay::s_maxCost);
        if (isFollowed) order.push_back(std::distance(sections.begin(), it));
        ++it->first.m_played;
        const play::FineInfo &fine = it->first.m_fineInfo;
        if (fine.m_fine && fine.m_timesGiven
            && (std::find(fine.m_times.begin(), fine.m_times.end(), it->first.m_played) != fine.m_times.end())) {
            fineReached = true;
            return;
        }
        for (const play::JumpInfo &jump : it->first.m_jumps) {
            if (!jump.m_timesGiven || !isTime(jump, it->first.m_played)) continue;
            if (const auto target = targetOf(jump)) {
                sent = { *target, jump.m_jump != play::JumpInfo::TOCODA };
                sentRepeats = jump.m_playRepeats;
                break;
            }
        }
    };
    const auto goesOn = [&isFollowed, &sent, &fineReached]() { return isFollowed && !sent && !fineReached; };
    // Where a jump lands, the repeat it lands in starts at the last repeat start at or before it, or at the score's
    // beginning (as a repeat end with no start goes back). (The repeat start last met was kept: after a D.C. into a
    // repeat with no start sign, played again after the jump, its passes began at a later repeat's start and ran
    // off the end of the parts: Maple Leaf Rag marked after-jump ended the process. MuseNote RC47)
    const auto landAt = [&](decltype(iter) target) {
        iter = target;
        rptIter = sections.begin();
        for (auto it = sections.begin(); it != std::next(target); ++it) {
            if (it->first.m_repeatStart) rptIter = it;
        }
        pass = 1;
    };
    // After a jump back, a Fine in an ending ends the play the last time that ending is played, at the end of the
    // last pass it names, and a To Coda there is taken then (both were asked of the last part of the endings alone:
    // in a first ending, played again after the jump by its repeat, they were passed. MuseNote RC47; MuseScore takes
    // them on their volta's last playthrough)
    bool isFinished = false;
    while (isFollowed && (iter != sections.end())) {
        // increment visited count
        iter->first.m_visited++;

        // remember this repeat start
        if (iter->first.m_repeatStart) {
            rptIter = iter;
            pass = 1;
        }

        // handle section
        if (iter->first.m_classId == SECTION) {
            // add the section
            add(iter);

            // repeat the sections, beginning with the repeat start
            int times = (jumpBack && !iter->first.m_repeatInfo.m_afterJump && !repeatsAfterJump)
                ? 1
                : iter->first.m_repeatInfo.m_times;
            for (int t = 2; goesOn() && (t <= times); ++t) {
                ++pass;
                for (auto it = rptIter; goesOn() && (it != std::next(iter)); ++it) {
                    if (!isPlayed(it)) continue;
                    add(it);
                }
            }

            // remember last section
            secIter = endIter = iter++;
        }
        // ending
        else {
            // gather the endings: each pass, and the endings played in it in score order. An ending is played in
            // the passes its number names that no ending before it has. One that names none goes on from the ending
            // just before it when it has that one's number and no repeat ends that one (one ending written as two
            // brackets); otherwise it is the pass after the last: a blank number (MusicXML: there is an ending, the
            // writer could not tell which), or a pass the repeat before it has left
            std::map<int, std::vector<decltype(iter)>> endings;
            std::vector<decltype(iter)> group; // the endings' parts in score order
            auto begIter = iter;
            std::optional<decltype(iter)> rptNestedIter;
            // a repeat begun inside these endings, not yet closed, and the parts whose sign closed one: that sign is
            // the ending's own repeat's, and the ending goes on after it (MuseNote RC65)
            bool innerOpen = false;
            std::set<const play::SectionInfo *> innerClosers;
            while (iter != sections.end() && iter->first.m_classId == ENDING) {
                const std::list<int> numbers = parseInts(iter->first.m_endingInfo.m_number);
                bool hasPass = false;
                for (int i : numbers) {
                    if (endings.contains(i)) continue;
                    endings[i].push_back(iter);
                    hasPass = true;
                }
                const bool goesOn = !hasPass && (iter != begIter)
                    && (parseInts(std::prev(iter)->first.m_endingInfo.m_number) == numbers)
                    && ((std::prev(iter)->second.back()->GetRight() != BARRENDITION_rptend)
                        || innerClosers.contains(&std::prev(iter)->first));
                if ((iter != begIter) && iter->first.m_repeatStart) innerOpen = true;
                if (innerOpen
                    && ((iter->second.back()->GetRight() == BARRENDITION_rptend)
                        || (iter->second.back()->GetRight() == BARRENDITION_rptboth))) {
                    innerClosers.insert(&iter->first);
                    innerOpen = false;
                }
                if (goesOn) {
                    for (auto &pass : endings) {
                        if (pass.second.back() == std::prev(iter)) pass.second.push_back(iter);
                    }
                }
                else if (!hasPass) {
                    const int last = endings.empty() ? 0 : endings.rbegin()->first;
                    endings[(last < INT_MAX) ? last + 1 : last].push_back(iter);
                }
                group.push_back(iter);
                endIter = iter++;

                // remember a nested repeat start
                if (endIter != begIter && endIter->first.m_repeatStart) rptNestedIter = endIter;

                // increment visited count of subsequent sections
                if (endIter != begIter) endIter->first.m_visited++;
            }

            // A repeat marked to be taken after the jump (MusicXML after-jump, on the sign that closes an ending)
            // plays its passes and its endings then as the first time. (Only the last ending was played: the mark
            // was read on a plain repeat alone. MuseNote RC38)
            bool isTakenAfterJump = false;
            for (auto part : group) isTakenAfterJump = isTakenAfterJump || part->first.m_repeatInfo.m_afterJump;
            // Endings that a D.C. or D.S. in one of them sent the play back from go on with the next time they name: an
            // ending's number "indicates which times the ending is played", and "can also indicate whether an ending is
            // played during a larger dal segno or da capo repeat" (MusicXML 4.0). (The last of them was played, as after
            // any jump: of "1. D.C.", "2. D.C." and "3." the second never was, and "1, 2. D.C." was played twice in a row
            // before its D.C. was taken, not once after it. MuseNote RC396) Once they are over, a later jump leaves the
            // last of them, whether or not it plays the repeats again: their ways back have been taken
            const int lastNumber = endings.empty() ? 0 : endings.rbegin()->first;
            const auto leftAt = sentBackFrom.find(&begIter->first);
            const bool isNextTime = (leftAt != sentBackFrom.end()) && leftAt->second;
            if (isNextTime) {
                endings.erase(endings.begin(), endings.upper_bound(leftAt->second->first));
                pass = leftAt->second->second + 1;
                leftAt->second.reset();
            }
            const bool isOver = !isNextTime && (leftAt != sentBackFrom.end());
            const bool isAfterJump = isOver || (!isNextTime && jumpBack && !isTakenAfterJump && !repeatsAfterJump);

            // when jumping back, keep only last ending: the last of its repeat. That one may stand further on, after
            // plain bars: an ending whose numbers go on from these (a "2" after this "1"). Then none of these is
            // played. One that starts its numbers again belongs to another repeat.
            if (isAfterJump && endings.size() > 0) {
                bool isLast = true;
                for (auto it = iter; it != sections.end(); ++it) {
                    if (it->first.m_classId == ENDING) {
                        const std::list<int> numbers = parseInts(it->first.m_endingInfo.m_number);
                        isLast = numbers.empty()
                            || (*std::min_element(numbers.begin(), numbers.end()) <= endings.rbegin()->first);
                        break;
                    }
                    if (it->first.m_repeatStart) break;
                }
                if (isLast) {
                    endings.erase(endings.begin(), std::prev(endings.end()));
                    endIter = endings.begin()->second.back();
                }
                else {
                    endings.clear();
                }
            }

            // whether a repeat sign follows these endings after plain bars, before another ending or repeat begins
            bool signFollows = false;
            for (auto it = iter; (it != sections.end()) && (it->first.m_classId == SECTION) && !it->first.m_repeatStart;
                ++it) {
                const data_BARRENDITION right = it->second.back()->GetRight();
                if ((right == BARRENDITION_rptend) || (right == BARRENDITION_rptboth)) {
                    signFollows = true;
                    break;
                }
            }

            const int passAtEndings = pass; // (the pass the first of these endings is played in)
            const auto placeOf = [&group](decltype(iter) part) {
                return std::distance(group.begin(), std::find(group.begin(), group.end(), part));
            };
            // A repeat begun inside an ending (a part of it after its first with a repeat start) and closed by a sign
            // inside it is the ending's own: in each pass the ending is played, its bars are played its times there,
            // and its sign sends the play back to it, not for the next pass. (The order had no repeat inside an
            // ending: its sign was taken for the ending's, and its bars were played once. MuseNote RC65)
            std::set<const play::SectionInfo *> closedInside;
            bool nestedClosed = false;
            const auto signAtEnd = [](decltype(iter) part) {
                const data_BARRENDITION right = part->second.back()->GetRight();
                return (right == BARRENDITION_rptend) || (right == BARRENDITION_rptboth);
            };
            bool isLeft = false; // the repeat left at an ending that nothing sends back from
            std::pair<int, int> playing{ 0, 0 }; // the number of the ending being played, and its pass
            // the map is automatically sorted by key (ending number), so just add them to expansion in the same order
            // skip section first time because it was already added in the SECTION block
            for (auto ending = endings.begin(); goesOn() && (ending != endings.end()); ++ending) {
                if (ending != endings.begin()) {
                    const auto played = std::prev(ending)->second.back();
                    const data_BARRENDITION right = played->second.back()->GetRight();
                    const bool hasOwnSign = ((right == BARRENDITION_rptend) || (right == BARRENDITION_rptboth))
                        && !closedInside.contains(&played->first);
                    // one ending for several passes comes round by the repeat sign at its end. Where that sign stands
                    // further on, after plain bars, it brings the ending round itself, in the passes it names. (Not
                    // where the ending has a sign of its own: the one further on is another repeat's. It passed the
                    // ending's second time over, and the next ending was played in its place. MuseNote RC29)
                    if ((ending->second == std::prev(ending)->second) && signFollows && !hasOwnSign) continue;
                    // The play goes back for this pass only where something sends it: a repeat sign at the end of
                    // the ending just played, or an ending further on that nothing else brings it to ([unplayed]: a file
                    // that leaves out the sign before its next ending). Otherwise the repeat is left there, and what the
                    // endings name after it is played after a jump back, as their last ending. (Every pass they named
                    // was played, as if a sign sent the play back for each: a last ending "2.3." with no sign after it,
                    // its third time after the D.C., was played a third time through. MuseNote RC27)
                    bool isSentBack = hasOwnSign;
                    for (auto later = ending; !isSentBack && (later != endings.end()); ++later) {
                        const auto first = later->second.front();
                        isSentBack = (placeOf(first) > placeOf(played))
                            && unplayed.contains(std::distance(sections.begin(), first));
                    }
                    if (!isSentBack) {
                        isLeft = true;
                        // (the play goes on from the ending just played: a Fine or a jump in one after it is not met)
                        endIter = played;
                        break;
                    }
                    ++pass;
                    for (auto it = rptIter; goesOn() && (it != std::next(secIter)); ++it) {
                        if (!isPlayed(it)) continue;
                        add(it);
                    }
                }
                const auto &parts = ending->second;
                if (goesOn()) playing = { ending->first, pass };
                // A D.C. or D.S. in an ending that names no times is taken the last time the ending is played, and where
                // the ending has no repeat sign of its own the jump is the ending's way back: the play goes where the jump
                // sends it, not round again by the endings. (Only the jump of the endings' last part was read, after all of
                // them: a D.S. in a first ending was dropped, and the play went back to the repeat's start as if the
                // endings were a repeat. Where the ending has a sign of its own, the repeat comes first, as at any bar that
                // ends a repeat: owner's choice, MuseScore's practice. MuseNote RC74) It is that each time the ending is
                // played, while these endings name a time after it (MuseNote RC396)
                const bool isWayBack = (ending->first < lastNumber)
                    && (!signAtEnd(parts.back()) || innerClosers.contains(&parts.back()->first));
                std::optional<size_t> innerStart;
                std::vector<decltype(iter)> met; // the parts whose signs the play has come to
                for (size_t k = 0; goesOn() && !isFinished && (k < parts.size()); ++k) {
                    const auto part = parts[k];
                    if ((part != begIter) && part->first.m_repeatStart) innerStart = k;
                    add(part);
                    if (innerStart && signAtEnd(part)) {
                        // the ending's own repeat: its bars again, up to its times
                        const int times = std::max(2, part->first.m_repeatInfo.m_times);
                        for (int time = 1; goesOn() && (time < times); ++time) {
                            for (size_t j = *innerStart; goesOn() && (j <= k); ++j) add(parts[j]);
                        }
                        closedInside.insert(&part->first);
                        if (rptNestedIter && (*rptNestedIter == parts[*innerStart])) nestedClosed = true;
                        innerStart.reset();
                    }
                    // What sends the play on or ends it at this part's end does so there, and the ending's parts after it
                    // are not played then: MusicXML 4.0's <sound> dalsegno is "the starting point for a backward jump",
                    // tocoda the one for a forward jump, and fine "follows the final note or rest". (Every part was
                    // played before any of their signs was looked at: the bars after a Fine in an ending were played
                    // again after the jump, and those after a D.S. there before it. MuseNote RC394.) But where nothing
                    // else plays the ending's bars after it ([unplayed]), its file wrote the sign ahead of the ending's
                    // end, where it is met: "Fine" over the first of two last bars, "D.C. al Coda" over the line
                    met.push_back(part);
                    if (std::any_of(parts.begin() + k + 1, parts.end(), [&](decltype(iter) later) {
                            return unplayed.contains(std::distance(sections.begin(), later));
                        })) {
                        continue;
                    }
                    for (auto with : met) {
                        if (!goesOn() || isFinished) break;
                        const std::list<int> numbers = parseInts(with->first.m_endingInfo.m_number);
                        const bool isLastPass = numbers.empty()
                            || (ending->first >= *std::max_element(numbers.begin(), numbers.end()));
                        if (!signAtEnd(with) && (isWayBack || (isLastPass && !jumped.contains(&with->first)))) {
                            for (const play::JumpInfo &jump : with->first.m_jumps) {
                                if (jump.m_timesGiven || (jump.m_jump == play::JumpInfo::TOCODA)) continue;
                                if (const auto target = targetOf(jump)) {
                                    sent = { *target, true };
                                    sentRepeats = jump.m_playRepeats;
                                    jumped.insert(&with->first);
                                    break;
                                }
                            }
                        }
                        if (!jumpBack || !goesOn()) continue;
                        bool playedLater = false;
                        for (auto later = std::next(ending); later != endings.end(); ++later) {
                            playedLater = playedLater
                                || (std::find(later->second.begin(), later->second.end(), with) != later->second.end());
                        }
                        if (playedLater) continue;
                        isFinished = with->first.m_fineInfo.m_fine;
                        // (so a To Coda the jump goes on by: one that names its times is taken by them, in add)
                        for (const play::JumpInfo &jump : with->first.m_jumps) {
                            if (isFinished || jump.m_timesGiven || (jump.m_jump != play::JumpInfo::TOCODA)) continue;
                            if (const auto target = targetOf(jump)) {
                                sent = { *target, false };
                                break;
                            }
                        }
                    }
                    met.clear();
                }
                if (isFinished) break;
            }

            // A repeat sign at the end of the last of these endings brings the play round too: the passes after the
            // last ending's, up to the count of the repeat (twice, or the times written), play the repeat's music
            // and go on after the endings. A first ending closed by a repeat sign, with the second time through
            // unmarked, is played once and then left out. (Only the passes the endings name were played: such a
            // repeat was never taken. W54) Passes the endings leave out between their numbers are not made up.
            if (!isAfterJump && !isLeft && !isFinished && !sent && !endings.empty()) {
                const auto last = std::prev(endings.end());
                const auto lastPart = last->second.back();
                const data_BARRENDITION right = lastPart->second.back()->GetRight();
                if (((right == BARRENDITION_rptend) || (right == BARRENDITION_rptboth))
                    && !closedInside.contains(&lastPart->first)) {
                    // (counted from the pass the repeat is in: a repeat that has played its passes by the endings
                    // before these is not taken again by a sign at their end)
                    const int times = std::max(2, lastPart->first.m_repeatInfo.m_times);
                    const int lastPass = endings.begin()->first + times - passAtEndings;
                    for (int p = last->first + 1; goesOn() && (p <= lastPass); ++p) {
                        ++pass;
                        for (auto it = rptIter; goesOn() && (it != std::next(secIter)); ++it) {
                            if (!isPlayed(it)) continue;
                            add(it);
                        }
                    }
                }
            }

            if (sent && sent->second && (playing.first < lastNumber)) sentBackFrom[&begIter->first] = playing;

            // set the repetition to the (latest) nested one (not one the ending closed itself)
            if (rptNestedIter && !nestedClosed) {
                rptIter = *rptNestedIter;
                pass = 1;
            }
        }

        // a jump that names its times, taken when its time came
        if (sent) {
            const auto target = sent->first;
            jumpBack = sent->second;
            if (jumpBack) repeatsAfterJump = sentRepeats;
            sent.reset();
            landAt(target);
            continue;
        }

        // fine
        if (isFinished || fineReached || (jumpBack && endIter->first.m_fineInfo.m_fine)) {
            break;
        }

        // the jumps that name no times, by the returns to the part: the first whose time it is (dacapo, dalsegno,
        // tocoda)
        for (const play::JumpInfo &jump : endIter->first.m_jumps) {
            if (jump.m_timesGiven || !isTime(jump, endIter->first.m_visited)) continue;
            if (const auto target = targetOf(jump)) {
                jumpBack = (jump.m_jump != play::JumpInfo::TOCODA);
                if (jumpBack) repeatsAfterJump = jump.m_playRepeats;
                landAt(*target);
                break;
            }
        }
    }
    return order;
}

} // namespace

//----------------------------------------------------------------------------
// Static methods
//----------------------------------------------------------------------------

bool ExpansionMap::IsRepeatStart(Measure *measure)
{
    static const std::vector<data_BARRENDITION> match{ BARRENDITION_rptboth, BARRENDITION_rptstart };

    if (!measure->HasLeft()) return false;

    return (std::find(match.begin(), match.end(), measure->GetLeft()) != match.end());
}

bool ExpansionMap::IsRepeatEnd(Measure *measure)
{
    static const std::vector<data_BARRENDITION> match{ BARRENDITION_rptboth, BARRENDITION_rptend };

    if (!measure->HasRight()) return false;

    return (std::find(match.begin(), match.end(), measure->GetRight()) != match.end());
}

bool ExpansionMap::IsNextRepeatStart(Measure *measure)
{
    static const std::vector<data_BARRENDITION> match{ BARRENDITION_rptboth, BARRENDITION_rptstart };

    if (!measure->HasRight()) return false;

    return (std::find(match.begin(), match.end(), measure->GetRight()) != match.end());
}

bool ExpansionMap::IsPreviousRepeatEnd(Measure *measure)
{
    static const std::vector<data_BARRENDITION> match{ BARRENDITION_rptboth, BARRENDITION_rptend };

    if (!measure->HasLeft()) return false;

    return (std::find(match.begin(), match.end(), measure->GetLeft()) != match.end());
}

} // namespace vrv
