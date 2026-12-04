# Crystal Quest (PSP Homebrew)

A small original third-person island-collecting adventure for PSP and PPSSPP.

## Controls
- Analog stick: move around the island
- Cross (X): jump
- Start: begin / pause / resume
- Select: return to title screen
- After collecting all ten crystals: X or Start restarts the adventure

## Build
Requires the PSPDEV toolchain and PSPSDK:
`make`

The build produces `EBOOT.PBP`, which is the native PSP homebrew package format. The web emulator's Pages workflow builds this package and makes it available as a built-in library install.
