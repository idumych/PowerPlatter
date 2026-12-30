// Copyright 2026, Ian Dumych. MIT licence.
// Mixes the drive's ambience, its load sounds and bad-sector bursts.
// Not thread safe: the app calls it under one lock from the window and
// the audio thread.
#pragma once

#include "Wav.h"

#include <memory>
#include <vector>

namespace pp {

typedef std::shared_ptr<const Clip> ClipRef;

class Mixer {
public:
	void		SetVolume(float volume) { fVolume = volume; }
	float		Volume() const { return fVolume; }

	// the looping hum of the idle drive
	void		SetAmbience(ClipRef clip, bool on);
	// a load sound, looped while the disk is busy
	void		StartLoad(ClipRef clip);
	void		StopLoad();
	// a bad sector: every load sound once and the bad-sector sound looped
	void		StartBurst(const std::vector<ClipRef>& loads, ClipRef bad);
	void		StopBurst();
	void		StopAll();

	// stereo float frames
	void		Render(float* out, size_t frames);
	size_t		CountVoices() const { return fVoices.size(); }

private:
	enum Role { kAmbience, kLoad, kBurst };
	struct Voice {
		ClipRef	clip;
		size_t	position;
		float	gain;
		float	target;
		float	step;		// gain change per frame
		bool	loop;
		Role	role;
	};

	void		_Add(ClipRef clip, Role role, bool loop, int fadeMs);
	void		_FadeOut(Role role, bool loopsOnly = false);

	std::vector<Voice> fVoices;
	float		fVolume = 0.5f;
};

}	// namespace pp
