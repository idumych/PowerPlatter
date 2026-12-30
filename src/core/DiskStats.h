// Copyright 2026, Ian Dumych. MIT licence.
// Linux (and VitruvianOS): bytes read and written, from /proc/diskstats.
#pragma once

#include <cstdint>
#include <functional>
#include <string>

namespace pp {

// The sum over the disks isDisk accepts; /proc/diskstats counts in
// 512-byte sectors whatever the disk's own sector size.
uint64_t DiskStatsBytes(const std::string& text,
	const std::function<bool(const std::string&)>& isDisk);

// whole disks only (a partition's traffic is in its disk's line), and
// none of the virtual ones that would count the same bytes twice
bool IsPhysicalDisk(const std::string& name, const std::string& sysBlock
	= "/sys/block");

// false where there is no /proc/diskstats
bool ReadLinuxDiskBytes(uint64_t& bytes);

}	// namespace pp
