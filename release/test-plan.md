# Test plan: PowerPlatter

## Fixtures

None. The disk activity comes from reading a large file, or the raw disk, that the
cache hasn't seen yet.

## Fresh state

Delete the settings folder before launch:
- Renku: `~/config/settings/PowerPlatter`
- VitruvianOS: `~/config/settings/PowerPlatter`
- Linux (Hokku): `~/.config/cosmoe/PowerPlatter`

Then the drive is the first one in the list, "1980S Daeyoung DX-3120A".

## Feature checks

### sounds

The package's recordings are found.

Steps: launch the app and take a screenshot.

PASS when: OCR of the window shows "Daeyoung" in the Drive field, and not "Choose
a drive".

### activity

Disk reads reach the app.

Steps:
1. Start a disk read that the cache can't serve:
   - Renku: write a new 300 MB file (`dd if=/dev/zero of=~/pp-test.dat bs=1M
     count=300`), then delete it. Without the kernel counters the app sees data
     entering the file cache, and a cached read wouldn't count again;
   - VitruvianOS: `sudo dd if=<the root disk> of=/dev/null bs=64k count=20000`;
   - Linux: `dd if=<a 200 MB file> of=/dev/null bs=1M iflag=direct`.
2. After 1.5 s, take a screenshot of the window.

PASS when: OCR of the window shows a figure above the 0.20 MB threshold. Write
`PASS activity: <figure> MB (<source label>)` to `{p}-activity.txt`.

The sound itself is checked where the VM records its sound card (Renku x86_64 and
VitruvianOS amd64). The RMS level while the disk is busy must be above the idle
level. This goes in the evidence as a note, not as a gate check: CI's Linux runs
have no sound card.
