# The SC-01-A phoneme ROM

`sc01a.bin`, 512 bytes: CRC32 `fc416227`, SHA1
`1d6da90b1807a01b5e186ef08476119a862b5e6d`. These are the hashes MAME's
`votrax` device lists for `sc01a`, and the file matches them. It is the same
file the Jace Apple II emulator carries
(`src/main/resources/jace/data/sc01a.bin`).

The build embeds it with `../bin2c.cmake` as `const uint8_t sc01_rom[512]`,
and so does `../host/Makefile`. The core reads phoneme parameters from it
exactly as the chip does, so this file is the voice.

It is a dump of Votrax's mask ROM, not code written for this project, and no
licence in this repository applies to it. It ships here for the same reason
the SP0256 firmware ships the AL2's mask ROM: without it nobody can rebuild
the firmware, and the UF2s in `firmware/` contain it anyway.
