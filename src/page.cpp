/////////////////////////////////////////////////////////////////////////////
// Name:        page.cpp
// Author:      Laurent Pugin
// Created:     2005
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#include "page.h"

//----------------------------------------------------------------------------

#include <cassert>
#include <set>

//----------------------------------------------------------------------------

#include "adjustaccidxfunctor.h"
#include "adjustarpegfunctor.h"
#include "adjustarticfunctor.h"
#include "adjustbeamsfunctor.h"
#include "adjustclefchangesfunctor.h"
#include "adjustdotsfunctor.h"
#include "adjustfloatingpositionerfunctor.h"
#include "adjustgracexposfunctor.h"
#include "adjustharmgrpsspacingfunctor.h"
#include "adjustlayersfunctor.h"
#include "adjustneumexfunctor.h"
#include "adjustossiastaffdeffunctor.h"
#include "adjustslursfunctor.h"
#include "adjuststaffoverlapfunctor.h"
#include "adjustsylspacingfunctor.h"
#include "adjusttempofunctor.h"
#include "adjusttupletsxfunctor.h"
#include "adjusttupletsyfunctor.h"
#include "adjustxoverflowfunctor.h"
#include "adjustxposfunctor.h"
#include "adjustxrelfortranscriptionfunctor.h"
#include "adjustyposfunctor.h"
#include "adjustyrelfortranscriptionfunctor.h"
#include "alignfunctor.h"
#include "bboxdevicecontext.h"
#include "cachehorizontallayoutfunctor.h"
#include "calcalignmentpitchposfunctor.h"
#include "calcalignmentxposfunctor.h"
#include "calcarticfunctor.h"
#include "calcbboxoverflowsfunctor.h"
#include "calcchordnoteheadsfunctor.h"
#include "calcdotsfunctor.h"
#include "calcledgerlinesfunctor.h"
#include "calcligatureorneumeposfunctor.h"
#include "calcslurdirectionfunctor.h"
#include "calcspanningbeamspansfunctor.h"
#include "calcstemfunctor.h"
#include "comparison.h"
#include "doc.h"
#include "functor.h"
#include "harm.h"
#include "justifyfunctor.h"
#include "libmei.h"
#include "miscfunctor.h"
#include "pageelement.h"
#include "pages.h"
#include "pgfoot.h"
#include "pghead.h"
#include "resetfunctor.h"
#include "score.h"
#include "staff.h"
#include "syl.h"
#include "system.h"
#include "verse.h"
#include "view.h"
#include "vrv.h"

namespace vrv {

//----------------------------------------------------------------------------
// Page
//----------------------------------------------------------------------------

Page::Page() : Object(PAGE)
{
    this->Reset();
}

Page::~Page() {}

void Page::Reset()
{
    Object::Reset();

    m_drawingScoreDef.Reset();
    m_score = NULL;
    m_scoreEnd = NULL;
    m_layoutDone = false;
    this->ResetID();

    // by default we have no values and use the document ones
    m_pageHeight = -1;
    m_pageWidth = -1;
    m_pageMarginBottom = 0;
    m_pageMarginLeft = 0;
    m_pageMarginRight = 0;
    m_pageMarginTop = 0;
    m_PPUFactor = 1.0;

    m_drawingJustifiableHeight = 0;
    m_justificationSum = 0.;
}

bool Page::IsSupportedChild(ClassId classId)
{
    static const std::vector<ClassId> supported{ SYSTEM };

    if (std::find(supported.begin(), supported.end(), classId) != supported.end()) {
        return true;
    }
    else if (Object::IsPageElement(classId)) {
        return true;
    }
    else {
        return false;
    }
}

bool Page::IsFirstOfSelection() const
{
    const Doc *doc = vrv_cast<const Doc *>(this->GetFirstAncestor(DOC));
    assert(doc);
    if (!doc->HasSelection()) return false;

    assert(this->GetParent());
    return (this->GetParent()->GetFirst() == this);
}

bool Page::IsLastOfSelection() const
{
    const Doc *doc = vrv_cast<const Doc *>(this->GetFirstAncestor(DOC));
    assert(doc);
    if (!doc->HasSelection()) return false;

    assert(this->GetParent());
    return (this->GetParent()->GetLast() == this);
}

RunningElement *Page::GetHeader()
{
    return const_cast<RunningElement *>(std::as_const(*this).GetHeader());
}

const RunningElement *Page::GetHeader() const
{
    assert(m_score);
    assert(m_score->GetScoreDef());

    const Doc *doc = vrv_cast<const Doc *>(this->GetFirstAncestor(DOC));
    if (!doc || (doc->GetOptions()->m_header.GetValue() == HEADER_none)) {
        return NULL;
    }

    const Pages *pages = doc->GetPages();
    assert(pages);

    // If we have the option turned on, return the header without `@func` or with
    // `@func="all"`
    if (doc->GetOptions()->m_usePgHeaderForAll.GetValue()) {
        RunningElement *header = m_score->GetScoreDef()->GetPgHead(PGFUNC_NONE);
        if (!header) {
            header = m_score->GetScoreDef()->GetPgHead(PGFUNC_all);
        }
        return header;
    }
    else {
        RunningElement *header = NULL;
        if (pages->GetFirst() == this) {
            header = m_score->GetScoreDef()->GetPgHead(PGFUNC_first);
        }
        // If we did not find it, or not the first page
        if (!header) {
            header = m_score->GetScoreDef()->GetPgHead(PGFUNC_all);
        }
        return header;
    }
}

RunningElement *Page::GetFooter()
{
    return const_cast<RunningElement *>(std::as_const(*this).GetFooter());
}

const RunningElement *Page::GetFooter() const
{
    assert(m_scoreEnd);
    assert(m_scoreEnd->GetScoreDef());

    const Doc *doc = vrv_cast<const Doc *>(this->GetFirstAncestor(DOC));
    if (!doc || (doc->GetOptions()->m_footer.GetValue() == FOOTER_none)) {
        return NULL;
    }

    const Pages *pages = doc->GetPages();
    assert(pages);

    // If we have the option turned on, return the footer without `@func` or with
    // `@func="all"`
    if (doc->GetOptions()->m_usePgFooterForAll.GetValue()) {
        RunningElement *footer = m_score->GetScoreDef()->GetPgFoot(PGFUNC_NONE);
        if (!footer) {
            footer = m_score->GetScoreDef()->GetPgFoot(PGFUNC_all);
        }
        return footer;
    }
    else {
        RunningElement *footer = NULL;
        if (pages->GetFirst() == this) {
            footer = m_score->GetScoreDef()->GetPgFoot(PGFUNC_first);
        }
        // If we did not find it, or not the first page
        if (!footer) {
            footer = m_score->GetScoreDef()->GetPgFoot(PGFUNC_all);
        }
        return footer;
    }
}

void Page::LayOut()
{
    if (m_layoutDone) {
        // We only need to reset the header - this will adjust the page number if necessary
        if (this->GetHeader()) this->GetHeader()->SetDrawingPage(this);
        if (this->GetFooter()) this->GetFooter()->SetDrawingPage(this);
        return;
    }

    // A new layout starts from the systems' own spacing, lyric size and harm size (MuseNote RC211, W200)
    ListOfObjects systems = this->FindAllDescendantsByType(SYSTEM, false, 1);
    for (Object *object : systems) {
        System *system = vrv_cast<System *>(object);
        system->m_drawingSpacingFactor = 1.0;
        system->m_drawingLyricScale = 1.0;
        system->m_drawingHarmScale = 1.0;
    }

    this->LayOutHorizontally();
    this->FitHorizontally();
    this->JustifyHorizontally();
    this->LayOutVertically();
    this->JustifyVertically();

    Doc *doc = vrv_cast<Doc *>(this->GetFirstAncestor(DOC));
    assert(doc);
    if (doc->GetOptions()->m_svgBoundingBoxes.GetValue()) {
        View view;
        view.SetDoc(doc);
        BBoxDeviceContext bBoxDC(&view, 0, 0);
        // Do not do the layout in this view - otherwise we will loop...
        view.SetPage(this, false);
        view.DrawCurrentPage(&bBoxDC, false);
    }

    m_layoutDone = true;
}

void Page::LayOutTranscription(bool force)
{
    if (m_layoutDone && !force) {
        return;
    }

    Doc *doc = vrv_cast<Doc *>(this->GetFirstAncestor(DOC));
    assert(doc);

    // Make sure we have the correct page size
    assert(doc->CheckPageSize(this));

    // Reset the horizontal alignment
    ResetHorizontalAlignmentFunctor resetHorizontalAlignment;
    this->Process(resetHorizontalAlignment);

    // Reset the vertical alignment
    ResetVerticalAlignmentFunctor resetVerticalAlignment;
    this->Process(resetVerticalAlignment);

    // Align the content of the page using measure aligners
    // After this:
    // - each LayerElement object will have its Alignment pointer initialized
    AlignHorizontallyFunctor alignHorizontally(doc);
    this->Process(alignHorizontally);

    // Align the content of the page using system aligners
    // After this:
    // - each Staff object will then have its StaffAlignment pointer initialized
    AlignVerticallyFunctor alignVertically(doc);
    this->Process(alignVertically);

    // Set the pitch / pos alignment
    CalcAlignmentPitchPosFunctor calcAlignmentPitchPos(doc);
    this->Process(calcAlignmentPitchPos);

    CalcLigatureOrNeumePosFunctor calcLigatureOrNeumePos(doc);
    this->Process(calcLigatureOrNeumePos);

    CalcStemFunctor calcStem(doc);
    this->Process(calcStem);

    CalcChordNoteHeadsFunctor calcChordNoteHeads(doc);
    this->Process(calcChordNoteHeads);

    CalcDotsFunctor calcDots(doc);
    this->Process(calcDots);

    if (!m_layoutDone) {
        // Render it for filling the bounding box
        View view;
        view.SetDoc(doc);
        BBoxDeviceContext bBoxDC(&view, 0, 0, BBOX_HORIZONTAL_ONLY);
        // Do not do the layout in this view - otherwise we will loop...
        view.SetPage(this, false);
        view.DrawCurrentPage(&bBoxDC, false);
    }

    AdjustXRelForTranscriptionFunctor adjustXRelForTranscription;
    this->Process(adjustXRelForTranscription);
    AdjustYRelForTranscriptionFunctor adjustYRelForTranscription;
    this->Process(adjustYRelForTranscription);

    CalcLedgerLinesFunctor calcLedgerLines(doc);
    this->Process(calcLedgerLines);

    m_layoutDone = true;
}

void Page::ResetAligners()
{
    Doc *doc = vrv_cast<Doc *>(this->GetFirstAncestor(DOC));
    assert(doc);

    // Make sure we have the correct page size
    assert(doc->CheckPageSize(this));

    // Reset the horizontal alignment
    ResetHorizontalAlignmentFunctor resetHorizontalAlignment;
    this->Process(resetHorizontalAlignment);

    // Reset the vertical alignment
    ResetVerticalAlignmentFunctor resetVerticalAlignment;
    this->Process(resetVerticalAlignment);

    // Align the content of the page using measure aligners
    // After this:
    // - each LayerElement object will have its Alignment pointer initialized
    AlignHorizontallyFunctor alignHorizontally(doc);
    this->Process(alignHorizontally);

    // Align the content of the page using system aligners
    // After this:
    // - each Staff object will then have its StaffAlignment pointer initialized
    AlignVerticallyFunctor alignVertically(doc);
    this->Process(alignVertically);

    // Unless duration-based spacing is disabled, set the X position of each Alignment.
    // Does non-linear spacing based on the duration space between two Alignment objects.
    if (!doc->GetOptions()->m_evenNoteSpacing.GetValue()) {
        data_DURATION longestActualDur = DURATION_4;

        // Detect the longest duration in order to adjust the spacing (false by default)
        if (doc->GetOptions()->m_spacingDurDetection.GetValue()) {
            // Get the longest duration in the piece
            AttDurExtremeComparison durExtremeComparison(LONGEST);
            Object *longestDur = this->FindDescendantExtremeByComparison(&durExtremeComparison);
            if (longestDur) {
                DurationInterface *interface = longestDur->GetDurationInterface();
                assert(interface);
                longestActualDur = interface->GetActualDur();
                // LogDebug("Longest duration is DUR_* code %d", longestActualDur);
            }
        }

        CalcAlignmentXPosFunctor calcAlignmentXPos(doc);
        calcAlignmentXPos.SetLongestActualDur(longestActualDur);
        this->Process(calcAlignmentXPos);
    }

    // Set the pitch / pos alignment
    CalcAlignmentPitchPosFunctor calcAlignmentPitchPos(doc);
    this->Process(calcAlignmentPitchPos);

    CalcLigatureOrNeumePosFunctor calcLigatureOrNeumePos(doc);
    this->Process(calcLigatureOrNeumePos);

    CalcStemFunctor calcStem(doc);
    this->Process(calcStem);

    CalcChordNoteHeadsFunctor calcChordNoteHeads(doc);
    this->Process(calcChordNoteHeads);

    CalcDotsFunctor calcDots(doc);
    this->Process(calcDots);

    // Adjust the position of outside articulations
    CalcArticFunctor calcArtic(doc);
    this->Process(calcArtic);

    CalcSlurDirectionFunctor calcSlurDirection(doc);
    this->Process(calcSlurDirection);

    CalcSpanningBeamSpansFunctor calcSpanningBeamSpans(doc);
    this->Process(calcSpanningBeamSpans);
}

void Page::LayOutHorizontally(bool countLines)
{
    Doc *doc = vrv_cast<Doc *>(this->GetFirstAncestor(DOC));
    assert(doc);

    // Make sure we have the correct page size
    assert(doc->CheckPageSize(this));

    this->ResetAligners();

    // Render it for filling the bounding box
    View view;
    view.SetDoc(doc);
    view.SetSlurHandling(SlurHandling::Ignore);
    BBoxDeviceContext bBoxDC(&view, 0, 0, BBOX_HORIZONTAL_ONLY);
    // Do not do the layout in this view - otherwise we will loop...
    view.SetPage(this, false);
    view.DrawCurrentPage(&bBoxDC, false);

    AdjustOssiaStaffDefFunctor adjustOssiaStaffDef(doc);
    this->Process(adjustOssiaStaffDef);

    // Adjust the position of outside articulations
    AdjustArticFunctor adjustArtic(doc);
    this->Process(adjustArtic);

    // Adjust the x position of the LayerElement where multiple layers collide
    // Look at each LayerElement and change the m_xShift if the bounding box is overlapping
    // For the first iteration align elements without taking dots into consideration
    AdjustLayersFunctor adjustLayers(doc);
    this->Process(adjustLayers);

    // Adjust dots for the multiple layers. Try to align dots that can be grouped together when layers collide,
    // otherwise keep their relative positioning
    AdjustDotsFunctor adjustDots(doc);
    this->Process(adjustDots);

    // Adjust the X position of the neume and syllables
    AdjustNeumeXFunctor adjustNeumeX(doc);
    this->Process(adjustNeumeX);

    // Adjust layers again, this time including dots positioning
    AdjustLayersFunctor adjustLayersWithDots(doc);
    adjustLayersWithDots.IgnoreDots(false);
    this->Process(adjustLayersWithDots);

    // Adjust the X position of the accidentals, including in chords
    AdjustAccidXFunctor adjustAccidX(doc);
    this->Process(adjustAccidX);

    // Adjust the X shift of the Alignment looking at the bounding boxes
    // Look at each LayerElement and change the m_xShift if the bounding box is overlapping
    AdjustXPosFunctor adjustXPos(doc);
    adjustXPos.SetExcluded({ TABDURSYM });
    this->Process(adjustXPos);

    // Adjust tabRhythm separately
    adjustXPos.ClearExcluded();
    adjustXPos.SetIncluded({ BARLINE, KEYSIG, METERSIG, TABDURSYM });
    adjustXPos.SetRightBarLinesOnly(true);
    this->Process(adjustXPos);

    // Adjust the X shift of the Alignment looking at the bounding boxes
    // Look at each LayerElement and change the m_xShift if the bounding box is overlapping
    AdjustGraceXPosFunctor adjustGraceXPos(doc);
    this->Process(adjustGraceXPos);

    // Adjust the spacing of clef changes since they are skipped in AdjustXPos
    // Look at each clef change and  move them to the left and add space if necessary
    AdjustClefChangesFunctor adjustClefChanges(doc);
    this->Process(adjustClefChanges);

    // We need to populate processing lists for processing the document by Layer (for matching @tie) and
    // by Verse (for matching syllable connectors)
    InitProcessingListsFunctor initProcessingLists;
    this->Process(initProcessingLists);

    const std::list<AdjustSylSpacingFunctor> sylSpacings
        = this->AdjustSylSpacingByVerse(initProcessingLists.GetVerseTree(), doc, countLines);

    AdjustHarmGrpsSpacingFunctor adjustHarmGrpsSpacing(doc);
    this->Process(adjustHarmGrpsSpacing);

    // Adjust the arpeg
    AdjustArpegFunctor adjustArpeg(doc);
    this->Process(adjustArpeg);

    // Adjust the tempo
    AdjustTempoFunctor adjustTempo(doc);
    this->Process(adjustTempo);

    // Adjust the position of the tuplets
    AdjustTupletsXFunctor adjustTupletsX(doc);
    this->Process(adjustTupletsX);

    // Prevent a margin overflow, only as far as each line has room where lines are broken to the page's width
    // (MuseNote RC240): the lines' widths first, as AlignMeasuresFunctor sums them
    AlignMeasuresFunctor alignMeasuresBefore(doc);
    this->Process(alignMeasuresBefore);
    AdjustXOverflowFunctor adjustXOverflow(doc->GetDrawingUnit(100));
    if ((doc->GetOptions()->m_breaks.GetValue() != BREAKS_none) && !doc->GetOptions()->m_adjustPageWidth.GetValue()) {
        adjustXOverflow.SetLineWidth(doc->m_drawingPageContentWidth);
    }
    this->Process(adjustXOverflow);

    // Adjust measure X position
    AlignMeasuresFunctor alignMeasures(doc);
    this->Process(alignMeasures);

    // The room each measure takes on a line for its first syllables, with all that the layout gave it (MuseNote RC239,
    // RC470)
    for (const AdjustSylSpacingFunctor &sylSpacing : sylSpacings) {
        sylSpacing.RecordSylRooms();
    }
}

bool Page::LayOutHorizontallyWithCache(bool restore)
{
    Doc *doc = vrv_cast<Doc *>(this->GetFirstAncestor(DOC));
    assert(doc);

    // Drawing a page creates the alignments again, so create them again for this page before restoring them
    if (restore) this->ResetAligners();

    CacheHorizontalLayoutFunctor cacheHorizontalLayout(doc);
    cacheHorizontalLayout.SetRestore(restore);
    this->Process(cacheHorizontalLayout);

    return !cacheHorizontalLayout.HasMismatch();
}

void Page::LayOutVertically()
{
    Doc *doc = vrv_cast<Doc *>(this->GetFirstAncestor(DOC));
    assert(doc);

    // Make sure we have the correct page size
    assert(doc->CheckPageSize(this));

    // Reset the vertical alignment
    ResetVerticalAlignmentFunctor resetVerticalAlignment;
    this->Process(resetVerticalAlignment);

    CalcLedgerLinesFunctor calcLedgerLines(doc);
    this->Process(calcLedgerLines);

    // Align the content of the page using system aligners
    // After this:
    // - each Staff object will then have its StaffAlignment pointer initialized
    AlignVerticallyFunctor alignVertically(doc);
    this->Process(alignVertically);

    // Render it for filling the bounding box
    View view;
    BBoxDeviceContext bBoxDC(&view, 0, 0);
    view.SetDoc(doc);
    // Do not do the layout in this view - otherwise we will loop...
    view.SetPage(this, false);
    view.DrawCurrentPage(&bBoxDC, false);

    // Adjust the position of outside articulations with slurs end and start positions
    AdjustArticWithSlursFunctor adjustArticWithSlurs(doc);
    this->Process(adjustArticWithSlurs);

    // Adjust the position of the beams in regards of layer elements
    AdjustBeamsFunctor adjustBeams(doc);
    this->Process(adjustBeams);

    // Adjust the position of the tuplets
    AdjustTupletsYFunctor adjustTupletsY(doc);
    this->Process(adjustTupletsY);

    // Adjust the position of the slurs
    AdjustSlursFunctor adjustSlurs(doc);
    this->Process(adjustSlurs);

    // At this point slurs must not be reinitialized, otherwise the adjustment we just did was in vain
    view.SetSlurHandling(SlurHandling::Drawing);
    view.SetPage(this, false);
    view.DrawCurrentPage(&bBoxDC, false);

    // Adjust the position of tuplets by slurs
    AdjustTupletWithSlursFunctor adjustTupletWithSlurs(doc);
    this->Process(adjustTupletWithSlurs);

    // Fill the arrays of bounding boxes (above and below) for each staff alignment for which the box overflows.
    CalcBBoxOverflowsFunctor calcBBoxOverflows(doc);
    this->Process(calcBBoxOverflows);

    // Adjust the positioners of floating elements (slurs, hairpin, dynam, etc)
    AdjustFloatingPositionersFunctor adjustFloatingPositioners(doc);
    this->Process(adjustFloatingPositioners);

    // Adjust the overlap of the staff alignments by looking at the overflow bounding boxes
    AdjustStaffOverlapFunctor adjustStaffOverlap(doc);
    this->Process(adjustStaffOverlap);

    // Set the Y position of each StaffAlignment
    // Adjust the Y shift to make sure there is a minimal space (staffMargin) between each staff
    AdjustYPosFunctor adjustYPos(doc);
    this->Process(adjustYPos);

    // Adjust the positioners of floating elements placed between staves
    AdjustFloatingPositionersBetweenFunctor adjustFloatingPositionersBetween(doc);
    this->Process(adjustFloatingPositionersBetween);

    AdjustCrossStaffYPosFunctor adjustCrossStaffYPos(doc);
    this->Process(adjustCrossStaffYPos);

    // Redraw are re-adjust the position of the slurs when we have cross-staff ones
    if (adjustSlurs.HasCrossStaffSlurs()) {
        view.SetSlurHandling(SlurHandling::Initialize);
        view.SetPage(this, false);
        view.DrawCurrentPage(&bBoxDC, false);
        this->Process(adjustSlurs);
    }

    if (this->GetHeader()) {
        this->GetHeader()->AdjustRunningElementYPos();
    }

    if (this->GetFooter()) {
        this->GetFooter()->AdjustRunningElementYPos();
    }

    // Adjust system Y position
    AlignSystemsFunctor alignSystems(doc);
    alignSystems.SetShift(doc->m_drawingPageContentHeight);
    alignSystems.SetSystemSpacing(doc->GetOptions()->m_spacingSystem.GetValue() * doc->GetDrawingUnit(100));
    this->Process(alignSystems);
}

namespace {

// A line's words are set no smaller than two fifths of their size (the owner's choice, 2026-11-24), and its harms
// alike (2026-11-27): where they cannot fit even then, JustifyHorizontally squeezes the line, as before
constexpr double MIN_LYRIC_SCALE = 0.4;

// The nearest a squeeze may bring two harms of a line, of the two units AdjustHarmGrpsSpacingFunctor sets between them:
// 100, the gap under which MuseNote's W200 reads two chord symbols as one (the owner's choice, 2026-11-27)
constexpr int MIN_HARM_GAP = 100;

// The lowest ratio JustifyXFunctor may squeeze a system by and keep each word clear of the next, and each hyphen its
// dash (MuseNote RC211): 0 when the system has no two words to close
double SafeSqueezeRatio(System *system, Doc *doc)
{
    // The syllables of each line of verses: a staff's side and verse number (as AdjustSylSpacingFunctor spaces them)
    std::map<std::tuple<int, bool, int>, std::vector<Syl *>> lines;
    ListOfObjects syls = system->FindAllDescendantsByType(SYL);
    for (Object *object : syls) {
        Syl *syl = vrv_cast<Syl *>(object);
        const Staff *staff = vrv_cast<const Staff *>(syl->GetFirstAncestor(STAFF));
        const Verse *verse = vrv_cast<const Verse *>(syl->GetFirstAncestor(VERSE));
        if (!staff || !verse || !syl->HasContentHorizontalBB()) continue;
        lines[{ staff->GetN(), verse->GetPlace() == STAFFREL_above, verse->GetN() }].push_back(syl);
    }
    double safe = 0.0;
    for (auto &[line, lineSyls] : lines) {
        std::stable_sort(lineSyls.begin(), lineSyls.end(),
            [](const Syl *syl1, const Syl *syl2) { return (syl1->GetContentLeft() < syl2->GetContentLeft()); });
        for (int i = 0; i + 1 < (int)lineSyls.size(); ++i) {
            Syl *syl = lineSyls.at(i);
            const Syl *next = lineSyls.at(i + 1);
            // JustifyXFunctor moves the notes; a syllable keeps its place by its note
            const LayerElement *note = syl->GetStart();
            const LayerElement *nextNote = next->GetStart();
            if (!note || !nextNote) continue;
            const int span = nextNote->GetDrawingX() - note->GetDrawingX();
            if (span <= 0) continue;
            const int staffSize = vrv_cast<const Staff *>(syl->GetFirstAncestor(STAFF))->m_drawingStaffSize;
            const int minGap = ((syl->GetWordpos() == sylLog_WORDPOS_i) || (syl->GetWordpos() == sylLog_WORDPOS_m))
                ? syl->CalcHyphenLength(doc, staffSize)
                : 0;
            const int gap = next->GetContentLeft() - syl->GetContentRight();
            safe = std::max(safe, 1.0 - (double)(gap - minGap) / (double)span);
        }
    }
    return std::min(safe, 1.0);
}

// The lowest ratio JustifyXFunctor may squeeze a system by and keep each harm MIN_HARM_GAP from the next (MuseNote
// W200, RC211): 0 when the system has no two harms to close
double SafeHarmSqueezeRatio(System *system)
{
    // The harms of each row, a grp drawn on one side of a staff, as AdjustHarmGrpsSpacingFunctor spaces them; a blank
    // one draws nothing (MuseNote RC226, RC500)
    std::map<std::tuple<int, data_STAFFREL, const StaffAlignment *>, std::vector<const FloatingPositioner *>> rows;
    ListOfObjects harms = system->FindAllDescendantsByType(HARM);
    for (Object *object : harms) {
        Harm *harm = vrv_cast<Harm *>(object);
        if (!harm->GetStart() || (harm->GetDrawingGrpId() == 0)) continue;
        ArrayOfFloatingPositioners positioners;
        system->m_systemAligner.FindAllPositionerPointingTo(&positioners, harm);
        for (const FloatingPositioner *positioner : positioners) {
            if (!positioner->HasContentBB() || (positioner->GetContentX2() <= positioner->GetContentX1())) continue;
            rows[{ harm->GetDrawingGrpId(), positioner->GetDrawingPlace(), positioner->GetAlignment() }].push_back(
                positioner);
        }
    }
    double safe = 0.0;
    for (auto &[row, positioners] : rows) {
        std::stable_sort(positioners.begin(), positioners.end(),
            [](const FloatingPositioner *positioner1, const FloatingPositioner *positioner2) {
                return (positioner1->GetContentLeft() < positioner2->GetContentLeft());
            });
        for (int i = 0; i + 1 < (int)positioners.size(); ++i) {
            const FloatingPositioner *positioner = positioners.at(i);
            const FloatingPositioner *next = positioners.at(i + 1);
            // JustifyXFunctor moves the notes; a harm keeps its place by its start, and harms of one start move
            // together
            const LayerElement *start = vrv_cast<const Harm *>(positioner->GetObject())->GetStart();
            const LayerElement *nextStart = vrv_cast<const Harm *>(next->GetObject())->GetStart();
            const int span = nextStart->GetDrawingX() - start->GetDrawingX();
            if (span <= 0) continue;
            const int gap = next->GetContentLeft() - positioner->GetContentRight();
            safe = std::max(safe, 1.0 - (double)(gap - MIN_HARM_GAP) / (double)span);
        }
    }
    return std::min(safe, 1.0);
}

// The harms of a system and where its line ends, against its last barline: each harm by its start (JustifyXFunctor
// moves the notes; a harm keeps its place by its start) and its right (MuseNote W212)
struct HarmEnds {
    int lineEnd = 0;
    std::vector<std::pair<int, int>> harms;
};

HarmEnds CalcHarmEnds(System *system)
{
    HarmEnds ends;
    const Measure *last = vrv_cast<const Measure *>(system->GetLast(MEASURE));
    if (!last) return ends;
    ends.lineEnd = last->GetDrawingX() + last->GetRightBarLineXRel();
    ListOfObjects harms = system->FindAllDescendantsByType(HARM);
    for (Object *object : harms) {
        Harm *harm = vrv_cast<Harm *>(object);
        if (!harm->GetStart() || (harm->GetDrawingGrpId() == 0)) continue;
        ArrayOfFloatingPositioners positioners;
        system->m_systemAligner.FindAllPositionerPointingTo(&positioners, harm);
        for (const FloatingPositioner *positioner : positioners) {
            if (!positioner->HasContentBB() || (positioner->GetContentX2() <= positioner->GetContentX1())) continue;
            ends.harms.push_back({ harm->GetStart()->GetDrawingX(), positioner->GetContentRight() });
        }
    }
    return ends;
}

// The lowest ratio JustifyXFunctor may squeeze a system by and keep each of its harms inside the line (MuseNote
// W212): 0 when it has none
double SafeHarmEndRatio(const HarmEnds &ends)
{
    double safe = 0.0;
    for (const auto &[start, right] : ends.harms) {
        const int span = ends.lineEnd - start;
        if (span <= 0) continue;
        safe = std::max(safe, 1.0 - (double)(ends.lineEnd - right) / (double)span);
    }
    return std::min(safe, 1.0);
}

// The factor a system's harms are set smaller by for the system to fit its line, [excess] too wide: the room past its
// last barline that its furthest harm takes (AdjustHarmGrpsSpacingFunctor::VisitSystemEnd) shrinks with that harm
// (MuseNote W212); 0 to 1
double HarmEndScale(const HarmEnds &ends, int excess)
{
    const auto furthest = std::max_element(ends.harms.begin(), ends.harms.end(),
        [](const std::pair<int, int> &harm1, const std::pair<int, int> &harm2) { return harm1.second < harm2.second; });
    if (furthest == ends.harms.end()) return 1.0;
    const int extent = furthest->second - furthest->first;
    if (extent <= 0) return 1.0;
    return std::max(0.0, 1.0 - (double)excess / (double)extent);
}

} // namespace

void Page::FitHorizontally()
{
    Doc *doc = vrv_cast<Doc *>(this->GetFirstAncestor(DOC));
    assert(doc);

    if ((doc->GetOptions()->m_breaks.GetValue() == BREAKS_none) || doc->GetOptions()->m_noJustification.GetValue()
        || doc->GetOptions()->m_adjustPageWidth.GetValue()) {
        return;
    }

    ListOfObjects systems = this->FindAllDescendantsByType(SYSTEM, false, 1);
    // Each system's width when last laid out; the systems whose words or harms are being set smaller; and the systems
    // left to JustifyHorizontally
    std::map<const System *, int> laidOutWidths;
    std::set<const System *> textSmaller;
    std::set<const System *> settled;
    for (int pass = 0; pass < 8; ++pass) {
        bool again = false;
        for (Object *object : systems) {
            System *system = vrv_cast<System *>(object);
            assert(system);
            if (settled.count(system)) continue;
            const double ratio = system->GetJustificationRatio(doc);
            if (ratio >= 1.0) continue;
            // A squeeze that keeps the words apart, and the harms MIN_HARM_GAP apart (MuseNote W200), is left to
            // JustifyHorizontally, as before
            const double wordsSafe = SafeSqueezeRatio(system, doc);
            // ...and, on a line the breaker counted wider than the page, which no break can shorten, keeps each harm
            // inside the line (MuseNote W212)
            const HarmEnds harmEnds = system->m_castOffOverfull ? CalcHarmEnds(system) : HarmEnds();
            const double harmsSqueezeSafe = SafeHarmSqueezeRatio(system);
            const double harmsEndSafe = SafeHarmEndRatio(harmEnds);
            const double harmsSafe = std::max(harmsSqueezeSafe, harmsEndSafe);
            if (ratio >= std::max(wordsSafe, harmsSafe)) continue;
            const int width = system->m_drawingTotalWidth;
            const auto laidOut = laidOutWidths.find(system);
            // The notes tighter while that narrows the system by a hundredth at least
            const bool narrowed
                = (laidOut == laidOutWidths.end()) || (laidOut->second - width > laidOut->second / 100);
            // Then the words, or the harms, smaller where the squeeze would still close them: each to two fifths
            const bool wordsToSet = (ratio < wordsSafe) && system->FindDescendantByType(SYL)
                && (system->m_drawingLyricScale > MIN_LYRIC_SCALE);
            const bool harmsToSet = (ratio < harmsSafe) && (system->m_drawingHarmScale > MIN_LYRIC_SCALE);
            if (!textSmaller.count(system) && narrowed) {
                system->m_drawingSpacingFactor *= ratio;
            }
            else if (!wordsToSet && !harmsToSet) {
                // Nothing to set smaller, or at two fifths already: JustifyHorizontally squeezes it, as before
                settled.insert(system);
                continue;
            }
            else {
                // Smaller words, and smaller harms, open the gaps between them, whether or not the system narrows
                textSmaller.insert(system);
                if (wordsToSet) {
                    system->m_drawingLyricScale = std::max(MIN_LYRIC_SCALE, system->m_drawingLyricScale * ratio);
                }
                if (harmsToSet) {
                    // By the squeeze, where two would come too close; where one would end past the line, by as much
                    // as the system is too wide (MuseNote W212)
                    double factor = (ratio < harmsSqueezeSafe) ? ratio : 1.0;
                    if (ratio < harmsEndSafe) {
                        const int excess = system->m_systemLeftMar + system->m_systemRightMar + width
                            - doc->m_drawingPageContentWidth;
                        factor = std::min(factor, HarmEndScale(harmEnds, excess));
                    }
                    system->m_drawingHarmScale = std::max(MIN_LYRIC_SCALE, system->m_drawingHarmScale * factor);
                }
            }
            laidOutWidths[system] = width;
            again = true;
        }
        if (!again) break;
        this->LayOutHorizontally();
    }
}

void Page::JustifyHorizontally()
{
    Doc *doc = vrv_cast<Doc *>(this->GetFirstAncestor(DOC));
    assert(doc);

    if ((doc->GetOptions()->m_breaks.GetValue() == BREAKS_none) || doc->GetOptions()->m_noJustification.GetValue()) {
        return;
    }

    // Make sure we have the correct page size
    assert(doc->CheckPageSize(this));

    if ((doc->GetOptions()->m_adjustPageWidth.GetValue())) {
        doc->m_drawingPageContentWidth = this->GetContentWidth();
        doc->m_drawingPageWidth
            = doc->m_drawingPageContentWidth + doc->m_drawingPageMarginLeft + doc->m_drawingPageMarginRight;
    }
    else {
        // Justify X position
        JustifyXFunctor justifyX(doc);
        justifyX.SetSystemFullWidth(doc->m_drawingPageContentWidth);
        this->Process(justifyX);
    }
}

void Page::JustifyVertically()
{
    Doc *doc = vrv_cast<Doc *>(this->GetFirstAncestor(DOC));
    assert(doc);

    // Make sure we have the correct page size
    assert(doc->CheckPageSize(this));

    // Nothing to justify
    if (m_drawingJustifiableHeight <= 0 || m_justificationSum <= 0) {
        return;
    }

    // Vertical justification is not enabled
    if (!doc->GetOptions()->m_justifyVertically.GetValue()) {
        return;
    }

    this->ReduceJustifiableHeight(doc);

    // Justify Y position
    JustifyYFunctor justifyY(doc);
    justifyY.SetJustificationSum(m_justificationSum);
    justifyY.SetSpaceToDistribute(m_drawingJustifiableHeight);
    this->Process(justifyY);

    if (!justifyY.GetShiftForStaff().empty()) {
        // Adjust cross staff content which is displaced through vertical justification
        JustifyYAdjustCrossStaffFunctor justifyYAdjustCrossStaff(doc);
        justifyYAdjustCrossStaff.SetShiftForStaff(justifyY.GetShiftForStaff());
        this->Process(justifyYAdjustCrossStaff);
    }
}

void Page::ReduceJustifiableHeight(const Doc *doc)
{
    const Pages *pages = doc->GetPages();
    assert(pages);

    double maxRatio = doc->GetOptions()->m_justificationMaxVertical.GetValue();
    // Special handling for justification of last page
    if (pages->GetLast() == this) {
        const System *firstSystem = vrv_cast<const System *>(this->GetFirst(SYSTEM));
        const System *lastSystem = vrv_cast<const System *>(this->GetLast(SYSTEM));
        if (firstSystem && lastSystem) {
            const int usedDrawingHeight
                = firstSystem->GetDrawingY() - lastSystem->GetDrawingY() + lastSystem->GetHeight();
            maxRatio *= (double)usedDrawingHeight / (double)doc->m_drawingPageHeight;
        }
    }

    m_drawingJustifiableHeight = std::min<int>(doc->m_drawingPageHeight * maxRatio, m_drawingJustifiableHeight);
}

void Page::LayOutPitchPos()
{
    Doc *doc = vrv_cast<Doc *>(this->GetFirstAncestor(DOC));
    assert(doc);

    // Make sure we have the correct page size
    assert(doc->CheckPageSize(this));

    // Set the pitch / pos alignment
    CalcAlignmentPitchPosFunctor calcAlignmentPitchPos(doc);
    this->Process(calcAlignmentPitchPos);

    CalcStemFunctor calcStem(doc);
    this->Process(calcStem);

    CalcLedgerLinesFunctor calcLedgerLines(doc);
    this->Process(calcLedgerLines);
}

int Page::GetContentHeight() const
{
    const Doc *doc = vrv_cast<const Doc *>(this->GetFirstAncestor(DOC));
    assert(doc);

    // Make sure we have the correct page size
    assert(doc->CheckPageSize(this));

    if (!this->GetChildCount()) {
        return 0;
    }

    const System *last = vrv_cast<const System *>(this->GetLast(SYSTEM));
    assert(last);
    int height = doc->m_drawingPageContentHeight - last->GetDrawingYRel() + last->GetHeight();

    if (this->GetFooter()) {
        height += this->GetFooter()->GetTotalHeight(doc);
    }

    return height;
}

int Page::GetContentWidth() const
{
    const Doc *doc = vrv_cast<const Doc *>(this->GetFirstAncestor(DOC));
    assert(doc);
    // in non debug
    if (!doc) return 0;

    // Make sure we have the correct page size
    assert(doc->CheckPageSize(this));

    int maxWidth = 0;
    for (const Object *child : this->GetChildren()) {
        const System *system = dynamic_cast<const System *>(child);
        if (system) {
            // we include the left margin and the right margin
            int systemWidth = system->m_drawingTotalWidth + system->m_systemLeftMar + system->m_systemRightMar;
            maxWidth = std::max(systemWidth, maxWidth);
        }
    }
    // For avoiding unused variable warning in non debug mode
    doc = NULL;

    return maxWidth;
}

std::list<AdjustSylSpacingFunctor> Page::AdjustSylSpacingByVerse(const IntTree &verseTree, Doc *doc, bool countLines)
{
    std::list<AdjustSylSpacingFunctor> sylSpacings;
    if (verseTree.child.empty()) return sylSpacings;

    // Same for the lyrics, but line by line since Syl are TimeSpanningInterface elements for handling connectors. A
    // line is a staff's side and verse number, every voice of the staff together: spaced voice by voice, the verses
    // of two voices drawn on one line ran into each other (MuseNote RC205). Each line is given what the walk of the
    // page filtered to it met, from one walk that records it (a walk for each verse took seconds for a token of 3,000
    // words: MuseNote RC92)
    RecordSylSpacingFunctor recordSylSpacing;
    this->Process(recordSylSpacing);
    for (const RecordSylSpacingFunctor::Line &line : recordSylSpacing.GetLines()) {
        AdjustSylSpacingFunctor &adjustSylSpacing = sylSpacings.emplace_back(doc);
        adjustSylSpacing.SetLine(line);
        adjustSylSpacing.SetCountLines(countLines);
        recordSylSpacing.Replay(line, adjustSylSpacing);
    }
    return sylSpacings;
}

//----------------------------------------------------------------------------
// Functor methods
//----------------------------------------------------------------------------

FunctorCode Page::Accept(Functor &functor)
{
    return functor.VisitPage(this);
}

FunctorCode Page::Accept(ConstFunctor &functor) const
{
    return functor.VisitPage(this);
}

FunctorCode Page::AcceptEnd(Functor &functor)
{
    return functor.VisitPageEnd(this);
}

FunctorCode Page::AcceptEnd(ConstFunctor &functor) const
{
    return functor.VisitPageEnd(this);
}

} // namespace vrv
