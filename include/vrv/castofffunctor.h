/////////////////////////////////////////////////////////////////////////////
// Name:        castofffunctor.h
// Author:      David Bauer
// Created:     2023
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#ifndef __VRV_CASTOFFFUNCTOR_H__
#define __VRV_CASTOFFFUNCTOR_H__

#include <array>
#include <map>
#include <utility>

#include "functor.h"
#include "scoredef.h"

namespace vrv {

//----------------------------------------------------------------------------
// CastOffLinesFunctor
//----------------------------------------------------------------------------

/**
 * The base of the functors casting a score off into lines: each line is counted on the score laid out on one line, as
 * the line breaker counts it, for its spacing estimate (System::EstimateJustificationRatio) and its fit
 * (Page::FitHorizontally): what its start draws (MuseNote RC216, RC453), what it ends with (MuseNote RC216), the room
 * past its last barline that its harms (MuseNote RC231) and its control events (MuseNote RC240) take, and the room its
 * first syllables take (MuseNote RC239). The line breaker (CastOffSystemsFunctor) and the layouts keeping the score's
 * breaks (CastOffEncodingFunctor) count with it alike: these counted their lines otherwise, and spaced the same lines
 * otherwise (MuseNote RC459, W399).
 */
class CastOffLinesFunctor : public DocFunctor {
public:
    /**
     * @name Constructors, destructors
     */
    ///@{
    CastOffLinesFunctor(Doc *doc);
    virtual ~CastOffLinesFunctor() = default;
    ///@}

    /*
     * Set the system width
     */
    void SetSystemWidth(int width) { m_systemWidth = width; }

protected:
    /**
     * The content system [system] begins to be cast off: no line is counted yet, the scoreDef in effect at its start
     * is the content page's, no change pending, and a line after the first starts as it draws it (MuseNote RC216,
     * RC453).
     */
    void BeginContent(System *system);

    /**
     * A scoreDef of the content: the scoreDef a line starting after it draws, set as ScoreDefSetCurrentFunctor sets it,
     * its draw flags the change the next measure draws (MuseNote RC216).
     */
    void ReadScoreDef(const ScoreDef *scoreDef);

    /**
     * A measure of the content, as the one-line layout has it: how far right its harms reach (MuseNote RC231), and the
     * room a line ending with it takes for its control events (MuseNote RC240).
     */
    void ReadMeasure(Measure *measure);

    /**
     * The line [line] begins with [measure]: it is counted from the measure on the one-line layout, with what its start
     * draws, the score's first measure's labels, a later measure's clefs, keys and abbreviated labels (MuseNote RC216,
     * RC453). The start counted is returned.
     */
    int BeginLine(System *line, const Measure *measure);

    /**
     * The measure [measure] is cast off, in a line or held to begin one: the scoreDef after it holds its clefs and
     * keys, its change drawn in it, and a line after it starts as it draws it (MuseNote RC216).
     */
    void PassMeasure(Measure *measure);

    /**
     * The width a change of clef, key or meter takes at the end of a line closing with the measure, cautionary: what
     * each staff whose draw flags the scoreDef set draws after the measure's right barline (MuseNote RC216).
     */
    int CalcChangeWidth(const ScoreDef &scoreDef, const Measure *measure) const;

    /**
     * How far right, on the one-line layout, the harms of a line's measures reach: those of the system given, of the
     * measures among the elements [held] (where given: the line breaker's pending elements) and of the measure given
     * (where any). VRV_UNSET for none (MuseNote RC231).
     */
    int CalcHarmRight(const System *system, const ArrayOfObjects *held, const Measure *measure) const;

    /**
     * The room past the measure's right barline that harms reaching as far right as given take where a line ends with
     * the measure (AdjustHarmGrpsSpacingFunctor::VisitSystemEnd), on the one-line layout: 0 where they reach no
     * further, or none is drawn (MuseNote RC231).
     */
    int CalcHarmEndWidth(int harmRight, const Measure *measure) const;

    /**
     * The room a line's first syllables take on it, where they never move back (AdjustSylSpacingFunctor; MuseNote
     * RC239): that of each measure's first verses (Measure::GetDrawingSylRooms), of the lines of verses beginning on
     * the line in it, the largest of those in one place of the measure (MuseNote RC470); the line held in [system], the
     * measures among the elements [held] (where given), and [measure].
     */
    int CalcSylRoom(const System *system, const ArrayOfObjects *held, const Measure *measure) const;

    /**
     * The room past a line's last barline that the measure's control events (Dir, Dynam, Tempo) take where the line
     * ends with it, beyond the room its harms reaching as far right as given take (AdjustXOverflowFunctor::
     * VisitSystemEnd, after AdjustHarmGrpsSpacingFunctor), on the one-line layout; only as far as a line [lineWidth]
     * wide has room, where given (MuseNote RC240).
     */
    int CalcOverflowRoom(int harmRight, const Measure *measure, int lineWidth) const;

    /**
     * A line ending, as every line ends, where the line breaker breaks it, at a smart break or at a text division: with
     * the change before the next line's first measure, cautionary, as given (MuseNote RC216), the room past its last
     * barline that its harms take (MuseNote RC231), the room its first syllables take (MuseNote RC239) and its control
     * events', as far as it has room (MuseNote RC240), counted with its widths for the spacing estimate (MuseNote
     * RC452, RC454).
     */
    void CountLineEnd(System *line, int changeWidth);

    /**
     * A measure's clefs and keys into a scoreDef, as ScoreDefSetCurrentFunctor::VisitClef and VisitKeySig set them,
     * and its draw flags cleared, the change before the measure being drawn there (MuseNote RC216).
     */
    void ApplyMeasure(ScoreDef &scoreDef, Measure *measure) const;

    /**
     * The content's last line, [line], ends with the content: with the room its first syllables take (MuseNote RC239),
     * and its last measure's control events', as far as it has room: the one-line layout made none for it (MuseNote
     * RC240).
     */
    void CountLastLineEnd(System *line);

private:
    /**
     * What a staff has in one of a measure's scoreDef alignments, as AdjustXPosFunctor places it (MuseNote RC216):
     * nothing; an element drawn empty, which keeps the alignment clear of what the staff drew before it but takes no
     * room and no margin; or a drawing, its left and right from the alignment, with its margins.
     */
    struct ScoreDefExtent {
        bool present = false;
        bool drawn = false;
        int left = 0;
        int right = 0;
        int leftMargin = 0;
        int rightMargin = 0;
    };

    /**
     * A staff's clef, key and meter in a run of scoreDef alignments (a mensur is not counted), and where the first may
     * start on that staff: past a system start line, or past the barline before a cautionary change (MuseNote RC216).
     */
    struct StaffScoreDefExtents {
        int minPos = 0;
        std::array<ScoreDefExtent, 3> elements;
    };

    /**
     * Where the alignment after a run of scoreDef alignments goes (a line's first measure's left barline, drawn empty;
     * or a measure's end after a cautionary change), the run's alignments all starting at 0, as
     * AdjustXPosFunctor::VisitMeasure places them: one at a time for every staff, each moving, and every one after it,
     * as far as the staff whose element there needs most to clear what that staff drew before (MuseNote RC216, RC223).
     */
    int CalcScoreDefEnd(const std::vector<StaffScoreDefExtents> &staves) const;

    /**
     * The width a line starting with the next measure takes beyond that measure's stored width (MuseNote RC216): what
     * its start draws (each staff's clef and key, a meter changing there), less what the stored width holds already of
     * a change right before the measure, drawn there within the line; and the abbreviated labels.
     */
    int CalcLineStartWidth() const;

    /**
     * A line closing: the room its last measure's control events take, as far as the line has room, counted with its
     * widths for the spacing estimate (MuseNote RC240).
     */
    void CountOverflowRoom(System *system);

    /**
     * What a staff draws in the scoreDef alignments of a line's start (its clef and key, and a meter where its draw
     * flags set one), or of a change within a line or at its end (what its draw flags set) (MuseNote RC216).
     */
    StaffScoreDefExtents CalcStaffScoreDefExtents(const StaffDef *staffDef, bool lineStart) const;

    /**
     * A staff's clef, key and meter in effect, as View::DrawClef (View::DrawTabClef), View::DrawKeySig and
     * View::DrawMeterSig draw them and BBoxDeviceContext bounds them, with their margins; at a line's start a key
     * draws no naturals (MuseNote RC216).
     */
    ///@{
    ScoreDefExtent CalcClefExtent(const StaffDef *staffDef) const;
    ScoreDefExtent CalcKeyExtent(const StaffDef *staffDef, bool lineStart) const;
    ScoreDefExtent CalcMeterExtent(const StaffDef *staffDef) const;
    ///@}

    /**
     * Glyphs drawn from x as BBoxDeviceContext::DrawMusicText bounds them (each glyph at the advances before it,
     * truncated, from its own left), added to an extent (MuseNote RC216).
     */
    void AddGlyphsExtent(const std::u32string &glyphs, int x, int staffSize, ScoreDefExtent &extent) const;

    /**
     * A glyph's advance as a device context measures text it draws (DeviceContext::AddGlyphToTextExtend: rounded up),
     * its width where it has none; and a string's, as DeviceContext::GetSmuflTextExtent sums them (MuseNote RC216)
     */
    ///@{
    int CalcGlyphAdvance(char32_t code, int staffSize) const;
    int CalcGlyphsAdvance(const std::u32string &glyphs, int staffSize) const;
    ///@}

protected:
    // The system we are taking the content from
    System *m_contentSystem;
    // The cumulated shift (m_drawingXRel of the first measure of the current system), the first line's too (MuseNote
    // RC453: it was -labels, before the first line's labels, which its start counts), and a line's a smart break or a
    // text division begins (MuseNote RC452, RC454: it was where the line before ended, or that line's shift)
    int m_shift;
    // The system width
    int m_systemWidth;
    // The scoreDef width to reserve at the start of the next system
    int m_nextScoreDefWidth;
    // The scoreDef in effect at this point of the content; its draw flags, the change right before the next measure.
    // Both widths are the start a line draws, counted from it (CalcLineStartWidth, MuseNote RC216); the first line's
    // start is its labels (MuseNote RC453)
    ScoreDef m_upcomingScoreDef;
    // How far right each measure's harms reach on the one-line layout, as the cast-off met it: VRV_UNSET for none
    // (MuseNote RC231)
    std::map<const Measure *, int> m_harmRights;
    // How far each measure's control events run past one unit before its right barline on the one-line layout, which a
    // line ending with it takes as room (MuseNote RC240)
    std::map<const Measure *, int> m_overflowRooms;
};

//----------------------------------------------------------------------------
// CastOffSystemsFunctor
//----------------------------------------------------------------------------

/**
 * This class fills a page by adding systems with the appropriate length.
 * Adds all the pending objects when reaching the end.
 */
class CastOffSystemsFunctor : public CastOffLinesFunctor {
public:
    /**
     * @name Constructors, destructors
     */
    ///@{
    CastOffSystemsFunctor(Page *page, Doc *doc, bool smart);
    virtual ~CastOffSystemsFunctor() = default;
    ///@}

    /*
     * Abstract base implementation
     */
    bool ImplementsEndInterface() const override { return true; }

    /*
     * Retrieve the leftover system
     */
    System *GetLeftoverSystem() const { return m_leftoverSystem; }

    /*
     * Functor interface
     */
    ///@{
    FunctorCode VisitDiv(Div *div) override;
    FunctorCode VisitEditorialElement(EditorialElement *editorialElement) override;
    FunctorCode VisitEnding(Ending *ending) override;
    FunctorCode VisitMeasure(Measure *measure) override;
    FunctorCode VisitPageElement(PageElement *pageElement) override;
    FunctorCode VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd) override;
    FunctorCode VisitSb(Sb *sb) override;
    FunctorCode VisitScoreDef(ScoreDef *scoreDef) override;
    FunctorCode VisitSystem(System *system) override;
    FunctorCode VisitSystemEnd(System *system) override;
    FunctorCode VisitSystemElement(SystemElement *systemElement) override;
    FunctorCode VisitSystemMilestone(SystemMilestoneEnd *systemMilestoneEnd) override;
    ///@}

protected:
    //
private:
    //
public:
    //
private:
    /**
     * The width of what a line ending with this measure ends with: the change right after it, if any, cautionary
     * (MuseNote RC216).
     */
    int CalcCautionaryWidth(Measure *measure) const;

    /**
     * The width of a line ending with [measure], as the line breaker counts it: its measures on the one-line layout
     * from its first ([shift]) to [measure], with its start ([startWidth]), and what a line ending with [measure] ends
     * with: the change after it, cautionary (MuseNote RC216), the room past its last barline that its harms take, the
     * harms of the line held in [line] (none where NULL) and of the measures held included (MuseNote RC231), and its
     * control events' (MuseNote RC240); and the room its first syllables take (MuseNote RC239). One count for every
     * place a line ends: where the line breaker breaks it, where the measures held begin one, where the score breaks
     * after them (MuseNote RC444).
     */
    int CalcLineWidth(const System *line, int startWidth, int shift, Measure *measure) const;

    /**
     * The first and the last of the measures held, as their places among the pending elements; -1 where none is held.
     */
    std::pair<int, int> FindHeld() const;

    /**
     * Whether the measures held, the last of them [lastHeld], fit the current line, ending it: a line taking more
     * measures, and holding one (MuseNote RC444).
     */
    bool HeldFitLine(Measure *lastHeld) const;

    /**
     * The pending elements placed where the score breaks after them (a break the engine takes, a text division), in
     * their order: on the current line where [fitLine]; else the measures held begin a line of their own, with what
     * waits with them, as the line breaker begins a line with them. No measure comes after them on their side of the
     * break for them to begin a line with (MuseNote RC444, W393, W395).
     */
    void PlacePendingAtBreak(bool fitLine);

private:
    // The page we are adding the system to
    Page *m_page;
    // The current system
    System *m_currentSystem;
    // The scoreDef width reserved in the current system
    int m_currentScoreDefWidth;
    // For a line starting with the first measure held: its start, and the change the line before it ends with
    // (MuseNote RC216)
    int m_heldLineStartWidth;
    int m_heldCautionaryWidth;
    // The pending elements (ScoreDef, Endings, etc.) to be placed at the beginning of a system
    ArrayOfObjects m_pendingElements;
    // The line a system break was read in while it waits with the pending elements, to be written after them in the
    // line they join: the line is read as holding it, as it held it when the break was put in it at once (MuseNote
    // RC444)
    System *m_waitingSbSystem;
    // A line a smart break or a text division ended, counted as ended when the next line's first measure comes, which
    // the change before it is known by, as a line the line breaker ends there is (MuseNote RC452, RC454)
    System *m_endedLine;
    // The current line takes no more measures: a smart break or a text division ended it, or it is a division's. The
    // next line is made where its first measure comes (MuseNote RC455)
    bool m_currentLineEnded;
    // Indicates to smartly use encoded system breaks
    bool m_smart;
    // The leftover system (last system with only one measure)
    System *m_leftoverSystem;
};

//----------------------------------------------------------------------------
// CastOffPagesFunctor
//----------------------------------------------------------------------------

/**
 * This class fills a document by adding pages with the appropriate length.
 */
class CastOffPagesFunctor : public DocFunctor {
public:
    /**
     * @name Constructors, destructors
     */
    ///@{
    CastOffPagesFunctor(Page *contentPage, Doc *doc, Page *currentPage);
    virtual ~CastOffPagesFunctor() = default;
    ///@}

    /*
     * Abstract base implementation
     */
    bool ImplementsEndInterface() const override { return true; }

    /*
     * Set the leftover system
     */
    void SetLeftoverSystem(System *system) { m_leftoverSystem = system; }

    /*
     * Set the page height
     */
    void SetPageHeight(int height) { m_pageHeight = height; }

    /*
     * Functor interface
     */
    ///@{
    FunctorCode VisitPageEnd(Page *page) override;
    FunctorCode VisitPageElement(PageElement *pageElement) override;
    FunctorCode VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd) override;
    FunctorCode VisitScore(Score *score) override;
    FunctorCode VisitSystem(System *system) override;
    ///@}

protected:
    //
private:
    /*
     * Returns the available height for system drawing on the current page
     */
    int GetAvailableDrawingHeight() const;

public:
    //
private:
    // The page we are taking the content from
    Page *m_contentPage;
    // The current page
    Page *m_currentPage;
    // Indicates whether the current page is the first
    bool m_firstCastOffPage;
    // The cumulated shift (m_drawingYRel of the first system of the current page)
    int m_shift;
    // The page heights
    int m_pageHeight;
    int m_pgHeadHeight;
    int m_pgFootHeight;
    int m_pgHead2Height;
    int m_pgFoot2Height;
    // The leftover system (last system with only one measure)
    System *m_leftoverSystem;
    // The pending elements (Mdiv, Score) to be placed at the beginning of a page
    ArrayOfObjects m_pendingPageElements;
};

//----------------------------------------------------------------------------
// CastOffEncodingFunctor
//----------------------------------------------------------------------------

/**
 * This class casts off the document according to the encoding provided (pb and sb).
 * Where the score was laid out on one line before it is cast off, each line is counted as the line breaker counts it
 * (CastOffLinesFunctor, MuseNote RC459).
 */
class CastOffEncodingFunctor : public CastOffLinesFunctor {
public:
    /**
     * @name Constructors, destructors
     */
    ///@{
    CastOffEncodingFunctor(Doc *doc, Page *currentPage, bool usePages = true);
    virtual ~CastOffEncodingFunctor() = default;
    ///@}

    /*
     * Count each line as the line breaker counts it, from the one-line layout the score was laid out on before it is
     * cast off (Doc::LayOutHorizontallyForCastOff). A score not so laid out (a transcription, laid out from its
     * facsimile) has no layout to count from, and is cast off with no line counted, as upstream casts it off. Not
     * counted unless set (MuseNote RC459).
     */
    void SetCountLines(bool countLines) { m_countLines = countLines; }

    /*
     * Abstract base implementation
     */
    bool ImplementsEndInterface() const override { return false; }

    /*
     * Functor interface
     */
    ///@{
    FunctorCode VisitDiv(Div *div) override;
    FunctorCode VisitEditorialElement(EditorialElement *editorialElement) override;
    FunctorCode VisitEnding(Ending *ending) override;
    FunctorCode VisitMeasure(Measure *measure) override;
    FunctorCode VisitPageElement(PageElement *pageElement) override;
    FunctorCode VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd) override;
    FunctorCode VisitPb(Pb *pb) override;
    FunctorCode VisitSb(Sb *sb) override;
    FunctorCode VisitScoreDef(ScoreDef *scoreDef) override;
    FunctorCode VisitStaff(Staff *staff) override;
    FunctorCode VisitSystem(System *system) override;
    FunctorCode VisitSystemElement(SystemElement *systemElement) override;
    ///@}

protected:
    //
private:
    //
public:
    //
private:
    // The current page
    Page *m_currentPage;
    // The current system
    System *m_currentSystem;
    // The line holding the last measure cast off: it ends where the next line's first measure comes, or with the score
    // (MuseNote RC459)
    System *m_measureLine;
    // Indicates if we want to use the pageBreaks from the document
    bool m_usePages;
    // Indicates if each line is counted, from the score laid out on one line (MuseNote RC459)
    bool m_countLines;
};

//----------------------------------------------------------------------------
// UnCastOffFunctor
//----------------------------------------------------------------------------

/**
 * This class undoes the cast off for both pages and systems.
 * This is used by Doc::UnCastOffDoc for putting all pages / systems continously.
 */
class UnCastOffFunctor : public Functor {
public:
    /**
     * @name Constructors, destructors
     */
    ///@{
    UnCastOffFunctor(Page *page);
    virtual ~UnCastOffFunctor() = default;
    ///@}

    /*
     * Abstract base implementation
     */
    bool ImplementsEndInterface() const override { return false; }

    /*
     * Set the reset cache flag
     */
    void SetResetCache(bool resetCache) { m_resetCache = resetCache; }

    /*
     * Functor interface
     */
    ///@{
    FunctorCode VisitBeam(Beam *beam) override;
    FunctorCode VisitFloatingObject(FloatingObject *floatingObject) override;
    FunctorCode VisitFTrem(FTrem *fTrem) override;
    FunctorCode VisitMeasure(Measure *measure) override;
    FunctorCode VisitOssia(Ossia *ossia) override;
    FunctorCode VisitPageElement(PageElement *pageElement) override;
    FunctorCode VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd) override;
    FunctorCode VisitScore(Score *score) override;
    FunctorCode VisitSystem(System *system) override;
    ///@}

protected:
    //
private:
    //
public:
    //
private:
    // The page we are adding systems to
    Page *m_page;
    // The system we are adding content to
    System *m_currentSystem;
    // Indicates if we need to reset the horizontal layout cache
    bool m_resetCache;
};

//----------------------------------------------------------------------------
// CastOffToSelectionFunctor
//----------------------------------------------------------------------------

/**
 * This class casts off a document to selection.
 * Moves everything before the selection to the first page, the selection to a second page,
 * and everything after the selection to a third page.
 */
class CastOffToSelectionFunctor : public DocFunctor {
public:
    /**
     * @name Constructors, destructors
     */
    ///@{
    CastOffToSelectionFunctor(Page *page, Doc *doc, const std::string &start, const std::string &end);
    virtual ~CastOffToSelectionFunctor() = default;
    ///@}

    /*
     * Abstract base implementation
     */
    bool ImplementsEndInterface() const override { return false; }

    /*
     * Functor interface
     */
    ///@{
    FunctorCode VisitDiv(Div *div) override;
    FunctorCode VisitEditorialElement(EditorialElement *editorialElement) override;
    FunctorCode VisitMeasure(Measure *measure) override;
    FunctorCode VisitPageElement(PageElement *pageElement) override;
    FunctorCode VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd) override;
    FunctorCode VisitScoreDef(ScoreDef *scoreDef) override;
    FunctorCode VisitSystem(System *system) override;
    FunctorCode VisitSystemElement(SystemElement *systemElement) override;
    FunctorCode VisitSystemMilestone(SystemMilestoneEnd *systemMilestoneEnd) override;
    ///@}

protected:
    //
private:
    //
public:
    //
private:
    // The system we are taking the content from
    System *m_contentSystem;
    // The page we are adding systems to
    Page *m_page;
    // The current system
    System *m_currentSystem;
    // The start measure ID of the selection
    std::string m_start;
    // The end measure ID of the selection
    std::string m_end;
    // Indicates whether we are currently in the selection range
    bool m_isSelection;
};

} // namespace vrv

#endif // __VRV_CASTOFFFUNCTOR_H__
