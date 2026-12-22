/////////////////////////////////////////////////////////////////////////////
// Name:        vrv.cpp
// Author:      Laurent Pugin
// Created:     2013
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#include "vrv.h"

//----------------------------------------------------------------------------

#include <cassert>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <cwctype>
#include <iostream>
#include <locale>
#include <regex>
#include <sstream>
#include <vector>

#ifndef _WIN32
#include <dirent.h>
#else
#include "win_dirent.h"
#include "win_time.h"
#endif

//----------------------------------------------------------------------------

// Windows has no Bourne shell (sh), therefore no "git_commit.h" is created.
#ifndef _WIN32
#ifdef COCOAPODS
#define GIT_COMMIT "[cocoapods]"
#elif defined(SWIFT_PACKAGE)
#define GIT_COMMIT "[swift-package]"
#else
#include "git_commit.h"
#endif
#else
#define GIT_COMMIT "[undefined]"
#endif

#include "object.h"
#include "vrvdef.h"

//----------------------------------------------------------------------------

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#ifdef ANDROID
#include <android/log.h>
#define android_log_puts(prio, msg) __android_log_print(prio, "Verovio", "%s", msg)
#endif

#define STRING_FORMAT_MAX_LEN 2048

namespace vrv {

//----------------------------------------------------------------------------
// Logging related methods
//----------------------------------------------------------------------------

/** Global for LogElapsedTimeXXX functions (debugging purposes) */
struct timeval start;

/** For controlling the log level - warning level enabled by default */
LogLevel logLevel = LOG_WARNING;

/** By default log to stderr or JS console */
bool loggingToBuffer = false;

std::vector<std::string> logBuffer;

void LogElapsedTimeStart()
{
    gettimeofday(&start, NULL);
}

void LogElapsedTimeStop(const char *msg)
{
    double elapsedTime;
    struct timeval end;
    gettimeofday(&end, NULL);
    elapsedTime = (end.tv_sec - start.tv_sec) * 1000.0; // sec to ms
    elapsedTime += (end.tv_usec - start.tv_usec) / 1000.0; // us to ms
    LogInfo("Elapsed time (%s): %.3fs", msg, elapsedTime / 1000);
}

void LogDebug(const char *fmt, ...)
{
    if (logLevel < LOG_DEBUG) return;

#if defined(DEBUG)
    std::string s;
    va_list args;
    va_start(args, fmt);
    s = "[Debug] " + StringFormatVariable(fmt, args) + "\n";
    LogString(s, LOG_DEBUG);
    va_end(args);
#endif
}

void LogError(const char *fmt, ...)
{
    if (logLevel < LOG_ERROR) return;

    std::string s;
    va_list args;
    va_start(args, fmt);
    s = "[Error] " + StringFormatVariable(fmt, args) + "\n";
    LogString(s, LOG_ERROR);
    va_end(args);
}

void LogInfo(const char *fmt, ...)
{
    if (logLevel < LOG_INFO) return;

    std::string s;
    va_list args;
    va_start(args, fmt);
    s = "[Info] " + StringFormatVariable(fmt, args) + "\n";
    LogString(s, LOG_INFO);
    va_end(args);
}

void LogWarning(const char *fmt, ...)
{
    if (logLevel < LOG_WARNING) return;

    std::string s;
    va_list args;
    va_start(args, fmt);
    s = "[Warning] " + StringFormatVariable(fmt, args) + "\n";
    LogString(s, LOG_WARNING);
    va_end(args);
}

void LogString(std::string message, LogLevel level)
{
    if (loggingToBuffer) {
        if (LogBufferContains(message)) return;
        logBuffer.push_back(message);
    }
    else {
#ifdef __EMSCRIPTEN__
        switch (level) {
            case LOG_DEBUG: EM_ASM_ARGS({ console.debug(UTF8ToString($0)); }, message.c_str()); break;
            case LOG_ERROR: EM_ASM_ARGS({ console.error(UTF8ToString($0)); }, message.c_str()); break;
            case LOG_WARNING: EM_ASM_ARGS({ console.warn(UTF8ToString($0)); }, message.c_str()); break;
            case LOG_INFO: EM_ASM_ARGS({ console.info(UTF8ToString($0)); }, message.c_str()); break;
            default: EM_ASM_ARGS({ console.log(UTF8ToString($0)); }, message.c_str()); break;
        }
#elif defined ANDROID
        switch (level) {
            case LOG_DEBUG: android_log_puts(ANDROID_LOG_DEBUG, message.c_str()); break;
            case LOG_ERROR: android_log_puts(ANDROID_LOG_ERROR, message.c_str()); break;
            case LOG_WARNING: android_log_puts(ANDROID_LOG_WARN, message.c_str()); break;
            case LOG_INFO:
            default: android_log_puts(ANDROID_LOG_INFO, message.c_str()); break;
        }
#else
        fputs(message.c_str(), stderr);
#endif
    }
}

LogLevel StrToLogLevel(const std::string &level)
{
    if (level == "off") return LOG_OFF;
    if (level == "error") return LOG_ERROR;
    if (level == "warning") return LOG_WARNING;
    if (level == "info") return LOG_INFO;
    if (level == "debug") return LOG_DEBUG;

    LogWarning("Unkown log level '%s' (warning is default)", level.c_str());
    return LOG_WARNING;
}

bool LogBufferContains(const std::string &s)
{
    return (std::find(logBuffer.cbegin(), logBuffer.cend(), s) != logBuffer.cend());
}

//----------------------------------------------------------------------------
// Function defined in toolkitdef.h
//----------------------------------------------------------------------------

void EnableLog(LogLevel level)
{
    logLevel = level;
}

void EnableLogToBuffer(bool value)
{
    loggingToBuffer = value;
}

//----------------------------------------------------------------------------
// Various helpers
//----------------------------------------------------------------------------

std::string StringFormat(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    std::string str = StringFormatVariable(fmt, args);
    va_end(args);
    return str;
}

std::string StringFormatVariable(const char *format, va_list arg)
{
    // MuseNote patch 248 (RC355): the string is formatted whole, at any length. It was written into
    // STRING_FORMAT_MAX_LEN bytes, and all past 2047 was cut: of a log message (the toolkit logs all that humlib says
    // in a conversion as one), and of a string built from a file's text (a MusicXML part's id, in the path the reader
    // looked the part up by: cut inside its quotes, the path threw; since patch 249 the path takes the id as its
    // variable). A format vsnprintf() cannot write (an encoding error) is written into those bytes, as before.
    va_list measured;
    va_copy(measured, arg);
    const int length = vsnprintf(NULL, 0, format, measured);
    va_end(measured);
    std::string str((length < 0) ? STRING_FORMAT_MAX_LEN : (size_t)length + 1, 0);
    vsnprintf(&str[0], str.size(), format, arg);
    str.resize(strlen(str.data()));
    return str;
}

bool ApproximatelyEqual(double firstVal, double secondVal)
{
    return std::fabs(firstVal - secondVal) < 1E-3;
}

bool IsValidInteger(const std::string &value)
{
    // Accept "1" " 1 " "+1" "-1" "1." "1.0"
    static const std::regex re(R"(^\s*[+-]?\d+\.?\d*\s*$)");
    return std::regex_match(value, re);
}

bool IsValidDouble(const std::string &value)
{
    // Accept "1.0" " 1.0 " ".0"  "1." "+1.0" "-1.0"
    static const std::regex re(R"(^\s*[+-]?(?:\d+\.?\d*|\.\d+)\s*$)");
    return std::regex_match(value, re);
}

std::optional<int> ToInt(const std::string &text)
{
    char *end = NULL;
    const long long number = std::strtoll(text.c_str(), &end, 10);
    if (end == text.c_str()) return std::nullopt;
    if ((number < INT_MIN) || (number > INT_MAX)) {
        LogWarning("Not read: the number '%s' is past what a whole number can be", text.substr(0, 40).c_str());
        return std::nullopt;
    }
    return static_cast<int>(number);
}

bool IsDigits(const std::string &value)
{
    static const std::regex re(R"(^\d+$)");
    return std::regex_match(value, re);
}

std::string ExtractIDFragment(std::string refID)
{
    size_t pos = refID.find_last_of("#");
    if ((pos != std::string::npos) && (pos < refID.length() - 1)) {
        refID = refID.substr(pos + 1);
    }
    return refID;
}

std::string ConcatenateIDs(const ListOfConstObjects &objects)
{
    // Get a list of strings
    std::vector<std::string> ids;
    for (const auto &object : objects) {
        ids.push_back("#" + object->GetID() + " ");
    }
    // Concatenate IDs
    std::stringstream sstream;
    std::copy(ids.begin(), ids.end(), std::ostream_iterator<std::string>(sstream));
    std::string uris = sstream.str();
    if (!uris.empty()) uris.pop_back(); // Remove extra space added by the concatenation
    return uris;
}

std::string UTF32to8(const std::u32string &in)
{
    std::string out;
    for (auto cp : in) {
        if (cp < 0x80) { // One byte
            out.push_back(static_cast<char>(cp));
        }
        else if (cp < 0x800) { // Two bytes
            out.push_back(static_cast<char>((cp >> 6) | 0xC0));
            out.push_back(static_cast<char>((cp & 0x3F) | 0x80));
        }
        else if (cp < 0x10000) { // Three bytes
            out.push_back(static_cast<char>((cp >> 12) | 0xE0));
            out.push_back(static_cast<char>(((cp >> 6) & 0x3F) | 0x80));
            out.push_back(static_cast<char>((cp & 0x3F) | 0x80));
        }
        else { // Four bytes
            out.push_back(static_cast<char>((cp >> 18) | 0xF0));
            out.push_back(static_cast<char>(((cp >> 12) & 0x3F) | 0x80));
            out.push_back(static_cast<char>(((cp >> 6) & 0x3F) | 0x80));
            out.push_back(static_cast<char>((cp & 0x3F) | 0x80));
        }
    }
    return out;

    // deprecated code
    /*
    std::wstring_convert<std::codecvt_utf8<char32_t>, char32_t> strCnv;
    return strCnv.to_bytes(in);
    */
}

std::u32string UTF8to32(const std::string &in)
{
    std::u32string out;
    for (size_t i = 0; i < in.size();) {
        uint32_t cp = in[i] & 0xFF;
        // A character the text ends inside is left out. (Its other bytes were read from past the end of the text: a
        // lyric, a title or a chord symbol that is cut inside a character of several bytes, in a file of any format)
        const size_t length = (cp <= 0x7F) ? 1 : (cp <= 0xDF) ? 2 : (cp <= 0xEF) ? 3 : 4;
        if (i + length > in.size()) break;
        if (cp <= 0x7F) { // One byte
            out.push_back(cp);
            ++i;
        }
        else if (cp <= 0xDF) { // Two bytes
            cp = ((cp & 0x1F) << 6) | (in[i + 1] & 0x3F);
            out.push_back(cp);
            i += 2;
        }
        else if (cp <= 0xEF) { // Three bytes
            cp = ((cp & 0x0F) << 12) | ((in[i + 1] & 0x3F) << 6) | (in[i + 2] & 0x3F);
            out.push_back(cp);
            i += 3;
        }
        else { // Four bytes
            cp = ((cp & 0x07) << 18) | ((in[i + 1] & 0x3F) << 12) | ((in[i + 2] & 0x3F) << 6) | (in[i + 3] & 0x3F);
            out.push_back(cp);
            i += 4;
        }
    }
    return out;

    // deprecated code
    /*
    std::wstring_convert<std::codecvt_utf8<char32_t>, char32_t> strCnv;
    return strCnv.from_bytes(in);
    */
}

// The white space at the start and at the end of an element's text is taken off when it is how the file is laid out: a
// run with a line break in it. A run on one line is text, as the writer wrote it ("<rend> CODA</rend>" after another
// run): it was taken off too, and a text that went out to MEI and came back ran into the one before it.
// White space is XML's (1.0, 2.3: "S ::= (#x20 | #x9 | #xD | #xA)+"), which a file is laid out with. (It was the locale's:
// where that counts a no-break space, U+00A0, one written as text was taken off with the layout, and where it was all of
// the text, the element that would hold it was not made and every id after it moved. MuseNote RC365)
static bool IsXmlSpace(char32_t c)
{
    return (c == U' ') || (c == U'\t') || (c == U'\r') || (c == U'\n');
}

std::u32string LeftTrimLaidOut(std::u32string str)
{
    std::u32string::size_type pos = 0;
    bool lineBreak = false;
    while (pos < str.size() && IsXmlSpace(str[pos])) {
        lineBreak = lineBreak || (str[pos] == U'\n') || (str[pos] == U'\r');
        pos++;
    }
    if (lineBreak) str.erase(0, pos);
    return str;
}

std::u32string RightTrimLaidOut(std::u32string str)
{
    std::u32string::size_type pos = str.size();
    bool lineBreak = false;
    while (pos > 0 && IsXmlSpace(str[pos - 1])) {
        lineBreak = lineBreak || (str[pos - 1] == U'\n') || (str[pos - 1] == U'\r');
        pos--;
    }
    if (lineBreak) str.erase(pos);
    return str;
}

std::string UTF16to8(const std::u16string &in)
{
    std::string out;
    auto it = in.begin();

    while (it != in.end()) {
        uint32_t cp; // Code point

        // Read the first UTF-16 unit
        uint16_t lead = *it++;

        // If it's a high surrogate, read the next unit to form a full code point
        if (lead >= 0xD800 && lead <= 0xDBFF) {
            // Make sure there's a trailing surrogate
            if (it != in.end()) {
                uint16_t trail = *it++;
                if (trail >= 0xDC00 && trail <= 0xDFFF) {
                    // Combine lead and trail to form a full code point
                    cp = ((lead - 0xD800) << 10) + (trail - 0xDC00) + 0x10000;
                }
                else {
                    throw std::runtime_error("Invalid UTF-16 sequence");
                }
            }
            else {
                throw std::runtime_error("Incomplete UTF-16 sequence");
            }
        }
        else {
            // It's a single UTF-16 unit, treat as a single code point
            cp = lead;
        }

        // Convert code point to UTF-8
        if (cp < 0x80) { // One byte
            out.push_back(static_cast<char>(cp));
        }
        else if (cp < 0x800) { // Two bytes
            out.push_back(static_cast<char>((cp >> 6) | 0xC0));
            out.push_back(static_cast<char>((cp & 0x3F) | 0x80));
        }
        else if (cp < 0x10000) { // Three bytes
            out.push_back(static_cast<char>((cp >> 12) | 0xE0));
            out.push_back(static_cast<char>(((cp >> 6) & 0x3F) | 0x80));
            out.push_back(static_cast<char>((cp & 0x3F) | 0x80));
        }
        else { // Four bytes
            out.push_back(static_cast<char>((cp >> 18) | 0xF0));
            out.push_back(static_cast<char>(((cp >> 12) & 0x3F) | 0x80));
            out.push_back(static_cast<char>(((cp >> 6) & 0x3F) | 0x80));
            out.push_back(static_cast<char>((cp & 0x3F) | 0x80));
        }
    }

    return out;
}

std::string GetFileVersion(int vmaj, int vmin, int vrev)
{
    return StringFormat("%04d.%04d.%04d", vmaj, vmin, vrev);
}

std::string GetFilename(std::string &fullpath)
{
    // remove extension
    std::string name = fullpath;
    size_t lastdot = name.find_last_of(".");
    if (lastdot != std::string::npos) {
        name.resize(lastdot);
    }
    size_t lastslash = name.find_last_of("/");
    if (lastslash != std::string::npos) {
        name = name.substr(lastslash + 1, std::string::npos);
    }
    return name;
}

std::string GetVersion()
{
    std::string dev;
    if (VERSION_DEV) dev = "-dev";
    return StringFormat("%d.%d.%d%s%s", VERSION_MAJOR, VERSION_MINOR, VERSION_REVISION, dev.c_str(), GIT_COMMIT);
}

static const std::string base62Chars = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";

std::string BaseEncodeInt(uint32_t value, uint8_t base)
{
    assert(base > 10);
    assert(base < 63);

    std::string base62;
    if (value < base) return std::string(1, base62Chars[value]);

    while (value) {
        base62 += base62Chars[value % base];
        value /= base;
    }

    reverse(base62.begin(), base62.end());
    return base62;
}

std::string FromCamelCase(const std::string &s)
{
    static const std::regex regExp1("(.)([A-Z][a-z]+)");
    static const std::regex regExp2("([a-z0-9])([A-Z])");

    std::string result = s;
    result = std::regex_replace(result, regExp1, "$1-$2");
    result = std::regex_replace(result, regExp2, "$1-$2");

    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

std::string ToCamelCase(const std::string &s)
{
    std::istringstream iss(s);
    std::string token;
    std::string result;

    while (getline(iss, token, '-')) {
        token[0] = toupper(token[0]);
        result += token;
    }

    result[0] = tolower(result[0]);

    return result;
}

//----------------------------------------------------------------------------
// Notation type checks
//----------------------------------------------------------------------------

bool IsMensuralType(data_NOTATIONTYPE notationType)
{
    return (notationType == NOTATIONTYPE_mensural || notationType == NOTATIONTYPE_mensural_white
        || notationType == NOTATIONTYPE_mensural_black);
}

bool IsNeumeType(data_NOTATIONTYPE notationType)
{
    // Maybe one day we will have other neume types too
    return (notationType == NOTATIONTYPE_neume);
}

bool IsTabType(data_NOTATIONTYPE notationType)
{
    // Next version of MEI will have other tab types
    return (notationType == NOTATIONTYPE_tab);
}

//----------------------------------------------------------------------------
// Base64 code borrowed
//----------------------------------------------------------------------------

/*
 base64.cpp and base64.h

 Copyright (C) 2004-2008 René Nyffenegger

 This source code is provided 'as-is', without any express or implied
 warranty. In no event will the author be held liable for any damages
 arising from the use of this software.

 Permission is granted to anyone to use this software for any purpose,
 including commercial applications, and to alter it and redistribute it
 freely, subject to the following restrictions:

 1. The origin of this source code must not be misrepresented; you must not
 claim that you wrote the original source code. If you use this source code
 in a product, an acknowledgment in the product documentation would be
 appreciated but is not required.

 2. Altered source versions must be plainly marked as such, and must not be
 misrepresented as being the original source code.

 3. This notice may not be removed or altered from any source distribution.

 René Nyffenegger rene.nyffenegger@adp-gmbh.ch

 */

// See also https://stackoverflow.com/questions/180947/base64-decode-snippet-in-c

static const std::string base64Chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                       "abcdefghijklmnopqrstuvwxyz"
                                       "0123456789+/";

static inline bool IsBase64(unsigned char c)
{
    return (isalnum(c) || (c == '+') || (c == '/'));
}

std::string Base64Encode(unsigned char const *bytesToEncode, unsigned int inLen)
{
    std::string ret;
    int i = 0;
    unsigned char charArray3[3];
    unsigned char charArray4[4];

    while (inLen--) {
        charArray3[i++] = *(bytesToEncode++);
        if (i == 3) {
            charArray4[0] = (charArray3[0] & 0xfc) >> 2;
            charArray4[1] = ((charArray3[0] & 0x03) << 4) + ((charArray3[1] & 0xf0) >> 4);
            charArray4[2] = ((charArray3[1] & 0x0f) << 2) + ((charArray3[2] & 0xc0) >> 6);
            charArray4[3] = charArray3[2] & 0x3f;

            for (i = 0; (i < 4); ++i) ret += base64Chars[charArray4[i]];
            i = 0;
        }
    }

    if (i) {
        for (int j = i; j < 3; ++j) charArray3[j] = '\0';

        charArray4[0] = (charArray3[0] & 0xfc) >> 2;
        charArray4[1] = ((charArray3[0] & 0x03) << 4) + ((charArray3[1] & 0xf0) >> 4);
        charArray4[2] = ((charArray3[1] & 0x0f) << 2) + ((charArray3[2] & 0xc0) >> 6);
        charArray4[3] = charArray3[2] & 0x3f;

        for (int j = 0; (j < i + 1); ++j) ret += base64Chars[charArray4[j]];

        while ((i++ < 3)) ret += '=';
    }

    return ret;
}

std::vector<unsigned char> Base64Decode(std::string const &encodedString)
{
    int inLen = (int)encodedString.size();
    int i = 0;
    int in_ = 0;
    unsigned char charArray4[4], charArray3[3];
    std::vector<unsigned char> ret;

    while (inLen-- && (encodedString[in_] != '=') && IsBase64(encodedString[in_])) {
        charArray4[i++] = encodedString[in_];
        in_++;
        if (i == 4) {
            for (i = 0; i < 4; ++i) {
                charArray4[i] = base64Chars.find(charArray4[i]);
            }

            charArray3[0] = (charArray4[0] << 2) + ((charArray4[1] & 0x30) >> 4);
            charArray3[1] = ((charArray4[1] & 0xf) << 4) + ((charArray4[2] & 0x3c) >> 2);
            charArray3[2] = ((charArray4[2] & 0x3) << 6) + charArray4[3];

            for (i = 0; (i < 3); ++i) {
                ret.push_back(charArray3[i]);
            }
            i = 0;
        }
    }

    if (i) {
        for (int j = i; j < 4; ++j) {
            charArray4[j] = 0;
        }

        for (int j = 0; j < 4; ++j) {
            charArray4[j] = base64Chars.find(charArray4[j]);
        }

        charArray3[0] = (charArray4[0] << 2) + ((charArray4[1] & 0x30) >> 4);
        charArray3[1] = ((charArray4[1] & 0xf) << 4) + ((charArray4[2] & 0x3c) >> 2);
        charArray3[2] = ((charArray4[2] & 0x3) << 6) + charArray4[3];

        for (int j = 0; (j < i - 1); ++j) ret.push_back(charArray3[j]);
    }

    return ret;
}

} // namespace vrv
