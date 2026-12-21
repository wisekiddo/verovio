/////////////////////////////////////////////////////////////////////////////
// Name:        timestamp.cpp
// Author:      Laurent Pugin
// Created:     2016
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#include "timestamp.h"

//----------------------------------------------------------------------------

#include <cassert>

//----------------------------------------------------------------------------

#include "functor.h"

namespace vrv {

//----------------------------------------------------------------------------
// TimestampAttr
//----------------------------------------------------------------------------

TimestampAttr::TimestampAttr() : LayerElement(TIMESTAMP_ATTR)
{
    this->Reset();
}

TimestampAttr::~TimestampAttr() {}

void TimestampAttr::Reset()
{
    LayerElement::Reset();

    m_actualDurPos = 0.0;
    m_filingUnit = DURATION_NONE;
    m_timingStaffN = VRV_UNSET;
}

Fraction TimestampAttr::GetTimestampAttrAlignmentDuration(data_DURATION meterUnit) const
{
    return GetAlignmentDurationAt(m_actualDurPos, meterUnit);
}

Fraction TimestampAttr::GetAlignmentDurationAt(double pos, data_DURATION meterUnit)
{
    Fraction duration(meterUnit);
    return (duration * Fraction(pos * DUR_MAX, DUR_MAX));
}

FunctorCode TimestampAttr::Accept(Functor &functor)
{
    return functor.VisitTimestamp(this);
}

FunctorCode TimestampAttr::Accept(ConstFunctor &functor) const
{
    return functor.VisitTimestamp(this);
}

FunctorCode TimestampAttr::AcceptEnd(Functor &functor)
{
    return functor.VisitTimestampEnd(this);
}

FunctorCode TimestampAttr::AcceptEnd(ConstFunctor &functor) const
{
    return functor.VisitTimestampEnd(this);
}

} // namespace vrv
