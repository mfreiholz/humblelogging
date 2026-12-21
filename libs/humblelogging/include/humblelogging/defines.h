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

// Disables MSVC warning 4251 (private STL members of exported classes) for the
// code of the library only. Projects which include it keep their own settings.
#if defined(_MSC_VER)
#define HL_WARNINGS_PUSH __pragma(warning(push)) __pragma(warning(disable : 4251))
#define HL_WARNINGS_POP __pragma(warning(pop))
#else
#define HL_WARNINGS_PUSH
#define HL_WARNINGS_POP
#endif

// Namespace defines
#define HL_NAMESPACE_BEGIN \
	HL_WARNINGS_PUSH       \
	namespace humble {     \
	namespace logging {

#define HL_NAMESPACE_END \
	}                    \
	}                    \
	HL_WARNINGS_POP

// Namespace usages
#define HL_NS \
	::humble::logging

// Disable copy constructor.
#define HUMBLE_DISABLE_COPY(Class) \
	Class(const Class& other);

// Function name for LogEvent
#if defined(_MSC_VER)
#define __FUNCNAME__ __FUNCSIG__
#elif defined(__GNUC__)
#define __FUNCNAME__ __PRETTY_FUNCTION__
#else
#define __FUNCNAME__ __func__
#endif

#endif // HUMBLE_DEFINES_HEADER