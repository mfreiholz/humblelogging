#ifndef HL_FILEPATH_H
#define HL_FILEPATH_H

#include "humblelogging/defines.h"
#include <filesystem>
#include <string>
#include <system_error>

HL_NAMESPACE_BEGIN

/*
	Makes `filename` independent of later changes of the working directory.

	\return Returns the unchanged `filename`, if there is no absolute path for it.
*/
inline std::filesystem::path makeAbsolute(const std::string& filename)
{
	std::error_code ec;
	const auto path = std::filesystem::absolute(filename, ec);
	return ec ? std::filesystem::path(filename) : path;
}

HL_NAMESPACE_END
#endif
