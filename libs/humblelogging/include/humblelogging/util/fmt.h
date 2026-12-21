#ifndef HL_FMT_H
#define HL_FMT_H

#include "humblelogging/defines.h"
#include <cstdarg>
#include <cstdio>
#include <string>

// HL_HAS_STD_FORMAT: Defined if `std::format()` is available (C++20).
#if defined(__has_include)
#if __has_include(<version>)
#include <version>
#endif
#endif
#if defined(__cpp_lib_format)
#include <format>
#define HL_HAS_STD_FORMAT
#endif

// Lets the compiler check the parameters against the format string.
#if defined(__GNUC__)
#define HL_PRINTF_FORMAT(fmtIndex, argsIndex) __attribute__((format(printf, fmtIndex, argsIndex)))
#else
#define HL_PRINTF_FORMAT(fmtIndex, argsIndex)
#endif

HL_NAMESPACE_BEGIN

/*
	Formats the given string "fmt", which is the first parameter,
	with values from other paramteres.
	See `printf()`, it shares same signatures.

	\return Returns `fmt` itself, if it can not be formatted.
*/
HL_PRINTF_FORMAT(1, 2)
inline std::string strfmt(const char* fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	va_list argsCopy;
	va_copy(argsCopy, args);
	const int size = vsnprintf(nullptr, 0, fmt, argsCopy);
	va_end(argsCopy);

	std::string s;
	if (size < 0)
	{
		s = fmt;
	}
	else
	{
		s.resize(static_cast<size_t>(size));
		vsnprintf(&s[0], s.size() + 1, fmt, args); // Writes '\0' to `s[size]`, which is valid.
	}
	va_end(args);
	return s;
}

HL_NAMESPACE_END
#endif
