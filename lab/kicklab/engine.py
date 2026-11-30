"""R1 "Staged Distortion" engine - Python prototype.

This is the REFERENCE for source/dsp/kickengine.cpp. Same blocks, same order, same math.
If you change one, change the other, then run lab/test_plugin_vs_proto.py.

Chain (see docs/PLUGIN_DESIGN.md):
  mono in -> [pad delay] -> upsample ->
     Stage 1: LowCut, Punch bell (env), Tok bell, Sub bell -> Drive -> Shaper -> DC block
     Stage 2: Tok bell (1), Resonant Sub bell (env) -> Drive*0.6 -> Shaper -> DC block
     Stage 3: Tok bell (0.6), Resonant Sub bell (env/2) -> Drive*0.35 -> Shaper -> DC block
     Headroom trim (-9 dB)
     Post-EQ: LowCut, Resonant Sub (env), Tok bell (1/2), Punch bell (env x1.5), Mud cut, Crunch, Air LP -> Soft clip
  -> downsample -> OTT (3-band, mix env) -> Width (side >200 Hz) -> Tail gate (env) * Output * makeup (+5.5 dB)
  -> Final safety clip (-0.3 dBFS)

Why the headroom trim: every stage clips to a near-square wave at 0 dBFS. Without headroom the post soft clip
and the safety clip flatten every post-EQ move again, so Tok / Punch / Crunch / Sub knobs did almost nothing.
"""
import math

import numpy as np
from numba import njit

from . import halfband as hb
from .spec import INDEX, LFO_RATE_BEATS, P_KIND, P_MAX, P_WARP

CTRL = 16  # control rate: envelopes + filter coefficients update every 16 base samples
TWO_PI = 2.0 * math.pi
RATE_BEATS = np.array(LFO_RATE_BEATS)

# Halfband filters as one padded 2D array (numba-friendly). Row k = stage k+1.
TAP_LEN = np.array([len(hb.H1), len(hb.H2), len(hb.H3)], dtype=np.int64)
HB = np.zeros((3, TAP_LEN.max()))
for _k, _h in enumerate((hb.H1, hb.H2, hb.H3)):
    HB[_k, : len(_h)] = _h
TOTAL_LATENCY = hb.TOTAL_LATENCY
PAD_BASE = np.array(hb.PAD_BASE, dtype=np.int64)
PAD_TOP = np.array(hb.PAD_TOP, dtype=np.int64)
STAGE_OFFSET = np.array(hb.STAGE_OFFSET, dtype=np.int64)

# Param indices (must match spec order)
P = {k: v for k, v in INDEX.items()}
I_DIST, I_STAGES, I_ROOT, I_QUAL = P["dist_type"], P["stages"], P["root"], P["quality"]
I_DRIVE, I_TOK, I_TONE, I_CRUNCH, I_MUD = P["drive"], P["tok"], P["tone"], P["crunch"], P["mud"]
I_PUNCH, I_SUB, I_RESO, I_DENS, I_WIDTH = P["punch"], P["sub"], P["reso"], P["density"], P["width"]
I_LEN, I_OUT = P["length"], P["output"]
I_PT, I_PF, I_PTO = P["punch_time"], P["punch_from"], P["punch_to"]
I_SD, I_SH, I_SS = P["sub_decay"], P["sub_hold"], P["sub_slide"]
I_DS, I_DE, I_DRF, I_DRT = P["dens_start"], P["dens_end"], P["dens_rise_from"], P["dens_rise_to"]
I_FADE, I_SENS = P["tail_fade"], P["trig_sens"]
I_L1 = P["lfo1_target"]  # target, rate, shape, depth, fade follow in this order
I_L2 = P["lfo2_target"]

# LFO targets
T_DRIVE, T_TOK, T_TONE, T_SUB, T_CRUNCH, T_DENS, T_WIDTH = 1, 2, 3, 4, 5, 6, 7

# Biquad slots
B_PREHP, B_PUNCH, B_TOK0, B_SUB0 = 0, 1, 2, 5
B_POSTHP, B_POSTSUB, B_MUD, B_CRUNCH, B_AIR = 8, 9, 10, 11, 12
B_TRIG = 13
B_OTT_LP1, B_OTT_HP1, B_OTT_LP2, B_OTT_HP2, B_OTT_AP = 14, 16, 18, 20, 22
B_WIDTH = 23
B_TRIG_MID = 27   # 2 biquads: high-pass 600 Hz, 24 dB/oct
B_TRIG_HIGH = 29  # 2 biquads: high-pass 2.5 kHz, 24 dB/oct
B_POSTTOK = 31
B_POSTPUNCH = 32
NUM_BQ = 33

# Fixed constants (tuned by ear later)
STAGE_DRIVE = np.array([1.0, 0.6, 0.35])
STAGE_TOK = np.array([1.0, 1.0, 0.6])
POST_TOK_AMT = 0.5     # post-EQ Tok bell = 1/2 of the Tok knob
POST_SUB_AMT = 1.0     # post-EQ resonant sub = full sub envelope
POST_PUNCH_AMT = 1.5   # post-EQ punch bell = 1.5 x punch envelope (the attack is short)
HEADROOM_DB = 9.0  # trim before the post-EQ (room for its boosts)
MAKEUP_DB = 5.5    # given back before the safety clip
OTT_UP_AMT = np.array([1.0, 0.8, 0.5])
OTT_DOWN_THR = -20.0  # dB, downward compression above this level
OTT_DOWN_AMT = 0.75   # strength of the downward part (1 = full ratio 4)
PUNCH_Q = 0.7         # post-EQ punch bell Q (broad)


# --------------------------------------------------------------------------- helpers
@njit(cache=True)
def plain(pn, i):
    """Knob position -> plain value. Same math as spec.warp_plain / params.h toPlain."""
    n = pn[i]
    k = P_KIND[i]
    if k == 2:
        return math.floor(n * P_MAX[i] + 0.5)
    u0, u1, u2, u3, a, b = P_WARP[i, 0], P_WARP[i, 1], P_WARP[i, 2], P_WARP[i, 3], P_WARP[i, 4], P_WARP[i, 5]
    if n < a:
        u = u0 + (u1 - u0) * n / a
    elif n <= b or b >= 1.0:
        u = u1 + (u2 - u1) * (n - a) / (b - a)
    else:
        u = u2 + (u3 - u2) * (n - b) / (1.0 - b)
    return math.exp(u) if k == 1 else u


@njit(cache=True)
def root_hz(idx):
    # Root note in the 38-74 Hz zone: D#1..B1 or C2..D2
    midi = 36 + idx if idx <= 2 else 24 + idx
    return 440.0 * 2.0 ** ((midi - 69) / 12.0)


@njit(cache=True)
def clampf(f, fs):
    return min(max(f, 10.0), 0.45 * fs)


@njit(cache=True)
def bq_peak(c, i, fs, f, q, gdb):
    f = clampf(f, fs)
    A = 10.0 ** (gdb / 40.0)
    w0 = TWO_PI * f / fs
    cw = math.cos(w0)
    al = math.sin(w0) / (2.0 * q)
    a0 = 1.0 + al / A
    c[i, 0] = (1.0 + al * A) / a0
    c[i, 1] = (-2.0 * cw) / a0
    c[i, 2] = (1.0 - al * A) / a0
    c[i, 3] = (-2.0 * cw) / a0
    c[i, 4] = (1.0 - al / A) / a0


@njit(cache=True)
def bq_hp(c, i, fs, f, q):
    f = clampf(f, fs)
    w0 = TWO_PI * f / fs
    cw = math.cos(w0)
    al = math.sin(w0) / (2.0 * q)
    a0 = 1.0 + al
    c[i, 0] = ((1.0 + cw) / 2.0) / a0
    c[i, 1] = (-(1.0 + cw)) / a0
    c[i, 2] = ((1.0 + cw) / 2.0) / a0
    c[i, 3] = (-2.0 * cw) / a0
    c[i, 4] = (1.0 - al) / a0


@njit(cache=True)
def bq_lp(c, i, fs, f, q):
    f = clampf(f, fs)
    w0 = TWO_PI * f / fs
    cw = math.cos(w0)
    al = math.sin(w0) / (2.0 * q)
    a0 = 1.0 + al
    c[i, 0] = ((1.0 - cw) / 2.0) / a0
    c[i, 1] = (1.0 - cw) / a0
    c[i, 2] = ((1.0 - cw) / 2.0) / a0
    c[i, 3] = (-2.0 * cw) / a0
    c[i, 4] = (1.0 - al) / a0


@njit(cache=True)
def bq_ap(c, i, fs, f, q):
    f = clampf(f, fs)
    w0 = TWO_PI * f / fs
    cw = math.cos(w0)
    al = math.sin(w0) / (2.0 * q)
    a0 = 1.0 + al
    c[i, 0] = (1.0 - al) / a0
    c[i, 1] = (-2.0 * cw) / a0
    c[i, 2] = (1.0 + al) / a0
    c[i, 3] = (-2.0 * cw) / a0
    c[i, 4] = (1.0 - al) / a0


@njit(cache=True)
def bq(c, s, i, x):
    y = c[i, 0] * x + s[i, 0]
    s[i, 0] = c[i, 1] * x - c[i, 3] * y + s[i, 1]
    s[i, 1] = c[i, 2] * x - c[i, 4] * y
    return y


@njit(cache=True)
def softclip(x, knee, ceil):
    s = x / ceil
    a = abs(s)
    if a <= knee:
        return x
    y = knee + (1.0 - knee) * math.tanh((a - knee) / (1.0 - knee))
    return (y if s > 0 else -y) * ceil


@njit(cache=True)
def shaper(kind, x):
    if kind == 0 or kind == 1:  # Hard B / Hard A (A adds a lowpass after)
        return min(max(x, -1.0), 1.0)
    if kind == 2:  # Soft
        return math.tanh(x)
    if kind == 3:  # Asym
        return math.tanh(x + 0.35) - math.tanh(0.35)
    if kind == 4:  # Fold
        return math.sin(0.5 * math.pi * 4.0 * math.tanh(x / 4.0))
    c = min(max(x, -1.0), 1.0)  # Crush: 16 levels per side
    return math.floor(c * 16.0 + 0.5) / 16.0


# --------------------------------------------------------------------------- envelopes
# All envelopes are pure functions of u = time since hit / kick length (0..1).
@njit(cache=True)
def env_punch(u, pt):
    if u < 0.0 or u >= pt:
        return 0.0
    v = 1.0 - u / pt
    return v * v


@njit(cache=True)
def env_sub(u, decay, hold, slide):
    end = hold * (1.0 - slide)
    if u < 0.0 or u >= 1.0:
        return end
    if u < decay:
        s = 1.0 - u / decay
        return hold + (1.0 - hold) * s * s
    if u < 0.7:
        return hold
    return hold * (1.0 - slide * (u - 0.7) / 0.3)


@njit(cache=True)
def env_dens(u, a, b, rf, rt):
    rt = max(rt, rf + 0.01)
    if u < 0.0 or u >= rt:  # idle or after the rise -> tail value
        return b
    if u <= rf:
        return a
    s = (u - rf) / (rt - rf)
    return a + (b - a) * s * s * (3.0 - 2.0 * s)


@njit(cache=True)
def env_amp(u, fade):
    if u < 0.0:
        return 1.0  # idle (never hit yet): open
    if u >= 1.0:
        return 0.0
    start = 1.0 - fade
    if fade <= 0.0 or u <= start:
        return 1.0
    c = (u - start) / fade
    return 0.5 * (1.0 + math.cos(math.pi * c))


@njit(cache=True)
def lfo_shape(shape, p):
    if shape == 0:
        return math.sin(TWO_PI * p)
    if shape == 1:
        return (2.0 / math.pi) * math.asin(math.sin(TWO_PI * p))
    if shape == 2:
        return 2.0 * p - 1.0
    return 1.0 - 2.0 * p


@njit(cache=True)
def add_lfo(pn, base, t, u, beat, mods):
    target = int(plain(pn, base))
    if target == 0 or t < 0.0:
        return
    period = beat * RATE_BEATS[int(plain(pn, base + 1))]
    ph = t / period
    ph = ph - math.floor(ph)
    v = lfo_shape(int(plain(pn, base + 2)), ph)
    fade = plain(pn, base + 4) / 100.0
    f = min(1.0, u / fade) if fade > 0.0 else 1.0
    mods[target] += plain(pn, base + 3) / 100.0 * v * f


@njit(cache=True)
def region_time(n, last, prev, off, fs):
    """Seconds since the hit that is 'active' in a region delayed by `off` samples. -1 = idle."""
    if last >= 0 and n - last >= off:
        return (n - last - off) / fs
    if prev >= 0 and n - prev >= off:
        return (n - prev - off) / fs
    return -1.0


# --------------------------------------------------------------------------- render
@njit(cache=True)
def _render(x, pn, fs, bpm, out_l, out_r, hits, ext, use_ext):
    K = int(plain(pn, I_QUAL))
    F = 1 << K
    fso = fs * F
    dist = int(plain(pn, I_DIST))
    nst = int(plain(pn, I_STAGES)) + 1
    f0 = root_hz(int(plain(pn, I_ROOT)))

    c = np.zeros((NUM_BQ, 5))
    s = np.zeros((NUM_BQ, 2))
    # static base-rate filters
    bq_hp(c, B_TRIG, fs, 150.0, 0.7071)
    for j in range(2):
        bq_hp(c, B_TRIG_MID + j, fs, 600.0, 0.7071)
        bq_hp(c, B_TRIG_HIGH + j, fs, 2500.0, 0.7071)
    for j in range(2):
        bq_lp(c, B_OTT_LP1 + j, fs, 88.0, 0.7071)
        bq_hp(c, B_OTT_HP1 + j, fs, 88.0, 0.7071)
        bq_lp(c, B_OTT_LP2 + j, fs, 2500.0, 0.7071)
        bq_hp(c, B_OTT_HP2 + j, fs, 2500.0, 0.7071)
    bq_ap(c, B_OTT_AP, fs, 2500.0, 0.7071)
    for j in range(4):
        bq_hp(c, B_WIDTH + j, fs, 200.0, 0.7071)

    # oversampling state
    up_h = np.zeros((3, HB.shape[1]))
    dn_h = np.zeros((3, HB.shape[1]))
    pad_b = np.zeros(max(PAD_BASE[K], 1))
    pad_b_pos = 0
    pad_t = np.zeros(max(PAD_TOP[K], 1))
    pad_t_pos = 0
    buf = np.zeros(8)
    tmp = np.zeros(8)

    lp_a = np.zeros(3)
    dc_x = np.zeros(3)
    dc_y = np.zeros(3)
    a_lp = 1.0 - math.exp(-TWO_PI * 5000.0 / fso)
    dc_r = math.exp(-TWO_PI * 10.0 / fso)

    # trigger: 3 detector bands (>150 Hz, >600 Hz, >2.5 kHz), each with fast + slow envelope
    fast = np.zeros(3)
    slow = np.zeros(3)
    det = np.zeros(3)
    lvl = 0.0  # full-band input level (confirmation + level-jump backup detector)
    lvl_min = 0.0  # lowest input level since 1/4 beat after the last hit (0 before the first hit)
    settle = 0.0
    cla = math.exp(-1.0 / (0.001 * fs))
    clr = math.exp(-1.0 / (0.100 * fs))
    cand = -1  # candidate hit waiting for confirmation
    cand_max = 0.0
    conf_len = int(math.floor(0.001 * fs + 0.5))  # 1 ms
    conf_thr = 10.0 ** (-30.0 / 20.0)
    cfa = math.exp(-1.0 / (0.0003 * fs))
    cfr = math.exp(-1.0 / (0.020 * fs))
    csa = math.exp(-1.0 / (0.015 * fs))
    csr = math.exp(-1.0 / (0.150 * fs))
    last = -1
    prev = -1
    ext_pos = 0  # next external hit (use_ext: HYSTERIA engine B takes engine A's hits)

    # OTT
    ott_env = np.zeros(3)
    o_att = math.exp(-1.0 / (0.001 * fs))
    o_rel = math.exp(-1.0 / (0.060 * fs))
    bands = np.zeros(3)

    # width delay
    wd = int(math.floor(0.0006 * fs + 0.5))
    wbuf = np.zeros(max(wd, 1))
    w_pos = 0

    drive_gain = np.zeros(3)
    mods_s = np.zeros(8)
    mods_p = np.zeros(8)
    mix = 0.0
    width = 0.0
    gain = 1.0
    guard = 0.0
    ratio = 1.0
    thr = 10.0 ** (-40.0 / 20.0)
    trim = 10.0 ** (-HEADROOM_DB / 20.0)

    for n in range(len(x)):
        # ---------------- control rate
        if n % CTRL == 0:
            beat = 60.0 / bpm
            klen = plain(pn, I_LEN) / 100.0 * beat
            guard = 0.5 * beat * fs
            settle = 0.25 * beat * fs
            ratio = 10.0 ** ((12.0 - 9.0 * plain(pn, I_SENS) / 100.0) / 20.0)

            t_s = region_time(n, last, prev, STAGE_OFFSET[K], fs)
            t_p = region_time(n, last, prev, TOTAL_LATENCY, fs)
            u_s = t_s / klen if t_s >= 0.0 else -1.0
            u_p = t_p / klen if t_p >= 0.0 else -1.0

            for j in range(8):
                mods_s[j] = 0.0
                mods_p[j] = 0.0
            add_lfo(pn, I_L1, t_s, u_s, beat, mods_s)
            add_lfo(pn, I_L2, t_s, u_s, beat, mods_s)
            add_lfo(pn, I_L1, t_p, u_p, beat, mods_p)
            add_lfo(pn, I_L2, t_p, u_p, beat, mods_p)

            e_punch = env_punch(u_s, plain(pn, I_PT) / 100.0)
            e_sub = env_sub(u_s, plain(pn, I_SD) / 100.0, plain(pn, I_SH) / 100.0, plain(pn, I_SS) / 100.0)
            e_dens = env_dens(u_p, plain(pn, I_DS) / 100.0, plain(pn, I_DE) / 100.0,
                              plain(pn, I_DRF) / 100.0, plain(pn, I_DRT) / 100.0)
            e_amp = env_amp(u_p, plain(pn, I_FADE) / 100.0)

            # Stage settings
            drive_db = 0.36 * plain(pn, I_DRIVE) + 12.0 * mods_s[T_DRIVE]
            for j in range(3):
                drive_gain[j] = 10.0 ** (drive_db * STAGE_DRIVE[j] / 20.0)
            tok_db = plain(pn, I_TOK) + 6.0 * mods_s[T_TOK]
            harm = max(1.0, math.floor(plain(pn, I_TONE) / f0 + 0.5))
            tok_f = harm * f0 * 2.0 ** mods_s[T_TONE]
            q = plain(pn, I_RESO)
            comp = min(max(1.15 - 0.05 * q, 0.55), 1.0)
            sub = plain(pn, I_SUB)
            sub_dyn = sub * e_sub * comp + 6.0 * mods_s[T_SUB]
            p_f = plain(pn, I_PTO) * (plain(pn, I_PF) / plain(pn, I_PTO)) ** e_punch

            bq_hp(c, B_PREHP, fso, 0.7 * f0, 0.7071)
            bq_peak(c, B_PUNCH, fso, p_f, 1.4, plain(pn, I_PUNCH) * e_punch)
            for j in range(3):
                bq_peak(c, B_TOK0 + j, fso, tok_f, 0.9, tok_db * STAGE_TOK[j])
            bq_peak(c, B_SUB0, fso, f0, 1.0, 0.5 * sub)
            bq_peak(c, B_SUB0 + 1, fso, f0, q, sub_dyn)
            bq_peak(c, B_SUB0 + 2, fso, f0, q, 0.5 * sub_dyn)
            bq_hp(c, B_POSTHP, fso, 0.55 * f0, 0.7071)
            bq_peak(c, B_POSTSUB, fso, f0, q, POST_SUB_AMT * sub_dyn)
            bq_peak(c, B_POSTTOK, fso, tok_f, 1.4, POST_TOK_AMT * tok_db)
            bq_peak(c, B_POSTPUNCH, fso, p_f, PUNCH_Q, POST_PUNCH_AMT * plain(pn, I_PUNCH) * e_punch)
            bq_peak(c, B_MUD, fso, 300.0, 1.0, -plain(pn, I_MUD))
            bq_peak(c, B_CRUNCH, fso, 4000.0, 0.8, plain(pn, I_CRUNCH) + 6.0 * mods_s[T_CRUNCH])
            bq_lp(c, B_AIR, fso, 16000.0, 0.7071)

            mix = min(max(plain(pn, I_DENS) / 100.0 * e_dens + 0.5 * mods_p[T_DENS], 0.0), 1.0)
            width = min(max(plain(pn, I_WIDTH) / 100.0 + 0.5 * mods_p[T_WIDTH], 0.0), 1.0)
            gain = e_amp * 10.0 ** ((plain(pn, I_OUT) + MAKEUP_DB) / 20.0)

        # ---------------- trigger (on the raw input)
        xin = x[n]
        if use_ext:
            # External hits (engine B): ext = onset positions in this engine's own sample frame. Each one
            # counts after the same 1 ms confirmation as a detected hit -> B reacts exactly like A.
            while ext_pos < len(ext) and n - ext[ext_pos] >= conf_len:
                prev = last
                last = ext[ext_pos]
                hits[last] = 1.0
                ext_pos += 1
        else:
            a_in = abs(xin)
            lvl = a_in + (cla if a_in > lvl else clr) * (lvl - a_in)
            if last < 0 or n - last > settle:  # ignore the attack itself
                lvl_min = min(lvl_min, lvl)
            det[0] = bq(c, s, B_TRIG, xin)
            det[1] = bq(c, s, B_TRIG_MID + 1, bq(c, s, B_TRIG_MID, xin))
            det[2] = bq(c, s, B_TRIG_HIGH + 1, bq(c, s, B_TRIG_HIGH, xin))
            onset = False
            for b in range(3):
                d = abs(det[b])
                fast[b] = d + (cfa if d > fast[b] else cfr) * (fast[b] - d)
                slow[b] = d + (csa if d > slow[b] else csr) * (slow[b] - d)
                if fast[b] > thr and fast[b] > slow[b] * ratio:
                    onset = True
            # Backup: full-band level jumps +6 dB above its lowest point since the last hit.
            # A ringing / fading tail never does this, a new note does.
            if lvl > conf_thr and lvl > 2.0 * lvl_min:
                onset = True
            if cand >= 0:
                # Confirm: real hits have sound right after them; a cut-off click does not.
                cand_max = max(cand_max, a_in)
                if n - cand >= conf_len:
                    if cand_max > conf_thr:
                        prev = last
                        last = cand
                        lvl_min = 1e9
                        hits[cand] = 1.0
                    cand = -1
            elif onset and (last < 0 or n - last > guard):
                cand = n
                cand_max = a_in

        # ---------------- pad delay (keeps total latency constant for every quality)
        xb = xin
        if PAD_BASE[K] > 0:
            xb = pad_b[pad_b_pos]
            pad_b[pad_b_pos] = xin
            pad_b_pos = (pad_b_pos + 1) % PAD_BASE[K]

        # ---------------- upsample
        buf[0] = xb
        cnt = 1
        for k in range(K):
            nt = TAP_LEN[k]
            nh = (nt + 1) // 2
            m = 0
            for i in range(cnt):
                for j in range(nh - 1, 0, -1):
                    up_h[k, j] = up_h[k, j - 1]
                up_h[k, 0] = buf[i]
                y0 = 0.0
                for j in range(nh):
                    y0 += HB[k, 2 * j] * up_h[k, j]
                y1 = 0.0
                for j in range(nt // 2):
                    y1 += HB[k, 2 * j + 1] * up_h[k, j]
                tmp[m] = 2.0 * y0
                tmp[m + 1] = 2.0 * y1
                m += 2
            cnt = m
            for i in range(cnt):
                buf[i] = tmp[i]

        # ---------------- oversampled chain
        for i in range(cnt):
            v = buf[i]
            v = bq(c, s, B_PREHP, v)
            v = bq(c, s, B_PUNCH, v)
            for st in range(nst):
                v = bq(c, s, B_TOK0 + st, v)
                v = bq(c, s, B_SUB0 + st, v)
                v = shaper(dist, v * drive_gain[st])
                if dist == 1:
                    lp_a[st] += a_lp * (v - lp_a[st])
                    v = lp_a[st]
                y = v - dc_x[st] + dc_r * dc_y[st]
                dc_x[st] = v
                dc_y[st] = y
                v = y
            v = bq(c, s, B_POSTHP, v * trim)
            v = bq(c, s, B_POSTSUB, v)
            v = bq(c, s, B_POSTTOK, v)
            v = bq(c, s, B_POSTPUNCH, v)
            v = bq(c, s, B_MUD, v)
            v = bq(c, s, B_CRUNCH, v)
            v = bq(c, s, B_AIR, v)
            v = softclip(v, 0.8, 1.0)
            if PAD_TOP[K] > 0:
                w = pad_t[pad_t_pos]
                pad_t[pad_t_pos] = v
                pad_t_pos = (pad_t_pos + 1) % PAD_TOP[K]
                v = w
            buf[i] = v

        # ---------------- downsample
        for k in range(K - 1, -1, -1):
            nt = TAP_LEN[k]
            m = 0
            for i in range(0, cnt, 2):
                for j in range(nt - 1, 0, -1):
                    dn_h[k, j] = dn_h[k, j - 1]
                dn_h[k, 0] = buf[i]
                y = 0.0
                for j in range(nt):
                    y += HB[k, j] * dn_h[k, j]
                for j in range(nt - 1, 0, -1):
                    dn_h[k, j] = dn_h[k, j - 1]
                dn_h[k, 0] = buf[i + 1]
                tmp[m] = y
                m += 1
            cnt = m
            for i in range(cnt):
                buf[i] = tmp[i]
        y = buf[0]

        # ---------------- OTT-style 3-band upward/downward compression
        lo = bq(c, s, B_OTT_LP1, y)
        lo = bq(c, s, B_OTT_LP1 + 1, lo)
        lo = bq(c, s, B_OTT_AP, lo)
        mh = bq(c, s, B_OTT_HP1, y)
        mh = bq(c, s, B_OTT_HP1 + 1, mh)
        mi = bq(c, s, B_OTT_LP2, mh)
        mi = bq(c, s, B_OTT_LP2 + 1, mi)
        hi = bq(c, s, B_OTT_HP2, mh)
        hi = bq(c, s, B_OTT_HP2 + 1, hi)
        bands[0] = lo
        bands[1] = mi
        bands[2] = hi
        dry = lo + mi + hi
        wet = 0.0
        for b in range(3):
            a = abs(bands[b])
            ott_env[b] = a + (o_att if a > ott_env[b] else o_rel) * (ott_env[b] - a)
            lev = 20.0 * math.log10(ott_env[b] + 1e-12)
            g = 0.0
            if lev < -30.0:
                up = min((-30.0 - lev) * 0.75, 18.0)
                g += up * min(max((lev + 70.0) / 12.0, 0.0), 1.0) * OTT_UP_AMT[b]
            if lev > OTT_DOWN_THR:
                g -= (lev - OTT_DOWN_THR) * 0.75 * OTT_DOWN_AMT
            wet += bands[b] * 10.0 ** (g / 20.0)
        y = dry + mix * (wet - dry)

        # ---------------- width: side signal from the >200 Hz band only (mono-safe)
        dly = y
        if wd > 0:
            dly = wbuf[w_pos]
            wbuf[w_pos] = y
            w_pos = (w_pos + 1) % wd
        sd = dly
        for j in range(4):
            sd = bq(c, s, B_WIDTH + j, sd)
        side = width * sd

        out_l[n] = softclip((y + side) * gain, 0.9, 0.966)
        out_r[n] = softclip((y - side) * gain, 0.9, 0.966)


def render(x, params, fs=44100.0, bpm=200.0, return_hits=False, ext_hits=None):
    """x: mono float array. params: normalized array (spec.make_params). Returns (L, R) [, hit sample indices].
    ext_hits: sorted onset positions (sample indices of x) -> no own hit detection, these are the hits
    (HYSTERIA engine B uses engine A's hits, SANATORIUM_SPEC §4.3)."""
    x = np.ascontiguousarray(x, dtype=np.float64)
    out_l = np.zeros_like(x)
    out_r = np.zeros_like(x)
    hits = np.zeros_like(x)
    use_ext = ext_hits is not None
    ext = np.zeros(0, np.int64) if ext_hits is None else np.ascontiguousarray(ext_hits, dtype=np.int64)
    _render(x, np.asarray(params, dtype=np.float64), float(fs), float(bpm), out_l, out_r, hits, ext, use_ext)
    if return_hits:
        return out_l, out_r, np.flatnonzero(hits)
    return out_l, out_r
