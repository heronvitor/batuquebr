fm1-emu 0.6.0: the M-VAVE FM-1 emulator, for linux-x86_64
https://github.com/joakimeriksson/fm1-emu

fm1-live plays a firmware live: the FM-1's screen and panel in a window, the computer keyboard
as the keys, every MIDI input of the computer, audio out.
It has an x86-64 JIT. If the sound stutters, lower the clock: --mhz 160.

It needs ALSA and X11. Debian 12, Ubuntu 22.04:
    sudo apt install libasound2 libx11-6 libxkbcommon0 libxcursor1 libxrandr2 libxi6
Ubuntu 24.04 and later: libasound2t64 in place of libasound2.

Play a firmware package (.fwsc): a community firmware (the list, with each author's link:
https://joakimeriksson.github.io/fm1-emu/ ; the packages: https://thefirmwarehub.com/) or
M-VAVE's own FM-1.fwsc:

    ./fm1-live --fwsc felucca.fwsc
    ./fm1-live --fwsc FM-1.fwsc --syx bank.syx     (M-VAVE's own, a DX7 bank loaded)
    ./fm1-live --help

fm1-emu is the batch runner for tests and debugging: WAV and screen output, breakpoints, memory
dumps (see the repository's README).

MIT licensed. The firmwares are their authors'.
