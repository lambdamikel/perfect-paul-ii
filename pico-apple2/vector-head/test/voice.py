"""Which head the tests run: VOICE=sp0256 (the default) or VOICE=sc01.

The two heads are one source assembled twice (src/build.sh); they differ in
stage 2 of the rules, the duration table and the mouth table.  So every test
runs against either, and the oracle changes with it: the SP0256 firmware's
nrl_test for the AL2, the SC-01 firmware's sc01_text for the Votrax -- each
the firmware's own code, built on the PC.
"""
import os, re, subprocess

VOICE = os.environ.get('VOICE', 'sp0256')
assert VOICE in ('sp0256', 'sc01'), 'VOICE is sp0256 or sc01, not %r' % VOICE
SC01 = VOICE == 'sc01'

BIN = '../src/vhead_sc01.bin' if SC01 else '../src/vhead.bin'
LBL = '../src/vhead_sc01.lbl' if SC01 else '../src/vhead.lbl'
HARNESS = 'nrltest_sc01' if SC01 else 'nrltest'       # .bin and .lbl

if SC01:
    _core = open('../../sc01/core/sc01.c').read()
    _tab = _core[_core.index('sc01_phone_names[64] = {'):]
    NAMES = re.findall(r'"(\w+)"', _tab[_tab.index('{') + 1:_tab.index('};')])
    ORACLE = '../../sc01/host/sc01_text'    # build it with sc01/host/Makefile
    UNIT = 'phonemes'
else:
    NAMES = [l.split()[0][3:] for l in open('../tools/allophones.txt')
             if l.startswith('SP_')]
    ORACLE = '../../sp0256/host/nrl_test'   # build it with sp0256/host/Makefile
    UNIT = 'allophones'
assert len(NAMES) == 64
IDS = {n: i for i, n in enumerate(NAMES)}


def expect(text):
    """What the firmware's own text mode makes of text, as codes."""
    out = subprocess.run([ORACLE, text], capture_output=True, text=True).stdout
    if SC01:
        toks = out.split()
    else:
        toks = next(l for l in out.splitlines() if 'al2 :' in l).split('al2 :')[1].split()
    return [IDS[t] for t in toks if t in IDS]
