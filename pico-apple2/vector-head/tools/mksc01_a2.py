"""The SC-01 head's tables: stage 2, durations and mouth shapes, as 6502 data.

The head speaks through either firmware.  With the SC-01 one, stage 1 of the
rules is unchanged -- both firmwares run the same nrl.c -- and only stage 2
differs: ARPAbet to the SC-01's 64 phonemes instead of the AL2's allophones.
That stage is ../../sc01/text_sc01.c, and its tables are read out of it here,
the same way mknrl_a2.py reads nrl.c, so the head says what the card's own
text mode says.  The few context rules in its code are transcribed in
../src/sc01s2.inc instead; this script refuses to run if the C no longer
reads the way that transcription assumes.

    python3 mksc01_a2.py             # writes ../src/sc01data.inc
    python3 mksc01_a2.py --measure   # first re-measures sc01_samples.txt

The durations are measured, never taken from the data sheet: the SP0256 head
found the sheet up to 45% long for its chip.  d(X) = samples("PA1 X X PA1")
- samples("PA1 X PA1"), from the firmware's own host renderer, which is the
card's output sample for sample.  They do not depend on the inflection, and
they add up: a whole sentence comes out within a few samples of the sum.
"""
import os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
SC01 = os.path.join('..', '..', 'sc01')
RENDER = os.path.join(SC01, 'host', 'pp2_render')
RATE = 22050.0                          # pp2_render writes 22.05 kHz

# ---- the SC-01's names and codes, from the core and from text_sc01.c ------
core = open(os.path.join(SC01, 'core', 'sc01.c')).read()
tab = core[core.index('sc01_phone_names[64] = {'):]
tab = tab[tab.index('{') + 1:tab.index('};')]
NAMES = re.findall(r'"(\w+)"', tab)
assert len(NAMES) == 64, len(NAMES)

src = open(os.path.join(SC01, 'text_sc01.c')).read()
V = {m.group(1): int(m.group(2), 16)
     for m in re.finditer(r'V_(\w+)=0x([0-9A-Fa-f]+)', src)}
assert len(V) == 64 and all(NAMES[c] == n for n, c in V.items()), \
    'text_sc01.c and sc01.c disagree about the phoneme numbering'

# ---- the phoneme numbering the 6502 rules use (nrlsym.inc, from nrl.c) ----
P = {m.group(1): int(m.group(2))
     for m in re.finditer(r'^P_(\w+)\s*=\s*(\d+)', open('../src/nrlsym.inc').read(), re.M)}
VOWELS = ['IY', 'IH', 'EY', 'EH', 'AE', 'AA', 'AO', 'OW', 'UH', 'UW', 'ER',
          'AX', 'AH', 'AY', 'AW', 'OY']
assert [P[v] for v in VOWELS] == list(range(16)), 'vowels are not P 0..15'
CONS = [n for n, i in sorted(P.items(), key=lambda kv: kv[1])
        if 16 <= i < P['BOUND']]
assert len(CONS) == 25, CONS

# ---- stage 2's tables, out of text_sc01.c ----------------------------------
def vowel_table(name):
    body = src[src.index('static const uint8_t %s[16][2] = {' % name):]
    body = body[:body.index('};')]
    t = {m.group(1): (V[m.group(2)], V[m.group(3)[2:]] if m.group(3) != '0' else 0)
         for m in re.finditer(r'\[P_(\w+)\]\s*=\s*\{V_(\w+),\s*(V_\w+|0)\s*\}', body)}
    assert sorted(t) == sorted(VOWELS), (name, sorted(t))
    return [t[v] for v in VOWELS]

VLONG, VSHORT = vowel_table('vowel_long'), vowel_table('vowel_short')

SPECIAL = {'t', 'CH', 'j', 'WH'}         # in sc01s2.inc, as code
single = {m.group(1): V[m.group(2)]
          for m in re.finditer(r'case P_(\w+):\s*PUT\(V_(\w+)\); break;', src)}
assert set(single) | SPECIAL == set(CONS) and not set(single) & SPECIAL, \
    ('consonants', sorted(set(CONS) - set(single) - SPECIAL))

# What sc01s2.inc transcribes as code.  If any of these lines changes in the
# firmware, the transcription has to be looked at again, so stop here.
for line in [
    'if ((cur == P_AO || cur == P_OW) && next == P_r) {',
    'PUT(vowels_in_word == 1 ? V_O1 : V_O2);',
    'const uint8_t *v = (vowels_in_word == 1) ? vowel_long[cur] : vowel_short[cur];',
    'case P_t:  PUT(is_vowel_phon(prev) && is_vowel_phon(next) ? V_DT : V_T); break;',
    'case P_WH: PUT(V_H); PUT(V_W); break;',
    'case P_CH: if (prev != P_t) PUT(V_T); PUT(V_CH); break;',
    'case P_j:  if (prev != P_d) PUT(V_D); PUT(V_J); break;',
    'if (cur == P_BOUND) { PUT(V_PA0); continue; }',
    'PUT(V_PA1);   /* let the last sound finish before the queue goes idle */',
    'if (w > 0 && ph[i] == ph[w-1] && !is_vowel_phon(ph[i])) continue;',
    'if (initial || i == 0) {',
]:
    assert line in src, 'text_sc01.c changed; re-check sc01s2.inc against: ' + line

# ---- mouth shapes ------------------------------------------------------------
# Michael's ten classes from mkhead.py, by sound, as its comments define them:
# rest; shut (M P B); small (AX IH and most consonants); mid (EH EY AE);
# wide (AA AY AW); ee (IY YY, stretched); oo (UW WW SH, rounded);
# oh (OW AO OR); fv (F V); th (TH L DH).  The SC-01 phonemes go in the class
# of the sound they are, which is the class the AL2 table gives the same
# sound: R, ER, CH, SH and ZH round the lips there too.
REST, SHUT, SMALL, MID, WIDE, EE, OO, OH, FV, TH = range(10)
CLASS = {
    'PA0': REST, 'PA1': REST, 'STOP': REST,
    'M': SHUT, 'B': SHUT, 'P': SHUT,
    'EH3': MID, 'EH2': MID, 'EH1': MID, 'EH': MID,
    'A2': MID, 'A1': MID, 'A': MID, 'AY': MID, 'AE': MID, 'AE1': MID,
    'AH2': WIDE, 'AH1': WIDE, 'AH': WIDE,
    'I3': SMALL, 'I2': SMALL, 'I1': SMALL, 'I': SMALL,
    'UH3': SMALL, 'UH2': SMALL, 'UH1': SMALL, 'UH': SMALL,
    'E': EE, 'E1': EE, 'Y': EE, 'Y1': EE,
    'OO1': OO, 'OO': OO, 'U': OO, 'U1': OO, 'IU': OO, 'W': OO, 'R': OO,
    'ER': OO, 'SH': OO, 'ZH': OO, 'CH': OO,
    'O': OH, 'O1': OH, 'O2': OH, 'AW': OH, 'AW1': OH, 'AW2': OH,
    'V': FV, 'F': FV,
    'TH': TH, 'THV': TH, 'L': TH,
    'DT': SMALL, 'T': SMALL, 'D': SMALL, 'K': SMALL, 'G': SMALL, 'N': SMALL,
    'NG': SMALL, 'S': SMALL, 'Z': SMALL, 'H': SMALL, 'J': SMALL,
}
assert sorted(CLASS) == sorted(NAMES), sorted(set(NAMES) ^ set(CLASS))
VIS = [CLASS[n] for n in NAMES]

# ---- durations ---------------------------------------------------------------
def samples(seq):
    out = subprocess.run([RENDER, '-P', '-q', seq], capture_output=True,
                         text=True, check=True).stdout
    return int(re.search(r'samples=(\d+)', out).group(1))

if '--measure' in sys.argv:
    if not os.access(RENDER, os.X_OK):
        subprocess.run(['make', '-C', os.path.join(SC01, 'host'), 'pp2_render'],
                       check=True)
    d = [samples('PA1 %s %s PA1' % (n, n)) - samples('PA1 %s PA1' % n)
         for n in NAMES]
    with open('sc01_samples.txt', 'w') as f:
        for n, s in zip(NAMES, d):
            f.write('%-4s %d\n' % (n, s))
    # The check that makes a table of single durations usable at all.
    c = samples('PA1') - d[V['PA1']]
    for text in ['THE QUICK BROWN FOX JUMPS OVER THE LAZY DOG',
                 'HELLO. I AM A VECTOR HEAD WITH A VOWTRAX VOICE.']:
        seq = subprocess.run([os.path.join(SC01, 'host', 'sc01_text'), text],
                             capture_output=True, text=True, check=True).stdout.split()
        got = samples(' '.join(seq))
        want = sum(d[NAMES.index(x)] for x in seq) + c
        print('%3d phonemes: %d samples, the table says %d (%+d)'
              % (len(seq), got, want, got - want))

rows = [l.split() for l in open('sc01_samples.txt')]
assert [r[0] for r in rows] == NAMES
q = [int(round(int(r[1]) / RATE * 4000.0)) for r in rows]
assert max(q) < 4096, max(q)

# ---- the include ---------------------------------------------------------------
def by8(f, label, vals, fmt, names=None):
    f.write('%s\n' % label)
    for j in range(0, len(vals), 8):
        f.write('        .byte ' + ','.join(fmt % v for v in vals[j:j + 8])
                + ('   ; ' + ' '.join(names[j:j + 8]) if names else '') + '\n')

with open(os.path.join('..', 'src', 'sc01data.inc'), 'w') as f:
    f.write('; Generated by mksc01_a2.py -- do not edit.\n'
            '; The SC-01 head: stage 2 from ../../sc01/text_sc01.c, durations\n'
            '; measured with ../../sc01/host/pp2_render, mouth classes by sound.\n\n')
    for n in ['PA0', 'PA1', 'DT', 'T', 'D', 'H', 'W', 'CH', 'J', 'O1', 'O2']:
        f.write('SC_%-4s = %d\n' % (n, V[n]))
    f.write('\n; stage 2: each ARPAbet vowel (P 0..15) as one or two SC-01 codes,\n'
            '; long for the only vowel of a word, short otherwise; 0 = none\n')
    by8(f, 'sc_vlong:', [a for a, b in VLONG], '%d', VOWELS)
    by8(f, 'sc_vlong2:', [b for a, b in VLONG], '%d', VOWELS)
    by8(f, 'sc_vshort:', [a for a, b in VSHORT], '%d', VOWELS)
    by8(f, 'sc_vshort2:', [b for a, b in VSHORT], '%d', VOWELS)
    f.write('\n; the consonants P_p..P_WH; $FF = decided in code (t CH j WH)\n')
    by8(f, 'sc_cons:', [0xFF if c in SPECIAL else single[c] for c in CONS],
        '$%02X', CONS)
    f.write('\n; SC-01 code -> mouth shape\n')
    by8(f, 'sc_viseme:', VIS, '%d', NAMES)
    f.write('\n; SC-01 code -> duration in quarter milliseconds, measured\n')
    by8(f, 'allo_dur4:              ; low bytes', q, '<%d', NAMES)
    by8(f, 'allo_dur4h:             ; high bytes', q, '>%d')
print('sc01data.inc: durations %d..%d quarter-ms (%.0f..%.0f ms)'
      % (min(q), max(q), min(q) / 4.0, max(q) / 4.0))
