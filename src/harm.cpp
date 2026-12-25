/////////////////////////////////////////////////////////////////////////////
// Name:        harm.cpp
// Author:      Laurent Pugin
// Created:     2016
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#include "harm.h"

//----------------------------------------------------------------------------

#include <algorithm>
#include <cassert>
#include <map>
#include <regex>

//----------------------------------------------------------------------------

#include "doc.h"
#include "editorial.h"
#include "f.h"
#include "fb.h"
#include "functor.h"
#include "measure.h"
#include "system.h"
#include "text.h"
#include "verticalaligner.h"
#include "vrv.h"

namespace vrv {

namespace {

    // Whether [text] can stand behind a note name in brackets or after a slash: behind a root, the words of its kind;
    // behind a bass in lower case, no letter and no number. A word or a number that only begins with such a letter is
    // no note name ("(ADD9)", "/Bridge", "/b5")
    bool CanFollowNoteName(const std::u32string &text, bool isLowerCase)
    {
        static const std::regex kind(
            "(add|alt|aug|dim|dom|h|maj?|min?|m|no|omit|o|sus)*(?![a-z])", std::regex_constants::icase);
        static const std::regex end("(?![a-z0-9])", std::regex_constants::icase);
        std::string ascii;
        for (const char32_t character : text) ascii += (character < 0x80) ? (char)character : '?';
        return std::regex_search(ascii, isLowerCase ? end : kind, std::regex_constants::match_continuous);
    }

} // namespace

//----------------------------------------------------------------------------
// Harm
//----------------------------------------------------------------------------

static const ClassRegistrar<Harm> s_factory("harm", HARM);

Harm::Harm()
    : ControlElement(HARM)
    , TextListInterface()
    , TextDirInterface()
    , TimeSpanningInterface()
    , AttLang()
    , AttNNumberLike()
{
    this->RegisterInterface(TextDirInterface::GetAttClasses(), TextDirInterface::IsInterface());
    this->RegisterInterface(TimeSpanningInterface::GetAttClasses(), TimeSpanningInterface::IsInterface());
    this->RegisterAttClass(ATT_LANG);
    this->RegisterAttClass(ATT_NNUMBERLIKE);

    this->Reset();
}

Harm::~Harm() {}

void Harm::Reset()
{
    ControlElement::Reset();
    TextDirInterface::Reset();
    TimeSpanningInterface::Reset();
    this->ResetLang();
    this->ResetNNumberLike();

    m_drawingXRel = 0;
    this->ResetCachedLayout();
}

void Harm::CacheLayout(bool restore)
{
    if (!restore) {
        m_cachedXRel = m_drawingXRel;
    }
    // Only what was cached: a harm laid out after the cache keeps its own
    else if (m_cachedXRel != VRV_UNSET) {
        m_drawingXRel = m_cachedXRel;
    }
}

void Harm::ResetCachedLayout()
{
    ControlElement::ResetCachedLayout();
    m_cachedXRel = VRV_UNSET;
}

bool Harm::IsSupportedChild(ClassId classId)
{
    static const std::vector<ClassId> supported{ FB, LB, REND, TEXT };

    if (std::find(supported.begin(), supported.end(), classId) != supported.end()) {
        return true;
    }
    else if (Object::IsEditorialElement(classId)) {
        return true;
    }
    else {
        return false;
    }
}

data_STAFFREL Harm::CalcDrawingPlace() const
{
    if (this->GetPlace() != STAFFREL_NONE) return this->GetPlace();
    const Object *firstChild = this->GetFirst();
    return (firstChild && firstChild->Is(FB)) ? STAFFREL_below : STAFFREL_above;
}

void Harm::TransposeNames(Transposer &transposer)
{
    // ABC 2.1 (4.18): a chord symbol is "<note><accidental><type></bass>", its bass "any letter (A-G or a-g)", and
    // "alternate chords can be indicated ... by enclosing them in parentheses ... after the regular chord, e.g.,
    // "G(Em)"". A whole symbol stands in brackets too ("(G/D)"), and an accidental can stand before its letter
    // (MusicXML 4.0, @location)
    static const std::map<char32_t, int> accidentals{ { U'b', -1 }, { U'#', 1 }, { UNICODE_FLAT, -1 },
        { UNICODE_NATURAL, 0 }, { UNICODE_SHARP, 1 }, { UNICODE_DOUBLE_FLAT, -2 }, { UNICODE_DOUBLE_SHARP, 2 } };

    bool isFound = false;
    // The last character before the place looked at, spaces aside: none at the symbol's begin
    char32_t before = 0;
    ListOfObjects texts = this->FindAllDescendantsByType(TEXT);
    for (Object *object : texts) {
        Text *textObject = vrv_cast<Text *>(object);
        assert(textObject);
        const std::u32string text = textObject->GetText();
        std::u32string transposed;
        for (size_t pos = 0; pos < text.size();) {
            const bool isAccidFirst
                = (text.at(pos) >= 0x80) && accidentals.contains(text.at(pos)) && (pos + 1 < text.size());
            const char32_t letter = text.at(isAccidFirst ? pos + 1 : pos);
            int accid = isAccidFirst ? accidentals.at(text.at(pos)) : 0;
            size_t end = pos + (isAccidFirst ? 2 : 1);
            for (; !isAccidFirst && (end < text.size()) && accidentals.contains(text.at(end)); ++end) {
                accid += accidentals.at(text.at(end));
            }
            const bool isLowerCase = (letter >= U'a') && (letter <= U'g') && (before == U'/');
            const bool isUpperCase = (letter >= U'A') && (letter <= U'G');
            // The root at the symbol's begin, whatever its kind is called
            const bool isRoot = isUpperCase && (before == 0);
            const bool isOther = (isUpperCase || isLowerCase)
                && ((before == U'(') || (before == U'[') || (before == U'/'))
                && CanFollowNoteName(text.substr(end), isLowerCase);
            if (isRoot || isOther) {
                isFound = true;
                TransPitch pitch(((int)letter - (isLowerCase ? 'c' : 'C') + 7) % 7, accid, 4);
                transposer.Transpose(pitch);
                std::u32string name = pitch.GetPitchString();
                if (isLowerCase && !name.empty()) name.front() += U'a' - U'A';
                if (isAccidFirst) std::reverse(name.begin(), name.end());
                transposed += name;
                before = letter;
                pos = end;
                continue;
            }
            if (std::u32string(U" \t\n\r\u00A0").find(text.at(pos)) == std::u32string::npos) before = text.at(pos);
            transposed += text.at(pos);
            ++pos;
        }
        textObject->SetText(transposed);
    }
    if (!isFound) LogWarning("Failed to extract a pitch.");
}

//----------------------------------------------------------------------------
// Harm functor methods
//----------------------------------------------------------------------------

FunctorCode Harm::Accept(Functor &functor)
{
    return functor.VisitHarm(this);
}

FunctorCode Harm::Accept(ConstFunctor &functor) const
{
    return functor.VisitHarm(this);
}

FunctorCode Harm::AcceptEnd(Functor &functor)
{
    return functor.VisitHarmEnd(this);
}

FunctorCode Harm::AcceptEnd(ConstFunctor &functor) const
{
    return functor.VisitHarmEnd(this);
}

} // namespace vrv
