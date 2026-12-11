; ---------------------------------------------------------------------------
; nrl_stage2, SC-01 edition -- phonemes to Votrax SC-01 codes.
;
; Assembled instead of the AL2 stage 2 when SC01 is defined.  Stage 1 is the
; same for both chips, because both firmwares run the same nrl.c; this is a
; transcription of text_to_sc01() in ../../sc01/text_sc01.c, and its tables
; (sc01data.inc) are generated from that file by mksc01_a2.py, which also
; refuses to run if the lines transcribed here as code have changed.
;
; What the SC-01 needs is simpler than the AL2:
;   * its plosives carry their own closure, so no pause goes in front;
;   * most vowels come in several lengths of one sound, and the rules mark no
;     stress, so the length comes from a proxy: the only vowel of a word gets
;     the long variant, the vowels of a longer word the short one;
;   * diphthongs are two codes, as Votrax's own examples build them.
; ---------------------------------------------------------------------------
vw      = tmp1                  ; vowels in the current word

nrl_stage2:
        jsr nrl_gem             ; BIZZY's zz is said once, as in the C
        lda #0
        sta an
        sta i2

@loop:  lda i2
        cmp pn
        JCS @end
        ldx i2
        lda ph,x
        sta cur
        lda #P_BOUND            ; prev, or a boundary at the start
        sta prev
        ldx i2
        beq @noprev
        dex
        lda ph,x
        sta prev
@noprev:
        lda #P_BOUND            ; next, or a boundary at the end
        sta nextp
        ldx i2
        inx
        cpx pn
        bcs @nonext
        lda ph,x
        sta nextp
@nonext:
        ; At a word's first phoneme, count the word's vowels.  Vowels are
        ; phonemes 0..15, below P_p -- mksc01_a2.py checks that numbering.
        lda i2
        beq @count
        lda prev
        cmp #P_BOUND
        bne @counted
@count: lda #0
        sta vw
        ldx i2
@cnt:   cpx pn
        bcs @counted
        lda ph,x
        cmp #P_BOUND
        beq @counted
        cmp #P_p
        bcs @cnext
        inc vw
@cnext: inx
        jmp @cnt
@counted:
        lda cur
        cmp #P_BOUND            ; a boundary is a short pause
        bne @notb
        lda #SC_PA0
        jmp @put
@notb:  cmp #P_p
        bcs @cons

        ; A vowel.  "fOr", "abOArd": the data sheet's own O before r, long
        ; or short by the same proxy.  The r itself stays.
        cmp #P_AO
        beq @or
        cmp #P_OW
        bne @vow
@or:    lda nextp
        cmp #P_r
        bne @vow
        lda vw
        cmp #1
        bne @o2
        lda #SC_O1
        jmp @put
@o2:    lda #SC_O2
        jmp @put

@vow:   ldx cur
        lda vw
        cmp #1
        bne @short
        lda sc_vlong,x
        jsr nrl_put
        ldx cur
        lda sc_vlong2,x
        jmp @second
@short: lda sc_vshort,x
        jsr nrl_put
        ldx cur
        lda sc_vshort2,x
@second:
        beq @adv                ; 0: a single phoneme
        jmp @put

@cons:  sec                     ; A = cur, P_p..P_WH
        sbc #P_p
        tax
        lda sc_cons,x
        cmp #$FF
        bne @put
        lda cur                 ; the four that depend on their neighbours
        cmp #P_t
        beq @t
        cmp #P_WH
        beq @wh
        cmp #P_CH
        beq @ch

        ; j, and CH below: the affricates get their stop in front, unless
        ; the spelling already gave them one -- JUDGE and WATCH end d-j, t-CH.
        lda prev
        cmp #P_d
        beq @j1
        lda #SC_D
        jsr nrl_put
@j1:    lda #SC_J
        jmp @put

@ch:    lda prev
        cmp #P_t
        beq @ch1
        lda #SC_T
        jsr nrl_put
@ch1:   lda #SC_CH
        jmp @put

@wh:    lda #SC_H
        jsr nrl_put
        lda #SC_W
        jmp @put

        ; DT is the data sheet's flap, "buTTer": a t between two vowels.
@t:     lda prev
        cmp #P_p
        bcs @tt
        lda nextp
        cmp #P_p
        bcs @tt
        lda #SC_DT
        jmp @put
@tt:    lda #SC_T

@put:   jsr nrl_put
@adv:   inc i2
        jmp @loop

@end:   lda #SC_PA1             ; let the last sound finish before the
        jmp nrl_put             ; card's queue goes idle
