// Copyright 2026, Ian Dumych. MIT licence.
#include "DiskStats.h"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace pp {

uint64_t
DiskStatsBytes(const std::string& text,
	const std::function<bool(const std::string&)>& isDisk)
{
	uint64_t total = 0;
	std::istringstream lines(text);
	std::string line;
	while (std::getline(lines, line)) {
		// major minor name reads merged sectors ms writes merged sectors ...
		std::istringstream fields(line);
		std::string name;
		uint64_t major, minor, reads, merged, sectorsRead, ms, writes,
			writesMerged, sectorsWritten;
		if (!(fields >> major >> minor >> name >> reads >> merged
				>> sectorsRead >> ms >> writes >> writesMerged
				>> sectorsWritten))
			continue;
		if (isDisk(name))
			total += (sectorsRead + sectorsWritten) * 512;
	}
	return total;
}


bool
IsPhysicalDisk(const std::string& name, const std::string& sysBlock)
{
	static const char* const kVirtual[] = {"loop", "ram", "zram", "dm-",
		"md", "nbd"};
	for (const char* prefix : kVirtual) {
		if (name.rfind(prefix, 0) == 0)
			return false;
	}
	std::error_code error;
	return std::filesystem::exists(sysBlock + "/" + name, error);
}


bool
ReadLinuxDiskBytes(uint64_t& bytes)
{
	std::ifstream file("/proc/diskstats");
	if (!file)
		return false;
	std::stringstream text;
	text << file.rdbuf();
	bytes = DiskStatsBytes(text.str(),
		[](const std::string& name) { return IsPhysicalDisk(name); });
	return true;
}

}	// namespace pp
