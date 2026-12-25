/////////////////////////////////////////////////////////////////////////////
// Name:        devicecontext.cpp
// Author:      Laurent Pugin
// Created:     2010
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#include "devicecontext.h"

//----------------------------------------------------------------------------

#include <algorithm>
#include <cassert>
#include <math.h>

//----------------------------------------------------------------------------

#include "boundingbox.h"
#include "doc.h"
#include "glyph.h"
#include "vrv.h"

namespace vrv {

void BezierCurve::SetControlSides(bool leftAbove, bool rightAbove)
{
    m_leftControlAbove = leftAbove;
    m_rightControlAbove = rightAbove;
}

void BezierCurve::Rotate(float angle, const Point &rotationPoint)
{
    p1 = BoundingBox::CalcPositionAfterRotation(p1, angle, rotationPoint);
    p2 = BoundingBox::CalcPositionAfterRotation(p2, angle, rotationPoint);
    c1 = BoundingBox::CalcPositionAfterRotation(c1, angle, rotationPoint);
    c2 = BoundingBox::CalcPositionAfterRotation(c2, angle, rotationPoint);
}

void BezierCurve::CalcInitialControlPointParams()
{
    const int dist = abs(p2.x - p1.x);
    this->SetControlOffset(dist / 3.0);
    this->SetControlHeight(0);
}

void BezierCurve::CalcInitialControlPointParams(const Doc *doc, float angle, int staffSize)
{
    // Note: For convex curves (both control points on the same side) we assume that the curve is rotated
    // such that p1.y == p2.y, but for curves with mixed curvature we assume that the curve is unrotated
    const int dist = abs(p2.x - p1.x);
    const int unit = doc->GetDrawingUnit(staffSize);

    // Initialize offset
    int offset = 0;
    if (m_leftControlAbove == m_rightControlAbove) {
        const double ratio = double(dist) / double(unit);
        double baseVal = (ratio > 4.0) ? 3.0 : 6.0;
        if ((ratio > 4.0) && (ratio < 32.0)) {
            // interpolate baseVal between 6.0 and 3.0
            baseVal = 8.0 - log2(ratio);
        }
        offset = dist / baseVal;
    }
    else {
        offset = dist / 12.0;
        offset = std::min(offset, 4 * unit);
    }

    m_leftControlOffset = offset;
    m_rightControlOffset = offset;

    // Initialize height
    int height = 0;
    if (m_leftControlAbove == m_rightControlAbove) {
        height = std::max<int>(dist / 5, 1.2 * unit);
        height = std::min(3 * unit, height);
        height *= doc->GetOptions()->m_slurCurveFactor.GetValue();
        height = std::min(height, 2 * doc->GetDrawingOctaveSize(staffSize));
        height = std::min<int>(height, 2 * offset * cos(angle));
    }
    else {
        height = std::max(std::abs(p2.y - p1.y), 4 * unit);
        height *= doc->GetOptions()->m_slurCurveFactor.GetValue();
    }
    this->SetControlHeight(height);
}

void BezierCurve::UpdateControlPointParams()
{
    m_leftControlOffset = c1.x - p1.x;
    m_rightControlOffset = p2.x - c2.x;
    int sign = m_leftControlAbove ? 1 : -1;
    m_leftControlHeight = sign * (c1.y - p1.y);
    sign = m_rightControlAbove ? 1 : -1;
    m_rightControlHeight = sign * (c2.y - p2.y);
}

void BezierCurve::UpdateControlPoints()
{
    c1.x = p1.x + m_leftControlOffset;
    c2.x = p2.x - m_rightControlOffset;
    int sign = m_leftControlAbove ? 1 : -1;
    c1.y = p1.y + sign * m_leftControlHeight;
    sign = m_rightControlAbove ? 1 : -1;
    c2.y = p2.y + sign * m_rightControlHeight;
}

std::pair<double, double> BezierCurve::EstimateCurveParamForControlPoints() const
{
    const double dist1 = BoundingBox::CalcDistance(p1, c1);
    const double dist2 = BoundingBox::CalcDistance(c1, c2);
    const double dist3 = BoundingBox::CalcDistance(c2, p2);
    const double distSum = dist1 + dist2 + dist3;
    if (distSum > 0.0) {
        return { dist1 / distSum, (dist1 + dist2) / distSum };
    }
    else {
        return { 0.0, 1.0 };
    }
}

//----------------------------------------------------------------------------
// DeviceContext
//----------------------------------------------------------------------------

DeviceContext::~DeviceContext()
{
    if (m_penStack.size() != 1) LogDebug("Pen stack should have only one pen");
    if (m_brushStack.size() != 1) LogDebug("Brush stack should have only one brush");
    if (!m_fontStack.empty()) LogDebug("Font stack should be empty");
}

const Resources *DeviceContext::GetResources(bool showWarning) const
{
    if (!m_resources && showWarning) LogWarning("Requested resources unavailable.");
    return m_resources;
}

void DeviceContext::SetViewBoxFactor(double ppuFactor)
{
    m_viewBoxFactor = double(DEFINITION_FACTOR) / ppuFactor;
}

void DeviceContext::SetPen(int width, PenStyle style, int dashLength, int gapLength, LineCapStyle lineCap,
    LineJoinStyle lineJoin, float opacity, int color)
{
    switch (style) {
        case PEN_SOLID: break;
        case PEN_DOT:
            dashLength = dashLength ? dashLength : 1;
            gapLength = gapLength ? gapLength : width * 3;
            break;
        case PEN_LONG_DASH:
            dashLength = dashLength ? dashLength : width * 4;
            gapLength = gapLength ? gapLength : width * 3;
            break;
        case PEN_SHORT_DASH:
            dashLength = dashLength ? dashLength : width * 2;
            gapLength = gapLength ? gapLength : width * 3;
            break;
        default: break; // solid brush by default
    }

    m_penStack.push(Pen(width, style, dashLength, gapLength, lineCap, lineJoin, opacity, color));
}

void DeviceContext::SetBrush(float opacity, int color)
{
    m_brushStack.push(Brush(opacity, color));
}

void DeviceContext::SetFont(FontInfo *font)
{
    // If we have a previous font on the stack and the new font has not size,
    // pass it because we need a font size in all cases
    if ((m_fontStack.size() > 0) && (font->GetPointSize() == 0)) {
        font->SetPointSize(m_fontStack.top()->GetPointSize());
    }
    m_fontStack.push(font);
}

FontInfo *DeviceContext::GetFont()
{
    assert(!m_fontStack.empty());
    return m_fontStack.top();
}

void DeviceContext::ResetPen()
{
    m_penStack.pop();
}

void DeviceContext::ResetBrush()
{
    m_brushStack.pop();
}

void DeviceContext::ResetFont()
{
    m_fontStack.pop();
}

void DeviceContext::DeactivateGraphic()
{
    assert(!m_isDeactivatedX && !m_isDeactivatedY);
    m_isDeactivatedX = true;
    m_isDeactivatedY = true;
}

void DeviceContext::DeactivateGraphicX()
{
    assert(!m_isDeactivatedX && !m_isDeactivatedY);
    m_isDeactivatedX = true;
}

void DeviceContext::DeactivateGraphicY()
{
    assert(!m_isDeactivatedX && !m_isDeactivatedY);
    m_isDeactivatedY = true;
}

void DeviceContext::ReactivateGraphic()
{
    assert(m_isDeactivatedX || m_isDeactivatedY);
    m_isDeactivatedY = false;
    m_isDeactivatedX = false;
}

namespace {

    // The characters Unicode draws a whole em wide: Wide and Fullwidth in UAX #11's EastAsianWidth.txt (16.0.0)
    const std::vector<std::pair<char32_t, char32_t>> s_eastAsianWide = { { 0x1100, 0x115F }, { 0x231A, 0x231B },
        { 0x2329, 0x232A }, { 0x23E9, 0x23EC }, { 0x23F0, 0x23F0 }, { 0x23F3, 0x23F3 }, { 0x25FD, 0x25FE },
        { 0x2614, 0x2615 }, { 0x2630, 0x2637 }, { 0x2648, 0x2653 }, { 0x267F, 0x267F }, { 0x268A, 0x268F },
        { 0x2693, 0x2693 }, { 0x26A1, 0x26A1 }, { 0x26AA, 0x26AB }, { 0x26BD, 0x26BE }, { 0x26C4, 0x26C5 },
        { 0x26CE, 0x26CE }, { 0x26D4, 0x26D4 }, { 0x26EA, 0x26EA }, { 0x26F2, 0x26F3 }, { 0x26F5, 0x26F5 },
        { 0x26FA, 0x26FA }, { 0x26FD, 0x26FD }, { 0x2705, 0x2705 }, { 0x270A, 0x270B }, { 0x2728, 0x2728 },
        { 0x274C, 0x274C }, { 0x274E, 0x274E }, { 0x2753, 0x2755 }, { 0x2757, 0x2757 }, { 0x2795, 0x2797 },
        { 0x27B0, 0x27B0 }, { 0x27BF, 0x27BF }, { 0x2B1B, 0x2B1C }, { 0x2B50, 0x2B50 }, { 0x2B55, 0x2B55 },
        { 0x2E80, 0x2E99 }, { 0x2E9B, 0x2EF3 }, { 0x2F00, 0x2FD5 }, { 0x2FF0, 0x303E }, { 0x3041, 0x3096 },
        { 0x3099, 0x30FF }, { 0x3105, 0x312F }, { 0x3131, 0x318E }, { 0x3190, 0x31E5 }, { 0x31EF, 0x321E },
        { 0x3220, 0x3247 }, { 0x3250, 0xA48C }, { 0xA490, 0xA4C6 }, { 0xA960, 0xA97C }, { 0xAC00, 0xD7A3 },
        { 0xF900, 0xFAFF }, { 0xFE10, 0xFE19 }, { 0xFE30, 0xFE52 }, { 0xFE54, 0xFE66 }, { 0xFE68, 0xFE6B },
        { 0xFF01, 0xFF60 }, { 0xFFE0, 0xFFE6 }, { 0x16FE0, 0x16FE4 }, { 0x16FF0, 0x16FF1 }, { 0x17000, 0x187F7 },
        { 0x18800, 0x18CD5 }, { 0x18CFF, 0x18D08 }, { 0x1AFF0, 0x1AFF3 }, { 0x1AFF5, 0x1AFFB }, { 0x1AFFD, 0x1AFFE },
        { 0x1B000, 0x1B122 }, { 0x1B132, 0x1B132 }, { 0x1B150, 0x1B152 }, { 0x1B155, 0x1B155 }, { 0x1B164, 0x1B167 },
        { 0x1B170, 0x1B2FB }, { 0x1D300, 0x1D356 }, { 0x1D360, 0x1D376 }, { 0x1F004, 0x1F004 }, { 0x1F0CF, 0x1F0CF },
        { 0x1F18E, 0x1F18E }, { 0x1F191, 0x1F19A }, { 0x1F200, 0x1F202 }, { 0x1F210, 0x1F23B }, { 0x1F240, 0x1F248 },
        { 0x1F250, 0x1F251 }, { 0x1F260, 0x1F265 }, { 0x1F300, 0x1F320 }, { 0x1F32D, 0x1F335 }, { 0x1F337, 0x1F37C },
        { 0x1F37E, 0x1F393 }, { 0x1F3A0, 0x1F3CA }, { 0x1F3CF, 0x1F3D3 }, { 0x1F3E0, 0x1F3F0 }, { 0x1F3F4, 0x1F3F4 },
        { 0x1F3F8, 0x1F43E }, { 0x1F440, 0x1F440 }, { 0x1F442, 0x1F4FC }, { 0x1F4FF, 0x1F53D }, { 0x1F54B, 0x1F54E },
        { 0x1F550, 0x1F567 }, { 0x1F57A, 0x1F57A }, { 0x1F595, 0x1F596 }, { 0x1F5A4, 0x1F5A4 }, { 0x1F5FB, 0x1F64F },
        { 0x1F680, 0x1F6C5 }, { 0x1F6CC, 0x1F6CC }, { 0x1F6D0, 0x1F6D2 }, { 0x1F6D5, 0x1F6D7 }, { 0x1F6DC, 0x1F6DF },
        { 0x1F6EB, 0x1F6EC }, { 0x1F6F4, 0x1F6FC }, { 0x1F7E0, 0x1F7EB }, { 0x1F7F0, 0x1F7F0 }, { 0x1F90C, 0x1F93A },
        { 0x1F93C, 0x1F945 }, { 0x1F947, 0x1F9FF }, { 0x1FA70, 0x1FA7C }, { 0x1FA80, 0x1FA89 }, { 0x1FA8F, 0x1FAC6 },
        { 0x1FACE, 0x1FADC }, { 0x1FADF, 0x1FAE9 }, { 0x1FAF0, 0x1FAF8 }, { 0x20000, 0x2FFFD }, { 0x30000, 0x3FFFD } };

    bool IsEastAsianWide(char32_t c)
    {
        return std::any_of(s_eastAsianWide.begin(), s_eastAsianWide.end(),
            [c](const auto &range) { return (range.first <= c) && (c <= range.second); });
    }

} // namespace

void DeviceContext::GetTextExtent(const std::string &string, TextExtend *extend, bool typeSize)
{
    std::u32string wtext(string.begin(), string.end());
    this->GetTextExtent(wtext, extend, typeSize);
}

void DeviceContext::GetTextExtent(const std::u32string &string, TextExtend *extend, bool typeSize)
{
    assert(m_fontStack.top());
    assert(extend);

    const Resources *resources = this->GetResources();
    assert(resources);

    extend->m_width = 0;
    extend->m_height = 0;

    if (typeSize) {
        this->AddGlyphToTextExtend(resources->GetTextGlyph(L'p'), extend);
        this->AddGlyphToTextExtend(resources->GetTextGlyph(L'M'), extend);
        extend->m_width = 0;
    }

    const Glyph *unknown = resources->GetTextGlyph(L'o');
    // The square an East Asian font draws a character on, by OpenType's own numbers: 0.12 em of it under the baseline
    Glyph emSquare(1000);
    emSquare.SetBoundingBox(0, -120, 1000, 1000);
    emSquare.SetHorizAdvX(1000);

    for (char32_t c : string) {
        const Glyph *glyph = resources->GetTextGlyph(c);
        if (!glyph) {
            glyph = resources->GetGlyph(resources->GetMusicCodeInText(c));
        }
        // In neither font: a font of the reader's system draws it (MuseNote patch 328, RC481)
        if (!glyph) glyph = IsEastAsianWide(c) ? &emSquare : unknown;
        this->AddGlyphToTextExtend(glyph, extend);
    }
}

void DeviceContext::GetSmuflTextExtent(const std::u32string &string, TextExtend *extend)
{
    assert(m_fontStack.top());
    assert(extend);

    const Resources *resources = this->GetResources();
    assert(resources);

    extend->m_width = 0;
    extend->m_height = 0;

    for (char32_t c : string) {
        const Glyph *glyph = resources->GetGlyph(c);
        if (!glyph) {
            continue;
        }
        this->AddGlyphToTextExtend(glyph, extend);
    }
}

void DeviceContext::AddGlyphToTextExtend(const Glyph *glyph, TextExtend *extend)
{
    assert(glyph);
    assert(extend);

    int x, y, partialWidth, partialHeight, advX;
    double tmp;

    glyph->GetBoundingBox(x, y, partialWidth, partialHeight);

    tmp = partialHeight * m_fontStack.top()->GetPointSize();
    partialHeight = ceil(tmp / (double)glyph->GetUnitsPerEm());
    tmp = y * m_fontStack.top()->GetPointSize();
    y = ceil(tmp / (double)glyph->GetUnitsPerEm());
    // Following lines were commented out because result of these assignments were not used (dead store)
    // tmp = x * m_fontStack.top()->GetPointSize();
    // x = ceil(tmp / (double)glyph->GetUnitsPerEm());

    advX = glyph->GetHorizAdvX();
    tmp = advX * m_fontStack.top()->GetPointSize();
    advX = ceil(tmp / (double)glyph->GetUnitsPerEm());

    const int letterSpacing = m_fontStack.top()->GetLetterSpacing();
    // This is not the first letter, add a letter spacing
    if ((letterSpacing != 0) && (extend->m_width > 0)) {
        extend->m_width += letterSpacing;
    }

    // Changed because the width should only be the sum of advX
    // Alternatively we could add what is below 0 for the first and what is beyond the advx for the last
    // extend->m_width += std::max(partialWidth + x, advX);
    // An advance of 0 is one: a mark drawn over the letter before it takes no room (MuseNote patch 326, RC480)
    extend->m_width += advX;
    extend->m_height = std::max(partialHeight, extend->m_height);
    extend->m_ascent = std::max(partialHeight + y, extend->m_ascent);
    extend->m_descent = std::max(-y, extend->m_descent);
}

} // namespace vrv
