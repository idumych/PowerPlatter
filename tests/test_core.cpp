// Copyright 2026, Ian Dumych. MIT licence.
// Host tests for the portable core: make test
#include "Activity.h"
#include "DiskStats.h"
#include "Mixer.h"
#include "SoundSets.h"
#include "Wav.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using namespace pp;

static int sFailures = 0;

#define CHECK(condition) \
	do { \
		if (!(condition)) { \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
			sFailures++; \
		} \
	} while (0)


static void
Put32(std::vector<uint8_t>& out, uint32_t value)
{
	for (int i = 0; i < 4; i++)
		out.push_back(value >> (8 * i));
}


static void
Put16(std::vector<uint8_t>& out, uint16_t value)
{
	out.push_back(value);
	out.push_back(value >> 8);
}


// a WAV file with an extra chunk before "data", as some editors write
static std::vector<uint8_t>
MakeWav(int channels, uint32_t rate, int bits, const std::vector<int32_t>& raw)
{
	std::vector<uint8_t> data;
	for (int32_t value : raw) {
		for (int i = 0; i < bits / 8; i++)
			data.push_back(value >> (8 * i));
	}
	std::vector<uint8_t> out = {'R', 'I', 'F', 'F'};
	Put32(out, 4 + 24 + 12 + 8 + data.size());
	out.insert(out.end(), {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '});
	Put32(out, 16);
	Put16(out, 1);
	Put16(out, channels);
	Put32(out, rate);
	Put32(out, rate * channels * bits / 8);
	Put16(out, channels * bits / 8);
	Put16(out, bits);
	out.insert(out.end(), {'L', 'I', 'S', 'T'});
	Put32(out, 3);	// odd length: padded to 4
	out.insert(out.end(), {'a', 'b', 'c', 0});
	out.insert(out.end(), {'d', 'a', 't', 'a'});
	Put32(out, data.size());
	out.insert(out.end(), data.begin(), data.end());
	return out;
}


static void
TestWav()
{
	Clip clip;
	std::string error;

	std::vector<uint8_t> stereo = MakeWav(2, kRate, 16,
		{16384, -16384, 0, 32767});
	CHECK(DecodeWav(stereo.data(), stereo.size(), clip, error));
	CHECK(clip.Frames() == 2);
	CHECK(std::fabs(clip.samples[0] - 0.5f) < 1e-4);
	CHECK(std::fabs(clip.samples[1] + 0.5f) < 1e-4);

	std::vector<uint8_t> mono = MakeWav(1, kRate, 16, {-32768, 8192});
	CHECK(DecodeWav(mono.data(), mono.size(), clip, error));
	CHECK(clip.Frames() == 2);
	CHECK(clip.samples[0] == -1.0f && clip.samples[1] == -1.0f);
	CHECK(std::fabs(clip.samples[3] - 0.25f) < 1e-4);

	std::vector<uint8_t> deep = MakeWav(1, kRate, 24, {-4194304, 4194304});
	CHECK(DecodeWav(deep.data(), deep.size(), clip, error));
	CHECK(std::fabs(clip.samples[0] + 0.5f) < 1e-4);
	CHECK(std::fabs(clip.samples[2] - 0.5f) < 1e-4);

	std::vector<uint8_t> byteWide = MakeWav(1, kRate, 8, {255, 128});
	CHECK(DecodeWav(byteWide.data(), byteWide.size(), clip, error));
	CHECK(clip.samples[0] > 0.99f && clip.samples[2] == 0.0f);

	// 48 kHz, as a third of DiskClick's sets: one second stays one second
	std::vector<int32_t> second(48000, 1000);
	std::vector<uint8_t> fast = MakeWav(1, 48000, 16, second);
	CHECK(DecodeWav(fast.data(), fast.size(), clip, error));
	CHECK(clip.Frames() == size_t(kRate));

	std::vector<uint8_t> junk = {'R', 'I', 'F', 'F', 0, 0, 0, 0};
	CHECK(!DecodeWav(junk.data(), junk.size(), clip, error));
	std::vector<uint8_t> cut = MakeWav(2, kRate, 16, {1, 2, 3, 4});
	cut.resize(cut.size() - 3);	// a truncated file plays what is there
	CHECK(DecodeWav(cut.data(), cut.size(), clip, error));
	CHECK(clip.Frames() == 1);
}


static ClipRef
Tone(size_t frames, float value)
{
	auto clip = std::make_shared<Clip>();
	clip->samples.assign(frames * 2, value);
	return clip;
}


static void
TestMixer()
{
	Mixer mixer;
	mixer.SetVolume(1.0f);
	std::vector<float> out(kRate * 2);

	ClipRef hum = Tone(100, 0.5f);
	mixer.SetAmbience(hum, true);
	mixer.SetAmbience(hum, true);	// no second copy
	CHECK(mixer.CountVoices() == 1);
	mixer.Render(out.data(), kRate / 2);
	CHECK(std::fabs(out[0]) < 0.01f);	// fades in
	CHECK(std::fabs(out[(kRate / 2 - 1) * 2] - 0.5f) < 1e-4);

	ClipRef load = Tone(50, 0.25f);
	mixer.StartLoad(load);
	mixer.Render(out.data(), kRate / 2);
	CHECK(std::fabs(out[(kRate / 2 - 1) * 2] - 0.75f) < 1e-4);
	mixer.StopLoad();
	mixer.Render(out.data(), kRate / 2);
	CHECK(mixer.CountVoices() == 1);	// the load sound faded out and went
	CHECK(std::fabs(out[(kRate / 2 - 1) * 2] - 0.5f) < 1e-4);

	mixer.SetVolume(0.5f);
	mixer.Render(out.data(), 10);
	CHECK(std::fabs(out[0] - 0.25f) < 1e-4);

	// a burst: one-shots end by themselves, the bad sector loops until stopped
	ClipRef bad = Tone(30, 0.1f);
	mixer.StartBurst({load, load}, bad);
	mixer.StartBurst({load}, bad);	// one bad-sector loop at most
	CHECK(mixer.CountVoices() == 5);
	mixer.Render(out.data(), kRate / 2);
	CHECK(mixer.CountVoices() == 2);
	mixer.StopBurst();
	mixer.Render(out.data(), kRate / 2);
	CHECK(mixer.CountVoices() == 1);

	mixer.SetVolume(1.0f);
	for (int i = 0; i < 40; i++)
		mixer.StartBurst({Tone(kRate, 0.9f)}, bad);
	CHECK(mixer.CountVoices() <= 24);
	mixer.Render(out.data(), kRate / 2);
	CHECK(out[(kRate / 2 - 1) * 2] <= 1.0f);	// clipped, not wrapped

	mixer.StopAll();
	mixer.Render(out.data(), kRate / 2);
	CHECK(mixer.CountVoices() == 0);
	mixer.SetAmbience(nullptr, true);	// a set without a loop
	CHECK(mixer.CountVoices() == 0);
}


static void
TestActivity()
{
	Activity activity(1);
	const uint64_t mb = 1024 * 1024;
	CHECK(activity.Sample(5000 * mb, 0.2) == Activity::kNone);	// start point
	CHECK(!activity.Busy());
	CHECK(activity.Sample(5000 * mb + mb / 10, 0.2) == Activity::kNone);
	CHECK(activity.Sample(5001 * mb, 0.2) == Activity::kStarted);
	CHECK(activity.Busy() && std::fabs(activity.LastMB() - 0.9) < 1e-5);
	CHECK(activity.Sample(5003 * mb, 0.2) == Activity::kNone);
	CHECK(activity.Sample(5003 * mb, 0.2) == Activity::kStopped);
	CHECK(!activity.BadSector(1.0));	// only while busy
	CHECK(activity.Sample(10, 0.2) == Activity::kNone);	// counter went back
	CHECK(activity.Sample(10 + mb, 0.01) == Activity::kStarted);
	CHECK(activity.BadSector(1.0));
	CHECK(!activity.BadSector(0));

	int seen[3] = {0, 0, 0};
	for (int i = 0; i < 300; i++)
		seen[activity.PickLoad(3)]++;
	CHECK(seen[0] > 0 && seen[1] > 0 && seen[2] > 0);
	CHECK(activity.PickLoad(0) == -1);
}


static void
TestDiskStats()
{
	const std::string text =
		"   8       0 sda 100 0 2000 0 50 0 1000 0 0 0 0\n"
		"   8       1 sda1 90 0 1800 0 40 0 900 0 0 0 0\n"
		" 259       0 nvme0n1 1 0 4 0 1 0 4 0 0 0 0 0 0 0 0 0 0\n"
		"   7       0 loop0 5 0 999 0 0 0 0 0 0 0 0\n"
		"garbage\n";
	uint64_t bytes = DiskStatsBytes(text, [](const std::string& name) {
		return name == "sda" || name == "nvme0n1";
	});
	CHECK(bytes == (2000 + 1000 + 4 + 4) * 512ULL);

	namespace fs = std::filesystem;
	fs::path sys = fs::temp_directory_path() / "pp-test-sysblock";
	fs::remove_all(sys);
	fs::create_directories(sys / "sda");
	fs::create_directories(sys / "loop0");
	fs::create_directories(sys / "fd0");
	CHECK(IsPhysicalDisk("sda", sys.string()));
	CHECK(IsPhysicalDisk("fd0", sys.string()));	// floppies click too
	CHECK(!IsPhysicalDisk("sda1", sys.string()));
	CHECK(!IsPhysicalDisk("loop0", sys.string()));
	fs::remove_all(sys);
}


static void
TestSoundSets()
{
	namespace fs = std::filesystem;
	fs::path root = fs::temp_directory_path() / "pp-test-sets";
	fs::remove_all(root);
	fs::create_directories(root / "1987 Seagate");
	fs::create_directories(root / "Empty");
	fs::create_directories(root / "a Conner");
	for (const char* name : {"1987 Seagate/looping.wav",
			"1987 Seagate/load2.wav", "1987 Seagate/Load.WAV",
			"1987 Seagate/notes.txt", "a Conner/load.wav"})
		std::ofstream(root / name) << "x";

	std::vector<SoundSet> sets = FindSoundSets(root.string());
	CHECK(sets.size() == 2);
	if (sets.size() == 2) {
		CHECK(sets[0].name == "1987 Seagate");
		CHECK(sets[0].loops.size() == 1 && sets[0].loads.size() == 2);
		CHECK(sets[1].name == "a Conner" && sets[1].loops.empty());
	}
	CHECK(FindSoundSets((root / "missing").string()).empty());
	fs::remove_all(root);
}


// optional: every WAV of a real set folder decodes (PP_SETS=<folder>)
static void
TestRealSets()
{
	const char* folder = getenv("PP_SETS");
	if (folder == NULL)
		return;
	int files = 0;
	for (const SoundSet& set : FindSoundSets(folder)) {
		for (const auto* list : {&set.loops, &set.loads}) {
			for (const std::string& path : *list) {
				Clip clip;
				std::string error;
				if (!LoadWav(path, clip, error) || clip.Frames() == 0) {
					printf("FAIL %s: %s\n", path.c_str(), error.c_str());
					sFailures++;
				}
				files++;
			}
		}
	}
	printf("decoded %d files from %s\n", files, folder);
}


int
main()
{
	TestWav();
	TestMixer();
	TestActivity();
	TestDiskStats();
	TestSoundSets();
	TestRealSets();
	if (sFailures != 0) {
		printf("%d check(s) failed\n", sFailures);
		return 1;
	}
	printf("all core tests passed\n");
	return 0;
}
