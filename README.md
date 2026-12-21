# TLBX-1 HexR for SMK-37 Pro

![Static Badge](https://img.shields.io/badge/Version-0.1.1-orange)

## Switching SMK instruments

All seven instruments share one hardware bank. Compatible updates preserve it. Before switching or migrating, use **Back up saved data** with the original firmware running. A `-complete-` file includes all persistent user audio for Animate, SynDRM, HexR or Tape-Deck. Other instruments save patches and settings only. Unsaved edits, live Tape-Deck recordings and browser projects are excluded. Confirming a switch erases previous banks, settings and user audio.

Use the [updater](web/update.html) with one keyboard connected. After restart, use **Finish storage setup** if needed. Restore a matching backup with the updated browser and firmware. The updater checks the file and restores the bank, then restores and verifies audio in the original slots. Empty slots in a complete backup clear the corresponding overrides. Older patch-only files leave audio untouched. If interrupted, keep the file and retry the full restore. Restart to reload settings.

Dense patterns share limited storage. The same pad number in all four user banks shares one 3,840-byte record. If a group is full, save to another pad number. Changing banks alone will not free space.

Experimental standalone adaptation of one HexR tracker. Local native, WASM, SMK and package checks passed. Hardware testing is pending.

## First pattern

Press PLAY for Byte City. SEQ shows four channels. Turn K1 to choose a channel and K2 to scroll. The four faders mix channels 1–4. Use Left/Right to move by 16 rows. The orange row number follows playback when visible.

- Tap a pad to add a C4 with the selected sample, or erase that cell.
- Hold a pad and press a key to enter its pitch. Hold a pad or Shift and turn K1–K8 for note, instrument, velocity, pan, FX1, value, FX2 and value. A blank instrument, velocity or pan inherits that channel's previous value.
- REC toggles note entry on the tracker page. Stopped entry advances the cursor. During playback, keys write to the current row.
- Without a held pad, K3 chooses a sample, K4 selects a pattern, K5 sets tempo, K6 enables song mode, K7 sets the order length and K8 assigns a pattern to the selected order entry. GLOBE → Song exposes the order cursor separately from the playhead. PLAY restarts from the first entry in song mode. Editing does not require stopping playback.

## Instruments and effects

PARA opens the sample editor. K1 selects one of 16 one-shots. In Library Manager, transfer individual user patterns to and from keyboard slots over USB MIDI. Keep audio separately. Each hardware sound accepts a user override of 2–4096 mono signed 8-bit frames at 11,025 Hz. U01–U16 identify replacements in every pattern referencing those sounds. Delete an override to hear its built-in sound again. K2–K7 set level, attack, decay amount, release, cutoff and semitone tune. K8 selects a channel. Pads audition samples. The four keyboard channels each play one sample at a time. C4 plays at the original sample rate.

| Cell command | Value                                            |
| ------------ | ------------------------------------------------ |
| POS          | Start offset 0–100%, with 100 silent             |
| CHANCE       | 0–100% probability                               |
| RAND         | Random sample radius 0–15                        |
| CENTS        | −99 to +99 cents                                 |
| ROLL         | 1–16 evenly spaced strikes, 0 disables repeat    |
| GATE         | Square gate, 0–15 selects divisions 1–16 per bar |
| OFF          | Cancel the persistent gate in that effect column |

FX opens distortion, chorus, delay send, reverb send, level and pan. Shift + Pad 16 opens the visualizer. Shift + GLOBE goes Home.

## Storage and scope

Eight working patterns hold 64 rows each. The song has up to eight order entries. PATCH loads a factory or user pattern into the current working pattern. Pad 4 chooses a bank, pads 1–4 select factory banks and pads 9–12 select user banks. Use Pad 3 to save and Pad 1 to confirm.

Hardware saves persist across restarts. Slots with the same pad number across the four banks share 3,816 bytes of pattern payload. Dense patterns can fill that group. If a save fails, try another pad. Unsaved edits and the song order remain volatile. Browser user patterns use IndexedDB. Export a browser project for all eight working patterns and their order. Browser data stays on the computer.

Desktop sample import, full AHDSR editing, per-sample LFOs, shaped rolls, additional gate waveforms and arbitrary-length collections are outside this first adaptation. Older sibling updaters may not recognize HexR's port.

## Local development

Use Python 3, a host C compiler, Zig 0.13 and the SMK Jieli toolchain. Set ZIG and JIELI_TOOLCHAIN for the build shell. The host compiler generates the kit from tools/kit.c during each build. No stock firmware is needed for native or simulator builds.

```sh
python3 tools/build.py test
python3 tools/build.py wasm
node tests/worklet_test.mjs
python3 tools/build.py smk
node tools/package.mjs --stock "/path/to/SMK-37 Pro_016.fwsc"
node tests/updater_test.mjs --package
```

Serve this folder with `python -m http.server 8802 --bind 127.0.0.1`. Open [the simulator](http://127.0.0.1:8802/web/) or the [updater](http://127.0.0.1:8802/web/update.html). The updater requires the locally packaged build/smk/hexr-update.bin and matching metadata. The product identity is SMK-37_988. Check the updater and recovery path before any hardware trial.

GPL-3.0-only. See LICENSE and vendor/melodee/LICENSING.md. Shared SMK board, display, patch navigation and update code adapted from the sibling TLBX firmware sources. The built-in sample set is generated locally.

## Release version

Run `npm run version:sync` to increment the patch version or
`npm run version:sync -- X.Y.Z` to set a specific version. The command
updates package.json, the README badge and, inside the TLBX-1 workspace,
the expected docs release version. Run `npm run version:sync -- --check`
to check these values without changing them.

The hardware and WASM builds read package.json for **GLOBE → About**.
Rebuild both after a version change, then package the firmware and refresh
the docs snapshot. The hosted installer checks the downloaded version.
Use matching `release/X.Y.Z` and `vX.Y.Z` refs for release builds.
Set the SMK37_V016_URL Actions variable to the official V016 HTTPS download before running the workflow.
