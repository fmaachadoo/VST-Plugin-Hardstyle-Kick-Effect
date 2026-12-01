"""Render a test 808 loop through the built VST3 and through the Python prototype; compare.

Run (Windows Python):
  uv run --no-project --python 3.12 --with pedalboard --with numba --with numpy python lab/test_plugin_vs_proto.py
"""
import sys
from pathlib import Path

import numpy as np
import pedalboard

sys.path.insert(0, str(Path(__file__).parent))
from kicklab import engine, limiter, sanatorium, spec, synth  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
# pedalboard cannot scan the bundle folder, so point at the DLL inside it.
PLUGIN = ROOT / "build/VST3/Release/UptempoKick.vst3/Contents/x86_64-win/UptempoKick.vst3"
FS = 44100.0

plugin = pedalboard.load_plugin(str(PLUGIN))
params = list(plugin.parameters.values())
assert len(params) == spec.NUM, f"param count {len(params)} != spec {spec.NUM}"
print("Loaded:", plugin.name, "| latency:", plugin.reported_latency_samples, "samples")
assert plugin.reported_latency_samples == sanatorium.latency(FS), "latency != sanatorium.latency (SPEC §4.4)"

CASES = {
    "defaults": {},
    "punchy": spec.STYLE_PRESETS["Punchy"],
    "hardA_3st_8x": dict(dist_type="Hard A", stages="3", quality="8x"),
    "soft_2x_rootA": dict(dist_type="Soft", quality="2x", root="A"),
    "asym_os_off": dict(dist_type="Asym", quality="Off", width=60),
    "fold_1st": dict(dist_type="Fold", stages="1", lfo1_target="Drive", lfo1_shape="Saw Down"),
    "lfo_density": dict(lfo2_target="Density", lfo2_rate="1/32", lfo2_depth=80, density=30),
    # SSSMASH! (OTT x3 -> limiter), Part 4
    "smash_defaults": dict(sssmash="On"),
    "smash_hardA_3st_8x": dict(sssmash="On", dist_type="Hard A", stages="3", quality="8x", output=-9.75),
    "smash_fold_os_off": dict(sssmash="On", dist_type="Fold", quality="Off", width=60, output=-24),
    # SANATORIUM OTT knobs (Part 5): every control type moved, also extremes (muted band, Time 0 %, max gain)
    "smash_ott_custom": dict(sssmash="On", ott1_depth=0.6, ott1_time=0.8, ott1_out_gain=0.7, ott1_upward=0.0,
                             ott2_in_gain=0.3, ott2_thresh_l=0.8, ott2_thresh_m=0.2, ott2_gain_m=0.9,
                             ott2_time=0.0, ott3_gain_h=0.0, ott3_upward=1.0, ott3_downward=0.9,
                             ott3_in_gain=1.0, ott3_depth=0.35),
    "ott_custom_smash_off": dict(ott1_depth=0.2, ott2_in_gain=1.0, ott3_gain_l=0.0),  # off = OTT knobs do nothing
    # HYSTERIA (engine B after SSSMASH!, sound = Hysteria Preset, A's hits), Part 6
    "hyst_beta": dict(hysteria="On"),
    "hyst_beta_smash": dict(hysteria="On", sssmash="On"),
    "hyst_alpha_punchy": dict(hysteria="On", hysteria_preset="Type Alpha", **spec.STYLE_PRESETS["Punchy"]),
    "hyst_default_smash_asym": dict(hysteria="On", hysteria_preset="Default", sssmash="On", dist_type="Asym",
                                    quality="Off"),
    "hyst_preset_off": dict(hysteria_preset="Default"),  # off = Hysteria Preset does nothing
    # CAPACITOR macros (CAPACITOR_SPEC Part 4): processor = macros.effective() before engine A
    "macro_aggro0_body100": dict(aggro=0, body=100),
    "macro_aggro100_body0_wob100": dict(aggro=100, body=0, wobble=100),
    "macro_wob0_lfo_crunch": dict(wobble=0, lfo1_target="Crunch"),
    # moved anchors (a = 0, 1, between), children outside the macro range (Punch 20 dB, Reso Q 24)
    "macro_anchors_moved": dict(aggro=80, body=20, wobble=30, anc_drive=0.3, anc_punch=0.0, anc_crunch=1.0,
                                anc_reso=0.7, anc_width=0.0, anc_lfo1_rate=0.9, anc_lfo1_depth=0.1,
                                punch=20, reso=24),
    "macro_smash_hyst": dict(sssmash="On", hysteria="On", aggro=90, body=70, wobble=65),
}
CEIL = limiter.CEIL + 1e-6  # float32 output rounding


def P(**over):
    """Params for a case. SSSMASH! is on by default (CAPACITOR_SPEC §8.1): cases without it set it Off."""
    return spec.make_params(**{"sssmash": "Off", **over})


def plugin_render(x, pn, bpm_guess):
    for p, n in zip(params, pn):
        p.raw_value = float(n)
    plugin.reset()
    y = plugin.process(np.stack([x, x]).astype(np.float32), FS, reset=True)
    return y.astype(np.float64)


def compare(y, ref):
    """Best alignment within +-200 samples. ref = proto output (not latency-compensated);
    the host compensates the plugin's reported latency, so shift ref back by the same amount first."""
    lat = sanatorium.latency(FS)
    ref = np.concatenate([ref[:, lat:], np.zeros((2, lat))], axis=1)
    best = (1e9, 0)
    n = ref.shape[1] - 400
    for lag in range(-200, 201):
        a = y[:, 200 + lag: 200 + lag + n]
        b = ref[:, 200: 200 + n]
        err = np.max(np.abs(a - b))
        best = min(best, (err, lag))
    return best


# pedalboard (JUCE) reports 120 BPM to the plugin -> loop at 120 so the tail gate is exercised too.
x = synth.kick_loop(FS, 120.0, hits=4).astype(np.float32).astype(np.float64)
worst = 0.0
bpm_used = None
for name, over in CASES.items():
    pn = P(**over)
    y = plugin_render(x, pn, 200)
    results = []
    for bpm in ([bpm_used] if bpm_used else [120.0, 200.0]):
        l, r = sanatorium.render(x, pn, FS, bpm)
        err, lag = compare(y, np.stack([l, r]))
        results.append((err, lag, bpm))
    err, lag, bpm = min(results)
    bpm_used = bpm_used or bpm
    rms = float(np.sqrt(np.mean(y ** 2)))
    peak = float(np.max(np.abs(y)))
    print(f"{name:20s} max|plugin-proto|={err:.2e}  lag={lag:+d}  host_bpm={bpm:.0f}  rms={rms:.3f}  "
          f"peak={20 * np.log10(peak):+.2f} dBFS")
    worst = max(worst, err)
    if (over.get("sssmash") == "On" or over.get("hysteria") == "On") and peak > CEIL:
        print(f"  FAIL: SSSMASH! / HYSTERIA peak above the -0.3 dBFS ceiling")
        worst = max(worst, 1.0)

# Extra input signals: the cases that used to go silent (higher / sustained 808s, notes cut early).
def loop(note, sustain, note_len=1.0, bpm=120.0, hits=6):
    beat = int(round(FS * 60.0 / bpm))
    k = synth.kick_808_pitched(FS, note, sustain)[:int(beat * note_len)]
    pre = int(0.05 * FS)
    out = np.zeros(pre + beat * hits + int(0.2 * FS))
    for i in range(hits):
        out[pre + i * beat: pre + i * beat + len(k)] = k
    return out.astype(np.float32).astype(np.float64)


def stop_ring(note="C3", bpm=120.0, hits=4):
    """hits, then the last note keeps ringing for 3 s (the 'sound after I stop' bug)."""
    x = loop(note, True, 1.0, bpm, hits - 1)
    ratio = synth.note_hz(note) / synth.note_hz("F1")
    tail = synth.kick_808(FS, f_tail=43.65 * ratio, f_start=220.0 * ratio, amp_tau=2.0, length=3.0)
    start = int(0.05 * FS) + (hits - 1) * int(round(FS * 60.0 / bpm))
    out = np.zeros(start + len(tail))
    out[: len(x)] = x[: len(out)]
    out[start:] = tail
    return out.astype(np.float32).astype(np.float64)


SIGNALS = {"sig_sustain_C3": loop("C3", True), "sig_decay_F3": loop("F3", False),
           "sig_cut60_C4": loop("C4", True, 0.6), "sig_stop_ring": stop_ring()}
for chain, over in {"": {}, "+hyst+smash": dict(hysteria="On", sssmash="On")}.items():
    for name, sig in SIGNALS.items():
        pn = P(**over)
        y = plugin_render(sig, pn, 120)
        l, r, hits = sanatorium.render(sig, pn, FS, bpm_used, return_hits=True)
        err, lag = compare(y, np.stack([l, r]))
        tail_peak = float(np.max(np.abs(y[:, -int(1.5 * FS):])))
        print(f"{name + chain:26s} max|plugin-proto|={err:.2e}  lag={lag:+d}  proto_hits={len(hits)}  "
              f"plugin_peak_last_1.5s={tail_peak:.4f}")
        worst = max(worst, err)

# SSSMASH! toggled during playback (param change between process calls, reset=False):
# plugin must follow the prototype's 10 ms crossfade. Toggles land mid-kick on purpose.
def chunked(x, pn, toggles, key="sssmash"):
    """toggles: list of (input sample, on/off) of param `key`. Returns plugin output + per-sample target."""
    i_sm = spec.INDEX[key]
    for p, n in zip(params, pn):
        p.raw_value = float(n)
    plugin.reset()
    target = np.full(len(x), float(pn[i_sm] >= 0.5))
    edges = [0] + [t for t, _ in toggles] + [len(x)]
    outs = []
    for k in range(len(edges) - 1):
        if k > 0:
            on = toggles[k - 1][1]
            params[i_sm].raw_value = 1.0 if on else 0.0
            target[edges[k]:] = 1.0 if on else 0.0
        seg = np.stack([x[edges[k]:edges[k + 1]]] * 2).astype(np.float32)
        # reset=False for every chunk (also the 1st): reset=True would flush extra zeros through the plugin.
        # Output = latency-compensated, just shorter by the latency at the end -> pad it back.
        outs.append(plugin.process(seg, FS, reset=False))
    y = np.concatenate(outs, axis=1)
    y = np.concatenate([y, np.zeros((2, len(x) - y.shape[1]), np.float32)], axis=1)
    return y.astype(np.float64), target


beat = int(round(FS * 0.5))  # 120 BPM
pre = int(0.05 * FS)
tog = [(pre + beat + 1200, True), (pre + 2 * beat + 300, False), (pre + 3 * beat + 2500, True)]
y, target = chunked(x, P(), tog)
l, r = sanatorium.render(x, P(), FS, bpm_used, smash_on=target)
err, lag = compare(y, np.stack([l, r]))
# Click check (proto; the plugin = proto, see above). Around each toggle:
#  1) fade: the output never steps more than the dry / wet it fades between (SSSMASH! wet is very spiky)
#  2) turn-on: the wet starts at full level (fresh chain is primed, no 1.5 ms silent gap from the limiter)
ea, eb = engine.render(x, P(), FS, bpm_used)
dry, wet, mix = sanatorium.process(ea, eb, target, FS, parts=True)
_, wet_steady, _ = sanatorium.process(ea, eb, 1.0, FS, parts=True)
click = gap = 0.0
lat_s = sanatorium.latency(FS) - engine.TOTAL_LATENCY
for t, on in tog:
    a = lat_s + t  # output index of the toggle
    win = slice(a - 20, a + int(0.012 * FS))
    ref_step = max(np.max(np.abs(np.diff(dry[win]))), np.max(np.abs(np.diff(wet[win]))))
    fade_step = np.max(np.abs(np.diff(l[win])))
    click = max(click, fade_step / ref_step)
    msg = f"  toggle {'on ' if on else 'off'} @ {t:6d}: step fade={fade_step:.3f}  dry/wet own={ref_step:.3f}"
    if on:
        w0 = slice(a, a + limiter.lookahead(FS))
        db = 10 * np.log10(np.mean(wet[w0] ** 2) / np.mean(wet_steady[w0] ** 2) + 1e-30)
        gap = max(gap, abs(db))
        msg += f"  wet level 1st 1.5 ms vs steady={db:+.1f} dB"
    print(msg)
print(f"{"smash_toggle":20s} max|plugin-proto|={err:.2e}  lag={lag:+d}  click ratio={click:.3f} (<= 1.05)  "
      f"turn-on gap={gap:.1f} dB (<= 6)")
worst = max(worst, err)
if click > 1.05 or gap > 6.0:
    print("  FAIL: click on SSSMASH! toggle")
    worst = max(worst, 1.0)

# HYSTERIA toggled during playback: off -> on (mid-kick) -> off -> on again after B has fully stopped
# (= a fresh engine B, reset) -> plugin must follow the proto's run rule (sanatorium.py doc) + 10 ms crossfade.
tog_h = [(pre + beat + 900, True), (pre + 2 * beat + 2000, False), (pre + 2 * beat + 9000, True)]
y, target = chunked(x, spec.make_params(sssmash="On"), tog_h, key="hysteria")
l, r = sanatorium.render(x, spec.make_params(sssmash="On"), FS, bpm_used, hyst_on=target)
err, lag = compare(y, np.stack([l, r]))
# Click check: around each toggle the output never steps more than the dry (y) / wet (engine B) it fades between.
ea, eb, a_hits = engine.render(x, spec.make_params(sssmash="On"), FS, bpm_used, return_hits=True)
yl, yr, *_ = sanatorium.smash(ea, eb, 1.0, FS)
b_on = sanatorium.hysteria(yl, yr, 1.0, a_hits + sanatorium.b_delay(FS), FS, None, bpm_used)[0]
dry_h = sanatorium.delay(yl, sanatorium.B_LATENCY)
click_h = 0.0
lat_h = sanatorium.latency(FS) - engine.TOTAL_LATENCY
for t, on in tog_h:
    a = lat_h + t
    win = slice(a - 20, a + int(0.012 * FS))
    ref_step = max(np.max(np.abs(np.diff(dry_h[win]))), np.max(np.abs(np.diff(b_on[win]))))
    fade_step = np.max(np.abs(np.diff(l[win])))
    click_h = max(click_h, fade_step / ref_step)
    print(f"  toggle {'on ' if on else 'off'} @ {t:6d}: step fade={fade_step:.3f}  dry/wet own={ref_step:.3f}")
print(f"{"hyst_toggle":20s} max|plugin-proto|={err:.2e}  lag={lag:+d}  click ratio={click_h:.3f} (<= 1.05)  "
      f"engine B runs={sanatorium.b_runs(target, sanatorium.fade(target, 1 / (0.01 * FS)))}")
worst = max(worst, err)
if click_h > 1.05:
    print("  FAIL: click on HYSTERIA toggle")
    worst = max(worst, 1.0)

ok = worst < 1e-3
print("RESULT:", "PASS" if ok else "FAIL", f"(worst error {worst:.2e})")
sys.exit(0 if ok else 1)
