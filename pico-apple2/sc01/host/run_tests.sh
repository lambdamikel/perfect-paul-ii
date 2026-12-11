#!/bin/sh
# Perfect Paul ][ SC-01 firmware: the checks that must hold before flashing.
# SPDX-License-Identifier: GPL-3.0-or-later
#
# These run the firmware's OWN protocol and voice code, built in fixed point
# as the card builds it, so a failure here is a failure on the card. Run from
# this directory after `make` (or just `make test`).
# NO set -e: a rejected token must exit 2, and set -e would end the check
# inside $( ) before the status could be reported.
cd "$(dirname "$0")" || exit 1
fail=0
t=$(mktemp -d) || exit 1
trap 'rm -rf "$t"' EXIT
chk() { r=$(eval "$2"); if [ "$r" = "$3" ]; then echo "  pass  $1";
        else echo "  FAIL  $1: got [$r] want [$3]"; fail=1; fi; }

echo "protocol, word by word (proto_test):"
./proto_test > $t/proto.txt; r=$?
sed 's/^/  /' $t/proto.txt
[ $r = 0 ] || { echo "  FAIL  proto_test exited $r"; fail=1; }

echo "the same speech three ways:"
# H EH1 L O U1 PA1 by name, by number, and as raw $C0+ POKEs.
chk "names == numbers == raw POKEs" \
  './pp2_render -P -o $t/a.wav "H EH1 L O U1 PA1" >/dev/null; ./pp2_render -P -o $t/b.wav "27 2 24 38 55 62" >/dev/null; ./pp2_render -o $t/c.wav -p 219,194,216,230,247,254 >/dev/null; md5sum $t/a.wav $t/b.wav $t/c.wav | awk "{print \$1}" | sort -u | wc -l' 1
chk "case insensitive" './pp2_render -P -o $t/d.wav "h eh1 l o u1 pa1" >/dev/null; cmp -s $t/a.wav $t/d.wav && echo same' same
chk "inflection changes the sound" './pp2_render -P -o $t/e.wav "H:3 EH1:3 L:3 O:3 U1:3 PA1:3" >/dev/null; cmp -s $t/a.wav $t/e.wav || echo differs' differs
chk "\$B7 == :3 on every phoneme" './pp2_render -o $t/f.wav -p 183,219,194,216,230,247,254 >/dev/null; cmp -s $t/e.wav $t/f.wav && echo same' same
chk "bad tokens rejected, exit 2" './pp2_render -P -q "XX ZZZZ 99" >/dev/null 2>&1; echo $?' 2
chk "text mode is the default" './pp2_render -q "HELLO" | grep -c "rejected=0"' 1
chk "stage overflow is counted" './pp2_render -P -q "$(python3 -c "print(\" \".join([\"AH\"]*5000))")" 2>/dev/null | grep -oE "dropped=[0-9]+" | grep -cv "dropped=0"' 1

echo "the core's tables:"
chk "core/sc01_fxtab.h regenerates identically" './sc01_mktab 2>/dev/null > $t/fx.h && cmp -s $t/fx.h ../core/sc01_fxtab.h && echo same' same

[ $fail = 0 ] && echo "ALL PASS" || { echo "SOME CHECKS FAILED"; exit 1; }
