// Copyright 2026, Ian Dumych. MIT licence.
// DiskClick's rules: every kSampleSeconds the bytes read and written are
// compared with a threshold. Crossing it starts a random load sound,
// looped until the disk goes quiet. While busy, a bad sector may happen
// with the "drive age" chance at every kBurstSeconds.
#pragma once

#include <cstdint>
#include <random>

namespace pp {

constexpr double kSampleSeconds = 0.65;
constexpr double kBurstSeconds = 0.15;

class Activity {
public:
	enum Change { kNone, kStarted, kStopped };

	explicit	Activity(uint32_t seed = std::random_device()());

	// counter: total bytes moved so far (any start value, must not drop)
	Change		Sample(uint64_t counter, double thresholdMB);
	bool		Busy() const { return fBusy; }
	double		LastMB() const { return fLastMB; }

	// which of count load sounds to play
	int			PickLoad(int count);
	// whether a bad sector happens now
	bool		BadSector(double chance);

private:
	std::mt19937 fRandom;
	uint64_t	fLast = 0;
	bool		fHaveLast = false;
	bool		fBusy = false;
	double		fLastMB = 0;
};

}	// namespace pp
