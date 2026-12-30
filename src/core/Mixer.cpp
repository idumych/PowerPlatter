// Copyright 2026, Ian Dumych. MIT licence.
#include "Mixer.h"

#include <algorithm>

namespace pp {

// the fades DiskClick uses: 120 ms for loops and stops, 220 ms one-shots
static const int kLoopFadeMs = 120;
static const int kShotFadeMs = 220;
static const size_t kMaxVoices = 24;


static float
FadeStep(int ms)
{
	return 1.0f / (ms * kRate / 1000.0f);
}


void
Mixer::_Add(ClipRef clip, Role role, bool loop, int fadeMs)
{
	if (!clip || clip->Frames() == 0)
		return;
	if (fVoices.size() >= kMaxVoices) {
		// drop the oldest voice that is fading out, or else the oldest one
		auto it = std::find_if(fVoices.begin(), fVoices.end(),
			[](const Voice& v) { return v.target == 0; });
		fVoices.erase(it != fVoices.end() ? it : fVoices.begin());
	}
	fVoices.push_back(Voice{clip, 0, 0.0f, 1.0f, FadeStep(fadeMs), loop,
		role});
}


void
Mixer::_FadeOut(Role role, bool loopsOnly)
{
	for (Voice& voice : fVoices) {
		if (voice.role == role && (!loopsOnly || voice.loop)) {
			voice.target = 0;
			voice.step = FadeStep(kLoopFadeMs);
		}
	}
}


void
Mixer::SetAmbience(ClipRef clip, bool on)
{
	for (const Voice& voice : fVoices) {
		if (on && voice.role == kAmbience && voice.target > 0
			&& voice.clip == clip)
			return;	// already playing
	}
	_FadeOut(kAmbience);
	if (on)
		_Add(clip, kAmbience, true, kLoopFadeMs);
}


void
Mixer::StartLoad(ClipRef clip)
{
	_FadeOut(kLoad);
	_Add(clip, kLoad, true, kLoopFadeMs);
}


void
Mixer::StopLoad()
{
	_FadeOut(kLoad);
}


void
Mixer::StartBurst(const std::vector<ClipRef>& loads, ClipRef bad)
{
	for (const ClipRef& clip : loads)
		_Add(clip, kBurst, false, kShotFadeMs);
	bool badPlaying = false;
	for (const Voice& voice : fVoices) {
		if (voice.role == kBurst && voice.loop && voice.target > 0)
			badPlaying = true;
	}
	if (!badPlaying)
		_Add(bad, kBurst, true, kLoopFadeMs);
}


void
Mixer::StopBurst()
{
	_FadeOut(kBurst, true);
}


void
Mixer::StopAll()
{
	_FadeOut(kAmbience);
	_FadeOut(kLoad);
	_FadeOut(kBurst);
}


void
Mixer::Render(float* out, size_t frames)
{
	std::fill(out, out + frames * 2, 0.0f);
	for (Voice& voice : fVoices) {
		const float* samples = voice.clip->samples.data();
		const size_t length = voice.clip->Frames();
		for (size_t i = 0; i < frames; i++) {
			if (voice.gain < voice.target)
				voice.gain = std::min(voice.target, voice.gain + voice.step);
			else if (voice.gain > voice.target)
				voice.gain = std::max(voice.target, voice.gain - voice.step);
			if (voice.position >= length) {
				if (!voice.loop) {
					voice.target = voice.gain = 0;
					break;
				}
				voice.position = 0;
			}
			const float gain = voice.gain * fVolume;
			out[i * 2] += samples[voice.position * 2] * gain;
			out[i * 2 + 1] += samples[voice.position * 2 + 1] * gain;
			voice.position++;
		}
	}
	fVoices.erase(std::remove_if(fVoices.begin(), fVoices.end(),
		[](const Voice& v) { return v.target == 0 && v.gain == 0; }),
		fVoices.end());
	for (size_t i = 0; i < frames * 2; i++)
		out[i] = std::clamp(out[i], -1.0f, 1.0f);
}

}	// namespace pp
