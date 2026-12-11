#!/bin/sh
# Build the vector head.  Needs cc65's ca65 and ld65 -- nothing else.
#
# Two binaries, because one would not fit: the head runs from $6000 to within
# a page of ProDOS, so the NRL rule tables live in a file of their own down at
# $0C00.  The loader BLOADs that one and BRUNs this one.
set -e
cd "$(dirname "$0")"

ca65 -g -o vhead.o  vhead.s
ld65 -t none -Ln vhead.lbl -o vhead.bin vhead.o

# The same head for the Votrax SC-01 firmware: stage 2 of the rules, the
# durations and the mouth table change, nothing else.  VHNRL.BIN is shared.
ca65 -g -D SC01 -o vhead_sc01.o vhead.s
ld65 -t none -Ln vhead_sc01.lbl -o vhead_sc01.bin vhead_sc01.o

ca65    -o nrldata.o nrldata.s
ld65 -t none -o nrldata.bin nrldata.o

printf 'vhead.bin   %6d bytes at $6000\n' "$(wc -c < vhead.bin)"
printf 'vhead_sc01.bin %3d bytes at $6000\n' "$(wc -c < vhead_sc01.bin)"
printf 'nrldata.bin %6d bytes at $0C00\n' "$(wc -c < nrldata.bin)"
