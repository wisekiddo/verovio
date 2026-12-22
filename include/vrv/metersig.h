/////////////////////////////////////////////////////////////////////////////
// Name:        metersig.h
// Author:      Laurent Pugin
// Created:     2014
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#ifndef __VRV_METERSIG_H__
#define __VRV_METERSIG_H__

#include "atts_externalsymbols.h"
#include "atts_shared.h"
#include "atts_visual.h"
#include "layerelement.h"

namespace vrv {

class ScoreDefInterface;

//----------------------------------------------------------------------------
// MeterSig
//----------------------------------------------------------------------------

/**
 * This class models the MEI <meterSig> element.
 */
class MeterSig : public LayerElement,
                 public AttColor,
                 public AttEnclosingChars,
                 public AttExtSymNames,
                 public AttMeterSigLog,
                 public AttMeterSigVis,
                 public AttTypography,
                 public AttVisibility {
public:
    /**
     * @name Constructors, destructors, and other standard methods
     * Reset method resets all attribute classes.
     */
    ///@{
    MeterSig();
    virtual ~MeterSig();
    Object *Clone() const override { return new MeterSig(*this); }
    void Reset() override;
    std::string GetClassName() const override { return "meterSig"; }
    ///@}

    /** Override the method since alignment is required */
    bool HasToBeAligned() const override { return true; }

    /** Override the method since check is required */
    bool IsScoreDefElement() const override { return (this->GetParent() && this->GetFirstAncestor(SCOREDEF)); }

    /** Evaluate additive meter counts */
    int GetTotalCount() const;

    /** Return the implicit unit according to the sym (if any, return 0 otherwise) */
    int GetSymImplicitUnit() const;

    /**
     * The length of a meter's beat, which the engine aligns it in, as a part of a whole note: 1 / @unit, "the beat unit,
     * that is, the bottom number of the meter signature" (MEI 5); a quarter for a meter without a unit or for none
     * (AlignHorizontallyFunctor). Each staff's timestamps are filed and timed in it (MuseNote RC277). (A unit was a note
     * value, up to a thirty-second: one that is none, the 3 of 6/3, or a 64, was counted in quarters. MuseNote RC292)
     */
    static Fraction GetAlignmentUnit(const MeterSig *meterSig)
    {
        return (meterSig && meterSig->HasUnit() && (meterSig->GetUnit() > 0)) ? Fraction(1, meterSig->GetUnit())
                                                                              : Fraction(1, 4);
    }

    /** Retrieves the symbol glyph */
    char32_t GetSymbolGlyph() const;

    /**
     * The same, with the resources given: for a meter that is in no document, as a staffDef's current meter in a copy
     * of a scoreDef (MuseNote RC216: GetDocResources finds none for it)
     */
    char32_t GetSymbolGlyph(const Resources *resources) const;

    /** Retrieve parentheses from the enclose attribute */
    std::pair<char32_t, char32_t> GetEnclosingGlyphs(bool smallGlpyh) const;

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

private:
    //
public:
    //
private:
    //
};

} // namespace vrv

#endif
