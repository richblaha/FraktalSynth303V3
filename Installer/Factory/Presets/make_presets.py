#!/usr/bin/env python3
"""
Erzeugt Factory-Presets für Fraktal612 direkt als Preset-Dateien.
- liest alle Parameter (ID, Typ, Bereich, Standardwert) aus PluginProcessor.cpp
- jedes Preset = alle Parameter auf Standard + eigene Änderungen
- prüft jeden Wert gegen den erlaubten Bereich
Aufruf: python3 make_presets.py <PluginProcessor.cpp> <Zielordner>
"""
import re, sys, os
from xml.sax.saxutils import quoteattr

src, outdir = sys.argv[1], sys.argv[2]
code = open(src).read()
body = code[code.index("::createParameters()"):]
body = body[:body.index("return layout;")]

# ── Parameter einlesen ───────────────────────────────────────────────
params = {}   # id -> dict(type, min, max, default, n)
for m in re.finditer(r'make_unique<(F|C|B)>\("(\w+)","[^"]*",(.*?)\)\);\n', body):
    t, pid, rest = m.groups()
    if t == "B":
        params[pid] = dict(type="B", default=1.0 if "true" in rest else 0.0)
    elif t == "F":
        nr = re.match(r'juce::NormalisableRange<float>\(([-\d.]+)f?,([-\d.]+)f?.*?\),([-\d.]+)f?$', rest)
        if nr:
            lo, hi, d = map(float, nr.groups())
        else:
            lo, hi, d = map(float, re.findall(r'[-\d.]+(?=f)', rest)[:3])
        params[pid] = dict(type="F", min=lo, max=hi, default=d)
    else:
        d = int(re.findall(r',(\d+)$', rest)[0])
        if rest.startswith("waveNames"):
            n = 8
        elif "for(int i=0;i<128" in rest:
            n = 128
        else:
            n = len(re.findall(r'"[^"]*"', re.search(r'StringArray\{(.*?)\}', rest).group(1)))
        params[pid] = dict(type="C", n=n, default=float(d))
assert len(params) > 100, f"nur {len(params)} Parameter gefunden"

# ── Hilfen ───────────────────────────────────────────────────────────
W = dict(Lorenz=0, FM=1, Granular=2, Saw=3, Square=4, Drift=5, LorenzLive=6, Weierstrass=7)
def OCT(n): return n + 2                         # -2..+2 -> Index 0..4
MULT = dict(x1=0, xPhi=1, xPi=2, xSqrt2=3, xSqrt3=4, xe=5)
LFO2 = dict(Pitch=0, Cutoff=1, PWM=2, Morph=3, LFO1Rate=4)
FT   = dict(LP4=0, HP4=1, BP2=2, Notch=3)
ARP  = dict(Up=0, Down=1, UpDown=2, Random=3)
ADIV = {"1/4":0, "1/8":1, "1/16":2, "1/32":3}
SDIV = {d:i for i, d in enumerate(["1/4","1/8","1/16","1/32","1/64","1/128","1/4T","1/8T","1/16T","1/4Q","1/8Q","1/4S","1/8S"])}
DRIFT = dict(Brownian=0, Orbital=1, Avalanche=2)

presets = []
def P(cat, name, **kv): presets.append((cat, name, kv))

# ═════════════ BASS ═════════════
P("Bass", "Acid Lorenz", wave=W["Saw"], osc1Oct=OCT(-1), osc2On=0, cutoff=520, resonance=0.66,
  drive=0.28, filterEnvAmt=0.72, attack=0.002, decay=0.24, sustain=0.15, release=0.12,
  portamento=0.06, monoMode=1, lfoDepth=0, chaos=0.04, delayMix=0.10, reverbMix=0.05, volume=0.72)
P("Bass", "Sub Drift", wave=W["Drift"], osc1Oct=OCT(-1), wave2=W["Saw"], osc2Oct=OCT(-2), osc2Vol=0.30,
  osc2Detune=-6, cutoff=380, resonance=0.18, filterEnvAmt=0.35, attack=0.004, decay=0.5, sustain=0.75,
  release=0.18, monoMode=1, lfoDepth=0, chaos=0.0, delayMix=0, reverbMix=0.04)
P("Bass", "FM Growl", wave=W["FM"], osc1Oct=OCT(-1), wave2=W["Square"], osc2Oct=OCT(-1), osc2Vol=0.40,
  osc2Pwm=0.22, cutoff=850, resonance=0.42, drive=0.30, filterEnvAmt=0.55, lfo2Target=LFO2["Cutoff"],
  lfo2Rate=3.0, lfo2Depth=0.35, attack=0.003, decay=0.35, sustain=0.5, release=0.18, monoMode=1,
  lfoDepth=0, chaos=0.08, delayMix=0.05, reverbMix=0.06, volume=0.72)
P("Bass", "Weierstrass Reese", wave=W["Weierstrass"], weiDimension=1.35, osc1Oct=OCT(-1), wave2=W["Saw"],
  osc2Oct=OCT(-1), osc2Detune=14, osc2Vol=0.6, unisonDetune=12, unisonSpread=0.6, cutoff=700,
  resonance=0.28, filterEnvAmt=0.25, attack=0.01, decay=0.4, sustain=0.9, release=0.25, monoMode=1,
  lfoDepth=0.05, lfoRate=0.3, chaos=0.06, delayMix=0, reverbMix=0.08)

# ═════════════ LEAD ═════════════
P("Lead", "Chaos Lead", wave=W["Saw"], wave2=W["Square"], osc2Detune=7, osc2Vol=0.45, cutoff=2400,
  resonance=0.34, filterEnvAmt=0.4, attack=0.006, decay=0.4, sustain=0.7, release=0.3, portamento=0.05,
  monoMode=1, lfoRate=5.0, lfoDepth=0.06, delayMix=0.25, delayTime=0.375, delayFeedback=0.35, reverbMix=0.2)
P("Lead", "Lorenz Whistle", wave=W["LorenzLive"], lorenzRho=24.8, osc2On=0, cutoff=5000, resonance=0.2,
  filterEnvAmt=0.15, attack=0.02, decay=0.6, sustain=0.85, release=0.4, portamento=0.04, monoMode=1,
  lfoDepth=0.04, lfoRate=5.5, delayMix=0.3, delayTime=0.5, delayFeedback=0.4, reverbMix=0.3)
P("Lead", "Glass FM", wave=W["FM"], wave2=W["Weierstrass"], weiDimension=1.2, osc2Oct=OCT(1), osc2Vol=0.3,
  cutoff=6000, resonance=0.15, filterEnvAmt=0.2, attack=0.005, decay=0.8, sustain=0.3, release=0.6,
  lfoDepth=0.03, delayMix=0.2, reverbMix=0.35, reverbSize=0.7)
P("Lead", "Fractal Scream", wave=W["Saw"], wave2=W["Saw"], osc2Detune=-9, osc2Vol=0.5, drive=0.45,
  chaos2=0.35, resonance=0.5, cutoff=1800, filterEnvAmt=0.5, attack=0.004, decay=0.5, sustain=0.6,
  release=0.25, portamento=0.08, monoMode=1, lfoDepth=0.05, delayMix=0.2, reverbMix=0.15, volume=0.65)

# ═════════════ PAD ═════════════
P("Pad", "Gray-Scott Bloom", gsOn=1, gsFeed=0.037, gsKill=0.060, gsVol=0.5, wave=W["Drift"],
  wave2=W["Granular"], osc2Detune=-9, osc2Vol=0.45, attack=1.8, decay=2.0, sustain=0.8, release=3.5,
  cutoff=1500, resonance=0.15, filterEnvAmt=0.1, lfoRate=0.15, lfoDepth=0.25, lfoRateMult=MULT["xPhi"],
  reverbMix=0.55, reverbSize=0.85, delayMix=0.15, morphAuto=0.3, driftOn=1, driftSpeed=0.02, driftRange=0.1)
P("Pad", "Weierstrass Haze", wave=W["Weierstrass"], weiDimension=1.75, wave2=W["Weierstrass"],
  osc2Detune=8, osc2Vol=0.5, unisonDetune=18, unisonSpread=0.9, attack=2.5, decay=2.0, sustain=0.85,
  release=3.0, cutoff=2200, resonance=0.12, filterEnvAmt=0.1, lfoDepth=0.1, lfo2Target=LFO2["Morph"],
  lfo2Rate=0.1, lfo2Depth=0.4, reverbMix=0.6, reverbSize=0.9, delayMix=0.12)
P("Pad", "Slow Orbit", wave=W["Saw"], wave2=W["Saw"], osc2Detune=9, osc2Vol=0.6, unisonDetune=10,
  unisonSpread=0.7, driftOn=1, driftMode=DRIFT["Orbital"], driftSpeed=0.05, driftRange=0.2, cutoff=1100,
  resonance=0.2, filterEnvAmt=0.15, attack=1.2, decay=1.5, sustain=0.8, release=2.5, lfoRate=0.2,
  lfoDepth=0.2, lfoRateMult=MULT["xPi"], reverbMix=0.5, reverbSize=0.8, delayMix=0.1)
P("Pad", "Lorenz Choir", wave=W["LorenzLive"], lorenzRho=28.0, wave2=W["Granular"], osc2Oct=OCT(1),
  osc2Vol=0.4, gran1=0.2, gran2=0.15, attack=1.5, decay=1.5, sustain=0.85, release=3.0, cutoff=2600,
  resonance=0.25, filterEnvAmt=0.1, lfoDepth=0.12, lfoRate=0.25, reverbMix=0.6, reverbSize=0.85)

# ═════════════ DRONE ═════════════
P("Drone", "Deep Attractor", wave=W["Lorenz"], osc1Oct=OCT(-1), wave2=W["Drift"], osc2Oct=OCT(-2),
  osc2Vol=0.6, attack=3.0, decay=2.0, sustain=1.0, release=4.0, cutoff=600, resonance=0.4,
  filterEnvAmt=0.05, lfoRate=0.07, lfoDepth=0.5, driftOn=1, driftMode=DRIFT["Avalanche"], driftSpeed=0.01,
  driftRange=0.3, reverbMix=0.65, reverbSize=0.95, delayMix=0.3, delayTime=1.2, delayFeedback=0.6)
P("Drone", "Reaction Field", gsOn=1, gsFeed=0.025, gsKill=0.055, gsVol=0.8, wave=W["Drift"], osc1Vol=0.3,
  osc2On=0, attack=2.5, decay=2.0, sustain=1.0, release=3.5, cutoff=900, resonance=0.3, filterEnvAmt=0.05,
  lfoDepth=0.2, lfoRate=0.1, timeFold=0.2, reverbMix=0.6, reverbSize=0.9, delayMix=0.2)
P("Drone", "Bifurcation Hum", wave=W["LorenzLive"], lorenzRho=24.74, lorenzDt=0.0008, wave2=W["Square"],
  osc2Oct=OCT(-2), osc2Vol=0.25, osc2Pwm=0.1, attack=2.0, decay=2.0, sustain=1.0, release=3.0, cutoff=450,
  resonance=0.55, filterEnvAmt=0.05, lfoDepth=0.1, lfo2Target=LFO2["Cutoff"], lfo2Rate=0.08,
  lfo2Depth=0.5, reverbMix=0.5, reverbSize=0.85)

# ═════════════ PLUCK ═════════════
P("Pluck", "Fractal Pluck", wave=W["Square"], pwm=0.3, wave2=W["FM"], osc2Oct=OCT(1), osc2Vol=0.3,
  attack=0.001, decay=0.25, sustain=0.0, release=0.3, cutoff=800, resonance=0.45, filterEnvAmt=0.85,
  lfoDepth=0, delayMix=0.3, delayTime=0.25, delayFeedback=0.4, reverbMix=0.25)
P("Pluck", "Weierstrass Harp", wave=W["Weierstrass"], weiDimension=1.25, weiLacunarity=0, osc2On=0,
  attack=0.001, decay=0.9, sustain=0.0, release=0.9, cutoff=3000, resonance=0.2, filterEnvAmt=0.5,
  lfoDepth=0, reverbMix=0.4, reverbSize=0.75, delayMix=0.15)
P("Pluck", "Granular Rain", wave=W["Granular"], gran1=0.35, wave2=W["Drift"], osc2Vol=0.3, attack=0.001,
  decay=0.18, sustain=0.0, release=0.5, cutoff=2500, resonance=0.3, filterEnvAmt=0.6, lfoDepth=0,
  delayMix=0.35, delayTime=0.1875, delayFeedback=0.5, reverbMix=0.4)

# ═════════════ KEYS ═════════════
P("Keys", "Drift Rhodes", wave=W["Drift"], wave2=W["FM"], osc2Oct=OCT(1), osc2Vol=0.2, attack=0.005,
  decay=1.2, sustain=0.4, release=0.7, cutoff=1800, resonance=0.15, filterEnvAmt=0.35, lfoRate=4.5,
  lfoDepth=0.06, chaos=0.15, reverbMix=0.3, delayMix=0.1)
P("Keys", "Lorenz Organ", wave=W["Square"], pwm=0.5, wave2=W["Square"], osc2Oct=OCT(1), osc2Vol=0.5,
  osc2Pwm=0.25, attack=0.01, decay=0.3, sustain=1.0, release=0.15, cutoff=4000, resonance=0.1,
  filterEnvAmt=0.0, lfoDepth=0.03, lfoRate=6.0, chaos=0.25, reverbMix=0.25, delayMix=0.05)
P("Keys", "Morph Keys", wave=W["Saw"], morph=2.5, morphAuto=0.2, wave2=W["Weierstrass"], osc2Vol=0.3,
  attack=0.005, decay=0.7, sustain=0.5, release=0.5, cutoff=2000, resonance=0.2, filterEnvAmt=0.4,
  lfoDepth=0.05, reverbMix=0.3, delayMix=0.12)

# ═════════════ ARP ═════════════
P("ARP", "Attractor Arp", arpOn=1, arpMode=ARP["Random"], arpDiv=ADIV["1/16"], arpOctaves=1,
  wave=W["Saw"], wave2=W["Square"], osc2Vol=0.4, attack=0.001, decay=0.15, sustain=0.1, release=0.1,
  cutoff=1400, resonance=0.5, filterEnvAmt=0.6, lfoDepth=0, lfo2Target=LFO2["Cutoff"], lfo2Rate=0.2,
  lfo2Depth=0.3, delayMix=0.3, delayTime=0.375, delayFeedback=0.45, reverbMix=0.2)
P("ARP", "Up the Spiral", arpOn=1, arpMode=ARP["Up"], arpDiv=ADIV["1/16"], arpOctaves=2, wave=W["FM"],
  osc2On=0, attack=0.001, decay=0.2, sustain=0.05, release=0.15, cutoff=2500, resonance=0.3,
  filterEnvAmt=0.5, lfoDepth=0, delayMix=0.25, delayTime=0.25, delayFeedback=0.35, reverbMix=0.2)
P("ARP", "Pendulum", arpOn=1, arpMode=ARP["UpDown"], arpDiv=ADIV["1/8"], arpOctaves=1,
  wave=W["Weierstrass"], weiDimension=1.4, wave2=W["Drift"], osc2Vol=0.4, attack=0.002, decay=0.3,
  sustain=0.2, release=0.3, cutoff=1800, resonance=0.35, filterEnvAmt=0.45, lfoDepth=0.1, lfoRate=0.2,
  reverbMix=0.35, delayMix=0.2)

# ═════════════ CHAOS ═════════════
P("Chaos", "Strange Attractor", wave=W["LorenzLive"], lorenzRho=40.0, lorenzSigma=14.0, wave2=W["Lorenz"],
  osc2Vol=0.4, chaos=0.45, chaos2=0.25, phaseDest=0.3, timeFold=0.25, cutoff=2500, resonance=0.4,
  filterEnvAmt=0.3, attack=0.05, decay=1.0, sustain=0.7, release=1.0, reverbMix=0.4, volume=0.68)
P("Chaos", "Avalanche", wave=W["Saw"], wave2=W["Granular"], osc2Vol=0.5, gran2=0.3, driftOn=1,
  driftMode=DRIFT["Avalanche"], driftSpeed=0.3, driftRange=0.5, chaos=0.3, stutter=0.25, cutoff=1600,
  resonance=0.35, filterEnvAmt=0.35, attack=0.01, decay=0.8, sustain=0.6, release=0.8, reverbMix=0.35)
P("Chaos", "Edge of Chaos", wave=W["LorenzLive"], lorenzRho=24.74, lorenzDt=0.003, wave2=W["FM"],
  osc2Vol=0.35, morphAuto=0.6, driftOn=1, driftMode=DRIFT["Brownian"], driftSpeed=0.08, driftRange=0.2,
  cutoff=1800, resonance=0.3, filterEnvAmt=0.25, attack=0.02, decay=1.0, sustain=0.7, release=1.2,
  reverbMix=0.35, delayMix=0.2)

# ═════════════ EXPERIMENT ═════════════
P("Experiment", "Reaction Bells", gsOn=1, gsFeed=0.062, gsKill=0.0609, gsVol=0.6, wave=W["Weierstrass"],
  weiDimension=1.1, osc2On=0, attack=0.001, decay=1.5, sustain=0.0, release=1.5, cutoff=4000,
  resonance=0.15, filterEnvAmt=0.3, lfoDepth=0, reverbMix=0.5, reverbSize=0.85, delayMix=0.2)
P("Experiment", "Time Folder", wave=W["Saw"], wave2=W["Drift"], osc2Vol=0.4, timeFold=0.6, phaseDest=0.4,
  cutoff=3000, resonance=0.25, filterEnvAmt=0.3, attack=0.01, decay=1.0, sustain=0.7, release=0.8,
  delayMix=0.4, delayTime=0.5, delayFeedback=0.45, reverbMix=0.3)
P("Experiment", "Polytemporal", wave=W["Square"], wave2=W["FM"], osc2Vol=0.4, lfoRateMult=MULT["xPi"],
  lfoRate=1.0, lfoDepth=0.45, lfo2RateMult=MULT["xPhi"], lfo2Target=LFO2["LFO1Rate"], lfo2Rate=0.3,
  lfo2Depth=0.6, cutoff=1200, resonance=0.5, filterEnvAmt=0.2, attack=0.01, decay=1.0, sustain=0.8,
  release=0.8, reverbMix=0.3, delayMix=0.15)

# ═════════════ STUTTER ═════════════
P("Stutter", "Sync Stutter 16th", stutter=0.7, stutterMode=1, stutterDiv=SDIV["1/16"], wave=W["Saw"],
  wave2=W["Saw"], osc2Detune=8, osc2Vol=0.5, attack=0.01, decay=0.5, sustain=0.9, release=0.4, cutoff=2000,
  resonance=0.25, filterEnvAmt=0.2, reverbMix=0.2, delayMix=0.1)
P("Stutter", "Triplet Glitch", stutter=0.6, stutterMode=1, stutterDiv=SDIV["1/8T"], wave=W["FM"],
  wave2=W["Square"], osc2Vol=0.35, attack=0.005, decay=0.6, sustain=0.7, release=0.4, cutoff=2200,
  resonance=0.3, filterEnvAmt=0.35, delayMix=0.2, reverbMix=0.2)
P("Stutter", "Free Shatter", stutter=0.5, stutterMode=0, wave=W["Granular"], gran1=0.3, wave2=W["Drift"],
  osc2Vol=0.4, chaos=0.2, attack=0.01, decay=0.8, sustain=0.6, release=0.6, cutoff=2400, resonance=0.3,
  filterEnvAmt=0.3, reverbMix=0.3, delayMix=0.15)

# ═════════════ AMBIENT (fein, weich, natürlich) ═════════════
P("Ambient", "Morning Mist", wave=W["Drift"], wave2=W["Weierstrass"], weiDimension=1.15, osc2Oct=OCT(1),
  osc2Vol=0.18, attack=2.2, decay=2.5, sustain=0.75, release=4.0, cutoff=1400, resonance=0.08,
  filterEnvAmt=0.08, lfoRate=0.08, lfoDepth=0.12, lfoRateMult=MULT["xPhi"], chaos=0.06,
  reverbMix=0.62, reverbSize=0.92, delayMix=0.18, delayTime=0.75, delayFeedback=0.45, volume=0.7)
P("Ambient", "Soft Particles", wave=W["Granular"], gran1=0.12, gran2=0.08, wave2=W["Drift"], osc2Detune=6,
  osc2Vol=0.35, attack=1.4, decay=2.0, sustain=0.7, release=3.5, cutoff=2000, resonance=0.1,
  filterEnvAmt=0.05, lfoRate=0.12, lfoDepth=0.1, reverbMix=0.6, reverbSize=0.88, delayMix=0.22,
  delayTime=0.5, delayFeedback=0.4, volume=0.7)
P("Ambient", "Slow Tide", wave=W["Weierstrass"], weiDimension=1.3, wave2=W["Saw"], osc2Detune=-5,
  osc2Vol=0.15, unisonDetune=6, unisonSpread=0.8, attack=3.0, decay=3.0, sustain=0.8, release=4.0,
  cutoff=900, resonance=0.1, filterEnvAmt=0.05, lfoRate=0.05, lfoDepth=0.3, driftOn=1,
  driftMode=DRIFT["Orbital"], driftSpeed=0.01, driftRange=0.08, reverbMix=0.65, reverbSize=0.95, volume=0.7)

# ═════════════ PIANO (perkussiv, klar) ═════════════
P("Piano", "Fractal Piano", wave=W["Drift"], wave2=W["FM"], osc2Oct=OCT(1), osc2Vol=0.22, attack=0.001,
  decay=1.6, sustain=0.0, release=0.8, cutoff=2600, resonance=0.1, filterEnvAmt=0.45, lfoDepth=0,
  chaos=0.04, reverbMix=0.22, reverbSize=0.6, delayMix=0.0)
P("Piano", "Felt Piano", wave=W["Weierstrass"], weiDimension=1.2, weiLacunarity=0, wave2=W["Drift"],
  osc2Vol=0.3, attack=0.004, decay=1.2, sustain=0.0, release=0.6, cutoff=1300, resonance=0.05,
  filterEnvAmt=0.35, lfoDepth=0, reverbMix=0.3, reverbSize=0.55, delayMix=0.0)
P("Piano", "Toy Piano", wave=W["Square"], pwm=0.25, wave2=W["FM"], osc2Oct=OCT(2), osc2Vol=0.2,
  attack=0.001, decay=0.55, sustain=0.0, release=0.4, cutoff=4500, resonance=0.15, filterEnvAmt=0.4,
  lfoDepth=0, chaos=0.08, reverbMix=0.25, delayMix=0.08, delayTime=0.25, delayFeedback=0.2)

# ═════════════ ORGANIC (natürlich, atmend) ═════════════
P("Organic", "Breathing Reed", wave=W["Drift"], wave2=W["Granular"], gran2=0.1, osc2Vol=0.25,
  attack=0.25, decay=0.8, sustain=0.75, release=0.9, cutoff=1600, resonance=0.18, filterEnvAmt=0.15,
  lfoRate=4.2, lfoDepth=0.05, chaos=0.1, driftOn=1, driftSpeed=0.03, driftRange=0.06, reverbMix=0.3)
P("Organic", "Wooden Bowl", wave=W["Weierstrass"], weiDimension=1.45, weiLacunarity=2, osc2On=0,
  attack=0.002, decay=2.2, sustain=0.0, release=2.2, cutoff=2200, resonance=0.3, filterType=FT["BP2"],
  filterEnvAmt=0.2, lfoDepth=0, reverbMix=0.4, reverbSize=0.7)
P("Organic", "Living Moss", gsOn=1, gsFeed=0.03, gsKill=0.057, gsVol=0.45, wave=W["Drift"], osc1Vol=0.45,
  wave2=W["Granular"], gran1=0.1, osc2Vol=0.25, attack=1.0, decay=1.5, sustain=0.7, release=2.5,
  cutoff=1700, resonance=0.12, filterEnvAmt=0.08, lfoRate=0.2, lfoDepth=0.15, reverbMix=0.45)

# ═════════════ DARK ═════════════
P("Dark", "Black Lorenz", wave=W["Lorenz"], osc1Oct=OCT(-1), wave2=W["Square"], osc2Oct=OCT(-2), osc2Vol=0.35,
  osc2Pwm=0.15, attack=0.8, decay=1.5, sustain=0.85, release=2.5, cutoff=380, resonance=0.45,
  filterEnvAmt=0.1, lfoRate=0.06, lfoDepth=0.25, reverbMix=0.5, reverbSize=0.9, volume=0.75)
P("Dark", "Underground Choir", wave=W["LorenzLive"], lorenzRho=26.0, osc1Oct=OCT(-1), wave2=W["Granular"],
  osc2Oct=OCT(-1), osc2Vol=0.45, gran2=0.2, attack=1.5, decay=2.0, sustain=0.8, release=3.0, cutoff=650,
  resonance=0.3, filterEnvAmt=0.08, lfo2Target=LFO2["Cutoff"], lfo2Rate=0.1, lfo2Depth=0.25,
  reverbMix=0.6, reverbSize=0.92)
P("Dark", "Cold Iron", wave=W["FM"], osc1Oct=OCT(-1), wave2=W["Weierstrass"], weiDimension=1.85,
  osc2Vol=0.3, attack=0.01, decay=1.8, sustain=0.3, release=2.0, cutoff=900, resonance=0.35,
  filterType=FT["BP2"], filterEnvAmt=0.25, chaos=0.15, reverbMix=0.45, delayMix=0.2, delayTime=0.8,
  delayFeedback=0.5)

# ═════════════ BROKEN (kaputt, glitchy) ═════════════
P("Broken", "Cracked Tape", wave=W["Saw"], wave2=W["Drift"], osc2Vol=0.4, timeFold=0.35, phaseDest=0.25,
  stutter=0.2, cutoff=1500, resonance=0.25, filterEnvAmt=0.2, attack=0.01, decay=0.8, sustain=0.6,
  release=0.6, lfoRate=7.0, lfoDepth=0.08, reverbMix=0.2, delayMix=0.15)
P("Broken", "Bit Rot", wave=W["Square"], pwm=0.15, wave2=W["Granular"], osc2Vol=0.4, gran2=0.4,
  chaos2=0.2, stutter=0.45, stutterMode=1, stutterDiv=SDIV["1/32"], cutoff=2200, resonance=0.3,
  filterEnvAmt=0.3, attack=0.002, decay=0.5, sustain=0.5, release=0.3, reverbMix=0.15, volume=0.7)
P("Broken", "Dying Radio", wave=W["LorenzLive"], lorenzRho=35.0, wave2=W["FM"], osc2Vol=0.3,
  filterType=FT["BP2"], cutoff=1400, resonance=0.55, filterEnvAmt=0.1, phaseDest=0.45, lfo2Target=LFO2["Cutoff"],
  lfo2Rate=4.5, lfo2Depth=0.3, attack=0.05, decay=1.0, sustain=0.7, release=0.8, reverbMix=0.25)

# ═════════════ DRUMS (kurz, perkussiv) ═════════════
P("Drums", "Chaos Kick", wave=W["Square"], pwm=0.5, osc1Oct=OCT(-2), wave2=W["Lorenz"], osc2Oct=OCT(-2),
  osc2Vol=0.3, attack=0.001, decay=0.22, sustain=0.0, release=0.08, cutoff=180, resonance=0.25,
  filterEnvAmt=0.75, drive=0.15, lfoDepth=0, chaos=0.0, delayMix=0, reverbMix=0.03, monoMode=1, volume=0.8)
P("Drums", "Fractal Snare", wave=W["Granular"], gran1=0.6, wave2=W["Square"], osc2Vol=0.3, chaos2=0.15,
  attack=0.001, decay=0.16, sustain=0.0, release=0.12, cutoff=3500, resonance=0.2, filterEnvAmt=0.4,
  lfoDepth=0, delayMix=0, reverbMix=0.15, volume=0.72)
P("Drums", "Attractor Hat", wave=W["LorenzLive"], lorenzRho=45.0, lorenzDt=0.005, wave2=W["Granular"],
  osc2Oct=OCT(2), gran2=0.6, osc2Vol=0.5, filterType=FT["HP4"], cutoff=7000, resonance=0.2,
  filterEnvAmt=0.1, attack=0.001, decay=0.06, sustain=0.0, release=0.05, lfoDepth=0, delayMix=0,
  reverbMix=0.05, volume=0.65)

# ═════════════ FX ═════════════
P("FX", "Lorenz Riser", wave=W["LorenzLive"], lorenzRho=30.0, wave2=W["Saw"], osc2Vol=0.4,
  lfo2Target=LFO2["Pitch"], lfo2Rate=0.05, lfo2Depth=0.7, lfo2Attack=4.0, lfo2Sustain=1.0,
  attack=3.0, decay=1.0, sustain=1.0, release=2.0, cutoff=600, resonance=0.45, filterEnvAmt=0.6,
  reverbMix=0.5, delayMix=0.3, delayFeedback=0.6, volume=0.68)
P("FX", "Space Debris", wave=W["Granular"], gran1=0.5, gran2=0.4, wave2=W["FM"], osc2Oct=OCT(2), osc2Vol=0.3,
  stutter=0.35, timeFold=0.4, cutoff=3000, resonance=0.4, filterEnvAmt=0.3, attack=0.01, decay=1.5,
  sustain=0.3, release=2.5, delayMix=0.45, delayTime=0.33, delayFeedback=0.7, reverbMix=0.55, volume=0.68)
P("FX", "Alarm Bifurcation", wave=W["Square"], pwm=0.4, osc1Oct=OCT(1), osc2On=0, lfo2Target=LFO2["Pitch"],
  lfo2Rate=6.0, lfo2Depth=0.35, lfo2RateMult=MULT["xPi"], cutoff=3000, resonance=0.3, filterEnvAmt=0.1,
  attack=0.01, decay=0.5, sustain=0.9, release=0.5, reverbMix=0.3, delayMix=0.2, volume=0.6)

# ═════════════ LOOPS (rhythmisch, tempo-synchron) ═════════════
P("Loops", "Sequence Engine", arpOn=1, arpMode=ARP["Up"], arpDiv=ADIV["1/16"], arpOctaves=1, wave=W["Saw"],
  wave2=W["Square"], osc2Oct=OCT(-1), osc2Vol=0.4, attack=0.001, decay=0.18, sustain=0.1, release=0.1,
  cutoff=900, resonance=0.55, filterEnvAmt=0.65, lfo2Target=LFO2["Cutoff"], lfo2Rate=0.12, lfo2Depth=0.4,
  delayMix=0.25, delayTime=0.375, delayFeedback=0.35, reverbMix=0.15)
P("Loops", "Pulse Garden", arpOn=1, arpMode=ARP["UpDown"], arpDiv=ADIV["1/8"], arpOctaves=2,
  wave=W["Weierstrass"], weiDimension=1.3, wave2=W["Drift"], osc2Vol=0.35, attack=0.002, decay=0.3,
  sustain=0.1, release=0.4, cutoff=2000, resonance=0.25, filterEnvAmt=0.4, stutter=0.3, stutterMode=1,
  stutterDiv=SDIV["1/16"], reverbMix=0.35, delayMix=0.2, delayTime=0.5, delayFeedback=0.4)
P("Loops", "Random Walk", arpOn=1, arpMode=ARP["Random"], arpDiv=ADIV["1/16"], arpOctaves=2, wave=W["FM"],
  wave2=W["Granular"], osc2Vol=0.3, gran2=0.2, attack=0.001, decay=0.12, sustain=0.0, release=0.15,
  cutoff=1800, resonance=0.4, filterEnvAmt=0.55, driftOn=1, driftSpeed=0.05, driftRange=0.15,
  delayMix=0.3, delayTime=0.1875, delayFeedback=0.5, reverbMix=0.25)

# ── Schreiben + prüfen ───────────────────────────────────────────────
errors = []
for cat, name, kv in presets:
    vals = {pid: p["default"] for pid, p in params.items()}
    for k, v in kv.items():
        if k not in params: errors.append(f"{name}: unbekannter Parameter {k}"); continue
        p = params[k]
        if p["type"] == "F" and not (p["min"] - 1e-9 <= v <= p["max"] + 1e-9):
            errors.append(f"{name}: {k}={v} ausserhalb {p['min']}..{p['max']}")
        if p["type"] == "C" and not (0 <= v < p["n"] and float(v).is_integer()):
            errors.append(f"{name}: {k}={v} keine gueltige Auswahl (0..{p['n']-1})")
        if p["type"] == "B" and v not in (0, 1):
            errors.append(f"{name}: {k}={v} muss 0 oder 1 sein")
        vals[k] = float(v)
    d = os.path.join(outdir, cat); os.makedirs(d, exist_ok=True)
    lines = [f'<?xml version="1.0" encoding="UTF-8"?>',
             f'<Parameters presetCategory={quoteattr(cat)} presetName={quoteattr(name)}>']
    for pid in params:
        v = vals[pid]
        s = str(int(v)) if v.is_integer() else repr(round(v, 6))
        lines.append(f'  <PARAM id="{pid}" value="{s}"/>')
    lines.append('</Parameters>')
    open(os.path.join(d, name + ".xml"), "w").write("\n".join(lines) + "\n")

if errors:
    print("FEHLER:\n  " + "\n  ".join(errors)); sys.exit(1)
print(f"{len(params)} Parameter gelesen, {len(presets)} Presets geschrieben nach {outdir}")
