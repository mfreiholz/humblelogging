#ifndef HL_DEFINES_H
#define HL_DEFINES_H

// DLL Import/Export macro
// HUMBLELOGGING_SHARED: Defined for the DLL and everything which uses it.
// HUMBLELOGGING_EXPORT: Only defined to build the DLL itself.
// The CMake target sets both of them.
#if defined(_WIN32) && defined(HUMBLELOGGING_SHARED)
#if defined(HUMBLELOGGING_EXPORT)
#define HUMBLE_EXPORT_API __declspec(dllexport)
#else
#define HUMBLE_EXPORT_API __declspec(dllimport)
#endif
#else
#define HUMBLE_EXPORT_API
#endif

// Namespace defines
#define HL_NAMESPACE_BEGIN \
	namespace humble {     \
	namespace logging {

#define HL_NAMESPACE_END \
	}                    \
	}

// Namespace usages
#define HL_NS \
	::humble::logging

// Disable copy constructor.
#define HUMBLE_DISABLE_COPY(Class) \
	Class(const Class& other);

// Disable warning on MSVC
#ifdef _MSC_VER
#pragma warning(disable : 4251)
#pragma warning(disable : 4996) // sprintf => sprintf_s
#endif

// Function name for LogEvent
#if defined(_MSC_VER)
#define __FUNCNAME__ __FUNCSIG__
#elif defined(__GNUC__)
#define __FUNCNAME__ __PRETTY_FUNCTION__
#else
#define __FUNCNAME__ __func__
#endif

#endif // HUMBLE_DEFINES_HEADER