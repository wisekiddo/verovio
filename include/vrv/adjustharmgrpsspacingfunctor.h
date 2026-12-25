/////////////////////////////////////////////////////////////////////////////
// Name:        adjustharmgrpsspacingfunctor.h
// Author:      David Bauer
// Created:     2023
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#ifndef __VRV_ADJUSTHARMGRPSSPACINGFUNCTOR_H__
#define __VRV_ADJUSTHARMGRPSSPACINGFUNCTOR_H__

#include "functor.h"

namespace vrv {

//----------------------------------------------------------------------------
// AdjustHarmGrpsSpacingFunctor
//----------------------------------------------------------------------------

/**
 * This class adjusts the horizontal position of harms by groups in order to avoid overlapping.
 */
class AdjustHarmGrpsSpacingFunctor : public DocFunctor {
public:
    /**
     * @name Constructors, destructors
     */
    ///@{
    AdjustHarmGrpsSpacingFunctor(Doc *doc);
    virtual ~AdjustHarmGrpsSpacingFunctor() = default;
    ///@}

    /*
     * Abstract base implementation
     */
    bool ImplementsEndInterface() const override { return true; }

    /*
     * Functor interface
     */
    ///@{
    FunctorCode VisitHarm(Harm *harm) override;
    FunctorCode VisitMeasureEnd(Measure *measure) override;
    FunctorCode VisitSystem(System *system) override;
    FunctorCode VisitSystemEnd(System *system) override;
    ///@}

protected:
    //
private:
    /**
     * Space a harm from the one before it in time, or keep it with the harms of its place (MuseNote RC226)
     */
    void AdjustHarmSpacing(Harm *harm);

public:
    //
private:
    // The rows of harms in the system, each a grpId on one side of the staff: a harm above it and one below never meet
    // (MuseNote RC500)
    std::vector<std::pair<int, data_STAFFREL>> m_rows;
    // The current row (grpId 0 for the first pass)
    std::pair<int, data_STAFFREL> m_currentRow;
    // The adjustment tuples (Alignment start|Alignment end|distance)
    ArrayOfAdjustmentTuples m_overlappingHarm;
    // The previous harm positioner (if any)
    FloatingPositioner *m_previousHarmPositioner;
    // The previous harm start (if any)
    LayerElement *m_previousHarmStart;
    // The previous measure (if any)
    Measure *m_previousMeasure;
    // The measures ended since the previous harm, its own first: the next harm stands their widths from it, the
    // measures not aligned yet (MuseNote RC226)
    std::vector<Measure *> m_previousMeasures;
    // The current system
    System *m_currentSystem;
    // The harms of the current grp in the current measure, spaced at its end in the order of time (MuseNote RC226)
    std::vector<Harm *> m_measureHarms;
    // The positioners of the harms at the previous harm's place, drawn one after the other where they meet (MuseNote
    // RC225)
    std::vector<FloatingPositioner *> m_placePositioners;
};

} // namespace vrv

#endif // __VRV_ADJUSTHARMGRPSSPACINGFUNCTOR_H__
