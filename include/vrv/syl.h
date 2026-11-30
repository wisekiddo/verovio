/////////////////////////////////////////////////////////////////////////////
// Name:        syl.h
// Author:      Laurent Pugin
// Created:     2014
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#ifndef __VRV_SYL_H__
#define __VRV_SYL_H__

#include "atts_shared.h"
#include "facsimileinterface.h"
#include "layerelement.h"
#include "offsetinterface.h"
#include "timeinterface.h"

namespace vrv {

class Note;
class TextElement;

//----------------------------------------------------------------------------
// Syl
//----------------------------------------------------------------------------

/**
 * Syl is a TimeSpanningInterface for managing syllable connectors. This means
 * that TimeSpanningInterface attributes will not be read from the MEI but
 * pointers will be populated in the PrepareLyricsFunctor.
 */

class Syl : public LayerElement,
            public TextListInterface,
            public OffsetInterface,
            public TimeSpanningInterface,
            public AttLang,
            public AttTypography,
            public AttSylLog {
public:
    /**
     * @name Constructors, destructors, and other standard methods
     * Reset method resets all attribute classes
     */
    ///@{
    Syl();
    virtual ~Syl();
    Object *Clone() const override { return new Syl(*this); }
    void Reset() override;
    std::string GetClassName() const override { return "syl"; }
    ///@}

    /** Override the method since it is align to the staff */
    bool IsRelativeToStaff() const override { return true; }

    /**
     * @name Getter to interfaces
     */
    ///@{
    OffsetInterface *GetOffsetInterface() override { return vrv_cast<OffsetInterface *>(this); }
    const OffsetInterface *GetOffsetInterface() const override { return vrv_cast<const OffsetInterface *>(this); }
    TimePointInterface *GetTimePointInterface() override { return vrv_cast<TimePointInterface *>(this); }
    const TimePointInterface *GetTimePointInterface() const override
    {
        return vrv_cast<const TimePointInterface *>(this);
    }
    TimeSpanningInterface *GetTimeSpanningInterface() override { return vrv_cast<TimeSpanningInterface *>(this); }
    const TimeSpanningInterface *GetTimeSpanningInterface() const override
    {
        return vrv_cast<const TimeSpanningInterface *>(this);
    }
    ///@}

    /**
     * Add an element (text, rend. etc.) to a syl.
     * Only supported elements will be actually added to the child list.
     */
    bool IsSupportedChild(ClassId classId) override;

    /**
     * Calculate the hyphen length using the text font
     */
    int CalcHyphenLength(Doc *doc, int staffSize);

    /**
     * The scale the syllable's system sets its text at: 1.0, but where a line's words cannot fit at full size
     * (MuseNote RC211, System::m_drawingLyricScale). Word gaps, hyphens and their lines keep their size: at two
     * fifths, a line squeezed as before keeps the room between its words.
     */
    double GetDrawingLyricScale() const;

    /**
     * Calculate the spacing needed depending on the @worpos and @con
     */
    int CalcConnectorSpacing(Doc *doc, int staffSize);

    int GetDrawingWidth() const;
    int GetDrawingHeight() const;

    /** Store and retrieve the actual glyph-ink bounds calculated while drawing the syllable text. */
    void SetDrawingTextInkBounds(int top, int bottom)
    {
        m_drawingTextInkTop = top;
        m_drawingTextInkBottom = bottom;
        m_hasDrawingTextInkBounds = true;
    }
    void ResetDrawingTextInkBounds()
    {
        m_hasDrawingTextInkBounds = false;
        m_hasDrawingConnectorInkBounds = false;
    }
    bool HasDrawingTextInkBounds() const { return m_hasDrawingTextInkBounds; }
    int GetDrawingTextInkTop() const { return m_drawingTextInkTop; }
    int GetDrawingTextInkBottom() const { return m_drawingTextInkBottom; }

    /**
     * The ink bounds of the connector's mark (@con="b"), stored when drawing it: it is drawn with no box of its own,
     * and the syllable's box covers it too (MuseNote RC203)
     */
    void SetDrawingConnectorInkBounds(int left, int right, int top, int bottom)
    {
        m_drawingConnectorInkLeft = left;
        m_drawingConnectorInkRight = right;
        m_drawingConnectorInkTop = top;
        m_drawingConnectorInkBottom = bottom;
        m_hasDrawingConnectorInkBounds = true;
    }
    bool HasDrawingConnectorInkBounds() const { return m_hasDrawingConnectorInkBounds; }
    int GetDrawingConnectorInkLeft() const { return m_drawingConnectorInkLeft; }
    int GetDrawingConnectorInkRight() const { return m_drawingConnectorInkRight; }
    int GetDrawingConnectorInkTop() const { return m_drawingConnectorInkTop; }
    int GetDrawingConnectorInkBottom() const { return m_drawingConnectorInkBottom; }

    /**
     * Return true when the syl has no textual content.
     */
    bool IsEmpty() const;

    //----------------//
    // Static methods //
    //----------------//

    /**
     * Adjust proportionally to the lyric size
     */
    static void AdjustToLyricSize(const Doc *doc, int &value);

    //----------//
    // Functors //
    //----------//

    /**
     * Interface for class functor visitation
     */
    ///@{
    FunctorCode Accept(Functor &functor) override;
    FunctorCode Accept(ConstFunctor &functor) const override;
    FunctorCode AcceptEnd(Functor &functor) override;
    FunctorCode AcceptEnd(ConstFunctor &functor) const override;
    ///@}

    /** Create a default zone for a syl based on syllable. */
    bool CreateDefaultZone(Doc *doc);

private:
    //
public:
    /**
     * The verse number with multiple verses
     * Value is 1 by default, set in PrepareLyrics
     */
    int m_drawingVerseN;
    /** The verse place (below by default) */
    data_STAFFREL m_drawingVersePlace;

    /**
     * A pointer to the next syllable of the word.
     * It is not set when the end of the lyric is not another syl but a note for extenders
     */
    Syl *m_nextWordSyl;

private:
    int m_drawingTextInkTop;
    int m_drawingTextInkBottom;
    bool m_hasDrawingTextInkBounds;
    int m_drawingConnectorInkLeft;
    int m_drawingConnectorInkRight;
    int m_drawingConnectorInkTop;
    int m_drawingConnectorInkBottom;
    bool m_hasDrawingConnectorInkBounds;
};

} // namespace vrv

#endif
