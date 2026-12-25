/////////////////////////////////////////////////////////////////////////////
// Name:        iomusxml.h
// Author:      Laurent Pugin and Klaus Rettinghaus
// Created:     22/09/2015
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#ifndef __VRV_IOMUSXML_H__
#define __VRV_IOMUSXML_H__

#include <map>
#include <optional>
#include <queue>
#include <set>
#include <string>
#include <vector>

//----------------------------------------------------------------------------

#include "attalternates.h"
#include "attdef.h"
#include "expansionmap.h"
#include "fraction.h"
#include "iobase.h"
#include "metersig.h"
#include "vrvdef.h"

//----------------------------------------------------------------------------

#include "pugixml.hpp"

namespace vrv {

class Arpeg;
class BeamSpan;
class BracketSpan;
class Clef;
class ControlElement;
class Dir;
class Dynam;
class F;
class Fermata;
class Fb;
class Gliss;
class Hairpin;
class Harm;
class InstrDef;
class KeySig;
class Label;
class LabelAbbr;
class Layer;
class LayerElement;
class Measure;
class MeterSigGrp;
class Octave;
class Pedal;
class Rest;
class ScoreDef;
class Section;
class Slur;
class StaffGrp;
class Tempo;
class Tie;
class Trill;

//----------------------------------------------------------------------------
// namespace for local MusicXML classes
//----------------------------------------------------------------------------

#ifndef NO_MUSICXML_SUPPORT

namespace musicxml {

    // A slur's start or stop, by the bar it was read in (a bar's number may repeat in a part: MuseNote RC54)
    struct OpenSlur {
        OpenSlur(const Measure *measure, short int number, curvature_CURVEDIR curvedir)
        {
            m_measure = measure;
            m_number = number;
            m_curvedir = curvedir;
        }

        const Measure *m_measure;
        short int m_number;
        curvature_CURVEDIR m_curvedir;
    };

    struct CloseSlur {
        CloseSlur(const Measure *measure, short int number, curvature_CURVEDIR curvedir)
        {
            m_measure = measure;
            m_number = number;
            m_curvedir = curvedir;
        }

        const Measure *m_measure;
        short int m_number;
        curvature_CURVEDIR m_curvedir;
    };

    struct OpenSpanner {
        OpenSpanner(const int &dirN, const int &lastMeasureCount)
        {
            m_dirN = dirN;
            m_lastMeasureCount = lastMeasureCount;
        }

        int m_dirN;
        int m_lastMeasureCount;
    };

    struct OpenArpeggio {
        OpenArpeggio(const int &arpegN, const Fraction &timeStamp)
        {
            m_arpegN = arpegN;
            m_timeStamp = timeStamp;
        }

        int m_arpegN;
        Fraction m_timeStamp;
    };

    // What an order of play is worked out from is every reader's (expansionmap.h): there is one rule for it.
    using EndingInfo = play::EndingInfo;
    using RepeatInfo = play::RepeatInfo;
    using JumpInfo = play::JumpInfo;
    using FineInfo = play::FineInfo;
    using SectionInfo = play::SectionInfo;

    // A clef change, by the bar it was read in (MuseNote RC54)
    struct ClefChange {
        ClefChange(const Measure *measure, Staff *staff, Layer *layer, Clef *clef, const int &scoreOnset, int count,
            int ppq, bool afterBarline)
        {
            m_measure = measure;
            m_staff = staff;
            m_layer = layer;
            m_countedLayer = layer;
            m_clef = clef;
            m_scoreOnset = scoreOnset;
            m_count = count;
            m_ppq = ppq;
            m_afterBarline = afterBarline;
        }

        const Measure *m_measure;
        Staff *m_staff;
        Layer *m_layer;
        Layer *m_countedLayer; // the one it was held to be of, by which a gap's ids are counted (MuseNote RC473)
        Clef *m_clef;
        int m_scoreOnset; // the score position of clef change
        int m_count; // the same by the file's count (MuseNote RC532)
        int m_ppq; // the divisions of a quarter it is counted in (MuseNote RC504)
        bool m_afterBarline = false; // musicXML attribute
    };

    // A key or meter change after the first bar, as a part writes it for one of its staves (MuseNote RC127)
    struct StaffChange {
        pugi::xml_node m_key;
        pugi::xml_node m_time;
        pugi::xml_node m_transpose; // (MuseNote RC263)
    };

    // The first part's change of a bar, written score-wide as it is read: the objects, the nodes they were read from,
    // and the part's staves (MuseNote RC127)
    struct ScoreWideChange {
        ScoreDef *m_scoreDef = NULL;
        KeySig *m_keySig = NULL;
        pugi::xml_node m_key;
        Object *m_meter = NULL; // a meterSig or a meterSigGrp
        pugi::xml_node m_time;
    };

    struct OpenDashes {
        OpenDashes(const int dirN, int staffNum, const int measureCount)
        {
            m_dirN = dirN;
            m_staffNum = staffNum;
            m_measureCount = measureCount;
        }

        int m_dirN; // direction number
        int m_staffNum;
        int m_measureCount; // measure number of dashes start
    };

    struct OpenTie {
        OpenTie(Tie *tie, Note *note, int layerNum, int position, const Measure *measure, int end)
        {
            m_tie = tie;
            m_note = note;
            m_layerNum = layerNum;
            m_position = position;
            m_measure = measure;
            m_end = end;
        }

        Tie *m_tie = NULL;
        Note *m_note = NULL;
        int m_layerNum = 0;
        // its note's place among the notes and rests of its voice; its measure, and where it ends in it
        int m_position = 0;
        const Measure *m_measure = NULL;
        int m_end = 0;
        // the place of the next note or rest of its voice (none yet: -1), and whether its voice went on past it
        int m_nextPosition = -1;
        bool m_passed = false;
        // its voice had nothing more in its measure: it waits for the next measure's; and whether its note ended at
        // the bar line (another voice may then end it at the next measure's start)
        bool m_carried = false;
        bool m_atBarLine = false;
        // the note of its pitch that begins in its voice where it ends: what the tie ends on when its file writes no stop
        // (MuseNote RC299)
        const Note *m_next = NULL;
    };

    struct CloseTie {
        CloseTie(Note *note, int layerNum, int position, int onset)
        {
            m_note = note;
            m_layerNum = layerNum;
            m_position = position;
            m_onset = onset;
        }

        Note *m_note = NULL;
        int m_layerNum = 0;
        // its note's place among the notes and rests of its voice, and where it begins in its measure
        int m_position = 0;
        int m_onset = 0;
    };

    /**
     * A gap the import wrote as spaces that do not play its time: its length is no sum of written values (a third of
     * a quarter, say), or it went into an open tuplet, which plays its spaces at the tuplet's ratio. m_scale is the
     * open tuplets' num / numbase: what is written there for a time. MusicXmlInput::WriteExactTime writes the gap
     * again, exactly, after the import.
     */
    struct InexactGap {
        std::vector<LayerElement *> m_spaces;
        Fraction m_ticks;
        int m_ppq;
        Fraction m_scale;
    };

    /**
     * Where a layer ends in its measure (MuseNote RC532): by the file's count, and where the cursor stood after its
     * last element, in ticks both; and how much time it holds, as that is written (its next element begins there). In
     * its own bar's divisions.
     */
    struct LayerEnd {
        int m_count = 0;
        int m_time = 0;
        Fraction m_held;
        int m_ppq = 0;
    };

    /**
     * A note, chord or rest timed by a ratio no <tuplet> bracket shows: its <time-modification> (actual notes in the
     * time of normal notes).
     */
    struct UnbracketedRatio {
        LayerElement *m_element;
        int m_num;
        int m_numbase;
    };

    struct Accidental {
        Accidental()
        {
            m_accid = ACCIDENTAL_WRITTEN_NONE;
            m_glyphName = "";
            m_glyphAuth = "";
        }

        Accidental(data_ACCIDENTAL_WRITTEN accid, std::string glyphName, std::string glyphAuth)
        {
            m_accid = accid;
            m_glyphName = glyphName;
            m_glyphAuth = glyphAuth;
        }

        data_ACCIDENTAL_WRITTEN m_accid;
        std::string m_glyphName;
        std::string m_glyphAuth;
    };

    /**
     * A segno or coda that a jump returns to, read in a bar: its label, and its place in the bar in divisions from the
     * bar's start (MusicXmlInput::PlaceOf). Where a part of the order of play starts (MuseNote RC281)
     */
    struct JumpTarget {
        std::string m_label;
        int m_place = 0;
    };

    /**
     * Where something stands in its part: its bar, the voice of the bar it was read in (a <backup> begins another), its
     * place in what was read, and its time in the bar. A file writes the voices of a bar one after the other, so what
     * stands together on the page may stand far apart in the file (MuseNote RC582)
     */
    struct PlaceInPart {
        /** Whether its time comes before that of [other], as far as the file's divisions tell */
        bool IsBefore(const PlaceInPart &other) const
        {
            return (m_bar != other.m_bar) ? (m_bar < other.m_bar) : (m_time + 1 <= other.m_time);
        }
        /** Whether it stands after the sign at [sign]: as the file has them within a voice, else by their time */
        bool IsAfter(const PlaceInPart &sign) const
        {
            const bool isOneVoice = (m_bar == sign.m_bar) && (m_voice == sign.m_voice);
            return isOneVoice ? (m_order > sign.m_order) : !this->IsBefore(sign);
        }

        int m_bar = 0;
        int m_voice = 0;
        int m_order = 0;
        Fraction m_time;
    };

    /** A note or a rest of the part being read, for the octave lines over it (MuseNote RC582) */
    struct NoteInPart {
        Note *m_note = NULL; // none for a rest, and for a note with no octave
        std::string m_id;
        int m_staffN = 0; // the staff it is drawn on
        int m_layerStaffN = 0; // the staff of its voice
        const Measure *m_measure = NULL;
        PlaceInPart m_place;
    };

    /** An <octave-shift> of the part being read: the start of a line, or a stop, which has none (MuseNote RC582) */
    struct OctaveShift {
        Octave *m_octave = NULL;
        std::string m_number;
        int m_staffN = 0;
        int m_octaves = 0; // how many its notes are written below where they sound
        PlaceInPart m_place;
        const OctaveShift *m_next = NULL; // the next one that the file has for its staff and number
        const OctaveShift *m_stop = NULL; // the line's, once it is found
    };
} // namespace musicxml

#endif // NO_MUSICXML_SUPPORT

//----------------------------------------------------------------------------
// MusicXmlInput
//----------------------------------------------------------------------------

class MusicXmlInput : public Input {
public:
    // constructors and destructors
    MusicXmlInput(Doc *doc);
    virtual ~MusicXmlInput();

private:
    /*
     * Objects that were not successfully added and should be destroyed at the end of the import
     */
    ListOfObjects m_garbage;

#ifndef NO_MUSICXML_SUPPORT
public:
    bool Import(const std::string &musicxml) override;

    /*
     * @name Public methods for converting MusicXML values to MEI attributes.
     */
    ///@{
    static data_ACCIDENTAL_WRITTEN ConvertAccidentalToAccid(const std::string &value);
    ///@}

private:
    /*
     * Top level method called from ImportFile or Import
     */
    bool ReadMusicXml(pugi::xml_node root);

    /*
     * Method to fill MEI header with title
     */
    void ReadMusicXmlTitle(pugi::xml_node title);

    /*
     * @name Top level methods for reading MusicXML part and measure elements.
     */
    ///@{
    bool ReadMusicXmlPart(pugi::xml_node node, Section *section, short int nbStaves, const short int staffOffset);
    bool ReadMusicXmlMeasure(pugi::xml_node node, Section *section, Measure *measure, short int nbStaves,
        const short int staffOffset, int index);
    ///@}

    /*
     * Methods for reading the first MusicXML attributes element as MEI staffDef.
     * Returns the number of staves in the part.
     */
    short int ReadMusicXmlPartAttributesAsStaffDef(
        pugi::xml_node node, StaffGrp *staffGrp, const short int staffOffset);

    /*
     * @name Methods for reading the content of a MusicXML measure.
     */
    ///@{
    void ReadMusicXmlAttributes(pugi::xml_node, Section *section, Measure *measure, const std::string &measureNum);
    void ReadMusicXmlBackup(pugi::xml_node, Measure *measure, const std::string &measureNum);
    void ReadMusicXmlBarLine(pugi::xml_node, Measure *measure, const std::string &measureNum);
    void ReadMusicXmlDirection(
        pugi::xml_node, Measure *measure, const std::string &measureNum, const short int staffOffset, Section *section);
    void ReadMusicXmlFigures(pugi::xml_node, Measure *measure, const std::string &measureNum);
    void ReadMusicXmlForward(pugi::xml_node, Measure *measure, const std::string &measureNum);
    void ReadMusicXmlHarmony(pugi::xml_node, Measure *measure, const std::string &measureNum, const short int nbStaves,
        const short int staffOffset);
    void ReadMusicXmlNote(
        pugi::xml_node, Measure *measure, const std::string &measureNum, const short int staffOffset, Section *section);
    void ReadMusicXmlPrint(pugi::xml_node, Section *section, Measure *measure);
    void ReadMusicXmlSound(pugi::xml_node, Measure *measure, Section *section);
    /**
     * The tempo in effect at bar [measureCount], @tstamp [tstamp]: the last of the tempos made at or before that place
     * (m_tempoPlaces), else MIDI's own (MuseNote plan V3_2_0_86, RC182).
     */
    double TempoAt(int measureCount, double tstamp) const;
    /**
     * The directions and sounds of the [bars] bars a multi-bar rest stands for, from [from] in the first, [bar], on:
     * read into [measure], the rest's (a start at its start, a jump at its end, as its barlines are its last bar's)
     */
    void ReadMultiRestMarks(pugi::xml_node from, pugi::xml_node bar, int bars, Measure *measure,
        const std::string &measureNum, const short int nbStaves, const short int staffOffset, Section *section);
    /**
     * What [sound] says of the jump or sign of [kind] that [mark] is, kept on the mark (MuseNote RC41): the label of
     * its coda or segno, or its own, where it is not the one the rule takes without one; the times it is taken, where
     * the file names them
     */
    void KeepWhatTheSoundSays(ControlElement *mark, const pugi::xml_node sound, const std::string &kind) const;
    /**
     * A mark for each jump, segno or coda [sound] gives that no mark carries ([carried] is the kind the direction's own
     * mark is): a direction of its kind with nothing to draw, at [tstamp] of [measure] (MuseNote RC41; a segno or coda,
     * MuseNote RC412)
     */
    void MarkJumpsOfSound(const pugi::xml_node sound, const Measure *measure, const std::string &carried, double tstamp);
    /**
     * The jump or sign the words of a direction with no <sound> for one are (MuseNote RC42): its kind (dacapo,
     * dalsegno, tocoda, fine, coda, segno) and the label of its segno or coda, when the whole text is one phrase of
     * the vocabulary MuseScore's importer reads; none otherwise
     */
    struct WordsJump {
        std::string kind; // dacapo, dalsegno, tocoda, fine, coda, segno
        std::string label; // of its segno or coda
        std::list<int> times; // the passes its words name ("2nd time to Coda"), none where they name none
        bool playRepeats = false; // "with repeat": the repeats are played again after the jump
    };
    static std::optional<WordsJump> JumpOfWords(const std::string &text);
    /**
     * What a jump or sign read from its words or its sign does to the order of play, as its <sound> would: a segno or
     * a coda at [place] in its bar (PlaceOf)
     */
    void PlayJumpOfWords(const std::string &kind, const std::string &label, int place, const std::list<int> &times = {},
        bool playRepeats = false);
    /**
     * The place of [node], a direction or a sound, in the bar being read: divisions from the bar's start, MusicXML's
     * current musical location (MusicXML 4.0, <offset>). A direction's offset moves what it shows, and what it plays
     * only where it says sound="yes"; a sound's own offset moves what it plays, over its direction's (MuseNote RC281)
     */
    int PlaceOf(const pugi::xml_node node) const;
    /**
     * The segnos and codas read in the bar [node] (m_jumpTargets) start parts of the order of play: each at the bar's
     * start, and one after all of the bar's music ([barTime], its longest voice's time) at the next bar's, which that
     * bar takes when it is read (m_targetsOfNextBar). The last bar keeps its own. (MuseNote RC281)
     */
    void StartPartsAtTargets(const pugi::xml_node node, int barTime);
    /**
     * The jump instructions read in the bar being read (m_jumpWordsOfBar), the bar's time ([barTime], its longest
     * voice's) and the start of its last note or rest that takes time (m_lastOnsetOfBar), in quarter notes, kept for
     * the bar of the score that bar [index] of each part goes into (m_jumpWords, m_timesOfBars): where they stand is
     * known once every part is read (AlignJumpWordsAtBarEnd). (MuseNote RC426, W379)
     */
    void NoteJumpWordsOfBar(int index, int barTime);
    /**
     * The jump instructions (m_jumpWords) that stand after all of their bar's music, or after the start of its last
     * note or rest, with nothing starting between them and its barline, in any part, are drawn ending at their place,
     * by its barline, where the jump is played: right-aligned, unless the file aligns them (HalignOf: its halign, or
     * its justify) or their sound did (TextRendition). Once every part is read: a bar's music is all of its parts'.
     * (MuseNote RC426; W379: those written just before the barline, as Dolet for Sibelius writes them, were drawn from
     * there over the next bar)
     */
    void AlignJumpWordsAtBarEnd();
    /** Whether [sound] says a jump: a D.C., a D.S., a To Coda or a Fine, as ReadMusicXmlSound reads them (RC426) */
    static bool SoundSaysJump(const pugi::xml_node sound);
    /**
     * Whether a <sound> anywhere in the score of [node] gives a jump or sign of [kind] (a measure's own, or a
     * direction's): then the score gives that kind's playback, and its words and signs of the kind are its print
     */
    static bool SoundOfScoreGives(const pugi::xml_node node, const std::string &kind);
    /** Whether [measure] holds a To Coda: by a <sound>, or in its words */
    static bool MeasureHoldsToCoda(const pugi::xml_node measure);
    /** Whether [measure] holds a D.C. or D.S.: by a <sound>, or in its words (MuseNote RC80) */
    static bool MeasureHoldsJumpBack(const pugi::xml_node measure);
    /** Whether [measure] holds a [kind] sign (coda, segno) in a direction of its own, with no words (MuseNote W76) */
    static bool MeasureHoldsSign(const pugi::xml_node measure, const std::string &kind);
    /**
     * Whether a segno or coda of [kind], a sign or its words, in [measure] is the print of a jump the measure holds:
     * any in a measure that holds a D.C. or D.S. ("D.S. § al Coda ⊕"), and a coda in one that holds a To Coda
     * ("To Coda ⊕"). A D.S. never lands in its own bar, nor a To Coda in its own or in that of the jump back it
     * leaves (MuseNote RC80; its words too, RC282)
     */
    static bool IsPrintOfJump(const pugi::xml_node measure, const std::string &kind);
    /** The label of the words in [measure] that name a [kind] sign (coda, segno); empty where none do (MuseNote W76) */
    static std::string NameOfSign(const pugi::xml_node measure, const std::string &kind);
    /**
     * Whether the words [text] of [direction] are "al Coda" written apart from the D.C. or D.S. of their measure
     * ("D.S. § al Coda ⊕" given as several directions): that jump's tail, no To Coda of their own (MuseNote RC80)
     */
    static bool IsTailOfJump(const pugi::xml_node direction, const std::string &text);
    bool ReadMusicXmlBeamsAndTuplets(const pugi::xml_node &node, Layer *layer, bool isChord);
    /**
     * Opens a tuplet level for [tupletStart] with its own ratio (MEI's rule: the ratios of nested tuplets multiply):
     * the numbers the notation writes, else [timedBy]'s time-modification over the levels open around it.
     */
    void ReadMusicXmlTupletStart(const pugi::xml_node &tupletStart, Layer *layer, const pugi::xml_node &timedBy);
    /**
     * Every tuplet that starts on [node] is a level: those around the innermost open here, outer first (the one that
     * stops later; an outer one with no numbers is timed by the first note it holds directly). Returns the innermost
     * start, which the caller opens as one tuplet always was.
     */
    pugi::xml_node OpenOuterTupletLevels(
        const pugi::xml_node &node, Layer *layer, bool isChord, const std::vector<pugi::xml_node> &measureNodes);
    /** The index on the layer's stack of the innermost open tuplet of [number], or -1 */
    int DepthOfTuplet(Layer *layer, const std::string &number) const;
    /** The product of the ratios (num / numbase) of the tuplets open in [layer] */
    Fraction OpenTupletRatio(Layer *layer) const;
    /**
     * A beam and a tuplet that start on one note nest by where each really ends in the note's voice: the beam on its
     * last note [beamEnd], the tuplet on its stop. The two have just been built, empty, in the order the import has
     * always built them (their ids); they swap when the other nesting is the right one.
     */
    void NestBeamAndTupletByTheirEnds(const pugi::xml_node &node, const pugi::xml_node &beamEnd,
        const pugi::xml_node &tupletStart, Layer *layer, const std::vector<pugi::xml_node> &measureNodes);
    /**
     * Closes the open tuplet of [number] (the innermost one when none has it), with what was opened inside it: a
     * tuplet ends on its stop and must not take in the notes after it.
     */
    void CloseTuplet(Layer *layer, const std::string &measureNum, const std::string &number);
    void ReadMusicXmlBeamStart(const pugi::xml_node &node, const pugi::xml_node &beamStart, Layer *layer);
    void ReadMusicXMLMeterSig(const pugi::xml_node &node, Object *parent);
    void ReadMusicXmlTies(const pugi::xml_node &node, Layer *layer, Note *note, const Measure *measure,
        const std::string &measureNum, int position, int onset, int duration);
    ///@}

    /**
     * Process all clef change queue and add clefs to corresponding places in the score
     */
    void ProcessClefChangeQueue(Section *section);

    /**
     * Add clef changes to all layers of a given measure, staff, and time stamp
     */
    void AddClefs(Measure *measure, const musicxml::ClefChange &clefChange);

    /**
     * Add clef as layer element to specified layer and #sameas clefs to previous layers, if needed
     */
    void InsertClefToLayer(Staff *staff, Layer *layer, Clef *clef, int scoreOnSet);

    /*
     * @name Helper function to insert clef into correct position in layer/other parent based on the insertAfter
     * variable.
     */
    ///@{
    void InsertClefIntoObject(Object *layerElement, Clef *clef, Layer *layer, int scoreOnset, bool insertAfter);
    void InsertClefIntoObject(Object *parent, Clef *clef, Object *relevantChild, bool insertAfter);
    ///@}

    /*
     * Add a Measure to the section.
     * If the measure already exists it will move all its content.
     * The measure can contain only staves. Other elements must be stacked on m_floatingElements.
     */
    void AddMeasure(Section *section, Measure *measure, int i);
    /** The bar of the score that the bar [read] went into: none where it was dropped, or is not a bar read */
    Measure *ContentMeasureOf(const Measure *read) const;
    /**
     * Where [beat] of [bar] falls, for a time stamp past the bar's end (an offset that reaches past it): the
     * following bar and beat its time is in; past the last bar, the last bar's right barline. Before the bar's start
     * (MEI's 0), the earlier bar it is in; before the first bar, its left barline (MuseNote RC55)
     */
    std::pair<Measure *, double> WhereItsTimeFalls(Section *section, Measure *bar, double beat) const;
    /** [element] of [bar], placed where its time falls (RC55): the bar it goes into */
    Measure *PlaceByItsTime(Section *section, Measure *bar, ControlElement *element) const;
    /**
     * The vertical groups (@vgrp) of [section]'s marks, each in its bar, kept apart where they would draw two marks on
     * one spot: the engine aligns a group's members at one height (MuseNote RC376). A pedal's group is its own pedal's;
     * of two words, or two dynamics or wedges, of one group that meet on a staff, the earlier is left out
     */
    void KeepGroupsApart(Section *section);

    /*
     * Add a Layer element to the layer or to the LayerElement at the top of m_elementStack.
     */
    /** Have the time [layer] shows nothing for end at [place] (at the bar's end, where that is later), for a clef
     * there; one that is another layer's ([isItsOwn] false) parts only a gap written with several spaces */
    void EndUnseenTimeAt(Layer *layer, int place, bool isItsOwn);
    void AddLayerElement(
        Layer *layer, LayerElement *element, int duration = 0, const std::optional<Fraction> &length = std::nullopt);

    /*
     * Add an accidental to a note.
     */
    void AddAccidental(pugi::xml_node accidental, Note *note);

    /*
     * Returns the appropriate layer for a node looking at its MusicXML staff and voice elements.
     */
    Layer *SelectLayer(pugi::xml_node node, Measure *measure);

    /*
     * Returns the appropriate first layer of a staff.
     */
    Layer *SelectLayer(short int staffNb, Measure *measure);

    /*
     * Returns the layer with \@n=layerNb on the staff.
     * Creates the layer if not found.
     */
    Layer *SelectLayer(short int layerNb, Staff *staff);

    /*
     * @name Methods for converting the content of MusicXML attributes.
     */
    ///@{
    /** [owner] and [name] name a clef made where 6.2.0 made none, the sign "none" (MuseNote RC473's rule) */
    Clef *ConvertClef(const pugi::xml_node &clef, const Object *owner, const std::string &name);
    KeySig *ConvertKey(const pugi::xml_node &key);
    ///@}

    /*
     * Remove the last ClassId element on top of m_elementStack.
     * For example, when closing a beam, we need to remove it from the stack, but it is not
     * necessary the top one (for example we can have an opened chord there).
     */
    void RemoveLastFromStack(ClassId classId, Layer *layer);

    /**
     * Check if element of classId type is present on the specified layer
     */
    bool IsInStack(ClassId classId, Layer *layer);

    /*
     * @name Helper methods for checking presence of values of attributes or elements
     */
    ///@{
    bool HasAttributeWithValue(const pugi::xml_node node, const std::string &attribute, const std::string &value) const;
    bool IsElement(const pugi::xml_node node, const std::string &name) const;
    bool HasContentWithValue(const pugi::xml_node node, const std::string &value) const;
    ///@}

    /*
     * @name Helper methods to work with sections and expansions.
     */
    ///@{
    bool MeasureInExistingSection(const Measure *measure) const;
    void CreateExpansion(Section *section);
    /** Gives each staff its file leaves without a clef one, named after the staff's definition: it takes no id of the
     * sequence (MuseNote RC473's rule) */
    void GiveStavesTheirClefs();
    ///@}

    /*
     * @name Helper methods for retrieving attribute values or element content
     */
    ///@{
    std::string GetContent(const pugi::xml_node node) const;
    std::string GetContentOfChild(const pugi::xml_node node, const std::string &child) const;
    ///@}

    /*
     * @name Methods for opening and closing ties and slurs.
     * Opened ties and slurs are stacked together with musicxml::OpenTie
     * and musicxml::OpenSlur objects.
     * Slur starts and ends are matched based on its number.
     */
    ///@{
    void OpenTie(Note *note, Tie *tie, int layerNum, int position, const Measure *measure, int end);
    void CloseTie(Note *note, int layerNum, int position, int onset);
    /** A note or rest at the place [position] of the layer [layerNum]: the next of its voice for the ties before it */
    void PassTies(int layerNum, int position);
    /** Whether [tie] is ended by the note at the place [position] of the layer [layerNum], beginning at [onset] in
     * [measure] */
    static bool EndsAt(
        const musicxml::OpenTie &tie, int layerNum, int position, const Measure *measure, int onset);
    /** [note], of the layer [layerNum], beginning at [onset] in [measure]: what a tie of that layer that ends there may
     * end on (musicxml::OpenTie::m_next) */
    void OfferToTies(const Note *note, int layerNum, const Measure *measure, int onset);
    /** Ends [tie] on [note] */
    void EndTie(Tie *tie, const Note *note);
    /** Ends the open tie at [tie], for which the file writes no stop, on the note of its pitch that begins in its voice
     * where it ends; leaves it out where no note continues it */
    void EndOpenTie(std::vector<musicxml::OpenTie>::iterator tie, const std::string &measureNum);
    void OpenSlur(Measure *measure, short int number, Slur *slur, curvature_CURVEDIR dir);
    void CloseSlur(Measure *measure, short int number, LayerElement *element, curvature_CURVEDIR dir);
    /** Closes the beams and the beam spans that [node], read as [element] into [layer], is the last note of */
    void CloseBeams(const pugi::xml_node &node, Layer *layer, LayerElement *element);
    /**
     * Where the beam mark "begin" of [node] took an id before MuseNote RC321: ahead of its note, for the <beam> it made,
     * or after it, for a <beamSpan>; or none. An id is the seed's next for each object made, and users' saved marks and
     * takes name notes by them: what a begin makes now takes the id it took then, where it took it, one that makes
     * nothing now still takes its id, and a beam made where none was is named after its note
     */
    enum class BeamId { None, AheadOfNote, AfterNote };
    BeamId BeamIdTaken(const pugi::xml_node &node, bool hasTupletStart, Layer *layer);
    /** How many containers other than beams are open in [layer] */
    int ContainersAroundBeams(Layer *layer) const;
    void MatchTies(const Measure *measure);
    // ends the ties of the bar that go over other notes of their voice (MuseNote RC549, RC550)
    void MatchTiesOverNotes(const Measure *measure);
    ///@}

    /**
     * Writes the sign of every note whose page would not show its sound: the importer gives a note with no
     * <accidental> the sound its <alter> says, and the sign a reader of the page needs is the importer's to write.
     */
    void WriteSignsOfSound();

    /**
     * Writes exactly, after the import, the time it could not: a gap whose length is no sum of written values, and a
     * note, chord or rest timed by a ratio no bracket shows, each in a tuplet that shows neither bracket nor number.
     * Every object the import built keeps its place in the build order (its id); what this makes comes after them.
     */
    void WriteExactTime();

    /**
     * The ratio of [node]'s <time-modification>, the first in the time of the second (0 and 0 when it has none). The
     * notes of a two-note tremolo have 2 in the time of 1 of their own, "multiplied by the existing tuplet ratio"
     * (MusicXML 4.0, <tremolo>): [inTremolo] leaves it out, as MEI's <fTrem> times its notes by it itself.
     */
    std::pair<int, int> RatioOf(const pugi::xml_node &node, bool inTremolo) const;

    /** Keeps [element] for WriteExactTime when [node] is timed by a ratio no open tuplet bracket gives it */
    void KeepUnbracketedRatio(const pugi::xml_node &node, Layer *layer, LayerElement *element);

    /**
     * The written value and dots of [node]'s ticks when they are not the time its type and dots give (a "half" rest
     * holding three beats): a value with up to two dots, or false when they make none. Not for what a ratio times (a
     * tuplet's, or its own), a grace note, or a note of a fingered tremolo (written at the whole tremolo's value).
     */
    bool ValueOfItsTicks(const pugi::xml_node &node, Layer *layer, const std::string &typeStr, int dots, int ticks,
        data_DURATION &duration, int &valueDots);

    /**
     * Whether a rest written [typeStr] and [dots], [ticks] long, fills its whole bar with another time than it is
     * written for (a whole rest in a bar of 3/4): it is the bar's rest.
     */
    /** Whether [ticks] are its bar's time by the meter (MuseNote RC56) */
    bool TicksFillTheBar(int ticks) const;
    // the ticks of a bar of its meter; 0 where they cannot be told (MuseNote RC573)
    int TicksOfTheBar() const;
    // how many measures of the page [measure] is after the one of [count], which a line's end says (its @tstamp2): the
    // bars of a rest of several bars are one of them (each was counted: MuseNote RC573)
    int MeasuresSince(int count, Measure *measure) const;
    /** How long a note or rest of [ticks] is, in ticks: as its value says, where the file's divisions rounded that */
    Fraction LengthOf(const pugi::xml_node &node, Layer *layer, const std::string &typeStr, int dots, int ticks);
    /** Set the cursor to [place], and move it as a <backup> (less than nothing) or a <forward> says */
    ///@{
    void SetPlace(const Fraction &place);
    void MoveCursor(const Fraction &ticks);
    ///@}
    /** The place in the part of what is read now in [measure], and the part's octave lines, once it is read */
    ///@{
    musicxml::PlaceInPart PlaceInPart(Measure *measure) const;
    void PlaceOctaveLines();
    ///@}
    /** A rest that says no value: the value its [ticks] make where it stands (MuseNote RC56) */
    void WriteItsTicks(Rest *rest, Layer *layer, int ticks);
    bool FillsItsBarOtherwise(const pugi::xml_node &node, Layer *layer, const std::string &typeStr, int dots, int ticks);

    /*
     * @name Helper methods for rendering text elements
     */
    ///@{
    std::string GetWordsOrDynamicsText(const pugi::xml_node node) const;
    void TextRendition(const pugi::xpath_node_set words, ControlElement *element) const;
    /**
     * The horizontal alignment MusicXML gives the text of [node] (words, rehearsal, credit-words): its halign, or where
     * it has none its justify ("For elements where the justify attribute is present but the halign attribute is not,
     * the halign attribute has the same value as the justify attribute"); empty where it has neither (MuseNote RC439)
     */
    static std::string HalignOf(const pugi::xml_node node);
    std::string StyleLabel(pugi::xml_node display);
    void PrintMetronome(pugi::xml_node metronome, Tempo *tempo);
    ///@}

    /*
     * @name Helper methods for filling in space elements
     */
    ///@{
    void FillSpace(Layer *layer, const Fraction &place, int count, bool withClefs = false);
    ///@}

    /*
     * @name Helper method for generating additional IDs
     */
    ///@{
    void GenerateID(pugi::xml_node node);
    ///@}

    /*
     * @name Helper method for meterSigGrp. Separates beat/beat-type into MeterSig and adds them to the MeterSigGrp.
     * Returns total meterCount and meterUnit for the group
     */
    ///@{
    std::pair<std::vector<int>, int> GetMeterSigGrpValues(const pugi::xml_node &node, MeterSigGrp *parent);
    ///@}

    /*
     * @name Helper method for multirests. Returns number of measure hidden by MRest before
     * measure with certain index
     */
    ///@{
    int GetMrestMeasuresCountBeforeIndex(int index) const;
    ///@}

    /*
     * @name Helper method for multirests. Checks whether measure should be hidden as part of MRest
     */
    ///@{
    bool IsMultirestMeasure(int index) const;
    ///@}

    /*
     * @name Helper method for styling fermatas
     */
    ///@{
    void SetFermataExternalSymbols(Fermata *fermata, const std::string &shape);
    void ShapeFermata(Fermata *fermata, pugi::xml_node node);
    ///@}

    /*
     * @name Helper method for getting glyph numbers for ornaments based on approach/depart attributes
     */
    ///@{
    std::string GetOrnamentGlyphNumber(int attributes) const;
    ///@}

    /*
     * @name Helper method for setting \@staff attribute for chords
     */
    ///@{
    void SetChordStaff(Layer *layer);
    ///@}

    /*
     * @name Update the carried-over accidentals for each pitch class based on key signature
     */
    ///@{
    void ResetAccidentals(const KeySig *keySig = NULL);
    ///@}

    /**
     * @name Find or create a ScoreDef before the given measure: before the bar of the score that it is read for, where
     * a part read before made that (BarReadFor), or last (MuseNote RC614)
     */
    ///@{
    ScoreDef *GetOrCreateLastScoreDef(Section *section, Measure *measure);
    Object *BarReadFor(Section *section, Measure *measure) const;
    ///@}

    /**
     * @name A key or meter change after the first bar, by the staves it is for: recorded as each part is read, and
     * written once every part is (MuseNote RC127)
     */
    ///@{
    void RecordStaffChanges(pugi::xml_node node, const Measure *measure, int index, bool firstOfBar);
    void ResolveStaffChanges(Section *section, int staffCount);
    ///@}

    /*
     * @name Helper for detecting the slur curve direction
     */
    static curvature_CURVEDIR CombineCurvedir(curvature_CURVEDIR startDir, curvature_CURVEDIR stopDir);

    /*
     * @name Methods for converting MusicXML values to MEI attributes.
     */
    ///@{
    static data_ACCIDENTAL_GESTURAL ConvertAlterToAccid(const float value);
    static data_ARTICULATION ConvertArticulations(const std::string &value);
    static data_BARRENDITION ConvertStyleToRend(const std::string &value, const bool repeat);
    static data_BOOLEAN ConvertWordToBool(const std::string &value);
    static data_DURATION ConvertTypeToDur(const std::string &value);
    static data_HEADSHAPE ConvertNotehead(const std::string &value);
    static data_LINESTARTENDSYMBOL ConvertLineEndSymbol(const std::string &value);
    static data_MIDIVALUE ConvertDynamicsToMidiVal(const float dynamics);
    static data_PITCHNAME ConvertStepToPitchName(const std::string &value);
    static data_TEXTRENDITION ConvertEnclosure(const std::string &value);
    static beamRend_FORM ConvertBeamFanToForm(const std::string &value);
    static curvature_CURVEDIR InferCurvedir(const pugi::xml_node slurOrTie);
    static fermataVis_SHAPE ConvertFermataShape(const std::string &value);
    static pedalLog_DIR ConvertPedalTypeToDir(const std::string &value);
    static repeatMarkLog_FUNC ConvertJumpType(const std::string &value);
    static sylLog_CON ConvertElisionToCon(const pugi::xml_node elision);
    static tupletVis_NUMFORMAT ConvertTupletNumberValue(const std::string &value);
    static std::u32string ConvertTypeToVerovioText(const std::string &value);
    static std::string ConvertAlterToSymbol(const std::string &value, bool plusMinus = false);
    static std::string ConvertKindToSymbol(const std::string &value);
    static std::string ConvertKindToText(const std::string &value);
    static std::string ConvertDegreeToText(const pugi::xml_node harmony);
    static std::string ConvertFigureGlyph(const std::string &value);
    ///@}

    /*
     * @name Methods for converting between MusicXML <pitch> and MIDI note numbers.
     */
    ///@{
    static int PitchToMidi(const std::string &step, int alter, int octave);
    static void MidiToPitch(int midi, std::string &step, int &alter, int &octave);
    ///@}

public:
    //
private:
    /* measure repeats */
    bool m_mRpt = false;
    /* measure repeats */
    bool m_slash = false;
    /* Whether a beam mark is its note's own Sibelius setting in this file (Dolet for Sibelius before 4) */
    bool m_isBeamMarkSetting = false;
    /* Whether a direction's <offset> is a time in this file, also where it does not say that it sounds (MuseScore) */
    bool m_isOffsetTime = false;
    /* Whether <cue/> is a small chord's in this file, one that plays too (MuseScore before 3.5) */
    bool m_isCueSmall = false;
    /* The chord being read: whether <cue/> is its first note's, all its notes are cue notes, all are drawn small */
    bool m_isChordMarkedCue = false;
    bool m_isChordCue = false;
    bool m_isChordSmall = false;
    /* MIDI ticks */
    int m_ppq = -1;
    /**
     * The cursor in the measure (MuseNote RC532). The file's divisions round a length that is no whole number of them
     * (a septuplet's note is 68 4/7 of 480 a quarter), and what the file counts is not where the music is:
     * m_place is, m_durTotal is the tick nearest to it, and m_count is the file's own count. m_places is where the
     * measure's notes begin and end, by that count.
     */
    ///@{
    int m_durTotal = 0;
    Fraction m_place;
    int m_count = 0;
    std::map<int, Fraction> m_places;
    ///@}
    /* where the last note or rest of the measure being read that takes time starts (a grace note takes none, and a
     * rest not drawn is a gap): -1 while it has none (NoteJumpWordsOfBar: MuseNote W379) */
    int m_lastOnsetOfBar = -1;
    // The furthest the cursor reaches in the measure by a <forward>, the forward that took it there and the layer
    // current then (MuseNote RC3)
    int m_forwardReach = 0;
    Fraction m_forwardReachPlace;
    pugi::xml_node m_forwardReachNode;
    Layer *m_forwardReachLayer = NULL;
    /* measure time */
    int m_durFb = 0;
    /* meter signature */
    std::vector<int> m_meterCount = { 4 };
    int m_meterUnit = 4;
    MeterCountSign m_meterSign = MeterCountSign::None;
    /* part information */
    Label *m_label = NULL;
    LabelAbbr *m_labelAbbr = NULL;
    InstrDef *m_instrdef = NULL;
    /* MIDI keys of unpitched notes per part and instrument id ("" for a part with a single instrument) */
    std::map<std::string, std::map<std::string, int>> m_unpitchedKeys;
    /* LastElementID */
    std::string m_ID;
    /* What PlaceOctaveLines brings together at the end of the part being read: its notes and rests, its octave shifts;
     * and how many <backup>s the bar being read has had, for their places */
    std::vector<musicxml::NoteInPart> m_notesInPart;
    std::vector<musicxml::OctaveShift> m_octaveShifts;
    int m_backupCount = 0;
    /* A map of stacks for piling open LayerElements (beams, tuplets, chords, btrem, ftrem) separately per layer */
    std::map<Layer *, std::vector<LayerElement *>> m_elementStackMap;
    /* A maps of time stamps (score time) to indicate write pointer of a given layer */
    std::map<Layer *, musicxml::LayerEnd> m_layerEndTimes;
    std::map<Layer *, std::multimap<int, LayerElement *>> m_layerTimes;
    /** The gaps and the ratios the import could not write exactly, for WriteExactTime */
    std::vector<musicxml::InexactGap> m_inexactGaps;
    std::vector<musicxml::UnbracketedRatio> m_unbracketedRatios;
    /** Grace rests: no time in the file, and MEI has no rest without one; left out after the import */
    std::vector<LayerElement *> m_graceRests;
    /** The number each tuplet level was opened with, which its stop names */
    std::map<const LayerElement *, std::string> m_tupletNumbers;
    /** The tuplet stops the chord being read has given (its later notes may write them again) */
    std::set<std::string> m_chordTupletStops;
    /**
     * The staves (by @n) a <staff-details print-object="no"> hides, until a <staff-details> that does not: MusicXML's
     * attributes hold until they are changed (MuseNote RC243)
     */
    std::set<int> m_hiddenStaves;
    /* Verse numbers with a pending <extend type="stop"/> per staff/layer @n, to anchor on the following note */
    std::map<std::pair<int, int>, std::set<int>> m_pendingExtenderStops;
    /* Verse numbers of lyric numbers that are not integers (e.g. "part1verse2") in the current part */
    std::map<std::string, int> m_lyricNumbers;
    /* To remember layer of last element (note) to handle chords */
    Layer *m_prevLayer = NULL;
    /* To remember current layer to properly handle layers/staves/cross-staff elements */
    Layer *m_currentLayer = NULL;
    bool m_isLayerInitialized = false;
    /* The stack for open slurs */
    std::vector<std::pair<Slur *, musicxml::OpenSlur>> m_slurStack;
    /* The stack for slur stops that might come before the slur has been opened */
    std::vector<std::pair<LayerElement *, musicxml::CloseSlur>> m_slurStopStack;
    /* The stack for open ties */
    std::vector<musicxml::OpenTie> m_tieStack;
    /* The notes of the part that a tie ends on */
    std::set<const Note *> m_tieEnds;
    // the notes and drawn rests of each layer of the part so far (a chord counts once, a grace note not): the place
    // of a note in its voice, by which a tie finds the next note of its voice
    std::map<int, int> m_voicePositions;
    // the places of the bar's rests that are drawn, by voice (MuseNote RC549)
    std::map<int, std::set<int>> m_restPositions;
    /* The stack for tie stops that might come before that tie was opened */
    std::vector<musicxml::CloseTie> m_tieStopStack;
    /* The stack for hairpins */
    std::vector<std::pair<Hairpin *, musicxml::OpenSpanner>> m_hairpinStack;
    /* The stack for hairpin stops that might occur before a hairpin was started staffNumber, tStamp2, (hairpinNumber,
     * measureCount) */
    // (a wedge stop read before its start: its time, and the shift its end is drawn by, @endto: MuseNote RC385)
    std::vector<std::tuple<int, double, musicxml::OpenSpanner, double>> m_hairpinStopStack;
    /* The stack for the beamspans with numbers of staff/layer where starting element is located*/
    std::vector<std::pair<BeamSpan *, pugi::xml_node>> m_beamspanStack;
    /* The open beams of the measure, each with its last note in the file */
    std::vector<std::pair<Beam *, pugi::xml_node>> m_openBeams;
    /* The last note of the beam that begins on the note being read, and every note a beam begun so far goes on to */
    pugi::xml_node m_beamEnd;
    std::set<pugi::xml_node> m_beamed;
    /* For the ids alone (BeamIdTaken): the beams each layer had open before RC321, each by the containers around it; where
     * the note being read took its beam's id; the beam it begins, until that has its id; and the spaces of a gap filled
     * before that beam, which take theirs as the note is added */
    std::map<Layer *, std::vector<int>> m_beamsOpenBefore;
    BeamId m_beamId = BeamId::None;
    Beam *m_beamWithNoId = NULL;
    std::vector<Object *> m_gapBeforeBeam;
    std::vector<std::pair<BracketSpan *, musicxml::OpenSpanner>> m_bracketStack;
    std::vector<std::pair<Trill *, musicxml::OpenSpanner>> m_trillStack;
    /* Current section/ending info for start/stop */
    std::optional<musicxml::SectionInfo> m_sectionStart;
    std::optional<musicxml::SectionInfo> m_sectionStop;
    /* The segnos and codas read in the measure being read, by kind ("segno", "coda"), each with its place in it: where
     * the parts of the order of play they begin start (StartPartsAtTargets: MuseNote RC281) */
    std::map<std::string, musicxml::JumpTarget> m_jumpTargets;
    /* Those the measure read last ended with, by kind: labels of the next measure's start (MuseNote RC281) */
    std::map<std::string, std::string> m_targetsOfNextBar;
    /* The directions of the measure being read whose words are a jump instruction, each with the place it is drawn at
     * in divisions from the measure's start (NoteJumpWordsOfBar: MuseNote RC426) */
    std::vector<std::pair<Dir *, int>> m_jumpWordsOfBar;
    /* Those of every bar read, each with the bar of the score its bar goes into (its count in its part) and its place
     * in quarter notes from the bar's start; and by that count, the bar's time and the start of its last note or rest
     * that takes time (-1 where it has none), in quarter notes, the latest of every part read (AlignJumpWordsAtBarEnd:
     * MuseNote RC426, W379) */
    std::vector<std::tuple<Dir *, int, Fraction>> m_jumpWords;
    std::map<int, std::pair<Fraction, Fraction>> m_timesOfBars;
    /* The jumps of the measure being read, each for its times: a barline can hold several (MuseNote RC36) */
    std::vector<musicxml::JumpInfo> m_jumps;
    std::optional<musicxml::FineInfo> m_fineInfo;
    /* The list of sections/endings to be inserted at the end of XML import */
    std::vector<std::pair<musicxml::SectionInfo, std::vector<Measure *>>> m_sections;
    /* The stack of open dashes (direction-type) containing *ControlElement, OpenDashes */
    std::vector<std::pair<ControlElement *, musicxml::OpenDashes>> m_openDashesStack;
    /* The stacks for ControlElements */
    std::vector<Dir *> m_dirStack;
    std::vector<Dynam *> m_dynamStack;
    std::vector<Gliss *> m_glissStack;
    // Figured bass waiting for the note it stands under, whose staff it takes (a chord symbol is its own staff's)
    std::vector<Harm *> m_harmStack;
    std::vector<Pedal *> m_pedalStack;
    // The function of each pedal held down in the part ("" for the damper), by its MusicXML number: its stop and
    // its change lift that pedal (MuseNote RC369)
    std::map<int, std::string> m_heldPedalFuncs;
    // The beat of each dynamics written in a note (timed by its note, @startid): KeepGroupsApart's time of it (MuseNote
    // RC376)
    std::map<const Dynam *, double> m_noteDynamBeats;
    std::vector<Tempo *> m_tempoStack;
    /**
     * The tempos the import has made, by their bar's count (m_measureCounts) and @tstamp: the score's start tempo before
     * its first bar, a direction's, and each bare <sound tempo> that changes the tempo. A bare one is built only where
     * TempoAt gives another (MuseNote plan V3_2_0_86, RC182).
     */
    std::map<std::pair<int, double>, double> m_tempoPlaces;
    /*
     * The stack of floating elements (tie, slur, etc.) to be added at the
     * end of each measure: each by the bar it was read in, which m_contentMeasures resolves to the bar of the score.
     * (By its number it went into the first bar with that number, and a bar's number may repeat in a part: MuseNote
     * RC54)
     */
    std::vector<std::pair<const Measure *, ControlElement *>> m_controlElements;
    /* each bar read, the bar of the score its content went into: itself, the bar of the first part it was merged
     * into, or none where it was dropped (a later part's bar is kept in m_garbage until the end, so it stays a key) */
    std::map<const Measure *, Measure *> m_contentMeasures;
    /* each bar of the score, its right barline as a time stamp (the last time its notes reach) and the unit of its
     * meter: a mark whose time stamp is past it falls in a following bar (MuseNote RC55) */
    std::map<const Measure *, std::pair<double, int>> m_barEnds;
    /* the ending that is open while the bars are read (started, not yet stopped), and which written ending it is: a
     * part begun inside it, at a sign or a repeat start, is that ending's (MuseNote RC62) */
    std::optional<musicxml::EndingInfo> m_openEnding;
    int m_openEndingGroup = -1;
    int m_endingGroups = 0;
    /* stack of clef changes to be inserted to all layers of a given staff */
    std::deque<musicxml::ClefChange> m_clefChangeQueue;
    /* stack of new arpeggios that get more notes added. */
    std::vector<std::pair<Arpeg *, musicxml::OpenArpeggio>> m_ArpeggioStack;
    /* a map for the measure counts storing the index of each measure created */
    std::map<Measure *, int> m_measureCounts;
    // how many measures the page has before that of each count (MuseNote RC573)
    std::map<int, int> m_measuresOfPage;
    /* each staff's key or meter change after the first bar, by the bar's count and the staff's @n (MuseNote RC127) */
    std::map<int, std::map<int, musicxml::StaffChange>> m_staffChanges;
    /* the first part's change of each bar, as it was written score-wide (MuseNote RC127) */
    std::map<int, musicxml::ScoreWideChange> m_scoreWideChanges;
    /* how many bars the score had when GetOrCreateLastScoreDef was asked last (MuseNote RC614) */
    int m_barsOfLastScoreDef = 0;
    /* measure rests */
    std::map<int, int> m_multiRests;
    /* a map of current accidental for each pitch class */
    std::map<data_PITCHNAME, std::vector<musicxml::Accidental>> m_currentAccids;
    /* current key signature */
    KeySig *m_currentKeySig = NULL;
    /* A flag indicating we had a clef change */
    int m_clefChanged = 0;

#endif // NO_MUSICXML_SUPPORT
};

} // namespace vrv

#endif // __VRV_IOMUSXML_H__
