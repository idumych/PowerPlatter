// Copyright 2026, Ian Dumych. MIT licence.
#include "Engine.h"

// V\OS picks B_MEDIA_HOST_ENDIAN from ByteOrder.h: include it first
#include <ByteOrder.h>
#include <Autolock.h>
#include <MediaDefs.h>
#include <Message.h>
#include <SoundPlayer.h>

#include <algorithm>

static const bigtime_t kTick = bigtime_t(pp::kBurstSeconds * 1000000);
static const bigtime_t kSampleInterval
	= bigtime_t(pp::kSampleSeconds * 1000000);


Engine::Engine(BMessenger target)
	:
	fLock("engine"),
	fTarget(target)
{
}


Engine::~Engine()
{
	fQuit = true;
	if (fThread >= 0) {
		status_t result;
		wait_for_thread(fThread, &result);
	}
	if (fPlayer != NULL) {
		fPlayer->Stop();
		delete fPlayer;
	}
}


bool
Engine::Start()
{
	fThread = spawn_thread(_MonitorThread, "disk watcher", B_NORMAL_PRIORITY,
		this);
	if (fThread >= 0)
		resume_thread(fThread);

	media_raw_audio_format format = media_raw_audio_format::wildcard;
	format.frame_rate = pp::kRate;
	format.channel_count = 2;
	format.format = media_raw_audio_format::B_AUDIO_FLOAT;
	format.byte_order = B_MEDIA_HOST_ENDIAN;
	fPlayer = new BSoundPlayer(&format, "PowerPlatter", _PlayBuffer, NULL,
		this);
	if (fPlayer->InitCheck() != B_OK) {
		delete fPlayer;
		fPlayer = NULL;
		return false;
	}
	fPlayer->Start();
	fPlayer->SetHasData(true);
	return true;
}


static bool
LoadClips(const std::vector<std::string>& paths,
	std::vector<pp::ClipRef>& clips, std::string& error)
{
	for (const std::string& path : paths) {
		auto clip = std::make_shared<pp::Clip>();
		if (!pp::LoadWav(path, *clip, error))
			return false;
		clips.push_back(clip);
	}
	return true;
}


bool
Engine::LoadSets(const pp::SoundSet& loopSet, const pp::SoundSet& loadSet,
	std::string& error)
{
	// decode outside the lock: the audio thread must not wait for files
	std::vector<pp::ClipRef> loops, loads;
	if (!LoadClips(loopSet.loops, loops, error)
		|| !LoadClips(loadSet.loads, loads, error))
		return false;

	BAutolock _(fLock);
	fLoop = loops.empty() ? pp::ClipRef()
		: loops[fActivity.PickLoad(loops.size())];
	fLoads.swap(loads);
	fMixer.SetAmbience(fLoop, fAmbience);
	if (fActivity.Busy() && !fLoads.empty())
		fMixer.StartLoad(fLoads[fActivity.PickLoad(fLoads.size())]);
	else
		fMixer.StopLoad();
	return true;
}


void
Engine::SetBadSector(const std::string& path)
{
	auto clip = std::make_shared<pp::Clip>();
	std::string error;
	if (!pp::LoadWav(path, *clip, error))
		clip.reset();
	BAutolock _(fLock);
	fBad = clip;
}


void
Engine::SetAmbience(bool on)
{
	BAutolock _(fLock);
	fAmbience = on;
	fMixer.SetAmbience(fLoop, on);
}


void
Engine::SetVolume(float volume)
{
	BAutolock _(fLock);
	fMixer.SetVolume(volume);
}


void
Engine::SetThreshold(double mb)
{
	BAutolock _(fLock);
	fThreshold = mb;
}


void
Engine::SetDriveAge(double chance)
{
	BAutolock _(fLock);
	fDriveAge = chance;
}


int32
Engine::_MonitorThread(void* data)
{
	static_cast<Engine*>(data)->_Monitor();
	return 0;
}


void
Engine::_Monitor()
{
	bigtime_t nextSample = system_time();
	while (!fQuit) {
		uint64_t bytes = 0;
		bool sample = system_time() >= nextSample;
		bool haveBytes = sample && fCounter.Read(bytes);
		if (sample)
			nextSample += kSampleInterval;

		BMessage update(kMsgActivity);
		{
			BAutolock _(fLock);
			if (haveBytes) {
				switch (fActivity.Sample(bytes, fThreshold)) {
					case pp::Activity::kStarted:
						if (!fLoads.empty()) {
							fMixer.StartLoad(
								fLoads[fActivity.PickLoad(fLoads.size())]);
						}
						break;
					case pp::Activity::kStopped:
						fMixer.StopLoad();
						fMixer.StopBurst();
						break;
					default:
						break;
				}
			}
			// DiskClick's drive age: a bad sector now and then while busy
			if (fActivity.Busy()) {
				if (fActivity.BadSector(fDriveAge))
					fMixer.StartBurst(fLoads, fBad);
				else
					fMixer.StopBurst();
			}
			update.AddDouble("mb", fActivity.LastMB());
			update.AddBool("busy", fActivity.Busy());
		}
		if (sample) {
			update.AddString("source",
				DiskCounter::SourceLabel(fCounter.CurrentSource()));
			fTarget.SendMessage(&update);
		}
		snooze(kTick);
	}
}


void
Engine::_PlayBuffer(void* cookie, void* buffer, size_t size,
	const media_raw_audio_format& format)
{
	Engine* engine = static_cast<Engine*>(cookie);
	const size_t channels = std::max<uint32>(1, format.channel_count);
	const bool isFloat = format.format == media_raw_audio_format::B_AUDIO_FLOAT;
	const size_t sampleBytes = isFloat ? sizeof(float) : sizeof(int16);
	const size_t frames = size / (sampleBytes * channels);

	std::vector<float>& mix = engine->fScratch;
	if (mix.size() < frames * 2)
		mix.resize(frames * 2);
	{
		BAutolock _(engine->fLock);
		engine->fMixer.Render(mix.data(), frames);
	}

	for (size_t i = 0; i < frames; i++) {
		for (size_t c = 0; c < channels; c++) {
			float value = mix[i * 2 + std::min<size_t>(c, 1)];
			if (isFloat)
				static_cast<float*>(buffer)[i * channels + c] = value;
			else {
				static_cast<int16*>(buffer)[i * channels + c]
					= int16(value * 32767);
			}
		}
	}
}
