// Copyright 2026, Ian Dumych. MIT licence.
#include "SoundSets.h"

#include <algorithm>
#include <cctype>
#include <filesystem>

namespace fs = std::filesystem;

namespace pp {

static std::string
Lower(std::string text)
{
	for (char& c : text)
		c = std::tolower((unsigned char)c);
	return text;
}


bool
ReadSoundSet(const std::string& folder, SoundSet& set)
{
	std::error_code error;
	set = SoundSet();
	set.path = folder;
	set.name = fs::path(folder).filename().string();
	for (const auto& entry : fs::directory_iterator(folder, error)) {
		if (!entry.is_regular_file(error))
			continue;
		std::string name = Lower(entry.path().filename().string());
		if (name.size() < 4 || name.compare(name.size() - 4, 4, ".wav") != 0)
			continue;
		if (name.rfind("loop", 0) == 0)
			set.loops.push_back(entry.path().string());
		else if (name.rfind("load", 0) == 0)
			set.loads.push_back(entry.path().string());
	}
	std::sort(set.loops.begin(), set.loops.end());
	std::sort(set.loads.begin(), set.loads.end());
	return !set.loops.empty() || !set.loads.empty();
}


std::vector<SoundSet>
FindSoundSets(const std::string& parent)
{
	std::vector<SoundSet> sets;
	std::error_code error;
	for (const auto& entry : fs::directory_iterator(parent, error)) {
		SoundSet set;
		if (entry.is_directory(error) && ReadSoundSet(entry.path().string(), set))
			sets.push_back(set);
	}
	std::sort(sets.begin(), sets.end(),
		[](const SoundSet& a, const SoundSet& b) {
			return Lower(a.name) < Lower(b.name);
		});
	return sets;
}

}	// namespace pp
