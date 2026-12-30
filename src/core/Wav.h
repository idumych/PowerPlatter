// Copyright 2026, Ian Dumych. MIT licence.
// WAV files as stereo float samples at the mixer's rate.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace pp {

constexpr int kRate = 44100;

struct Clip {
	std::vector<float> samples;	// interleaved left/right at kRate
	size_t Frames() const { return samples.size() / 2; }
};

// PCM WAV, 8, 16, 24 or 32 bits, any number of channels (the first two
// are used) and any rate (resampled to kRate).
bool DecodeWav(const uint8_t* data, size_t size, Clip& clip,
	std::string& error);
bool LoadWav(const std::string& path, Clip& clip, std::string& error);

}	// namespace pp
