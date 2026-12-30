// Copyright 2026, Ian Dumych. MIT licence.
#include "DiskCounter.h"

#include "DiskStats.h"

#ifdef __HAIKU__
#include <Drivers.h>
#include <OS.h>

#include <dirent.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <functional>
#include <string>

// Renku's devfs counts the bytes each disk moves (B_GET_DEVICE_IO_STATS,
// the ioctl after B_GET_DEVICE_FIRMWARE_REVISION). Older systems answer
// it with an error, and the block cache's growth stands in.
static const uint32 kGetDeviceIOStats = B_GET_DEVICE_FIRMWARE_REVISION + 1;

struct device_io_stats_v1 {
	uint64	bytes_read;
	uint64	bytes_written;
	uint64	reads;
	uint64	writes;
};

// look for the disk list again now and then: USB disks come and go
static const bigtime_t kRescanInterval = 10000000;
#endif


DiskCounter::DiskCounter()
{
}


DiskCounter::~DiskCounter()
{
#ifdef __HAIKU__
	for (int fd : fDisks)
		close(fd);
#endif
}


const char*
DiskCounter::SourceLabel(Source source)
{
	switch (source) {
		case kProcDiskstats:
			return "Disk statistics";
		case kKernelCounters:
			return "Disk counters";
		case kCacheGrowth:
			return "File cache (approximate)";
		default:
			return "No disk activity source";
	}
}


bool
DiskCounter::Read(uint64_t& bytes)
{
#ifdef __HAIKU__
	if (_ReadKernel(bytes)) {
		fSource = kKernelCounters;
		return true;
	}
	if (_ReadCache(bytes)) {
		fSource = kCacheGrowth;
		return true;
	}
#else
	if (pp::ReadLinuxDiskBytes(bytes)) {
		fSource = kProcDiskstats;
		return true;
	}
#endif
	fSource = kNone;
	return false;
}


#ifdef __HAIKU__

void
DiskCounter::_OpenDisks()
{
	for (int fd : fDisks)
		close(fd);
	fDisks.clear();

	// every whole disk is a "raw" node somewhere below /dev/disk
	std::function<void(const std::string&)> scan = [&](const std::string& dir) {
		DIR* directory = opendir(dir.c_str());
		if (directory == NULL)
			return;
		while (dirent* entry = readdir(directory)) {
			if (strcmp(entry->d_name, ".") == 0
				|| strcmp(entry->d_name, "..") == 0)
				continue;
			std::string path = dir + "/" + entry->d_name;
			struct stat st;
			if (stat(path.c_str(), &st) != 0)
				continue;
			if (S_ISDIR(st.st_mode))
				scan(path);
			else if (strcmp(entry->d_name, "raw") == 0) {
				int fd = open(path.c_str(), O_RDONLY | O_CLOEXEC);
				if (fd >= 0)
					fDisks.push_back(fd);
			}
		}
		closedir(directory);
	};
	scan("/dev/disk");
	fOpenedAt = system_time();
}


bool
DiskCounter::_ReadKernel(uint64_t& bytes)
{
	// On a kernel without the counters the ioctl reaches the disk drivers,
	// and some log every unknown one: ask once, then never again.
	if (fKernelChecked && !fKernelHasCounters)
		return false;
	if (fOpenedAt < 0 || system_time() - fOpenedAt > kRescanInterval)
		_OpenDisks();

	bool any = false;
	bytes = 0;
	for (int fd : fDisks) {
		device_io_stats_v1 stats;
		if (ioctl(fd, kGetDeviceIOStats, &stats, sizeof(stats)) != 0)
			continue;
		bytes += stats.bytes_read + stats.bytes_written;
		any = true;
	}
	if (!fKernelChecked && !fDisks.empty()) {
		fKernelChecked = true;
		fKernelHasCounters = any;
		if (!any) {
			for (int fd : fDisks)
				close(fd);
			fDisks.clear();
		}
	}
	return any;
}


bool
DiskCounter::_ReadCache(uint64_t& bytes)
{
	// shortcut: only reads that fill the caches show up, writes and cache
	// hits don't; the disk counters replace this where the kernel has them
	system_info info;
	if (get_system_info(&info) != B_OK)
		return false;
	const uint64_t pages = info.cached_pages + info.block_cache_pages;
	if (fHaveCache && pages > fCachePages)
		fCacheBytes += (pages - fCachePages) * B_PAGE_SIZE;
	fCachePages = pages;
	fHaveCache = true;
	bytes = fCacheBytes;
	return true;
}

#endif	// __HAIKU__
