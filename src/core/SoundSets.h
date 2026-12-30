// Copyright 2026, Ian Dumych. MIT licence.
// A sound set is a folder, as in DiskClick: looping*.wav for the idle
// drive and load*.wav for the busy one.
#pragma once

#include <string>
#include <vector>

namespace pp {

struct SoundSet {
	std::string name;	// the folder's name
	std::string path;
	std::vector<std::string> loops;	// full paths, sorted
	std::vector<std::string> loads;
};

// a folder as a set; false if it has neither kind of sound
bool ReadSoundSet(const std::string& folder, SoundSet& set);
// every set in the folders directly inside parent, sorted by name
std::vector<SoundSet> FindSoundSets(const std::string& parent);

}	// namespace pp
