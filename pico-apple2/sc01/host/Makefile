# Host build of the Perfect Paul ][ SC-01 firmware's protocol and voice.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   make            sc01_text, pp2_render, proto_test, sc01_mktab
#   make test       runs run_tests.sh: everything that must hold before flashing
#   make say T="HELLO WORLD"   renders it as the card would, to say.wav
#   make tables-check          regenerates core/sc01_fxtab.h and compares
#   make tables                regenerates it in place
#
# The core is built as the card builds it, in fixed point, so a render here
# is the card's output sample for sample.
CFLAGS ?= -O2 -std=gnu11 -Wall -Wextra
VOICE   = -I.. -I../core -I../../sp0256 -DSC01_FIXED -DPP2_SC_TRACE

VOICE_SRC = ../pp2_sc01.c ../text_sc01.c ../../sp0256/nrl.c ../core/sc01.c sc01_rom.c
VOICE_DEP = $(VOICE_SRC) ../pp2_sc01.h ../pp2_resample.h ../core/sc01.h ../core/sc01_fxtab.h

all: sc01_text pp2_render proto_test sc01_mktab

sc01_rom.c: ../rom/sc01a.bin ../bin2c.cmake
	cmake -DIN=../rom/sc01a.bin -DOUT=$@ -P ../bin2c.cmake

sc01_text: sc01_text.c ../text_sc01.c ../text_sc01.h ../../sp0256/nrl.c ../../sp0256/nrl.h
	$(CC) $(CFLAGS) -o $@ sc01_text.c ../text_sc01.c ../../sp0256/nrl.c

pp2_render: pp2_render.c $(VOICE_DEP)
	$(CC) $(CFLAGS) $(VOICE) -o $@ pp2_render.c $(VOICE_SRC)

proto_test: proto_test.c $(VOICE_DEP)
	$(CC) $(CFLAGS) $(VOICE) -o $@ proto_test.c $(VOICE_SRC)

# The table generator builds the core in double; it is not part of the card.
sc01_mktab: sc01_mktab.c ../core/sc01.c ../core/sc01.h
	$(CC) $(CFLAGS) -I../core -o $@ sc01_mktab.c -lm

tables: sc01_mktab
	./sc01_mktab > ../core/sc01_fxtab.h

tables-check: sc01_mktab
	@./sc01_mktab > fxtab.tmp && cmp -s fxtab.tmp ../core/sc01_fxtab.h \
	  && echo "core/sc01_fxtab.h: regenerates identically" \
	  || { echo "core/sc01_fxtab.h: DIFFERS from what sc01_mktab makes"; rm -f fxtab.tmp; exit 1; }
	@rm -f fxtab.tmp

test: all
	./run_tests.sh

say: pp2_render
	./pp2_render -o say.wav "$(T)"

clean:
	rm -f sc01_text pp2_render proto_test sc01_mktab sc01_rom.c say.wav fxtab.tmp
.PHONY: all test say tables tables-check clean
