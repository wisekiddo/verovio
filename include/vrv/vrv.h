/////////////////////////////////////////////////////////////////////////////
// Name:        vrv.h
// Author:      Laurent Pugin
// Created:     2013
// Copyright (c) Authors and others. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#ifndef __VRV_H__
#define __VRV_H__

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#ifndef _WIN32
#include <sys/time.h>
#else
#include <time.h>
#endif

#include "attdef.h"
#include "atttypes.h"
#include "toolkitdef.h"
#include "vrvdef.h"

namespace vrv {

class Object;
/**
 * The following functions are helpers for formatting, conversion, or logging.
 * Most of them differ if they are used in the command line tool or in emscripten
 */

/**
 * The first argument is a format, as printf's: a compiler that is told so checks every call, and refuses one
 * whose format is not a literal (-Wformat-security). Text of a file handed over as the format ended the process on
 * a percent sign in it.
 */
#if defined(__GNUC__) || defined(__clang__)
#define VRV_LOG_FORMAT __attribute__((format(printf, 1, 2)))
#else
#define VRV_LOG_FORMAT
#endif

void LogDebug(const char *fmt, ...) VRV_LOG_FORMAT;
void LogError(const char *fmt, ...) VRV_LOG_FORMAT;
void LogInfo(const char *fmt, ...) VRV_LOG_FORMAT;
void LogWarning(const char *fmt, ...) VRV_LOG_FORMAT;

/**
 * Member and functions specific to logging that uses a vector of string to buffer the logs.
 */
extern std::vector<std::string> logBuffer;
bool LogBufferContains(const std::string &s);
void LogString(std::string message, LogLevel level);

/**
 * Convert a string to a logLevel
 */
LogLevel StrToLogLevel(const std::string &level);

/**
 * Utility for comparing doubles
 */
bool ApproximatelyEqual(double firstVal, double secondVal);

/**
 * Utility to check if the string is a valid integer for std::stoi
 */
bool IsValidInteger(const std::string &value);

/**
 * Utility to check if the string is valid double for std::stod
 */
bool IsValidDouble(const std::string &value);

/**
 * Utility to check if the string contains only digits (positive integer without sign)
 */
bool IsDigits(const std::string &value);

/**
 * The whole number [text] begins with, if it begins with one that an int holds; a larger one is logged by its text.
 * Every reader reads what a file writes as a whole number with this: std::atoi is undefined for a number an int cannot
 * hold, and std::stoi throws, out of the library, where the process ends (CERT C ERR34-C; MuseNote RC360)
 */
std::optional<int> ToInt(const std::string &text);

/**
 * Extract the ID from any URI
 */
std::string ExtractIDFragment(std::string refID);

/**
 * Concatentate a list of IDs into a string of URIs
 */
std::string ConcatenateIDs(const ListOfConstObjects &objects);

/**
 * Utility for converting UTF32 (std::u32string) to UTF-8
 */
std::string UTF32to8(const std::u32string &in);

/**
 * Utility for converting UTF-8 to UTF32 (std::u32string)
 */
std::u32string UTF8to32(const std::string &in);

/**
 * The white space at the start (LeftTrimLaidOut) or at the end (RightTrimLaidOut) of a text, taken off when it is how
 * the file is laid out: a run with a line break in it. A run on one line is text, as the writer wrote it. The MEI
 * reader's rule for an element's first and last text, and the MusicXML reader's since MuseNote patch 89 (RC103)
 */
std::u32string LeftTrimLaidOut(std::u32string str);
std::u32string RightTrimLaidOut(std::u32string str);

/**
 * Utility for converting UTF16 (std::u16string) to UTF-8
 */
std::string UTF16to8(const std::u16string &in);

/**
 * Format a string using vsnprintf, whole, at any length (MuseNote patch 248, RC355: it was cut past
 * STRING_FORMAT_MAX_LEN - 1 bytes).
 */
std::string StringFormat(const char *fmt, ...);
// This is the implementation callable with variable arguments
std::string StringFormatVariable(const char *format, va_list arg);

/**
 * Return a formatted version (####.####.####) of the file version.
 * This can be used for comparing if the file version is < or >
 */
std::string GetFileVersion(int vmaj, int vmin, int vrev);

/**
 * Return the filename (without extension) extracted from the fullpath
 */
std::string GetFilename(std::string fullpath);

/**
 * Return the version number (X.X.X)
 */
std::string GetVersion();

/**
 * Encode the integer value using the specified base (max is 62)
 * Base 36 uses 0-9 and a-z, base 62 also A-Z.
 */
std::string BaseEncodeInt(uint32_t value, uint8_t base);

/**
 * Convert string from camelCase.
 */
std::string FromCamelCase(const std::string &s);

/**
 * Convert string to camelCase.
 */
std::string ToCamelCase(const std::string &s);

/**
 * Min / Max for data_DURATION
 */
inline data_DURATION DurationMin(data_DURATION dur1, data_DURATION dur2)
{
    return std::min(dur1, dur2);
}
inline data_DURATION DurationMax(data_DURATION dur1, data_DURATION dur2)
{
    return std::max(dur1, dur2);
}

/**
 *
 */
extern LogLevel logLevel;
extern bool loggingToBuffer;

/**
 * Functions for logging in milliseconds the elapsed time of an
 * operation (for debugging purposes).
 * LogElapsedTimeStart needs to be called before the operation
 *
 * Ex:
 *
 * LogElapsedTimeStart();
 * ... Do something
 * LogElapsedTimeEnd("name of the operation");
 */
extern struct timeval start;
void LogElapsedTimeStart();
void LogElapsedTimeStop(const char *msg = "unspecified operation");

//----------------------------------------------------------------------------
// Notation type checks
//----------------------------------------------------------------------------

bool IsMensuralType(data_NOTATIONTYPE notationType);
bool IsNeumeType(data_NOTATIONTYPE notationType);
bool IsTabType(data_NOTATIONTYPE notationType);

//----------------------------------------------------------------------------
// Base64 code borrowed
//----------------------------------------------------------------------------

std::string Base64Encode(unsigned char const *bytesToEncode, unsigned int len);
std::vector<unsigned char> Base64Decode(std::string const &encodedString);

} // namespace vrv

#endif
