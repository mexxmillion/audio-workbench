# Ember 1.4

An original 12-voice instrument for Apple Silicon, with a mono legato mode. The local build is ad hoc signed. The AU and VST3 appear under Copper Sound. Open Ember.app for standalone use. Choose an audio output and MIDI input in the standalone settings or click the keyboard. In Live, rescan Plug-Ins if needed. In Logic, select AU Instruments → Copper Sound → Ember on a software instrument track.

## Performance controls in 1.4

Drag a knob or fader for a live value popup. It stays visible for about 0.65 seconds after release. Amp and filter ADSR readouts use one decimal place in milliseconds, seconds or percent. The engine retains full precision.

Open MIDI to assign note velocity and key position independently to level, cutoff, resonance, drive, pulse width, pan and every stage of both envelopes. The upper half follows playing strength, centered on velocity 64. The lower half follows pitch, centered on MIDI note 60 and reaching full depth two octaves above or below. A clockwise setting increases the destination on harder or higher notes and reduces it on softer or lower notes. Positive time mappings lengthen that envelope stage. Double-click to clear one mapping.

Try Copper Keys with velocity to cutoff at +25% and key position to amp release at −20%. Play gently, then firmly, then compare low and high notes. Existing velocity, tracking and matrix settings still apply. The 28 new depths start at zero in every factory patch and imported older sessions.

## Quick start

Click **INIT** to start with one saw, an open filter, no active modulation and a bypassed effects rack. **Undo Init** recalls the patch you had immediately before initializing, including your edits, while this editor remains open and before choosing another preset. Click a dark OFF switch to enable its section. Amber means on. Dimmed controls retain their settings. Drag dials vertically and double-click for the Init setting.

**Hybrid.mp3** plays preset 11, DJP - Honey, for six seconds, followed by preset 12, PJD - Velvet, for six seconds. Load either one and change just the mixer to hear how it affects a held chord. Lower Output before increasing feedback.

### Seven independent modules

The three dropdowns across the top of Sound change the signal path. The two dropdowns beside the envelope displays and the two on Arp & LFO select the other four modules. Common controls like cutoff and mix levels follow you between models. Model-specific controls are remembered when hidden. Switching models during a sustained note can create a transient.

| Slot | Choices and controls |
| --- | --- |
| Oscillators | D Triple VCO gives three tuneable sources with C-to-A FM on Voice. J Single DCO shares a timer between saw, pulse and divided sub. Choose PWM source and depth. P Dual VCO adds B-to-A sync, pitch and width modulation and B-to-filter FM. Custom keeps the individually assignable original cores. |
| Mixer | D Overdrive feeds the filter output back into the saturating sum. J High-pass offers bass boost, flat and three cuts ahead of the filter. P Channel VCA saturates the individual oscillator channels with a color control. Linear is the clean alternative. |
| Filter | D Ladder offers 12 and 24 dB taps. J OTA uses faders, selectable responses and envelope polarity. P 3320 adds a bipolar velocity-to-cutoff control. Three additional 12 dB modes are also available. |
| Amp and filter envelopes | Choose each separately. D RC offers a free release, one linked to decay, or a short tail. J Digital uses faders and pitch-dependent rates. P Curve changes the response and adds velocity sensitivity. The preview sketches the base contour. |
| LFO 1 and LFO 2 | Analog adds adjustable rate wander. Stepped quantizes the modulation level. Lag smooths transitions. Choose independent shapes, clocks, fades, reset behavior and start phase. The Global reset option uses the Voice setting. |

Use **Voice** for pulse width, pitch range, sub and noise options, mixer balance, drift, tracking and poly or mono settings. A fixed tracking choice overrides the Key track dial. A muted source stays muted across changes. The J bank uses A for saw and B for pulse. B and C pitch routes only affect independent oscillators.

On **Arp & LFO**, turn ARP on in the header and hold a chord. Host uses project tempo with internal fallback. The pattern starts with the first held note and does not chase transport position. Hold latches a chord until the next chord or Panic. The header FX switch bypasses the whole rack, preserving per-effect switches. Enabling an individual effect also wakes the rack.

**Modulation** has four rows for amp envelope, filter envelope and both LFOs. Dragging a depth enables the corresponding direct routing and LFO. Try LFO 2 to Width on a pulse. **Matrix** offers six source, destination and amount groups. Env mix and LFO mix use the two blend knobs below. Enable the LFO itself for matrix modulation.

The independent slots draw on the [Diva guide's module workflow](https://u-he.com/downloads/manuals/plugins/diva/Diva-user-guide.pdf#page=31), the cutoff hierarchy in the [Sequential Take 5 guide](https://sequential.com/wp-content/uploads/2022/06/Take-5-Users-Guide-1.1.pdf#page=30) and the faders in the [Roland JUNO-X guide](https://static.roland.com/assets/media/pdf/JUNO-X_Startup_eng01_W.pdf#page=9). Ember uses its own DSP and interface.

## Listening examples

Ember.mp3 runs through the first nine presets for five seconds each. Start with Rubber Bass for the D voice, Velvet Horizon for a linked J voice, Solstice Brass for the P voice and Midnight Relay for oscillator sync with an arp. The preset selector loads a new sound and replaces current edits. Save edits with your DAW project or host preset function.

The original 1.1 comparison Matched.wav repeats A1, A2, E3, A3, E4, A4, E5 and A5 using A4 = 440 Hz. The same phrase starts every four seconds. Dry.wav leaves the original levels intact. Matched.wav equalizes the RMS of each four-second phrase. All effects are bypassed.

| Start in seconds | What changes in each group |
| --- | --- |
| 0 / 4 / 8 | D, J and P oscillator A, using simultaneous saw and pulse, same open ladder and linear mixer |
| 12 / 16 / 20 | D ladder, J OTA and P 3320, using the same saw at 880 Hz cutoff and 72% resonance |
| 24 / 28 / 32 | Complete D, J and P voice examples based on Rubber Bass, Velvet Horizon and Solstice Brass |

## Checks

Modules.cpp rendered short notes through 2,187 combinations of the seven three-way model selectors. Modules.csv uses bank IDs 1–3 and zero-based choices for the other six selectors, in menu order. The tests check for audible finite samples. They do not assess subjective tone or every knob position. The live editor harness also exercised source switches, preset changes, Init, Undo Init and loading a simulated older parameter tree. Test a copy of an existing project before replacing a saved performance. The installed VST3 scan and Audio Unit validation passed. AU reported four default-value warnings at sub-display precision for Speed, Tape time, High cut and Width C.

## What the circuit models represent

The design combines hardware-inspired behaviors with extensions such as interchangeable waveforms, a third oscillator in poly mode and separate direct modulation paths. The coefficients for drive, current limits, component spread, waveform curvature, resonance compensation and envelope response are engineering choices. No physical unit was measured and no individual model was fitted to isolated hardware recordings. The J voice combines a 106-style clock with a 6-inspired resonance path. The P voice takes Rev 3 as its reference. These are approximate nonlinear models, with shared supporting DSP, 2× voice processing, band-limited step corrections and a half-band decimator. Extreme sync, high pitch and audio-rate modulation can still alias.

- The [Model D manual](https://cdn.inmusicbrands.com/Moog/Model%20D/Minimoog_Model_D_Manual.pdf#page=16) and [service manual](https://www.benmook.com/tech/documents/Schematics%202/Schematics%201/minimoog2.pdf#page=4) informed independent ramp oscillators, pulse variants and the hybrid waveform. The nonlinear ladder uses differences of saturated node signals, drawing on [Huovilainen](https://www.dafx.de/paper-archive/2004/P_061.PDF) and [Levien](https://www.levien.com/ladder.pdf). Ember uses an approximate iterative trapezoidal solve.
- [Roland service notes](https://www.synfo.nl/servicemanuals/Roland/ROLAND_JUNO-106_SERVICE_NOTES_1st.pdf#page=9) and [Electric Druid’s DCO analysis](https://electricdruid.net/roland-juno-dcos/) describe the counter, reset ramp, comparator pulse and sub divider. The timer range selection is simplified. [IR3109 circuit analysis](https://electricdruid.net/roland-filter-designs-with-the-ir3109-or-as3109/) explains the compensating input and limiting feedback OTA.
- The [Prophet-5 Rev 3 service manual](https://seriescircuits.com/wp-content/uploads/2023/12/Sequential-Circuits-Prophet-5-Rev-3-Service-Manual.pdf#page=21) describes B-to-A sync and modulation. [CEM3340 circuit notes](https://electricdruid.net/cem3340-vco-voltage-controlled-oscillator-designs/) and the [CEM3320 datasheet](https://www.synfo.nl/datasheets/CEM3320.pdf) informed waveform shaping and a weak asymmetric gain-cell term. Ember does not reproduce the original chip's distortion specifications.

## Response measurements

Response.svg shows a subset of Response.csv. Measure.cpp tests the three isolated low-pass filters with 12 sine frequencies, three input peaks and three resonance settings at 96 kHz. Each test allows 200 ms to settle then measures one second of the fundamental and second and third harmonics. Gain is relative to the input. Harmonics are relative to the output fundamental. Tiny numerical residuals below −120 dBc have little practical meaning. The 880 Hz setting is the nominal pole frequency. The full four-pole response has a different −3 dB point. These tests isolate frequency and level dependence by excluding keyboard tracking, oscillators, envelopes, effects and mixer.

## Source

Build with CMake, Apple Clang and JUCE 8.0.6. Use a local build directory outside cloud-synced folders to avoid signature metadata problems.

```sh
cmake -S . -B /private/tmp/ember-build -DJUCE_DIR=/path/to/JUCE -DCMAKE_BUILD_TYPE=Release
cmake --build /private/tmp/ember-build -j6
```

Test.cpp, Measure.cpp and Compare.cpp compile independently with clang++ -std=c++17 -O3. Test emits stereo float32 at 48 kHz on stdout and runs cutoff sweeps. Compare emits dry stereo float32. Measure emits CSV. Report.py reads build/compare.raw and Response.csv. Verify.cpp exercises the JUCE editor, host state recall and MIDI. Check the JUCE licensing terms before redistributing builds.
