/////////////////////////////////////////////////////////////////////////////
// Name:        timestamp.h
// Author:      Laurent Pugin
// Created:     2016
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#ifndef __VRV_TIMESTAMP_H__
#define __VRV_TIMESTAMP_H__

#include "layerelement.h"

namespace vrv {

//----------------------------------------------------------------------------
// TimestampAttr
//----------------------------------------------------------------------------

class TimestampAttr : public LayerElement {
public:
    /**
     * @name Constructors, destructors, and other standard methods
     * Reset method reset all attribute classes
     */
    ///@{
    TimestampAttr();
    virtual ~TimestampAttr();
    void Reset() override;
    std::string GetClassName() const override { return "timestampAttr"; }
    ///@}

    /**
     * @name Setter and getter for the timestamp actual duration position.
     * The actual duration position is the timestamp position - 1.0.
     */
    ///@{
    double GetActualDurPos() const { return m_actualDurPos; }
    void SetDrawingPos(double pos) { m_actualDurPos = pos; }
    ///@}

    /**
     * @name The meter unit the timestamp is filed with, and the staff whose unit times it (MuseNote RC277). A beat is
     * in the meter of its mark's staff (MEI's @tstamp): after the first beat, one beat of staves of different units
     * is two timestamps. Up to the first beat a place is the same on every staff: no unit (DURATION_NONE) and no
     * staff (VRV_UNSET), and the measure's unit times it.
     */
    ///@{
    data_DURATION GetFilingUnit() const { return m_filingUnit; }
    int GetTimingStaffN() const { return m_timingStaffN; }
    void SetFiling(data_DURATION filingUnit, int timingStaffN)
    {
        m_filingUnit = filingUnit;
        m_timingStaffN = timingStaffN;
    }
    ///@}

    /**
     * Returns the duration (in Fraction) for the Timestamp.
     */
    Fraction GetTimestampAttrAlignmentDuration(data_DURATION meterUnit) const;

    /**
     * The time from its measure's start of a place [pos] beats after the first (MEI's @tstamp less 1) in a meter of
     * [meterUnit]: a timestamp's (GetTimestampAttrAlignmentDuration), and a mark's in the order of play, which is
     * worked out before any timestamp is made (MuseNote RC281)
     */
    static Fraction GetAlignmentDurationAt(double pos, data_DURATION meterUnit);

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
    /** The actual duration postion where 0.0 correspond to the first beat and -1.0 the beginning of the measure */
    double m_actualDurPos;
    /** The meter unit it is filed with, DURATION_NONE up to the first beat */
    data_DURATION m_filingUnit;
    /** The staff whose meter unit times it, VRV_UNSET up to the first beat */
    int m_timingStaffN;
};

} // namespace vrv

#endif
