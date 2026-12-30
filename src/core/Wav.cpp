// Copyright 2026, Ian Dumych. MIT licence.
#include "Wav.h"

#include <cstring>
#include <fstream>
#include <iterator>

namespace pp {

static uint32_t
Le32(const uint8_t* p)
{
	return p[0] | (p[1] << 8) | (p[2] << 16) | (uint32_t(p[3]) << 24);
}


static uint16_t
Le16(const uint8_t* p)
{
	return p[0] | (p[1] << 8);
}


static float
Sample(const uint8_t* p, int bits)
{
	switch (bits) {
		case 8:
			return (int(p[0]) - 128) / 128.0f;
		case 16:
			return int16_t(Le16(p)) / 32768.0f;
		case 24:
			return (int32_t((p[0] << 8) | (p[1] << 16) | (uint32_t(p[2]) << 24))
				>> 8) / 8388608.0f;
		default:
			return int32_t(Le32(p)) / 2147483648.0f;
	}
}


bool
DecodeWav(const uint8_t* data, size_t size, Clip& clip, std::string& error)
{
	if (size < 12 || memcmp(data, "RIFF", 4) != 0
		|| memcmp(data + 8, "WAVE", 4) != 0) {
		error = "not a WAV file";
		return false;
	}

	int channels = 0, bits = 0;
	uint32_t rate = 0;
	const uint8_t* pcm = NULL;
	size_t pcmSize = 0;
	for (size_t at = 12; at + 8 <= size;) {
		const uint8_t* chunk = data + at;
		size_t length = Le32(chunk + 4);
		size_t available = size - at - 8;
		if (length > available)
			length = available;
		if (memcmp(chunk, "fmt ", 4) == 0 && length >= 16) {
			uint16_t format = Le16(chunk + 8);
			if (format == 0xfffe && length >= 26)
				format = Le16(chunk + 8 + 24);	// WAVE_FORMAT_EXTENSIBLE
			if (format != 1) {
				error = "only PCM WAV files are supported";
				return false;
			}
			channels = Le16(chunk + 10);
			rate = Le32(chunk + 12);
			bits = Le16(chunk + 22);
		} else if (memcmp(chunk, "data", 4) == 0) {
			pcm = chunk + 8;
			pcmSize = length;
		}
		at += 8 + length + (length & 1);
	}

	if (channels < 1 || rate < 1000 || rate > 384000
		|| (bits != 8 && bits != 16 && bits != 24 && bits != 32)) {
		error = "unsupported WAV format";
		return false;
	}
	if (pcm == NULL) {
		error = "the WAV file has no sound data";
		return false;
	}

	const size_t bytes = bits / 8;
	const size_t frameBytes = bytes * channels;
	const size_t frames = pcmSize / frameBytes;
	std::vector<float> stereo(frames * 2);
	for (size_t i = 0; i < frames; i++) {
		const uint8_t* frame = pcm + i * frameBytes;
		float left = Sample(frame, bits);
		stereo[i * 2] = left;
		stereo[i * 2 + 1] = channels > 1 ? Sample(frame + bytes, bits) : left;
	}

	if (rate == uint32_t(kRate)) {
		clip.samples.swap(stereo);
		return true;
	}

	// linear interpolation is plenty for drive noises
	const double step = double(rate) / kRate;
	const size_t outFrames = size_t(uint64_t(frames) * kRate / rate);
	clip.samples.assign(outFrames * 2, 0.0f);
	for (size_t i = 0; i < outFrames; i++) {
		double position = i * step;
		size_t index = size_t(position);
		float fraction = float(position - index);
		size_t next = index + 1 < frames ? index + 1 : index;
		for (int c = 0; c < 2; c++) {
			clip.samples[i * 2 + c] = stereo[index * 2 + c] * (1 - fraction)
				+ stereo[next * 2 + c] * fraction;
		}
	}
	return true;
}


bool
LoadWav(const std::string& path, Clip& clip, std::string& error)
{
	std::ifstream file(path, std::ios::binary);
	if (!file) {
		error = "can't open " + path;
		return false;
	}
	std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)),
		std::istreambuf_iterator<char>());
	return DecodeWav(data.data(), data.size(), clip, error);
}

}	// namespace pp
