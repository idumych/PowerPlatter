// Copyright 2026, Ian Dumych. MIT licence.
// Total bytes read from and written to the disks, as a counter that only
// grows. Each user (the app, the Deskbar light) keeps its own.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

class DiskCounter {
public:
	enum Source { kNone, kProcDiskstats, kKernelCounters, kCacheGrowth };

						DiskCounter();
						~DiskCounter();

	bool				Read(uint64_t& bytes);
	Source				CurrentSource() const { return fSource; }
	static const char*	SourceLabel(Source source);

private:
#ifdef __HAIKU__
	bool				_ReadKernel(uint64_t& bytes);
	void				_OpenDisks();
	bool				_ReadCache(uint64_t& bytes);

	std::vector<int>	fDisks;
	int64_t				fOpenedAt = -1;
	bool				fKernelChecked = false;
	bool				fKernelHasCounters = false;
	uint64_t			fCachePages = 0;
	uint64_t			fCacheBytes = 0;
	bool				fHaveCache = false;
#endif
	Source				fSource = kNone;
};
