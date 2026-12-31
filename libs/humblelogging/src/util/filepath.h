#ifndef HL_FILEPATH_H
#define HL_FILEPATH_H

#include "humblelogging/defines.h"
#include <filesystem>
#include <fstream>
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

/*
	Opens `path` for writing. Creates missing parent directories first, so
	log files can be written into new folders, e.g. "logs/app.log".
*/
inline void openLogFile(std::ofstream& stream, const std::filesystem::path& path, std::ios::openmode mode)
{
	std::error_code ec;
	const auto parent = path.parent_path();
	if (!parent.empty() && !std::filesystem::exists(parent, ec))
	{
		std::filesystem::create_directories(parent, ec);
	}
	stream.open(path, mode);
}

HL_NAMESPACE_END
#endif
