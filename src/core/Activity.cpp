// Copyright 2026, Ian Dumych. MIT licence.
#include "Activity.h"

namespace pp {

Activity::Activity(uint32_t seed)
	:
	fRandom(seed)
{
}


Activity::Change
Activity::Sample(uint64_t counter, double thresholdMB)
{
	// the first sample, or a counter that went back (a disk went away),
	// only sets the starting point
	if (!fHaveLast || counter < fLast) {
		fLast = counter;
		fHaveLast = true;
		fLastMB = 0;
	} else {
		fLastMB = (counter - fLast) / (1024.0 * 1024.0);
		fLast = counter;
	}

	const bool busy = fLastMB > 0 && fLastMB >= thresholdMB;
	if (busy == fBusy)
		return kNone;
	fBusy = busy;
	return busy ? kStarted : kStopped;
}


int
Activity::PickLoad(int count)
{
	if (count <= 0)
		return -1;
	return std::uniform_int_distribution<int>(0, count - 1)(fRandom);
}


bool
Activity::BadSector(double chance)
{
	return fBusy && chance > 0
		&& std::uniform_real_distribution<double>(0, 1)(fRandom) < chance;
}

}	// namespace pp
