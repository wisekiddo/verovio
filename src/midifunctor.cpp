/////////////////////////////////////////////////////////////////////////////
// Name:        midifunctor.cpp
// Author:      David Bauer
// Created:     2023
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#include "midifunctor.h"

//----------------------------------------------------------------------------

#include <algorithm>
#include <climits>
#include <cmath>

//----------------------------------------------------------------------------

#include "arpeg.h"
#include "beatrpt.h"
#include "btrem.h"
#include "doc.h"
#include "featureextractor.h"
#include "ftrem.h"
#include "gracegrp.h"
#include "instrdef.h"
#include "layer.h"
#include "mrest.h"
#include "multirest.h"
#include "octave.h"
#include "pedal.h"
#include "rest.h"
#include "staff.h"
#include "syl.h"
#include "tabgrp.h"
#include "tempo.h"
#include "text.h"
#include "tie.h"
#include "timemap.h"
#include "tuplet.h"
#include "verse.h"
#include "vrv.h"

//----------------------------------------------------------------------------

#include "MidiFile.h"
#include "Tunings.h"

namespace vrv {

namespace {

    // A time in MIDI ticks as the MIDI file's int holds it, the nearest tick: past INT_MAX, INT_MAX, and below 0, or no
    // number, 0. Made an int at each call, a time past 17,895,697 quarter notes (at 120 ticks) was undefined behaviour
    // (MuseNote RC261), and one a hair below its tick (a triplet's 279.99999999999994) was the tick before (RC513)
    int MidiTick(double ticks)
    {
        if (!(ticks > 0.0)) return 0;
        if (ticks >= double(INT_MAX)) return INT_MAX;
        return int(std::lround(ticks));
    }

    // The time from the end of a note to the end of the one it is tied to. That is the other's length where the two are
    // neighbours; other notes of the voice can stand between them (MuseNote RC549)
    Fraction TimeFromEndToEnd(const Note *note1, const Note *note2)
    {
        const Measure *measure1 = vrv_cast<const Measure *>(note1->GetFirstAncestor(MEASURE));
        const Measure *measure2 = vrv_cast<const Measure *>(note2->GetFirstAncestor(MEASURE));
        // (a grace note has no time of its own yet: it ends where it stands, MuseNote RC581)
        const auto endOf = [](const Note *note) {
            return note->IsGraceNote() ? note->GetScoreTimeOnset() : note->GetScoreTimeOffset();
        };
        const Fraction end = endOf(note2);
        const Fraction time = end - endOf(note1);
        if (measure1 == measure2) return time;
        // (no tie of music goes over a whole bar: one that a file has wrong, into a bar far on, adds the length of its
        // other note alone, as it did. Beethoven's quartet, MEI, ties bar 55 to bar 155)
        if (!measure1 || !measure2 || (measure1->GetScoreTimeOffset() != measure2->GetScoreTimeOnset())) {
            return end - note2->GetScoreTimeOnset();
        }
        return time + measure2->GetScoreTimeOnset() - measure1->GetScoreTimeOnset();
    }

} // namespace

//----------------------------------------------------------------------------
// InitOnsetOffsetFunctor
//----------------------------------------------------------------------------

InitOnsetOffsetFunctor::InitOnsetOffsetFunctor(Doc *doc) : DocFunctor(doc)
{
    static const std::map<int, data_DURATION> durationEq{
        { DURATION_EQ_brevis, DURATION_brevis }, //
        { DURATION_EQ_semibrevis, DURATION_semibrevis }, //
        { DURATION_EQ_minima, DURATION_minima }, //
    };

    m_currentScoreTime = 0;
    m_currentRealTimeSeconds = 0.0;
    m_notationType = NOTATIONTYPE_cmn;
    m_currentTempo = MIDI_TEMPO;
    m_currentMeasure = NULL;
    m_meterParams.equivalence = durationEq.at(m_doc->GetOptions()->m_durationEquivalence.GetValue());
}

FunctorCode InitOnsetOffsetFunctor::VisitChordEnd(Chord *chord)
{
    LayerElement *element = chord->ThisOrSameasLink();

    Fraction incrementScoreTime = element->GetAlignmentDuration(m_meterParams, true, m_notationType) * SCORE_TIME_UNIT;
    // (each piece of the bar at its tempo: MuseNote RC189)
    const double realTimeIncrementSeconds
        = this->RealTimeSecondsAt(m_currentScoreTime + incrementScoreTime) - m_currentRealTimeSeconds;

    m_currentScoreTime = m_currentScoreTime + incrementScoreTime;
    m_currentRealTimeSeconds += realTimeIncrementSeconds;

    return FUNCTOR_CONTINUE;
}

FunctorCode InitOnsetOffsetFunctor::VisitLayer(Layer *layer)
{
    m_currentScoreTime = 0;
    m_currentRealTimeSeconds = 0.0;

    m_meterParams.mensur = layer->GetCurrentMensur();
    m_meterParams.meterSig = layer->GetCurrentMeterSig();
    m_meterParams.proport = layer->GetCurrentProport();

    return FUNCTOR_CONTINUE;
}

FunctorCode InitOnsetOffsetFunctor::VisitLayerElement(LayerElement *layerElement)
{
    if (layerElement->IsScoreDefElement()) return FUNCTOR_SIBLINGS;

    LayerElement *element = layerElement->ThisOrSameasLink();

    Fraction incrementScoreTime;

    if (element->Is(REST) || element->Is(SPACE)) {
        Rest *rest = element->Is(REST) ? vrv_cast<Rest *>(element) : NULL;
        // A rest inside a tab group is timed by its group, as the group's notes are: the group's end adds the time
        // (VisitTabGrpEnd), and the rest adds none of its own. (It added its own as well: what followed it was played
        // late, and the bar ran long. MuseNote RC156)
        TabGrp *tabGrp = rest ? vrv_cast<TabGrp *>(rest->GetFirstAncestor(TABGRP, MAX_TABGRP_DEPTH)) : NULL;
        if (tabGrp && !rest->HasDur() && !rest->HasDurGes()) {
            incrementScoreTime = tabGrp->GetAlignmentDuration(m_meterParams, true, m_notationType) * SCORE_TIME_UNIT;
        }
        else {
            incrementScoreTime = element->GetAlignmentDuration(m_meterParams, true, m_notationType) * SCORE_TIME_UNIT;
        }
        // For rests to be possibly added to the timemap (each piece of the bar at its tempo: MuseNote RC189)
        if (rest) {
            const double realTimeIncrementSeconds
                = this->RealTimeSecondsAt(m_currentScoreTime + incrementScoreTime) - m_currentRealTimeSeconds;
            rest->SetScoreTimeOnset(m_currentScoreTime);
            rest->SetRealTimeOnsetSeconds(m_currentRealTimeSeconds);
            rest->SetScoreTimeOffset(m_currentScoreTime + incrementScoreTime);
            rest->SetRealTimeOffsetSeconds(m_currentRealTimeSeconds + realTimeIncrementSeconds);
        }
        if (!tabGrp) {
            m_currentScoreTime = m_currentScoreTime + incrementScoreTime;
            m_currentRealTimeSeconds = this->RealTimeSecondsAt(m_currentScoreTime);
        }
    }
    else if (element->Is(NOTE)) {
        Note *note = vrv_cast<Note *>(element);
        assert(note);

        if (note->IsGraceNote()) {
            // Just store the current onset - only used for grace notes at the end of the layer
            note->SetScoreTimeOnset(m_currentScoreTime);
            note->SetRealTimeOnsetSeconds(m_currentRealTimeSeconds);
            return FUNCTOR_CONTINUE;
        }

        Chord *chord = note->IsChordTone();
        TabGrp *tabGrp = note->IsTabGrpNote();

        // If the note has a @dur or a @dur.ges, take it into account
        // This means that overwriting only @dots or @dots.ges will not be taken into account
        if (chord && !note->HasDur() && !note->HasDurGes()) {
            incrementScoreTime = chord->GetAlignmentDuration(m_meterParams, true, m_notationType) * SCORE_TIME_UNIT;
        }
        else if (tabGrp && !note->HasDur() && !note->HasDurGes()) {
            incrementScoreTime = tabGrp->GetAlignmentDuration(m_meterParams, true, m_notationType) * SCORE_TIME_UNIT;
        }
        else {
            incrementScoreTime = note->GetAlignmentDuration(m_meterParams, true, m_notationType) * SCORE_TIME_UNIT;
        }
        // (each piece of the bar at its tempo: MuseNote RC189)
        const double realTimeIncrementSeconds
            = this->RealTimeSecondsAt(m_currentScoreTime + incrementScoreTime) - m_currentRealTimeSeconds;

        // LogDebug("Note Alignment Duration %f - Dur %d - Diatonic Pitch %d - Track %d", GetAlignmentDuration(),
        // note->GetNoteOrChordDur(element), note->GetDiatonicPitch(), *midiTrack);
        // LogDebug("Oct %d - Pname %d - Accid %d", note->GetOct(), note->GetPname(), note->GetAccid());

        // When we have a @sameas, do store the onset / offset values of the pointed note in the pointing note
        Note *storeNote = (layerElement == element) ? note : dynamic_cast<Note *>(layerElement);
        if (storeNote) {
            storeNote->SetScoreTimeOnset(m_currentScoreTime);
            storeNote->SetRealTimeOnsetSeconds(m_currentRealTimeSeconds);
            storeNote->SetScoreTimeOffset(m_currentScoreTime + incrementScoreTime);
            storeNote->SetRealTimeOffsetSeconds(m_currentRealTimeSeconds + realTimeIncrementSeconds);
        }

        // increase the currentTime accordingly, but only if not in a chord or tabGrp
        if (!note->IsChordTone() && !note->IsTabGrpNote()) {
            m_currentScoreTime = m_currentScoreTime + incrementScoreTime;
            m_currentRealTimeSeconds += realTimeIncrementSeconds;
        }
    }
    else if (element->Is(BEATRPT)) {
        BeatRpt *rpt = vrv_cast<BeatRpt *>(element);
        assert(rpt);

        incrementScoreTime = rpt->GetAlignmentDuration(m_meterParams, true, m_notationType) * SCORE_TIME_UNIT;
        rpt->SetScoreTimeOnset(m_currentScoreTime);
        m_currentScoreTime = m_currentScoreTime + incrementScoreTime;
        m_currentRealTimeSeconds = this->RealTimeSecondsAt(m_currentScoreTime);
    }
    else if (layerElement->Is({ BEAM, LIGATURE, FTREM, TUPLET }) && layerElement->HasSameasLink()) {
        incrementScoreTime
            = layerElement->GetSameAsContentAlignmentDuration(m_meterParams, true, m_notationType) * SCORE_TIME_UNIT;
        m_currentScoreTime = m_currentScoreTime + incrementScoreTime;
        m_currentRealTimeSeconds = this->RealTimeSecondsAt(m_currentScoreTime);
    }
    else if (layerElement->Is(MENSUR)) {
        this->m_meterParams.mensur = vrv_cast<Mensur *>(layerElement);
    }
    else if (layerElement->Is(METERSIG)) {
        this->m_meterParams.meterSig = vrv_cast<MeterSig *>(layerElement);
    }
    else if (layerElement->Is(PROPORT)) {
        if (layerElement->GetType() == "cmme_tempo_change") return FUNCTOR_SIBLINGS;
        // replace the current proport
        const Proport *previous = (m_meterParams.proport) ? (m_meterParams.proport) : NULL;
        m_meterParams.proport = vrv_cast<Proport *>(layerElement);
        assert(m_meterParams.proport);
        if (previous) {
            m_meterParams.proport->Cumulate(previous);
        }
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode InitOnsetOffsetFunctor::VisitMeasure(Measure *measure)
{
    m_currentTempo = measure->GetCurrentTempo();
    m_currentMeasure = measure;

    return FUNCTOR_CONTINUE;
}

double InitOnsetOffsetFunctor::RealTimeSecondsAt(const Fraction &scoreTime) const
{
    return m_currentMeasure ? m_currentMeasure->GetRealTimeSecondsAt(scoreTime)
                            : scoreTime.ToDouble() * 60.0 / m_currentTempo;
}

FunctorCode InitOnsetOffsetFunctor::VisitStaff(Staff *staff)
{
    // A hidden staff is not timed, as it is not aligned (AlignHorizontallyFunctor): its content is passed over, and
    // a hidden ossia staff has no staffDef (ScoreDefSetOssiaFunctor sets none), which ended the process here
    if (staff->IsHidden()) return FUNCTOR_SIBLINGS;

    StaffDef *drawingStaffDef = staff->m_drawingStaffDef;
    assert(drawingStaffDef);

    m_notationType = (drawingStaffDef->HasNotationtype()) ? drawingStaffDef->GetNotationtype() : NOTATIONTYPE_cmn;

    return FUNCTOR_CONTINUE;
}

FunctorCode InitOnsetOffsetFunctor::VisitTabGrpEnd(TabGrp *tabGrp)
{
    LayerElement *element = tabGrp->ThisOrSameasLink();

    Fraction incrementScoreTime = element->GetAlignmentDuration(m_meterParams, true, m_notationType) * SCORE_TIME_UNIT;
    // (each piece of the bar at its tempo: MuseNote RC189)
    const double realTimeIncrementSeconds
        = this->RealTimeSecondsAt(m_currentScoreTime + incrementScoreTime) - m_currentRealTimeSeconds;

    m_currentScoreTime = m_currentScoreTime + incrementScoreTime;
    m_currentRealTimeSeconds += realTimeIncrementSeconds;

    return FUNCTOR_CONTINUE;
}

//----------------------------------------------------------------------------
// InitMaxMeasureDurationFunctor
//----------------------------------------------------------------------------

InitMaxMeasureDurationFunctor::InitMaxMeasureDurationFunctor() : Functor()
{
    m_currentScoreTime = 0;
    m_currentRealTimeSeconds = 0.0;
    m_currentTempo = MIDI_TEMPO;
    m_tempoAdjustment = 1.0;
    m_multiRestFactor = 1;
    m_currentMeasure = NULL;
}

FunctorCode InitMaxMeasureDurationFunctor::VisitLayerElement(LayerElement *layerElement)
{
    if (layerElement->Is(MULTIREST)) {
        MultiRest *multiRest = vrv_cast<MultiRest *>(layerElement);
        assert(multiRest);
        m_multiRestFactor = multiRest->GetBars();
    }

    return FUNCTOR_SIBLINGS;
}

FunctorCode InitMaxMeasureDurationFunctor::VisitMeasure(Measure *measure)
{
    // The bar's tempos: the one in effect at its start, then each change in it (MuseNote RC189)
    m_currentMeasure = measure;
    measure->ClearTempos();
    measure->AddTempo(0, this->GetAdjustedTempo());

    measure->ClearScoreTimeOnset();
    measure->AddScoreTimeOnset(m_currentScoreTime);

    measure->ClearRealTimeOnsetMilliseconds();
    measure->AddRealTimeOnsetMilliseconds(m_currentRealTimeSeconds * 1000.0);

    return FUNCTOR_CONTINUE;
}

FunctorCode InitMaxMeasureDurationFunctor::VisitMeasureEnd(Measure *measure)
{
    // The tempo carried on, the last one met in the bar
    const double tempo = this->GetAdjustedTempo();
    measure->SetCurrentTempo(tempo);

    // Each piece of the bar at its own tempo (MuseNote RC189: the bar was timed by the last one met in it); a multi-bar
    // rest's factor times the whole
    const Fraction barScoreTime = measure->m_measureAligner.GetRightAlignment()->GetTime() * SCORE_TIME_UNIT;
    const Fraction scoreTimeIncrement = barScoreTime * m_multiRestFactor;
    m_currentScoreTime = m_currentScoreTime + scoreTimeIncrement;
    // (each change of tempo in the rest at its own time: MuseNote RC573)
    measure->StretchTempos(m_multiRestFactor);
    m_currentRealTimeSeconds += measure->GetRealTimeSecondsAt(scoreTimeIncrement);

    measure->ClearScoreTimeOffset();
    measure->AddScoreTimeOffset(m_currentScoreTime);

    measure->ClearRealTimeOffsetMilliseconds();
    measure->AddRealTimeOffsetMilliseconds(m_currentRealTimeSeconds * 1000.0);

    m_multiRestFactor = 1;
    m_currentMeasure = NULL;

    return FUNCTOR_CONTINUE;
}

FunctorCode InitMaxMeasureDurationFunctor::VisitScoreDef(ScoreDef *scoreDef)
{
    // (as every tempo is read: MuseNote RC191)
    if (const double given = Tempo::PlaysAt(scoreDef, scoreDef); given > 0) {
        m_currentTempo = given;
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode InitMaxMeasureDurationFunctor::VisitTempo(Tempo *tempo)
{
    if (const double given = Tempo::PlaysAt(tempo, tempo); given > 0) {
        m_currentTempo = given;
        // It plays from where it stands in its bar, by its start's alignment (the layout is done before the timemap);
        // one with no place there, from the bar's start (MuseNote RC189). Its play start: where it is drawn
        // elsewhere (@to), it plays from its @tstamp (MuseNote RC385)
        if (m_currentMeasure) {
            Fraction offset = 0;
            if (tempo->GetPlayStart() && tempo->GetPlayStart()->GetAlignment()) {
                offset = tempo->GetPlayStart()->GetAlignment()->GetTime() * SCORE_TIME_UNIT;
                if (offset < 0) offset = 0;
            }
            m_currentMeasure->AddTempo(offset, this->GetAdjustedTempo());
        }
    }

    return FUNCTOR_CONTINUE;
}

//----------------------------------------------------------------------------
// InitTimemapTiesFunctor
//----------------------------------------------------------------------------

InitTimemapTiesFunctor::InitTimemapTiesFunctor() : Functor() {}

FunctorCode InitTimemapTiesFunctor::VisitTie(Tie *tie)
{
    Note *note1 = dynamic_cast<Note *>(tie->GetStart());
    Note *note2 = dynamic_cast<Note *>(tie->GetEnd());

    if (!note1 || !note2) {
        return FUNCTOR_CONTINUE;
    }

    // A tie holds a note on to one after it. One that goes back in time holds nothing, nor one from a note to itself or
    // to another before it that begins with it: so no chain of ties leads back into itself
    const Object *measure1 = note1->GetFirstAncestor(MEASURE);
    const Object *measure2 = note2->GetFirstAncestor(MEASURE);
    if (measure1 != measure2) {
        if (measure1 && measure2 && Object::IsPreOrdered(measure2, measure1)) return FUNCTOR_SIBLINGS;
    }
    else if (note2->GetScoreTimeOnset() <= note1->GetScoreTimeOnset()) {
        const bool isAtOnce = (note2->GetScoreTimeOnset() == note1->GetScoreTimeOnset());
        if (!isAtOnce || !Object::IsPreOrdered(note1, note2)) return FUNCTOR_SIBLINGS;
    }

    // The other is not struck, and the first sounds to its end, or to the end of what that one is held into
    note2->SetScoreTimeTiedDuration(-1);
    m_heldFrom[note2].push_back(note1);
    Fraction time = TimeFromEndToEnd(note1, note2);
    if (const auto held = m_holds.find(note2); held != m_holds.end()) time = time + held->second;
    this->HoldOn(note1, time);

    return FUNCTOR_SIBLINGS;
}

void InitTimemapTiesFunctor::HoldOn(Note *note, const Fraction &time)
{
    // The ties of a chain are read in whatever order they stand: the second of three notes can be held into the third
    // before the first is held into it (two staves of a bar, read one after the other), or after it, when it is held
    // itself. That one was struck again (MuseNote RC540). A note that two ties hold on sounds as long as the longer
    const auto [held, isFirst] = m_holds.emplace(note, time);
    if (!isFirst) {
        if (held->second >= time) return;
        held->second = time;
    }
    const auto from = m_heldFrom.find(note);
    if (from == m_heldFrom.end()) {
        note->SetScoreTimeTiedDuration(std::max(Fraction(0), time));
        return;
    }
    for (Note *before : from->second) this->HoldOn(before, TimeFromEndToEnd(before, note) + time);
}

//----------------------------------------------------------------------------
// InitTimemapAdjustNotesFunctor
//----------------------------------------------------------------------------

InitTimemapAdjustNotesFunctor::InitTimemapAdjustNotesFunctor() : Functor()
{
    m_noCue = false;
    m_lastNote = NULL;
    m_currentTempo = MIDI_TEMPO;
    m_currentMeasure = NULL;
}

FunctorCode InitTimemapAdjustNotesFunctor::VisitArpeg(Arpeg *arpeg)
{
    // A bracket that says not to arpeggiate its notes (MuseNote patch 336, RC506)
    if (arpeg->GetOrder() == arpegLog_ORDER_nonarp) return FUNCTOR_CONTINUE;

    // Sort the involved notes by playing order. What is not sounded takes no time
    const bool playTopDown = (arpeg->GetOrder() == arpegLog_ORDER_down);
    std::vector<Note *> sortedNotes = arpeg->GetNotes();
    std::erase_if(sortedNotes, [this](const Note *note) { return m_noCue && note->IsCueNote(); });
    if (sortedNotes.empty()) return FUNCTOR_CONTINUE;

    std::stable_sort(sortedNotes.begin(), sortedNotes.end(), [playTopDown](const Note *note1, const Note *note2) {
        const int pitch1 = note1->GetMIDIPitch();
        const int pitch2 = note2->GetMIDIPitch();
        return playTopDown ? (pitch1 > pitch2) : (pitch1 < pitch2);
    });

    // Defer the notes in playing order, from pitch to pitch: one that two voices hold is one key, struck once (each
    // note took a step, and of two on one pitch memory decided which came first: MuseNote patch 336, RC106). The step
    // is no longer than lets each key sound for one before it is let go: with one step for every chord the last keys of
    // a short one were struck after their end (MuseNote RC586)
    const Fraction startTime = sortedNotes.front()->GetScoreTimeOnset();
    Fraction step = UNACC_GRACENOTE_FRACTION * (int)this->TempoAt(startTime);
    std::vector<int> places; // how many steps each note waits
    int pitch = sortedNotes.front()->GetMIDIPitch();
    for (const Note *note : sortedNotes) {
        places.push_back(places.empty() ? 0 : places.back() + ((note->GetMIDIPitch() != pitch) ? 1 : 0));
        pitch = note->GetMIDIPitch();
        const Fraction held = note->GetScoreTimeTiedDuration();
        if (held < 0) continue; // (a tie holds it from before: it is not struck)
        step = std::min(step, (note->GetScoreTimeOffset() + held - startTime) / (places.back() + 1));
    }
    if (step <= 0) return FUNCTOR_CONTINUE; // (a note that is over when the first is struck)
    for (size_t i = 0; i < sortedNotes.size(); ++i) {
        if (places[i] > 0) this->SetNoteStartStop(sortedNotes[i], startTime + step * places[i]);
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode InitTimemapAdjustNotesFunctor::VisitChord(Chord *chord)
{
    if (chord->IsGraceNote()) {
        std::list<Note *> notes;
        const ListOfObjects &chordNotes = chord->GetList();
        for (Object *obj : chordNotes) {
            Note *note = vrv_cast<Note *>(obj);
            assert(note);
            if (m_noCue && note->IsCueNote()) continue;
            notes.push_back(note);
        }
        if (notes.empty()) return FUNCTOR_SIBLINGS;

        m_accentedGraceNote = (chord->GetGrace() == GRACE_acc);
        double time = chord->HasGraceTime() ? chord->GetGraceTime() : 50.0;
        const GraceGrp *graceGrp = vrv_cast<const GraceGrp *>(chord->GetFirstAncestor(GRACEGRP));
        if (graceGrp) {
            if (graceGrp->GetGrace() == GRACE_acc) m_accentedGraceNote = true;
            time = (graceGrp->HasGraceTime()) ? graceGrp->GetGraceTime() : 50.0;
        }
        m_graces.push_back({ notes, chord->GetActualDur(), time });

        return FUNCTOR_SIBLINGS;
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode InitTimemapAdjustNotesFunctor::VisitGraceGrpEnd(GraceGrp *graceGrp)
{
    // Handling of Nachschlag
    if (!m_graces.empty() && (graceGrp->GetAttach() == graceGrpLog_ATTACH_pre) && !m_accentedGraceNote && m_lastNote) {
        Fraction startTime = m_lastNote->GetScoreTimeOffset();
        const Fraction graceNoteDur = UNACC_GRACENOTE_FRACTION * (int)this->TempoAt(startTime);
        const Fraction totalDur = graceNoteDur * (int)m_graces.size();
        this->PlaceGraceNotes((startTime < totalDur) ? 0 : startTime - totalDur, graceNoteDur, startTime);
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode InitTimemapAdjustNotesFunctor::VisitLayer(Layer *layer)
{
    // (the last note is one of this layer: another voice's gave its time to grace notes with none before them)
    m_lastNote = NULL;

    return FUNCTOR_CONTINUE;
}

FunctorCode InitTimemapAdjustNotesFunctor::VisitLayerEnd(Layer *layer)
{
    // Process grace notes at the end of the layer - always treat them as "unacc"
    if (!m_graces.empty() && !m_graces.front().notes.empty()) {
        Fraction startTime = m_graces.front().notes.front()->GetScoreTimeOnset();
        const Fraction mainTime = startTime;
        Fraction graceNoteDur = UNACC_GRACENOTE_FRACTION * (int)this->TempoAt(startTime);
        const Fraction totalDur = graceNoteDur * (int)m_graces.size();
        startTime = startTime - totalDur;
        startTime = (startTime < 0) ? 0 : startTime;

        this->EndLastNoteAt(startTime);
        this->PlaceGraceNotes(startTime, graceNoteDur, mainTime);
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode InitTimemapAdjustNotesFunctor::VisitMeasure(Measure *measure)
{
    // Update the current tempo
    m_currentTempo = measure->GetCurrentTempo();
    m_currentMeasure = measure;

    return FUNCTOR_CONTINUE;
}

double InitTimemapAdjustNotesFunctor::TempoAt(const Fraction &scoreTime) const
{
    return m_currentMeasure ? m_currentMeasure->GetTempoAt(scoreTime) : m_currentTempo;
}

double InitTimemapAdjustNotesFunctor::RealTimeSecondsAt(const Fraction &scoreTime) const
{
    return m_currentMeasure ? m_currentMeasure->GetRealTimeSecondsAt(scoreTime)
                            : scoreTime.ToDouble() * 60.0 / m_currentTempo;
}

FunctorCode InitTimemapAdjustNotesFunctor::VisitNote(Note *note)
{
    // Skip linked notes
    if (note->HasSameasLink()) {
        return FUNCTOR_SIBLINGS;
    }

    // A grace note that a tie holds is not struck again
    if (note->IsGraceNote() && (note->GetScoreTimeTiedDuration() < 0)) return FUNCTOR_SIBLINGS;

    // Handle grace notes
    if (note->IsGraceNote()) {
        // MuseNote patch 329 (RC486): with midiNoCue, a silent grace note takes no time from the note it stands before.
        // Any other cue note is placed as before, so that a grace note before it that plays is too (it was put before
        // the next note that plays)
        if (m_noCue && note->IsCueNote()) return FUNCTOR_SIBLINGS;

        m_accentedGraceNote = (note->GetGrace() == GRACE_acc);
        double time = note->HasGraceTime() ? note->GetGraceTime() : 50.0;
        const GraceGrp *graceGrp = vrv_cast<const GraceGrp *>(note->GetFirstAncestor(GRACEGRP));
        if (graceGrp) {
            if (graceGrp->GetGrace() == GRACE_acc) m_accentedGraceNote = true;
            time = (graceGrp->HasGraceTime()) ? graceGrp->GetGraceTime() : 50.0;
        }
        m_graces.push_back({ { note }, note->GetDur(), time });

        return FUNCTOR_SIBLINGS;
    }

    // Check if some grace notes must be performed: before the note they stand before, struck or held. (Before a held
    // one they waited for the next that is struck, and a grace note tied to its main note was heard there: RC581)
    if (!m_graces.empty()) {
        this->SetGraceNotesFor(note);
    }

    // Store reference, i.e. for Nachschlag
    m_lastNote = note;

    return FUNCTOR_SIBLINGS;
}

void InitTimemapAdjustNotesFunctor::SetGraceNotesFor(Note *refNote)
{
    Fraction startTime = refNote->GetScoreTimeOnset();
    const Fraction mainTime = startTime;
    const bool isOneHeld = std::any_of(m_graces.begin(), m_graces.end(), [](const Grace &grace) {
        return std::any_of(grace.notes.begin(), grace.notes.end(),
            [](const Note *note) { return note->GetScoreTimeTiedDuration() > 0; });
    });

    Fraction graceNoteDur = 0;
    if (m_accentedGraceNote && !m_graces.empty()) {
        // Arbitrarily looks at the first note, not sure what to do if we have contradictory values
        double percent = m_graces.front().time;
        // Arbitrarily constraint the time between 5% and 95%
        percent = std::min(95.0, std::max(5.0, percent));
        const Fraction totalDur = refNote->GetScoreTimeDuration() * (int)percent / 100;
        // Adjust the start of the main note
        this->SetNoteOrChordStartStop(refNote, startTime + totalDur);
        graceNoteDur = totalDur / (int)m_graces.size();
    }
    else {
        graceNoteDur = UNACC_GRACENOTE_FRACTION * (int)this->TempoAt(startTime);
        const Fraction totalDur = graceNoteDur * (int)m_graces.size();
        if (startTime >= totalDur) {
            startTime = startTime - totalDur;
            // (a grace note that is held would be let go with the note before it, where the two are one key)
            if (isOneHeld) this->EndLastNoteAt(startTime);
        }
        else {
            // Adjust the start of the main note or chord
            this->SetNoteOrChordStartStop(refNote, startTime + totalDur);
        }
    }

    this->PlaceGraceNotes(startTime, graceNoteDur, mainTime);
}

void InitTimemapAdjustNotesFunctor::PlaceGraceNotes(
    Fraction startTime, const Fraction &noteDur, const Fraction &mainTime)
{
    for (const auto &grace : m_graces) {
        const Fraction stopTime = startTime + noteDur;
        for (const auto &note : grace.notes) {
            // Set the start (onset) and end (offset) of the grace note
            this->SetNoteStartStop(note, startTime, stopTime);
            // One held into the main note sounds to that one's end
            const Fraction held = note->GetScoreTimeTiedDuration();
            if (held > 0) note->SetScoreTimeTiedDuration(mainTime + held - stopTime);
        }
        startTime = stopTime;
    }
    m_graces.clear();
}

void InitTimemapAdjustNotesFunctor::EndLastNoteAt(const Fraction &time)
{
    if (!m_lastNote || (m_lastNote->GetScoreTimeTiedDuration() < 0)) return;
    if ((m_lastNote->GetScoreTimeOffset() > time) && (m_lastNote->GetScoreTimeOnset() < time)) {
        this->SetNoteOrChordStartStop(m_lastNote, m_lastNote->GetScoreTimeOnset(), time);
    }
}

void InitTimemapAdjustNotesFunctor::SetNoteOrChordStartStop(
    Note *note, const Fraction &startTime, const Fraction &stopTime)
{
    if (note->IsChordTone()) {
        Chord *chord = note->IsChordTone();
        ListOfObjects notes = chord->FindAllDescendantsByType(NOTE);
        for (Object *child : notes) {
            Note *chordNote = vrv_cast<Note *>(child);
            this->SetNoteStartStop(chordNote, startTime, stopTime);
        }
    }
    else {
        this->SetNoteStartStop(note, startTime, stopTime);
    }
}

void InitTimemapAdjustNotesFunctor::SetNoteStartStop(Note *note, const Fraction &startTime, const Fraction &stopTime)
{
    assert(note);

    note->SetScoreTimeOnset(startTime);
    // (each piece of the bar at its tempo: MuseNote RC189)
    const double startRealTimeSeconds = this->RealTimeSecondsAt(startTime);
    note->SetRealTimeOnsetSeconds(startRealTimeSeconds);
    if (stopTime != VRV_UNSET) {
        note->SetScoreTimeOffset(stopTime);
        const double stopRealTimeSeconds = this->RealTimeSecondsAt(stopTime);
        note->SetRealTimeOffsetSeconds(stopRealTimeSeconds);
    }
}

//----------------------------------------------------------------------------
// OctaveInfo
//----------------------------------------------------------------------------

std::optional<OctaveInfo::Place> OctaveInfo::PlaceOf(const LayerElement *element)
{
    const Alignment *alignment = element->GetAlignment();
    if (!alignment) return std::nullopt;
    const Measure *measure = vrv_cast<const Measure *>(alignment->GetFirstAncestor(MEASURE));
    assert(measure);
    return Place(measure->GetIndex(), alignment->GetTime(), !element->IsGraceNote());
}

bool OctaveInfo::IsOver(const Note *note, int noteStaffN, int noteLayerN) const
{
    const Layer *crossLayer = NULL;
    const Staff *crossStaff = note->GetCrossStaff(crossLayer);
    if ((crossStaff ? crossStaff->GetN() : noteStaffN) != staffN) return false;
    if ((layerN != 0) && (noteLayerN != layerN)) return false;
    const std::optional<Place> place = PlaceOf(note);
    return place && (start <= *place) && (*place <= end);
}

//----------------------------------------------------------------------------
// InitMIDIFunctor
//----------------------------------------------------------------------------

InitMIDIFunctor::InitMIDIFunctor() : ConstFunctor()
{
    m_currentTempo = MIDI_TEMPO;
}

FunctorCode InitMIDIFunctor::VisitMeasure(const Measure *measure)
{
    m_currentTempo = measure->GetCurrentTempo();

    return FUNCTOR_CONTINUE;
}

std::list<OctaveInfo> InitMIDIFunctor::GetOctaves() const
{
    std::list<OctaveInfo> octaves = m_octaves;
    octaves.remove_if([this](const OctaveInfo &octave) {
        return std::any_of(m_movedNotes.begin(), m_movedNotes.end(), [&octave](const Note *note) {
            const Layer *layer = vrv_cast<const Layer *>(note->GetFirstAncestor(LAYER));
            return octave.IsOver(note, note->GetAncestorStaff()->GetN(), layer->GetN());
        });
    });
    return octaves;
}

FunctorCode InitMIDIFunctor::VisitNote(const Note *note)
{
    if (note->HasOctGes() && (note->GetOctGes() != note->GetOct())) m_movedNotes.push_back(note);

    return FUNCTOR_CONTINUE;
}

FunctorCode InitMIDIFunctor::VisitOctave(const Octave *octave)
{
    // An octave line without both of its ends is not drawn (View::HasValidTimeSpanningOrder): leave it out. (Its notes
    // are those from its play start to its play end: where its line is drawn elsewhere, @startto and @endto, they are
    // those of its @tstamp and @tstamp2, MuseNote RC385)
    if (!octave->GetStart() || !octave->GetEnd()) return FUNCTOR_CONTINUE;
    const std::optional<OctaveInfo::Place> start = OctaveInfo::PlaceOf(octave->GetPlayStart());
    const std::optional<OctaveInfo::Place> end = OctaveInfo::PlaceOf(octave->GetPlayEnd());
    if (!start || !end) return FUNCTOR_CONTINUE;

    const Measure *measure = vrv_cast<const Measure *>(octave->GetFirstAncestor(MEASURE));
    assert(measure);
    std::vector<const Staff *> staffList = octave->GetTstampStaves(measure, octave);
    if (staffList.size() != 1) return FUNCTOR_CONTINUE;

    const bool raisePitch = (octave->GetDisPlace() != STAFFREL_basic_below);
    int shift = 0;
    switch (octave->GetDis()) {
        case OCTAVE_DIS_8: shift = 1; break;
        case OCTAVE_DIS_15: shift = 2; break;
        case OCTAVE_DIS_22: shift = 3; break;
        default: break;
    }

    // (it is its staff's, and a layer's where it names one: MEI 5.1, octave. It moved the first layer's notes, or the
    // last one's where it stands below: MuseNote RC582)
    const int layerN = octave->HasLayer() ? octave->GetLayer() : 0;
    m_octaves.push_back({ staffList[0]->GetN(), layerN, (raisePitch ? shift : -shift), *start, *end });

    return FUNCTOR_CONTINUE;
}

//----------------------------------------------------------------------------
// GenerateMIDIFunctor
//----------------------------------------------------------------------------

GenerateMIDIFunctor::GenerateMIDIFunctor(smf::MidiFile *midiFile) : ConstFunctor()
{
    m_midiFile = midiFile;
    m_midiTrack = 1;
    m_midiChannel = 0;
    m_totalTime = 0.0;
    m_staffN = 0;
    m_layerN = 0;
    m_transSemi = 0;
    m_currentTempo = MIDI_TEMPO;
    m_lastNote = NULL;
    m_noCue = false;
    m_controlEvents = false;
    m_instrDef = NULL;
    m_customTuning = NULL;
    m_notePitches = NULL;
}

FunctorCode GenerateMIDIFunctor::VisitBeatRpt(const BeatRpt *beatRpt)
{
    // Sameas not taken into account for now
    AlignMeterParams params;
    double beatLength = beatRpt->GetAlignmentDuration(params).ToDouble() * SCORE_TIME_UNIT;
    double startTime = m_totalTime + beatRpt->GetScoreTimeOnset().ToDouble();
    int tpq = m_midiFile->getTPQ();
    const int startTick = MidiTick(startTime * tpq);
    const int beatTick = MidiTick((startTime - beatLength) * tpq);

    // filter last beat and copy all notes
    smf::MidiEvent event;
    int eventCount = m_midiFile->getEventCount(m_midiTrack);
    for (int i = 0; i < eventCount; ++i) {
        event = m_midiFile->getEvent(m_midiTrack, i);
        if (event.tick > startTick)
            break;
        else if (event.tick >= beatTick) {
            if (((event[0] & 0xf0) == 0x80) || ((event[0] & 0xf0) == 0x90)) {
                m_midiFile->addEvent(m_midiTrack, MidiTick(event.tick + beatLength * tpq), event);
            }
        }
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateMIDIFunctor::VisitBTrem(const BTrem *bTrem)
{
    // Do nothing if the tremolo is unmeasured
    if (bTrem->GetForm() == tremForm_FORM_unmeas) {
        return FUNCTOR_CONTINUE;
    }

    // Adjust duration of the bTrem if it's nested within tuplet
    int num = 0;
    const Tuplet *tuplet = vrv_cast<const Tuplet *>(bTrem->GetFirstAncestor(TUPLET, MAX_TUPLET_DEPTH));
    if (tuplet) {
        num = (tuplet->GetNum() > 0) ? tuplet->GetNum() : 0;
    }
    // Get num value if it's set
    if (bTrem->HasNum()) {
        num = std::clamp(bTrem->GetNum(), 0, 256);
    }

    // Calculate duration of individual note in tremolo
    const data_DURATION individualNoteDur = bTrem->CalcIndividualNoteDuration();
    if ((individualNoteDur == DURATION_NONE) || (individualNoteDur > DURATION_2048)) return FUNCTOR_CONTINUE;
    const double noteInQuarterDur = pow(2.0, (DURATION_4 - individualNoteDur));

    // Define lambda which expands one note into multiple individual notes of the same pitch
    auto expandNote = [this, noteInQuarterDur, num](const Object *obj) {
        const Note *note = vrv_cast<const Note *>(obj);
        assert(note);
        // Secondary tied notes are not played, their duration is already added to the first note
        if (note->GetScoreTimeTiedDuration() < 0) return;
        const int pitch = this->GetMIDIPitch(note);
        const double totalInQuarterDur
            = note->GetScoreTimeDuration().ToDouble() + note->GetScoreTimeTiedDuration().ToDouble();
        int multiplicity = totalInQuarterDur / noteInQuarterDur;
        double noteDuration = noteInQuarterDur;
        // if NUM has been set for the bTrem, override calculated values
        if (num) {
            multiplicity = num;
            noteDuration = totalInQuarterDur / double(num);
        }
        if (multiplicity < 1 || totalInQuarterDur <= 0.0) return;
        m_expandedNotes[note] = MIDINoteSequence(multiplicity, { pitch, noteDuration });
    };

    // Apply expansion either to all notes in chord or to first note
    const Chord *chord = vrv_cast<const Chord *>(bTrem->FindDescendantByType(CHORD));
    if (chord) {
        ListOfConstObjects notes = chord->FindAllDescendantsByType(NOTE, false);
        std::for_each(notes.begin(), notes.end(), expandNote);
    }
    else {
        const Object *note = bTrem->FindDescendantByType(NOTE);
        if (note) {
            expandNote(note);
        }
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateMIDIFunctor::VisitChord(const Chord *chord)
{
    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateMIDIFunctor::VisitFTrem(const FTrem *fTrem)
{
    if (fTrem->HasUnitdur()) {
        LogWarning("FTrem produces incorrect MIDI output");
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateMIDIFunctor::VisitHalfmRpt(const HalfmRpt *halfmRpt)
{
    LogWarning("HalfmRpt produces empty MIDI output");

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateMIDIFunctor::VisitLayerEnd(const Layer *layer)
{
    // stop all previously held notes
    for (auto &[course, held] : m_heldNotes) {
        if (held.m_pitch > 0) {
            const int tick = MidiTick(held.m_stopTime * m_midiFile->getTPQ() - 1);
            m_midiFile->addNoteOff(m_midiTrack, tick, m_midiChannel, held.m_pitch);
        }
    }

    m_heldNotes.clear();

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateMIDIFunctor::VisitLayerElement(const LayerElement *layerElement)
{
    if (layerElement->IsScoreDefElement()) return FUNCTOR_SIBLINGS;

    // Only resolve simple sameas links to avoid infinite recursion
    const LayerElement *sameas = dynamic_cast<const LayerElement *>(layerElement->GetSameasLink());
    if (sameas && !sameas->HasSameasLink()) {
        sameas->Process(*this);
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateMIDIFunctor::VisitMeasure(const Measure *measure)
{
    // Here we need to update the m_totalTime from the starting time of the measure.
    m_totalTime = measure->GetScoreTimeOnset().ToDouble();

    // Each of the bar's tempos at its own tick: the one at its start, then each change in it, so the MIDI plays what the
    // timemap times (MuseNote RC189: the bar's last tempo was written at its first tick). The score's first tempo is
    // its first bar's at tick 0.
    std::vector<std::pair<Fraction, double>> tempos = measure->GetTempos();
    if (tempos.empty()) tempos.push_back({ 0, measure->GetCurrentTempo() });
    for (const auto &[offset, tempo] : tempos) {
        const bool scoreStart = (m_totalTime == 0.0) && (offset == 0);
        if (!scoreStart && (tempo == m_currentTempo)) continue;
        m_currentTempo = tempo;
        const int tick = MidiTick((m_totalTime + offset.ToDouble()) * m_midiFile->getTPQ());
        // One tempo event at a tick, for every track: the last tempo said for it, as the timemap has it. (The first was
        // kept: a tempo at a bar's end kept the next bar's own out of the MIDI. MuseNote RC528)
        smf::MidiEvent *&event = m_tempoEvents[tick];
        if (event) {
            event->setMetaTempo(m_currentTempo);
        }
        else {
            event = m_midiFile->addTempo(0, tick, m_currentTempo);
        }
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateMIDIFunctor::VisitMRpt(const MRpt *mRpt)
{
    LogWarning("MRpt produces empty MIDI output");

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateMIDIFunctor::VisitNote(const Note *note)
{
    // Record the pitch the note is played at, also for the notes skipped below (e.g. secondary tied notes)
    if (m_notePitches) {
        const auto expanded = m_expandedNotes.find(note);
        const bool isExpanded = (expanded != m_expandedNotes.end()) && !expanded->second.empty();
        (*m_notePitches)[note->GetID()] = isExpanded ? expanded->second.front().pitch : this->GetMIDIPitch(note);
    }

    // Skip linked notes
    if (note->HasSameasLink()) {
        return FUNCTOR_SIBLINGS;
    }

    // Skip cue notes when midiNoCue is activated
    if (m_noCue && note->IsCueNote()) {
        return FUNCTOR_SIBLINGS;
    }

    // If the note is a secondary tied note, then ignore it
    if (note->GetScoreTimeTiedDuration() < 0) {
        return FUNCTOR_SIBLINGS;
    }

    const int velocity = (note->HasVel()) ? note->GetVel() : MIDI_VELOCITY;
    if (!velocity) return FUNCTOR_SIBLINGS;

    const int channel = m_midiChannel;
    const int tpq = m_midiFile->getTPQ();
    double startTime = m_totalTime + note->GetScoreTimeOnset().ToDouble();

    // Check if note is deferred
    if (m_deferredNotes.find(note) != m_deferredNotes.end()) {
        startTime += m_deferredNotes.at(note);
        m_deferredNotes.erase(note);
    }

    // Check if note was expanded into sequence of short notes due to trills/tremolandi
    // Play either the expanded note sequence or a single note
    if (m_expandedNotes.find(note) != m_expandedNotes.end()) {
        for (const auto &midiNote : m_expandedNotes.at(note)) {
            const double stopTime = startTime + midiNote.duration;

            m_midiFile->addNoteOn(m_midiTrack, MidiTick(startTime * tpq), channel, midiNote.pitch, velocity);
            m_midiFile->addNoteOff(m_midiTrack, MidiTick(stopTime * tpq - 1), channel, midiNote.pitch);

            startTime = stopTime;
        }
    }
    else {
        const int pitch = this->GetMIDIPitch(note);

        if (note->HasTabCourse() && (note->GetTabCourse() >= 1)) {
            // Tablature 'rule of holds'.  A note on a course is held until the next note
            // on that course is required, or until a default hold duration is reached.

            const int course = note->GetTabCourse();
            MIDIHeldNote &onCourse = m_heldNotes[course];

            // if a previously held note on this course is already sounding, end it now.
            if (onCourse.m_pitch > 0) {
                onCourse.m_stopTime = startTime; // stop now
            }

            // end all previously held notes that have reached their stoptime
            // or if the new pitch is already sounding, on any course
            for (auto &[heldCourse, held] : m_heldNotes) {
                if ((held.m_pitch > 0) && ((held.m_stopTime <= startTime) || (held.m_pitch == pitch))) {
                    m_midiFile->addNoteOff(
                        m_midiTrack, MidiTick(held.m_stopTime * tpq - 1), channel, held.m_pitch);
                    held.m_pitch = 0;
                    held.m_stopTime = 0;
                }
            }

            // hold this note until the greater of its rhythm sign and the default duration.
            // TODO optimize the default hold duration
            const double defaultHoldTime = 4; // quarter notes
            onCourse.m_pitch = pitch;
            onCourse.m_stopTime = m_totalTime
                + std::max(defaultHoldTime,
                    note->GetScoreTimeOffset().ToDouble() + note->GetScoreTimeTiedDuration().ToDouble());

            // start this note
            m_midiFile->addNoteOn(m_midiTrack, MidiTick(startTime * tpq), channel, pitch, velocity);
        }
        else {
            const double stopTime
                = m_totalTime + note->GetScoreTimeOffset().ToDouble() + note->GetScoreTimeTiedDuration().ToDouble();

            m_midiFile->addNoteOn(m_midiTrack, MidiTick(startTime * tpq), channel, pitch, velocity);
            m_midiFile->addNoteOff(m_midiTrack, MidiTick(stopTime * tpq - 1), channel, pitch);
        }
    }

    // Store reference, i.e. for Nachschlag
    m_lastNote = note;

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateMIDIFunctor::VisitPedal(const Pedal *pedal)
{
    if (!pedal->HasDir()) return FUNCTOR_CONTINUE;

    // Check the functor flag - filters should always be there, but just in case we change how it is called
    if (!m_controlEvents || !this->GetFilters()) return FUNCTOR_CONTINUE;

    // Check if the pedal applies to the staff filtered
    const Measure *measure = vrv_cast<const Measure *>(pedal->GetFirstAncestor(MEASURE));
    assert(measure);
    std::vector<const Staff *> staffList = pedal->GetTstampStaves(measure, pedal);
    bool applies = false;
    for (const Staff *staff : staffList) {
        applies = (applies || this->GetFilters()->Apply(staff));
    }
    if (!applies) return FUNCTOR_CONTINUE;

    // A pedal whose start was not found (a @startid that names nothing) has no time to be played at. It plays from
    // its play start: where it is drawn elsewhere (@to), from its @tstamp (MuseNote RC385)
    if (!pedal->GetPlayStart() || !pedal->GetPlayStart()->GetAlignment()) return FUNCTOR_CONTINUE;

    // Each pedal on its own controller (upstream 985dbf83b; MuseNote RC368): the damper (64) when its function is
    // omitted or "sustain", the sostenuto (66) and the soft pedal (67) their own; a function no MIDI controller
    // plays changes no pedal, so it sends no event
    const std::string func = pedal->GetFunc();
    int controller = 64;
    if (func == "sostenuto") {
        controller = 66;
    }
    else if (func == "soft") {
        controller = 67;
    }
    else if (!func.empty() && (func != "sustain")) {
        return FUNCTOR_CONTINUE;
    }

    double pedalTime = pedal->GetPlayStart()->GetAlignment()->GetTime().ToDouble() * SCORE_TIME_UNIT;
    double startTime = m_totalTime + pedalTime;
    int tpq = m_midiFile->getTPQ();

    switch (pedal->GetDir()) {
        case pedalLog_DIR_down:
            m_midiFile->addController(m_midiTrack, MidiTick(startTime * tpq), m_midiChannel, controller, 127);
            break;
        case pedalLog_DIR_up:
            m_midiFile->addController(m_midiTrack, MidiTick(startTime * tpq), m_midiChannel, controller, 0);
            break;
        case pedalLog_DIR_bounce:
            m_midiFile->addController(m_midiTrack, MidiTick(startTime * tpq), m_midiChannel, controller, 0);
            m_midiFile->addController(m_midiTrack, MidiTick(startTime * tpq), m_midiChannel, controller, 127);
            break;
        default: return FUNCTOR_CONTINUE;
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateMIDIFunctor::VisitScoreDef(const ScoreDef *scoreDef)
{
    double totalTime = m_totalTime;
    // check next measure for the time offset
    const Object *parent = scoreDef->GetParent();
    if (parent && (parent->GetLast() != scoreDef)) {
        const Object *next = parent->GetNext(scoreDef);
        if (next && next->Is(MEASURE)) {
            const Measure *nextMeasure = vrv_cast<const Measure *>(next);
            totalTime = nextMeasure->GetScoreTimeOnset().ToDouble();
        }
    }
    const int currentTick = MidiTick(totalTime * m_midiFile->getTPQ());

    smf::MidiEvent midiEvent;
    midiEvent.tick = currentTick;
    // calculate reference pitch class based on @tune.pname
    int referencePitchClass = 0;
    if (scoreDef->HasTunePname()) {
        referencePitchClass = Note::PnameToPclass(scoreDef->GetTunePname());
    }
    // set and remember custom tuning if available
    if (scoreDef->HasCustomTuning()) {
        m_customTuning = scoreDef->GetCustomTuning();
        const int program = m_instrDef && m_instrDef->HasMidiInstrnum() ? m_instrDef->GetMidiInstrnum() : 0;
        const Tunings::Tuning &tuneCustom = m_customTuning->GetTuning();
        std::vector<std::pair<int, double>> mapping;
        // sysex messages should not have the high bit (0x80) set, which means that the full 128 MIDI notes
        // cannot be retuned in the same sysex message. For now, we skip MIDI key 0.
        for (int i = 1; i < 128; i++) {
            mapping.push_back(std::make_pair(i, tuneCustom.frequencyForMidiNote(i)));
        }
        midiEvent.makeMts2_KeyTuningsByFrequency(mapping, program);
        m_midiFile->addEvent(m_midiTrack, midiEvent);
    }
    // set temperament event if corresponding attribute present
    else if (scoreDef->HasTuneTemper()) {
        switch (scoreDef->GetTuneTemper()) {
            case TEMPERAMENT_equal: midiEvent.makeTemperamentEqual(referencePitchClass); break;
            case TEMPERAMENT_just: midiEvent.makeTemperamentBad(100.0, referencePitchClass); break;
            case TEMPERAMENT_mean: midiEvent.makeTemperamentMeantone(referencePitchClass); break;
            case TEMPERAMENT_pythagorean: midiEvent.makeTemperamentPythagorean(referencePitchClass); break;
            default: break;
        }
        m_midiFile->addEvent(m_midiTrack, midiEvent);
    }
    // set tuning
    if (scoreDef->HasTuneHz()) {
        const double tuneHz = scoreDef->GetTuneHz();
        // Add tuning for all keys from 0 to 127
        std::vector<std::pair<int, double>> tuneFrequencies;
        for (int i = 0; i < 127; ++i) {
            double freq = pow(2.0, (i - 69.0) / 12.0) * tuneHz;
            tuneFrequencies.push_back(std::make_pair(i, freq));
        }
        midiEvent.makeMts2_KeyTuningsByFrequency(tuneFrequencies);
        m_midiFile->addEvent(m_midiTrack, midiEvent);
    }
    // set MIDI key signature
    if (scoreDef->HasKeySigInfo()) {
        const KeySig *keySig = vrv_cast<const KeySig *>(scoreDef->GetKeySig());
        if (keySig && keySig->HasSig()) {
            // m_midiFile->addKeySignature(
            //     m_midiTrack, currentTick, keySig->GetFifthsInt(), (keySig->GetMode() == MODE_minor));
        }
    }
    // set MIDI time signature
    if (scoreDef->HasMeterSigInfo()) {
        const MeterSig *meterSig = vrv_cast<const MeterSig *>(scoreDef->GetMeterSig());
        if (meterSig && meterSig->HasCount() && meterSig->HasUnit()) {
            m_midiFile->addTimeSignature(m_midiTrack, currentTick, meterSig->GetTotalCount(), meterSig->GetUnit());
        }
        else if (meterSig && meterSig->HasUnit()) {
            m_midiFile->addTimeSignature(
                m_midiTrack, currentTick, meterSig->GetTotalCount(), meterSig->GetSymImplicitUnit());
        }
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateMIDIFunctor::VisitStaff(const Staff *staff)
{
    if (staff->IsOssia()) return FUNCTOR_SIBLINGS;

    m_expandedNotes.clear();

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateMIDIFunctor::VisitStaffDef(const StaffDef *staffDef)
{
    if (staffDef->GetN() == m_staffN) {
        // Update the semitone transposition
        if (staffDef->HasTransSemi()) m_transSemi = staffDef->GetTransSemi();
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateMIDIFunctor::VisitSyl(const Syl *syl)
{
    if (syl->IsEmpty()) return FUNCTOR_CONTINUE;

    const Note *note = NULL;
    if (syl->GetFirstAncestor(CHORD)) {
        const Chord *parentChord = vrv_cast<const Chord *>(syl->GetFirstAncestor(CHORD));
        note = vrv_cast<const Note *>(parentChord->GetFirst(NOTE));
    }
    else {
        note = vrv_cast<const Note *>(syl->GetFirstAncestor(NOTE));
    }
    if (!note) return FUNCTOR_CONTINUE;

    const double startTime = m_totalTime + note->GetScoreTimeOnset().ToDouble();
    const std::string sylText = UTF32to8(syl->GetText());

    m_midiFile->addLyric(m_midiTrack, MidiTick(startTime * m_midiFile->getTPQ()), sylText);

    return FUNCTOR_SIBLINGS;
}

FunctorCode GenerateMIDIFunctor::VisitVerse(const Verse *verse)
{
    const LayerElement *parent = vrv_cast<const Note *>(verse->GetFirstAncestor(NOTE));
    if (!parent) parent = vrv_cast<const Chord *>(verse->GetFirstAncestor(CHORD));
    assert(parent);

    const Verse *previousVerse = vrv_cast<const Verse *>(parent->GetPrevious(verse, VERSE));

    if (previousVerse) return FUNCTOR_SIBLINGS;

    return FUNCTOR_CONTINUE;
}

void GenerateMIDIFunctor::DeferMIDINote(const Note *refNote, double shift, bool includeChordSiblings)
{
    // Recursive call for chords
    const Chord *chord = refNote->IsChordTone();
    if (chord && includeChordSiblings) {
        const ListOfConstObjects &notes = chord->GetList();

        for (const Object *obj : notes) {
            const Note *note = vrv_cast<const Note *>(obj);
            assert(note);
            this->DeferMIDINote(note, shift, false);
        }
        return;
    }

    // Register the shift
    if (shift < refNote->GetScoreTimeDuration().ToDouble() + refNote->GetScoreTimeTiedDuration().ToDouble()) {
        m_deferredNotes[refNote] = shift;
    }
}

int GenerateMIDIFunctor::GetMIDIPitch(const Note *note)
{
    // The MIDI key of unpitched notes is neither transposed nor tuned
    if (note->HasPnum() && note->HasLoc() && !note->HasPname()) return note->GetPnum();
    int octaveShift = 0;
    for (const OctaveInfo &octave : m_octaves) {
        if (octave.IsOver(note, m_staffN, m_layerN)) octaveShift += octave.octaveShift;
    }
    if (m_customTuning && m_customTuning->IsValid()) {
        return m_customTuning->GetMIDIPitch(note, m_transSemi, octaveShift);
    }
    return note->GetMIDIPitch(m_transSemi, octaveShift);
}

//----------------------------------------------------------------------------
// GenerateTimemapFunctor
//----------------------------------------------------------------------------

GenerateTimemapFunctor::GenerateTimemapFunctor(Timemap *timemap) : ConstFunctor()
{
    m_currentScoreTime = 0;
    m_currentRealTimeMilliseconds = 0.0;
    m_currentTempo = MIDI_TEMPO;
    m_noCue = false;
    m_timemap = timemap;
    m_currentMeasure = NULL;
}

FunctorCode GenerateTimemapFunctor::VisitLayerElement(const LayerElement *layerElement)
{
    if (layerElement->IsScoreDefElement()) return FUNCTOR_SIBLINGS;

    // Only resolve simple sameas links to avoid infinite recursion
    const LayerElement *sameas = dynamic_cast<const LayerElement *>(layerElement->GetSameasLink());
    if (sameas && !sameas->HasSameasLink()) {
        sameas->Process(*this);
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateTimemapFunctor::VisitMeasure(const Measure *measure)
{
    m_currentScoreTime = measure->GetScoreTimeOnset();
    m_currentRealTimeMilliseconds = measure->GetRealTimeOnsetMilliseconds();
    m_currentTempo = measure->GetCurrentTempo();
    m_currentMeasure = measure;

    this->AddTimemapEntry(measure);

    // Each change of tempo in the bar has its own place in the timemap, where no note may start (MuseNote RC189); a
    // mark that gives the tempo already playing changes nothing
    double before = 0.0;
    for (const auto &[offset, tempo] : measure->GetTempos()) {
        const bool same = (tempo == before);
        before = tempo;
        if ((offset == 0) || same) continue;
        TimemapEntry &entry = m_timemap->GetEntry(m_currentScoreTime + offset);
        entry.tstamp = round(m_currentRealTimeMilliseconds + measure->GetRealTimeSecondsAt(offset) * 1000.0);
        entry.tempo = tempo;
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode GenerateTimemapFunctor::VisitMRest(const MRest *mRest)
{
    this->AddTimemapEntry(mRest);

    return FUNCTOR_SIBLINGS;
}

FunctorCode GenerateTimemapFunctor::VisitMultiRest(const MultiRest *multiRest)
{
    this->AddTimemapEntry(multiRest);

    return FUNCTOR_SIBLINGS;
}

FunctorCode GenerateTimemapFunctor::VisitNote(const Note *note)
{
    // Skip cue notes when midiNoCue is activated
    if (m_noCue && note->IsCueNote()) {
        return FUNCTOR_SIBLINGS;
    }

    note = dynamic_cast<const Note *>(note->ThisOrSameasLink());
    assert(note);

    this->AddTimemapEntry(note);

    return FUNCTOR_SIBLINGS;
}

FunctorCode GenerateTimemapFunctor::VisitRest(const Rest *rest)
{
    this->AddTimemapEntry(rest);

    return FUNCTOR_SIBLINGS;
}

FunctorCode GenerateTimemapFunctor::VisitStaff(const Staff *staff)
{
    if (staff->IsOssia()) return FUNCTOR_SIBLINGS;

    return FUNCTOR_CONTINUE;
}

void GenerateTimemapFunctor::AddTimemapEntry(const Object *object)
{
    assert(object);

    if (object->Is({ NOTE, REST })) {
        const DurationInterface *interface = object->GetDurationInterface();
        assert(interface);

        Fraction scoreTimeStart = m_currentScoreTime + interface->GetScoreTimeOnset();
        double realTimeStart = round(m_currentRealTimeMilliseconds + interface->GetRealTimeOnsetMilliseconds());

        Fraction scoreTimeEnd = m_currentScoreTime + interface->GetScoreTimeOffset();
        double realTimeEnd = round(m_currentRealTimeMilliseconds + interface->GetRealTimeOffsetMilliseconds());

        bool isRest = (object->Is(REST));

        /*********** start values ***********/

        TimemapEntry &startEntry = m_timemap->GetEntry(scoreTimeStart);

        // Should check if value for realTimeStart already exists and if so, then
        // ensure that it is equal to scoreTimeStart:
        startEntry.tstamp = realTimeStart;

        // Store the element ID in list to turn on at given time - note or rest
        if (!isRest) startEntry.notesOn.push_back(object->GetID());
        if (isRest) startEntry.restsOn.push_back(object->GetID());

        // Also add the tempo, the one at its onset in its bar (MuseNote RC189: the bar's last one)
        startEntry.tempo
            = m_currentMeasure ? m_currentMeasure->GetTempoAt(interface->GetScoreTimeOnset()) : m_currentTempo;

        /*********** end values ***********/

        TimemapEntry &endEntry = m_timemap->GetEntry(scoreTimeEnd);

        // Should check if value for realTimeEnd already exists and if so, then
        // ensure that it is equal to scoreTimeEnd:
        endEntry.tstamp = realTimeEnd;

        // Store the element ID in list to turn off at given time - notes or rest
        if (!isRest) endEntry.notesOff.push_back(object->GetID());
        if (isRest) endEntry.restsOff.push_back(object->GetID());
    }
    else if (object->Is(MEASURE)) {
        const Measure *measure = vrv_cast<const Measure *>(object);
        assert(measure);

        // Deal with repeated music later, for now get the last times.
        Fraction scoreTimeStart = m_currentScoreTime;
        double realTimeStart = round(m_currentRealTimeMilliseconds);

        TimemapEntry &startEntry = m_timemap->GetEntry(scoreTimeStart);

        // Should check if value for realTimeStart already exists and if so, then
        // ensure that it is equal to scoreTimeStart:
        startEntry.tstamp = realTimeStart;

        // Add the measureOn
        startEntry.measureOn = measure->GetID();
    }
    else if (object->Is({ MREST, MULTIREST })) {
        // Get the ancestor measure
        const Measure *measure = vrv_cast<const Measure *>(object->GetFirstAncestor(MEASURE));
        assert(measure);

        Fraction scoreTimeStart = m_currentScoreTime;
        double realTimeStart = round(m_currentRealTimeMilliseconds);
        Fraction scoreTimeEnd = measure->GetScoreTimeOffset();
        double realTimeEnd = round(measure->GetRealTimeOffsetMilliseconds());

        /*********** start values ***********/

        TimemapEntry &startEntry = m_timemap->GetEntry(scoreTimeStart);

        // Should check if a value for realTimeStart already exists and if so, then
        // ensure that it is equal to scoreTimeStart:
        startEntry.tstamp = realTimeStart;

        // Store the element ID in list to turn on at given time
        startEntry.restsOn.push_back(object->GetID());

        /*********** end values ***********/

        TimemapEntry &endEntry = m_timemap->GetEntry(scoreTimeEnd);

        endEntry.tstamp = realTimeEnd;

        // Store the element ID in list to turn off at given time
        endEntry.restsOff.push_back(object->GetID());
    }
}

//----------------------------------------------------------------------------
// GenerateFeaturesFunctor
//----------------------------------------------------------------------------

GenerateFeaturesFunctor::GenerateFeaturesFunctor(FeatureExtractor *extractor) : ConstFunctor()
{
    m_extractor = extractor;
}

FunctorCode GenerateFeaturesFunctor::VisitObject(const Object *object)
{
    m_extractor->Extract(object);

    return FUNCTOR_CONTINUE;
}

} // namespace vrv
