# Changelog

## [0.1.0] - 2026-12-19

- Added shared SMK-37 storage and verified backup and restore in the updater. Compatible updates keep saves. Confirming an instrument switch erases the previous banks and settings. Back up each instrument before switching.
- Added a four-channel, 64-row HexR tracker with two effect columns, live note entry, eight working patterns and song ordering.
- Added 16 factory sounds with hardware user sample overrides, 64 factory patterns, channel faders, shared FX and visualizers.
- Added individual user pattern transfers over USB MIDI.
- Added persistent keyboard user patterns and browser patch storage, project export and import.
- Added simulator and SMK-37 Pro build sources and offline updater packaging for SMK-37_988.
- Added `npm run version:sync` for package.json, the README badge and the hosted release version. Hardware and simulator About screens, installer metadata and release assets now use the package version. Find About after Overload under GLOBE.
- Added automated builds for release branches and publication of versioned firmware assets for matching tags.
