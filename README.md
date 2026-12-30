# PowerPlatter

![PowerPlatter: hear your disks like it's 1989](docs/hero.png)

**The sound of an old hard disk, played from your disks' real activity**, natively
on [Renku OS](https://github.com/RenkuOS/Source) (a fork of Haiku), on
[VitruvianOS](https://v-os.dev) (V\OS), a BeOS-like OS based on Linux, and on Linux
through [Hokku](https://github.com/idumych/hokku).

PowerPlatter watches how much your disks read and write. When they get busy, it
plays the seek and click sounds of a real drive, and it lets them fade out when the
disk goes quiet. There are 64 recorded drives, from 1980 to 2020, to choose from.
An amber light in the Deskbar flickers with the disk, like a computer's front panel.
It is written against the BeAPI.

> **[Download PowerPlatter 0.1.0](https://github.com/idumych/PowerPlatter/releases/tag/v0.1.0)**
> for Renku OS (x86_64), VitruvianOS (amd64) and Linux (x86_64, aarch64).
> Renku: `pkgman install ./powerplatter-0.1.0-1-x86_64.hpkg` ·
> VitruvianOS: `sudo apt install ./powerplatter_0.1.0-1_amd64.deb` ·
> Linux: `chmod +x PowerPlatter-0.1.0-x86_64.AppImage && ./PowerPlatter-0.1.0-x86_64.AppImage`
> (`-aarch64` on ARM). arm64 packages for Renku and VitruvianOS come in a later release.
> [Status](#status) says what has been tested.

## Where it comes from

PowerPlatter is a port of [DiskClick](https://deervo.itch.io/diskclick) by Deervo,
a Python tool for Windows. It takes from DiskClick:

- the drive recordings: 64 drives and the bad-sector sound, used unchanged;
- how it reacts: one disk sample every 0.65 s, the threshold in MB, a random
  "load" sound looped while the disk is busy, the "drive age" chance of bad sectors,
  Randomize, and loading your own sound folders.

The program itself is new code in C++. DiskClick and its recordings are MIT-licensed
(© 2024 Deervo, see [third_party/diskclick](third_party/diskclick)). PowerPlatter is
**not affiliated with or endorsed by Deervo**. It looks and behaves like a Haiku app,
following the
[Haiku Human Interface Guidelines](https://www.haiku-os.org/community/getting-involved/designing/).

## Features

**Sound**
- **Real activity:** reads and writes on all your disks, measured every 0.65 s.
  Above the threshold, a random seek sound from the chosen drive loops; below it,
  the sound fades out.
- **64 drives:** pick one from the Drive menu, from a 1980s Daeyoung to drives of 2020.
- **Drive ambience:** the drive's spindle hum, playing all the time.
- **Drive age:** the older the drive, the more often a busy disk hits a "bad
  sector": a burst of seeks and a grinding loop until the disk goes quiet.
- **Randomize:** one drive's hum with another drive's seeks.
- **Your own sounds:** "Other sound folder…" plays any folder in DiskClick's format
  (`loop*.wav` for the hum, `load*.wav` for the seeks).

**Light**
- **In the window:** amber while the disk works, dark when it rests.
- **In the Deskbar:** "Drive ▸ Show light in Deskbar" adds the light next to the
  clock. It follows the disk even when the window is closed. Click it to open
  PowerPlatter or to remove it.

**Where the numbers come from** (shown in the window)
- **Disk counters:** the kernel's count of bytes each disk reads and writes, which
  is what the light and sounds use when the system has it. Renku gains it with
  [RenkuOS/Source#2550](https://github.com/RenkuOS/Source/pull/2550) (open).
- **File cache (approximate):** without the counters, PowerPlatter watches the file
  cache grow. That sees reads that miss the cache and newly written data, but not
  reads served from the cache, nor data written again over cached pages.
- **Disk statistics:** on Linux and VitruvianOS, `/proc/diskstats`, whole disks only.

On Linux there is no Deskbar, so the light is in the window only.

Volume, threshold, drive age, the drive and the window's place are remembered.

## Screenshots

Taken on Renku OS hrev60072 in a VM, with the kernel change from #2550, unless the
caption says otherwise.

| | |
|---|---|
| ![The PowerPlatter window while the disk is busy](docs/screenshots/renku-busy.png) | ![The Drive menu](docs/screenshots/renku-drive-menu.png) |
| **Disk busy**: 314 MB in the last sample, the light on | **Drive menu**: Randomize, your own sounds, the Deskbar light |
| ![The list of 64 recorded drives](docs/screenshots/renku-drives.png) | ![The light in the Deskbar, lit](docs/screenshots/renku-deskbar-light.png) <br><br> ![The light's menu in the Deskbar](docs/screenshots/renku-deskbar-menu.png) |
| **The drives**: 64 recordings, 1980 to 2020 | **The Deskbar light**: lit during a disk read, and its menu |
| ![PowerPlatter on VitruvianOS while the disk is busy](docs/screenshots/vos-busy.png) | ![PowerPlatter on Linux while the disk is busy](docs/screenshots/linux-busy.png) |
| **VitruvianOS** (amd64): reading `/proc/diskstats` | **Linux** (X11, through Hokku) |

## Status

| Part | State |
|---|---|
| Portable core (`src/core/`: WAV reading, mixer, activity, sound sets, disk statistics) | Unit tests pass on the host (`make test`), and also in a build with address and undefined-behaviour sanitizers; all 207 drive recordings decode |
| Sound | Works on Renku: checked in QEMU's recording of the VM's sound card. The hum plays, the seeks start when the disk gets busy and fade when it goes quiet |
| Light in the window and the Deskbar | Works on Renku: lit during disk reads and writes, dark when idle; the Deskbar menu works |
| Disk counters (kernel) | Work on Renku with #2550: the light and sounds follow real disk traffic |
| File-cache fallback | Works on Renku without #2550: follows reads that miss the cache |
| `.hpkg` for Renku x86_64 | 0.1.0: installed and tested on Renku hrev60072 (stock kernel, so the file-cache fallback) in a VM |
| `.deb` for VitruvianOS amd64 | 0.1.0: installed and tested on V\OS in a VM: sound set, disk statistics, the Deskbar light |
| AppImage for Linux | 0.1.0: x86_64 tested under X11 (Xvfb); x86_64 and aarch64 start under X11 and Wayland in CI |

**Known limits:**
- Without #2550, Renku can't measure writes or reads served from the cache, so the
  drive stays quiet for them.
- The recordings are quiet: 50 % volume is softer than most system sounds.

**Where it differs from DiskClick:**
- It samples every 0.65 s all the time. DiskClick waits up to a second longer between
  samples while the disk is idle, so it reacts later to a disk that just got busy.
- No drive picker: DiskClick shows one, but always measures all disks, as
  PowerPlatter does.
- No themes or debug window; it follows the system's look.
- A light in the Deskbar, which DiskClick doesn't have.

## Platforms

| Platform | State |
|---|---|
| Renku OS x86_64 | 0.1.0 `.hpkg`; tested in a VM |
| Renku OS arm64 | Not in 0.1.0: Renku's arm64 repository lists a system package it doesn't serve (404), so the package can't be built against it |
| VitruvianOS amd64 | 0.1.0 `.deb`; tested in a VM |
| VitruvianOS arm64 | Not in 0.1.0: the V\OS arm64 repository has `vos-buildtools` from an older build than `vos` and `vos-dev`, so the SDK can't be put together |
| Linux (through Hokku), x86_64 and aarch64 | 0.1.0 AppImages; x86_64 tested, aarch64 started in CI |

## Using it

Start PowerPlatter and use the disk: open folders, copy files, build something.
Pick a drive in the Drive menu, set how busy the disk must be with Threshold, and
make the drive older with Drive age if you want to hear bad sectors.

| Keys | Action |
|---|---|
| Alt+R | Randomize: one drive's hum with another drive's seeks |
| Alt+O | Choose another sound folder |
| Alt+Q | Quit |

## Building

On Renku OS (or Haiku), with `gcc`, `make` and `haiku_devel` installed:

    make            # ./PowerPlatter
    make test       # unit tests of the portable core (any OS)

Run `./PowerPlatter` from the source folder: it finds the recordings in `sounds/`.
On a Linux host, `make test` runs the core tests, and
`sh tools/haiku-typecheck.sh` checks the BeAPI sources against Haiku's headers.

## How it's built

- `src/core/` is plain C++ with no BeAPI headers, unit-tested on any host: it reads
  WAV files, mixes the voices with their fades, decides when the disk is busy, and
  finds the sound sets.
- `src/app/` is the BeAPI side: a `BSoundPlayer` plays the mix, a thread samples the
  disk, and `DiskCounter` reads the activity from the kernel counters, the file cache
  or `/proc/diskstats`.
- The light (`DiskLight.cpp`) is an archivable view, so the Deskbar can load it from
  the app itself (on VitruvianOS, from `PowerPlatterLight.so`). It reads the disk on
  its own, every 100 ms.

## Licence

MIT, see [LICENSE](LICENSE). Copyright 2026, Ian Dumych. The drive recordings are
© 2024 Deervo, MIT, see [third_party/diskclick/LICENSE](third_party/diskclick/LICENSE).
