"""
YouKnowBall - Reproducible Gameplay Audio Offline Processing Pipeline (Option B)
Processes gameplay SFX from the original CC0 Pool And Billiards SFX library into
clean 1-channel mono 44.1 kHz 16-bit PCM WAV assets ready for SFML 2.4.2 / OpenAL
spatial panning, without modifying original Audio Library files, BGM, or UI SFX.
"""

import argparse
import os
import wave
import numpy as np
from scipy import signal

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
WS = os.path.abspath(os.path.join(SCRIPT_DIR, '..'))
SFX_SRC: str = ''
SFX_OUT = os.path.join(WS, 'assets', 'audio', 'sfx')

SR = 44100


def load_wav(path):
    with wave.open(path, 'rb') as w:
        ch, sw, sr, nf = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
        raw = w.readframes(nf)
    if sw == 2:
        d = np.frombuffer(raw, dtype=np.int16).astype(np.float32) / 32768.0
    elif sw == 3:
        b = np.frombuffer(raw, dtype=np.uint8).reshape(-1, 3)
        v = b[:, 0].astype(np.int32) | (b[:, 1].astype(np.int32) << 8) | (b[:, 2].astype(np.int32) << 16)
        v = np.where(v >= 0x800000, v - 0x1000000, v)
        d = v.astype(np.float32) / 8388608.0
    else:
        raise ValueError(f'Unsupported sample width: {sw}')
    return sr, (d.reshape(-1, ch) if ch > 1 else d[:, None])


def save_wav16_mono(path, mono, sr=SR):
    clipped = np.clip(mono, -0.9999, 0.9999)
    pcm = np.round(clipped * 32767.0).astype(np.int16)
    with wave.open(path, 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(sr)
        w.writeframes(pcm.tobytes())


def biquad_peaking(sig, sr, fc, gain_db, Q=1.0):
    A = 10.0 ** (gain_db / 40.0)
    w0 = 2.0 * np.pi * fc / sr
    alpha = np.sin(w0) / (2.0 * Q)
    b0 = 1.0 + alpha * A
    b1 = -2.0 * np.cos(w0)
    b2 = 1.0 - alpha * A
    a0 = 1.0 + alpha / A
    a1 = -2.0 * np.cos(w0)
    a2 = 1.0 - alpha / A
    return signal.lfilter([b0 / a0, b1 / a0, b2 / a0], [1.0, a1 / a0, a2 / a0], sig).astype(np.float32)


def lowpass(sig, sr, fc, order=2):
    b, a = signal.butter(order, min(0.95, fc / (sr * 0.5)), btype='low')
    return signal.lfilter(b, a, sig).astype(np.float32)


def highpass(sig, sr, fc, order=2):
    b, a = signal.butter(order, max(0.001, fc / (sr * 0.5)), btype='high')
    return signal.lfilter(b, a, sig).astype(np.float32)


def soft_crest_shape(sig, drive_db, knee=0.52, ceil=0.81):
    """
    Smooth C1-continuous hyperbolic-tangent transient crest shaper with 15 kHz intersample
    anti-overshoot smoothing so 4x true-peak stays cleanly below -1.0 dBTP.
    """
    g = 10.0 ** (drive_db / 20.0)
    x = sig * np.float32(g)
    ax = np.abs(x)
    span = ceil - knee
    excess = np.maximum(0.0, ax - knee)
    shaped = knee + span * np.tanh(excess / span)
    out = np.where(ax <= knee, x, np.sign(x) * shaped).astype(np.float32)
    out = lowpass(out, SR, 15000.0, 2)
    pk = float(np.max(np.abs(out))) + 1e-12
    if pk > ceil:
        out *= np.float32(ceil / pk)
    return out


def make_table_room_ir(sr=SR, dur_s=0.160, seed=2026):
    """
    Cohesive short wooden billiard-table + small lounge early reflection impulse response.
    Shared across all table impacts so every sound sits inside the same natural acoustic space
    without sounding hollow or reverberant.
    """
    n = int(sr * dur_s)
    ir = np.zeros(n, dtype=np.float32)
    rng = np.random.default_rng(seed)
    # Table slate/frame coupling (4-18ms) + short room early reflections (22-68ms)
    taps_ms = [4.2, 7.9, 13.1, 18.6, 25.8, 34.4, 44.7, 56.5, 70.0]
    taps_amp = [0.22, 0.17, 0.14, 0.11, 0.082, 0.060, 0.044, 0.028, 0.017]
    for t_ms, amp in zip(taps_ms, taps_amp):
        jitter = (rng.random() - 0.5) * 1.2
        idx = int(sr * max(1.0, t_ms + jitter) / 1000.0)
        if idx < n:
            ir[idx] += amp * (1.0 if rng.random() > 0.5 else -1.0)
    t = np.arange(n, dtype=np.float32) / sr
    noise = rng.standard_normal(n).astype(np.float32)
    env = np.where(t < 0.009, t / 0.009, np.exp(-(t - 0.009) / 0.038))
    ir += noise * env * 0.028
    ir = lowpass(highpass(ir, sr, 120.0, 2), sr, 3900.0, 2)
    nf = int(sr * 0.025)
    ir[-nf:] *= np.linspace(1.0, 0.0, nf, dtype=np.float32)
    ir /= (np.sqrt(np.sum(ir ** 2)) + 1e-12)
    return ir


def add_room_tail(mono, ir, wet=0.22):
    tail = signal.fftconvolve(mono, ir, mode='full')[:len(mono) + len(ir) - 1].astype(np.float32)
    out = np.zeros(len(tail), dtype=np.float32)
    out[:len(mono)] += mono
    out += tail * np.float32(wet)
    nf = min(len(out), int(SR * 0.018))
    out[-nf:] *= np.linspace(1.0, 0.0, nf, dtype=np.float32)
    # Remove any sub-DC drift
    out -= np.float32(np.mean(out))
    out[:16] *= np.linspace(0.0, 1.0, 16, dtype=np.float32)
    out[-32:] *= np.linspace(1.0, 0.0, 32, dtype=np.float32)
    return out


def measure_metrics(mono, sr=SR):
    pk = float(np.max(np.abs(mono))) + 1e-12
    rms = float(np.sqrt(np.mean(mono ** 2))) + 1e-12
    # Active RMS (above -45 dBFS) to compare impact loudness independently of tail length
    act = mono[np.abs(mono) > 0.0056]
    act_rms = float(np.sqrt(np.mean(act ** 2))) + 1e-12 if len(act) else rms
    # 4x oversampled true peak around maximum
    pk_i = int(np.argmax(np.abs(mono)))
    lo = max(0, pk_i - 128)
    hi = min(len(mono), pk_i + 128)
    win = mono[lo:hi]
    if len(win) >= 16:
        up = np.fft.irfft(np.fft.rfft(win), n=len(win) * 4) * 4.0
        tp = float(np.max(np.abs(up))) + 1e-12
    else:
        tp = pk
    clip = int(np.sum(np.abs(mono) >= 0.999))
    return {
        'dur_ms': len(mono) / sr * 1000.0,
        'peak_db': 20.0 * np.log10(pk),
        'tp_db': 20.0 * np.log10(tp),
        'rms_db': 20.0 * np.log10(rms),
        'act_rms_db': 20.0 * np.log10(act_rms),
        'clip': clip,
    }


def snapshot_existing_sfx():
    prev = {}
    for fn in sorted(os.listdir(SFX_OUT)):
        if fn.endswith('.wav') and fn.startswith('ball_'):
            sr, d = load_wav(os.path.join(SFX_OUT, fn))
            prev[fn] = measure_metrics(np.mean(d, axis=1), sr)
    return prev


def build_felt_rolling_loop():
    """
    Creates a 3.20s seamless mono loop of a billiard ball rolling smoothly across worsted felt
    over slate. Combines heavily smoothed low-end slate vibration derived from ball_roll_in_hole.wav
    with deterministic warm wool-cloth weave micro-friction (no hiss, no metallic ring, no rhythm).
    """
    dur_s = 3.20
    xfade_s = 0.45
    n_loop = int(SR * dur_s)
    n_xf = int(SR * xfade_s)
    n_total = n_loop + n_xf

    # 1. Extract smooth low-end slate roll body from real CC0 ball_roll_in_hole.wav
    _, d_roll = load_wav(os.path.join(SFX_SRC, 'ball_roll_in_hole.wav'))
    rm = np.mean(d_roll, axis=1)
    # Select the steadiest continuous rolling window (0.30s..4.15s = 3.85s)
    src_seg = rm[int(SR * 0.30):int(SR * 0.30) + n_total].copy()
    # Suppress hollow plastic chute box resonance (380-520Hz) and high rattle; keep warm slate rumble (75-780Hz)
    slate = highpass(src_seg, SR, 72.0, 2)
    slate = biquad_peaking(slate, SR, 420.0, -7.5, Q=1.1)
    slate = lowpass(slate, SR, 720.0, 2)
    # Smooth amplitude envelope gently so chute bumps become uniform slate roll
    win = int(SR * 0.14)
    sq = np.convolve(slate ** 2, np.ones(win, dtype=np.float32) / win, mode='same')
    env = np.sqrt(sq + 1e-8)
    target_env = float(np.median(env))
    slate = slate * np.clip(target_env / (env + 1e-6), 0.35, 1.85)
    slate /= (np.sqrt(np.mean(slate ** 2)) + 1e-12)

    # 2. Deterministic velvety wool-cloth micro-texture (filtered brown/pink blend, 120-1250Hz)
    rng = np.random.default_rng(9090)
    white = rng.standard_normal(n_total).astype(np.float32)
    # Pink-ish tilt via 1/f^0.65 FFT weighting for velvety cloth grain (no harsh hiss)
    spec = np.fft.rfft(white)
    freqs = np.fft.rfftfreq(n_total, 1.0 / SR)
    weight = np.where(freqs < 20.0, 0.0, 1.0 / np.maximum(freqs, 60.0) ** 0.72)
    cloth = np.fft.irfft(spec * weight, n=n_total).astype(np.float32)
    cloth = highpass(cloth, SR, 130.0, 2)
    cloth = lowpass(cloth, SR, 1180.0, 2)
    cloth = biquad_peaking(cloth, SR, 280.0, +2.5, Q=0.9)
    # Subtle slow non-periodic cloth-weave shimmer (+-0.6 dB)
    mod_noise = lowpass(rng.standard_normal(n_total).astype(np.float32), SR, 2.2, 2)
    mod_noise /= (np.max(np.abs(mod_noise)) + 1e-6)
    cloth *= (1.0 + 0.08 * mod_noise)
    cloth /= (np.sqrt(np.mean(cloth ** 2)) + 1e-12)

    # 3. Blend 42% slate body + 58% velvety felt weave
    raw_loop = (0.42 * slate + 0.58 * cloth).astype(np.float32)
    raw_loop = lowpass(highpass(raw_loop, SR, 68.0, 2), SR, 1450.0, 2)

    # 4. Equal-power circular overlap-add crossfade for 100% click-free seamless loop
    t_xf = np.linspace(0.0, np.pi * 0.5, n_xf, dtype=np.float32)
    fade_in = np.sin(t_xf)
    fade_out = np.cos(t_xf)
    loop = raw_loop[:n_loop].copy()
    loop[:n_xf] = loop[:n_xf] * fade_in + raw_loop[n_loop:n_loop + n_xf] * fade_out

    # Remove DC and calibrate RMS to -20.5 dBFS (clean, ample headroom for runtime velocity scaling)
    loop -= np.float32(np.mean(loop))
    cur_rms = float(np.sqrt(np.mean(loop ** 2))) + 1e-12
    loop *= (10.0 ** (-20.5 / 20.0)) / cur_rms
    loop = np.clip(loop, -0.45, 0.45).astype(np.float32)

    # Verify zero-click seam continuity (blend last 4ms linearly to match sample 0)
    n_seam = int(SR * 0.004)
    diff = loop[0] - loop[-1]
    loop[-n_seam:] += diff * np.linspace(0.0, 1.0, n_seam, dtype=np.float32)
    return loop


def main():
    prev = snapshot_existing_sfx()
    base_ir = make_table_room_ir(SR, 0.160, seed=2026)

    outputs = {}

    # ------------------------------------------------------------------
    # 1. CUE HIT: ball_shoot_1..4 (mono) + ball_shoot_soft_1..2 (mono)
    #    Compensates OpenAL's ~-3.95 dB mono 3D pan-law attenuation + delivers
    #    real +4 dB live loudness gain over previous build while keeping 0 clipping.
    # ------------------------------------------------------------------
    cue_eq_tweaks = [
        (360.0, +5.2, 3000.0, -2.0),
        (395.0, +4.6, 3200.0, -2.5),
        (375.0, +5.0, 2950.0, -2.2),
        (410.0, +4.8, 3300.0, -2.4),
    ]
    for i in range(1, 5):
        fn = f'ball_shoot_{i}.wav'
        _, d = load_wav(os.path.join(SFX_SRC, fn))
        # Trim before 90-115ms phantom artifact blip
        m = np.mean(d, axis=1)[:int(SR * 0.044)].copy()
        nf = int(SR * 0.010)
        m[-nf:] *= np.linspace(1.0, 0.0, nf, dtype=np.float32)
        f_body, g_body, f_tame, g_tame = cue_eq_tweaks[i - 1]
        m = biquad_peaking(m, SR, f_body, g_body, Q=1.0)
        m = biquad_peaking(m, SR, f_tame, g_tame, Q=1.2)
        m = add_room_tail(m, base_ir, wet=0.26)
        cue_drv = [+15.0, +14.6, +14.0, +15.0][i - 1]
        m = soft_crest_shape(m, drive_db=cue_drv, knee=0.52, ceil=0.85)
        outputs[fn] = m

        if i in (1, 4):
            soft_fn = f'ball_shoot_soft_{1 if i == 1 else 2}.wav'
            ms = lowpass(m, SR, 2750.0, 2)
            ms = biquad_peaking(ms, SR, 420.0, +2.0, Q=1.0)
            ms = soft_crest_shape(ms, drive_db=+1.5, knee=0.52, ceil=0.83)
            outputs[soft_fn] = ms

    # ------------------------------------------------------------------
    # 2. BALL COLLISION: ball_collide_ball_1..5 (mono) + soft_1..2 (mono)
    # ------------------------------------------------------------------
    ball_profiles = [
        (52, 620.0, +2.4, 2100.0, +0.6, 2031, +14.2),
        (52, 740.0, +2.0, 1750.0, -0.8, 2032, +15.0),
        (44, 580.0, +2.8, 2550.0, +0.8, 2033, +13.6),
        (44, 680.0, +2.2, 1950.0, +0.2, 2034, +12.8),
        (52, 650.0, +2.6, 2300.0, +1.0, 2035, +13.8),
    ]
    for i in range(1, 6):
        fn = f'ball_collide_ball_{i}.wav'
        cut_ms, f1, g1, f2, g2, seed, drv = ball_profiles[i - 1]
        _, d = load_wav(os.path.join(SFX_SRC, fn))
        m = np.mean(d, axis=1)[:int(SR * cut_ms / 1000.0)].copy()
        if abs(m[0]) > 0.0005:
            ni = int(SR * 0.0004)
            m[:ni] *= np.linspace(0.0, 1.0, ni, dtype=np.float32)
        nf = int(SR * 0.010)
        m[-nf:] *= np.linspace(1.0, 0.0, nf, dtype=np.float32)
        m = biquad_peaking(m, SR, f1, g1, Q=1.1)
        m = biquad_peaking(m, SR, f2, g2, Q=1.3)
        ir_var = make_table_room_ir(SR, 0.150, seed=seed)
        m = add_room_tail(m, ir_var, wet=0.26)
        m = soft_crest_shape(m, drive_db=drv, knee=0.48, ceil=0.81)
        outputs[fn] = m

        if i in (1, 5):
            soft_fn = f'ball_collide_ball_soft_{1 if i == 1 else 2}.wav'
            ms = lowpass(m, SR, 3100.0, 2)
            ms = biquad_peaking(ms, SR, 520.0, +1.8, Q=1.0)
            ms = soft_crest_shape(ms, drive_db=+1.2, knee=0.48, ceil=0.80)
            outputs[soft_fn] = ms

    # ------------------------------------------------------------------
    # 3. CUSHION COLLISION: ball_collide_wall_1..3 (mono, level-matched)
    # ------------------------------------------------------------------
    wall_target_act_rms = 10.0 ** (-11.6 / 20.0)
    for i in range(1, 4):
        fn = f'ball_collide_wall_{i}.wav'
        cut_ms = 125 if i == 1 else (110 if i == 2 else 82)
        _, d = load_wav(os.path.join(SFX_SRC, fn))
        m = np.mean(d, axis=1)[:int(SR * cut_ms / 1000.0)].copy()
        if abs(m[0]) > 0.0005:
            ni = int(SR * 0.0004)
            m[:ni] *= np.linspace(0.0, 1.0, ni, dtype=np.float32)
        nf = int(SR * (0.036 if i == 3 else 0.016))
        m[-nf:] *= np.linspace(1.0, 0.0, nf, dtype=np.float32)
        if i == 3:
            m = biquad_peaking(m, SR, 400.0, -3.5, Q=1.3)
            m = biquad_peaking(m, SR, 210.0, +2.0, Q=1.0)
        m = add_room_tail(m, make_table_room_ir(SR, 0.140, seed=2040 + i), wet=0.18)
        act = m[np.abs(m) > 0.0056]
        cur_act = float(np.sqrt(np.mean(act ** 2))) + 1e-12
        drv_db = 20.0 * np.log10(wall_target_act_rms / cur_act)
        m = soft_crest_shape(m, drive_db=drv_db, knee=0.52, ceil=0.86)
        outputs[fn] = m

    # ------------------------------------------------------------------
    # 4. POCKET LAYERING: ball_dropped_in_hole.wav + ball_dropped_in_hole_soft.wav
    # ------------------------------------------------------------------
    _, d_drop = load_wav(os.path.join(SFX_SRC, 'ball_dropped_in_hole.wav'))
    _, d_roll = load_wav(os.path.join(SFX_SRC, 'ball_roll_in_hole.wav'))
    drop_m = np.mean(d_drop, axis=1)
    roll_m = np.mean(d_roll, axis=1)

    imp1 = drop_m[int(SR * 0.022):int(SR * 0.088)].copy()
    imp1[:int(SR * 0.002)] *= np.linspace(0.0, 1.0, int(SR * 0.002), dtype=np.float32)
    imp1[-int(SR * 0.016):] *= np.linspace(1.0, 0.0, int(SR * 0.016), dtype=np.float32)
    imp1 = biquad_peaking(imp1, SR, 310.0, +4.0, Q=1.0)
    imp1 = biquad_peaking(imp1, SR, 1850.0, -2.0, Q=1.0)

    imp2 = drop_m[int(SR * 0.312):int(SR * 0.375)].copy()
    imp2[:int(SR * 0.003)] *= np.linspace(0.0, 1.0, int(SR * 0.003), dtype=np.float32)
    imp2[-int(SR * 0.016):] *= np.linspace(1.0, 0.0, int(SR * 0.016), dtype=np.float32)
    imp2 = biquad_peaking(imp2, SR, 340.0, +2.5, Q=1.0)

    roll_seg = roll_m[int(SR * 0.22):int(SR * 0.45)].copy()
    roll_seg[:int(SR * 0.022)] *= np.linspace(0.0, 1.0, int(SR * 0.022), dtype=np.float32)
    roll_seg[-int(SR * 0.085):] *= np.linspace(1.0, 0.0, int(SR * 0.085), dtype=np.float32)

    pkt_ir = make_table_room_ir(SR, 0.175, seed=2051)

    pkt = np.zeros(int(SR * 0.38), dtype=np.float32)
    pkt[:len(roll_seg)] += roll_seg * 1.45
    o1 = int(SR * 0.115)
    pkt[o1:o1 + len(imp1)] += imp1 * 0.98
    o2 = int(SR * 0.225)
    pkt[o2:o2 + len(imp2)] += imp2 * 0.65
    pkt = add_room_tail(pkt, pkt_ir, wet=0.28)
    pkt = soft_crest_shape(pkt, drive_db=+9.8, knee=0.52, ceil=0.86)
    outputs['ball_dropped_in_hole.wav'] = pkt

    pkt_s = np.zeros(int(SR * 0.40), dtype=np.float32)
    pkt_s[:len(roll_seg)] += lowpass(roll_seg, SR, 1200.0, 2) * 1.45
    o1s = int(SR * 0.138)
    pkt_s[o1s:o1s + len(imp1)] += lowpass(imp1, SR, 2200.0, 2) * 0.80
    o2s = int(SR * 0.242)
    pkt_s[o2s:o2s + len(imp2)] += lowpass(imp2, SR, 1800.0, 2) * 0.55
    pkt_s = add_room_tail(pkt_s, pkt_ir, wet=0.26)
    pkt_s = soft_crest_shape(pkt_s, drive_db=+9.0, knee=0.54, ceil=0.86)
    outputs['ball_dropped_in_hole_soft.wav'] = pkt_s

    # ------------------------------------------------------------------
    # 5. CONTINUOUS TABLE FELT ROLLING LOOP: ball_roll_felt.wav (3.20s mono)
    # ------------------------------------------------------------------
    roll_loop = build_felt_rolling_loop()
    outputs['ball_roll_felt.wav'] = roll_loop

    # Write all mono 16-bit PCM WAVs and print verification metrics
    print(f"{'File':30s} {'DurMs':>6s} {'Peak':>7s} {'TP4x':>7s} {'RMS':>7s} {'ActRMS':>7s} {'PrevAct':>8s} {'dAct':>7s} {'Clip':>4s}")
    for fn in sorted(outputs.keys()):
        dst = os.path.join(SFX_OUT, fn)
        save_wav16_mono(dst, outputs[fn], SR)
        # Re-read exact 16-bit on-disk PCM
        sr_d, d_disk = load_wav(dst)
        m = measure_metrics(d_disk[:, 0], sr_d)
        prev_act = prev[fn]['act_rms_db'] if fn in prev else None
        p_str = f"{prev_act:+7.2f}" if prev_act is not None else "   (new)"
        d_str = f"{(m['act_rms_db'] - prev_act):+6.2f}" if prev_act is not None else "    n/a"
        print(f"{fn:30s} {m['dur_ms']:6.1f} {m['peak_db']:+7.2f} {m['tp_db']:+7.2f} {m['rms_db']:+7.2f} {m['act_rms_db']:+7.2f} {p_str:>8s} {d_str:>7s} {m['clip']:4d}")

    # Rolling loop seam & stability check
    _, rd = load_wav(os.path.join(SFX_OUT, 'ball_roll_felt.wav'))
    rm_disk = rd[:, 0]
    seam = float(abs(rm_disk[0] - rm_disk[-1]))
    seg_rms = [20.0 * np.log10(float(np.sqrt(np.mean(rm_disk[k:k+SR//4] ** 2))) + 1e-12)
               for k in range(0, len(rm_disk) - SR//4 + 1, SR//4)]
    print(f"\nRolling loop check (ball_roll_felt.wav): seamDiff={seam:.5f}, segRMS min={min(seg_rms):+.2f}dB max={max(seg_rms):+.2f}dB spread={max(seg_rms)-min(seg_rms):.2f}dB")


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Prepare gameplay SFX offline. Not required to build or play YouKnowBall.')
    parser.add_argument('source', help='Sounds directory from the original CC0 Pool And Billiards SFX pack')
    parser.add_argument('--output', default=SFX_OUT, help='Destination directory for the generated WAV files')
    args = parser.parse_args()
    SFX_SRC = os.path.abspath(args.source)
    SFX_OUT = os.path.abspath(args.output)
    if not os.path.isdir(SFX_SRC):
        parser.error('source must be an existing directory')
    if os.path.normcase(os.path.realpath(SFX_SRC)) == os.path.normcase(os.path.realpath(SFX_OUT)):
        parser.error('output must not be the original asset directory')
    os.makedirs(SFX_OUT, exist_ok=True)
    main()
