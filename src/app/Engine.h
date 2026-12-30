// Copyright 2026, Ian Dumych. MIT licence.
// Plays the drive: watches the disks and drives the mixer.
#pragma once

#include "Activity.h"
#include "DiskCounter.h"
#include "Mixer.h"
#include "SoundSets.h"

#include <Locker.h>
#include <Messenger.h>
#include <OS.h>

#include <string>
#include <vector>

class BSoundPlayer;
struct media_raw_audio_format;

// sent to the target after every sample: "mb" (double), "busy" (bool),
// "source" (string)
static const uint32 kMsgActivity = 'actv';

class Engine {
public:
						Engine(BMessenger target);
						~Engine();

	// false if there is no sound output; the disks are still watched
	bool				Start();

	// the ambience comes from loopSet, the load sounds from loadSet
	// (the same set, or two different ones after Randomize)
	bool				LoadSets(const pp::SoundSet& loopSet,
							const pp::SoundSet& loadSet, std::string& error);
	void				SetBadSector(const std::string& path);
	void				SetAmbience(bool on);
	void				SetVolume(float volume);
	void				SetThreshold(double mb);
	void				SetDriveAge(double chance);

private:
	static int32		_MonitorThread(void* data);
	void				_Monitor();
	static void			_PlayBuffer(void* cookie, void* buffer, size_t size,
							const media_raw_audio_format& format);

	BLocker				fLock;
	pp::Mixer			fMixer;
	pp::Activity		fActivity;
	DiskCounter			fCounter;
	std::vector<pp::ClipRef> fLoads;
	pp::ClipRef			fLoop;
	pp::ClipRef			fBad;
	bool				fAmbience = false;
	double				fThreshold = 0.2;
	double				fDriveAge = 0;

	BMessenger			fTarget;
	BSoundPlayer*		fPlayer = NULL;
	std::vector<float>	fScratch;
	thread_id			fThread = -1;
	volatile bool		fQuit = false;
};
