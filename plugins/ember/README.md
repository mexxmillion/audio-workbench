# Ember 1.19.1

A 12-voice hybrid synth with independent oscillator, mixer, filter, envelope and effects modules. The Mac build targets AU, VST3 and standalone. The plugin codes and existing parameter IDs are unchanged.

## Edit history

Use **Undo** and **Redo** above the tabs. The sequencer Undo button uses the same history. A knob drag, painted stroke, pattern import, sound recall, Init and MIDI assignment each count as one edit. The editor retains up to 128 edits. A fresh edit clears the redo branch. Closing the editor or restoring a project clears the history. MIDI performance and external automation do not add steps. Saved files stay on disk.

## MIDI mapping

1. Press **MIDI Map** above Panic. Highlighted controls are available across pages. Select one, then move an absolute MIDI CC on the controller. The display confirms the channel and CC number. Move it again to play the mapped control.
2. Map another control or press **Done**. A badge like 2:21 means channel 2, CC 21. Right-click or Option-click a target in mapping mode to unassign it. Reusing a channel and CC moves that assignment to the new destination.
3. Mappings follow the instrument instance across preset changes. Save the DAW project to recall them. Sound and pattern exports leave hardware mappings alone.

The input uses 7-bit absolute values. The bank selectors, mod wheel, sustain, parameter selection and data increment controls (CC 0, 1, 32, 64, 96–101), channel mode CCs (120–127), and MPE member CC74 are reserved. The selected lower sequencer lane exposes its individual steps for mapping. Assignments to switched-off modules still require the module to be enabled.

## Live step sequencer

On **ARP / SEQ**, press **Steps On** and play a note or chord. This enables the arp and selects Up if the pattern was Off. The header ARP key bypasses both. Steps Off keeps the classic arp running. For a single repeating root, set Octaves to 1. Play starts immediately from the first step. Host follows tempo, independent of transport position. Hold keeps a chord until you replace it. A new latched chord cancels pending repeats.

- Use **LEN** with the minus and plus keys, drag vertically or scroll to set 1–32 steps. The grid fits the active length. Shortening a loop preserves hidden edits.
- Pick a root and scale manually. Chromatic uses semitones. Other scales snap each arp note to the closest scale tone, rounding ties down. Zero plays that tone. +3 moves up three scale steps. C major from C gives F at +3 and A at +5. Scroll the pitch view or press the ±5 keys to reach offsets up to ±24. Zero resets the view.
- Paint pitches across columns. Click an existing note for a rest, Shift-drag for ties, or click a step number to cycle play, rest and tie. A tie sustains the preceding note. A missed chance breaks the tie.
- Select one lower lane to draw. Shift-drag or scroll for fine edits. Right-drag resets values. Velocity scales incoming velocity. Length multiplies the division by ¼ to 4. Gate scales the shared gate. Chance runs once per step. Repeat fits 1–5 attacks inside the step.
- **Mod A** and **Mod B** add bipolar movement to the selected destinations. They advance once per step, including rests. Use the keys under Target to give each lane its own 1–32 step loop. Click its number to relink. Try a 12-step pitch grid with a 7-step cutoff lane and a 5-step pan lane. The arrows rotate the pattern. Dice Row changes the selected lower lane. Clear resets active cells. Undo follows the shared edit history.
- **Import / Export** here shares an `.emberseq` pattern with its key, timing, arp controls and modulation. **Presets → Export** writes a full `.ember` sound including the pattern and MPE setting. Import loads it. Save preset keeps a local copy. Older sounds open with sequencing and MPE off.

## MPE input

Select a lower or upper zone on **Expression** under Mod Wheel / Bend. Match the member pitch range to the controller at 12, 24 or 48 semitones. The manager channel is 1 for lower or 16 for upper. The remaining channels carry one note each. Member pressure feeds the aftertouch mappings. CC74 moves cutoff up or down three octaves around 64. Global bend retains its own range. A zone change clears sounding notes. Route MPE directly to Ember to preserve the channel of each note. The internal arp follows the selected source channel. Simultaneous unisons play independently in poly mode and share a pitch slot in the arp.

Run `clang++ -std=c++17 -O3 SequencerTest.cpp -o seqtest && ./seqtest` for live triggering, scale, independent loop, timing and MPE checks.

## Chorus

Open **Effects → Chorus**. Pressing a circuit key enables the chorus and the FX rack. The Mix knob blends the delayed signal with the dry voice. All modes retain a dry component at maximum Mix.

- **Orig** preserves the original Ember sound and uses Rate and Depth.
- **J I** adds a slow stereo sweep. Start at 55% Mix and 60% Tone.
- **J II** moves faster with the same spread. Try 70% Mix for sustained chords.
- **I+II** gives a quick, shallow shimmer. Both channels move together.
- **CE** uses a warmer, centered pedal-style sweep. Try 0.85 Hz, 70% Depth and 55% Mix.

The three J modes share a Tone control. Their free-running modulation rates are 0.513, 0.863 and 9.75 Hz, based on [Juno-60 measurements](https://github.com/pendragon-andyh/Juno60/blob/master/Chorus/README.md). CE uses a triangular modulation signal inspired by the [CE-2 circuit](https://anasounds.com/working-analog-chorus-effect-boss-ce2/). These are original DSP interpretations with filtered, saturating delay lines. Changes crossfade over 18 ms.

Run `clang++ -std=c++17 -O3 ChorusTest.cpp -o chorustest && ./chorustest` to check stereo width, bypass and rapid switching.

## Arpeggiator timing

On LFO / ENV, turn Division clockwise for faster steps. Straight, dotted and triplet values share one scale ordered by duration. Drag the knob to see the base interval in milliseconds at the current tempo. Swing alternates longer and shorter steps around this interval.

At 120 BPM, a quarter note takes 500 ms. Next clockwise comes a dotted eighth at 375 ms, then a quarter-note triplet at 333.3 ms and an eighth at 250 ms.

Synced modulation rates also speed up clockwise. Delay and pre-delay time increase clockwise. Use the Sync key to return to free timing. Ember preserves existing division IDs, so the host's own list may follow the original storage order. Check normalized arp Division automation when opening older sessions because the arp now has 15 choices. New dotted and triplet choices require 1.18.2 or later.

## Beat sync and Chaos

On **LFO / ENV**, set Clock to Host to follow the DAW, or Internal to use Tempo. Host falls back to Tempo when the host supplies no BPM. Tempo sync sets the cycle length. Key reset and phase remain independent of transport position.

Press **1 Sync** or **2 Sync** above the keyboard, or **3 Sync** in the LFO 3 row. The illuminated key switches the rate dial to beat divisions. Turn it off to return to your free rate. The editor remembers the last division used by each switch while open. D means dotted and T means triplet. Bar values assume four quarter notes.

- Select **Chaos** in an LFO row. Detail adds faster layers of smooth noise. Smooth rounds the movement over a fraction of each cycle. Try 2 bars, 35% Detail and 55% Smooth with a small positive Cutoff depth. The noise continues to evolve across beats. On Key restarts the contour.
- Effects has separate switches for chorus, phaser, delay time, tape time, tape wow and reverb pre-delay. Sync overrides the fixed J rates. J I and J II use the same sweep when set to the same division.
- On Space, use Mod Sync for TideEcho II or MoonHall II. Their existing time, hold and pulse selectors also have sync keys. Loading a Space program restores that program's free modulation rate.
- Existing presets retain their source and timing indices. Check normalized automation for LFO type, LFO 3 wave and clock menus after upgrading, as those menus have new choices.

Run `clang++ -std=c++17 -O3 TimingTest.cpp -o timingtest && ./timingtest` for the clock and noise checks.

## Rendering and regression tests

Engine.h updates smoothed parameters every 16 samples and on host block boundaries. Effects.h owns the rack and configures its shared coefficients at those updates. Envelope mappings also refresh when a voice starts or changes note. Oscillator phase, audio modulation, envelope progression and effects tails still run at audio rate.

Build the standalone benchmark with `clang++ -O3 -std=c++17 RenderBench.cpp -o bench`. Run `./bench` to time idle, single voice, 12 voices and 12 voices with effects. The voice tests use Init with zero resonance. Run `./bench render.raw` to include every factory preset with automation and save all 20 one-second renders as stereo 48 kHz float32. Compare builds on the same machine with the same compiler flags using `cmp before.raw after.raw`. Timings measure DSP only.

## Front panel

The upper window shows the program number, category and name alongside stereo output peaks in dBFS. Mint segments turn orange at −3 dBFS. Peak marks hold for 650 ms. The knob at the far right controls output gain. The chassis reuses StillRoom’s metal finish, with a silver master knob and black Model D-style knobs in the shared sections. The navigation and toggle buttons share the rectangular FX and Panic key design. The synth models keep their own control shapes. The meter reads the final stereo samples and has no effect on the audio or saved preset.

## Playing Ember

The twelve panel keys open Sound, Voice, Signal, Analog, Expression, ARP / SEQ, LFO / ENV, Modulation, Matrix, Effects, Space and Presets directly. The 1100 × 830 editor keeps the performance controls above the keyboard on every page.

### LFO mix and voice controls

The two LFO OUT traces show the last half second of modulation from the newest held voice or its release tail. The lights brighten as the values rise. Each trace includes delay, steps and smoothing before destination depths and the crossfade. Free LFOs continue to animate between notes. Global follows LFO Reset on Voice. On Key, Random and ENV 3 fade from the display after the voice finishes. Disabled LFOs stay dark. While the host suspends audio, the editor previews the free clocks using the last available tempo. The live voice takes over again when you play, so its random values and phase may differ from the preview. Very fast modulation may appear slower due to the display refresh rate.

1. Hold a note. Set the filter cutoff near 800 Hz. Choose LFO 2 under Cutoff in the lower strip and turn its depth to +1.5 octaves. Try Triangle at 0.5 Hz.
2. Choose Mix under Cutoff and set LFO 1 to a different rate. Turn LFO Mix to blend the two. The readout gives the LFO 1 and LFO 2 shares. Dragging the blend enables both sources. A single enabled LFO plays at full depth through the direct Mix selection.
3. Pitch, Cutoff, Amp, Width and Pan have independent source selectors. Env 1 follows the amp envelope, Env 2 follows the filter envelope and Env 3 uses its own ADSR on LFO / ENV. LFO 3 is available independently of the LFO 1/2 blend. Width affects pulse waves and becomes Shape for the Digital bank. These depths add to existing modulation and matrix routes. Use LFO / ENV for sync, restart, phase and delay.
4. Click Voice above the keys to switch between poly and mono. Mono Env toggles Legato and Retrigger. Priority cycles through Last, Low and High. Glide Mode switches between Always and Overlap. Try Mono, Legato, Overlap and 120 ms glide. Hold the first key while playing another to slide. The first note after a reset starts at its own pitch.

Drag **Bend** or **Mod** vertically beside the on-screen keyboard. Bend returns to center when released. Mod holds its value until moved or double-clicked to zero. Hold Shift for fine control. Both wheels follow incoming MIDI and control Ember internally. Their positions are temporary.

On **Expression**, the first dial in each source group controls pitch from −12 to +12 semitones. Velocity 64 and MIDI note 60 are neutral. Key Position reaches full depth at ±24 keys. Aftertouch and the mod wheel apply the selected pitch shift at full travel. These amounts add to normal pitch bend. Try +2 st on Mod Wheel → Pitch and hold a note while dragging Mod. The separate Bend Range sets the pitch bend wheel travel.

**Expression** groups the mappings by source. Note Velocity is on the left and Key Position is on the right. Each has seven destinations and independent Attack, Decay, Sustain and Release depths for both the amp and filter. Hover over a knob for a description. Sound sets the base envelope. Expression adjusts how each note changes it.

- For harder notes that stay louder and brighter, try velocity → Amp Env Sustain at +25% and Cutoff at +20%. Positive Release extends the tail after you let go. Leave headroom in the base sustain.
- Amp Sensitivity reduces level on soft strikes. Level Trim is bipolar around velocity 64. Env Depth scales the filter envelope with velocity. Env Speed makes the filter envelope faster on higher keys. J and P controls appear with the corresponding modules.
- Aftertouch uses channel pressure. Base Vib sets continuous vibrato. The wheel and aftertouch can each add more. Env + Wheel sends the sum of the amp envelope and wheel to cutoff. The wheel-only Cutoff control is independent.
- Meters show velocity, pressure and CC 1. Active matrix routes have links beside their source. These add to the dedicated depths.

Use Presets → Open File for the optional Solar Brass - Touch preset in the Presets folder. It starts with Solar Brass and applies the displayed MIDI and analog settings from the reference screenshots.

On **Analog**, adjust voice pairing, VCO spread, pitch wander, phase reset, drift, tolerance and stereo position. Filter circuit controls apply to the D Series.

## ENV 3 and LFO 3

Open **LFO / ENV** and play a note. Four live traces follow LFO 1, LFO 2, LFO 3 and ENV 3 on the newest sounding voice. The envelope trace runs from zero at the bottom to full scale at the top. LFO traces are bipolar.

**ENV 3** is an auxiliary ADSR with its own Attack, Decay, Sustain, Release and Curve. Positive curves settle early and negative curves settle late during decay and release. Mono Legato keeps it running across overlapping notes. Retrigger restarts it. The minimum Release setting, AD, lets a zero-sustain contour finish through the amp tail on early key-up. With sustain above zero the minimum releases immediately.

For a pitch scoop, set Attack to 0 ms, Decay to 100 ms, Sustain to 0% and Curve to Linear. Select **Env 3** under **Pitch** above the keyboard and set depth to **−2 st**. Clear the pitch depth to remove the scoop. You can keep using the same contour for cutoff or pan.

**LFO 3** offers sine, triangle, ramp, square and sample & hold. The 3 Sync button switches Rate between Hz and beat divisions. Free shares a running clock, On key restarts at the selected phase. Fade brings in the modulation gradually. Choose LFO 3 under a strip destination, use its row on Modulation, or select it as a Matrix source.

Older patches can have simultaneous pitch routes. Click the numbered Pitch label to cycle through the original strip (1), former Pitch Mod (2) and former Pitch Env (3). Their depths add. Route 3 preserves the ±24 semitone range. Check source menu automation in hosts that store normalized positions because the menus gained choices.

Run `clang++ -std=c++17 -O3 PitchTest.cpp -o pitchtest && ./pitchtest` to check pitch timing, envelope release, mono triggering and routing.

## Mixer controls

Drag the J mixer noise fader vertically. It moves relative to the starting level, with the first half of travel covering 0–25%. Only the gesture changes. Saved levels and host automation retain the same gain mapping.

Version 1.8 patches and sessions load with zero pitch depth. Ember 1.13 reads formats 1–5 using Classic distortion and neutral additional controls. Formats before 5 default the modulation mix depths to zero. Formats 1–6 load with Pitch Env at zero. Format 7 imports with route 3 set to ENV 3 and AD release. Formats 1–8 load the original chorus. New .ember files use format 9 and need Ember 1.18 or later.

## Distortion

Open Effects and press a mode key to enable distortion and the rack. Switching modes crossfades over 5 ms. Low Cut removes bass from the wet input, Tone rolls off highs after distortion, Mix blends with dry, and Trim adjusts the whole stage. Use Trim to match bypass volume.

- Classic retains the original relationship between Drive and wet level.
- Soft Clip rounds peaks. Hard Clip flattens them. Raise Ceiling Cut to lower the clipping threshold.
- Saturate compresses peaks progressively with Density. Tube uses separate gain curves for each polarity controlled by Asymmetry.
- Fuzz has a Gate for cutting off quieter tails. Fold bends peaks back toward zero repeatedly.
- Bit Crush sets resolution from 2 to 16 bits and holds each sample for 1 to 64 input frames. Try 6 bits and Hold at 1 / 8.

Bias shifts the input on all five nonlinear analog-style modes and Fold. The Shape automation parameter is shared by Ceiling Cut, Density, Asymmetry, Gate and Folds. Bit Crush keeps its own Bits and Hold settings.

Run `clang++ -std=c++17 -O3 DirtTest.cpp -o dirttest && ./dirttest` to compare Classic with the original formula and check all modes at three sample rates.

## Presets

On Presets, search by name or category and choose All banks, Factory or User. Single-click a row to select it, then press Return or Load. Double-click loads immediately. The green dot marks the current sound. The header arrows step through filtered results here and the entire library on other tabs. Loading replaces current edits.

Save the current sound by entering a name, choosing a category and clicking Save preset. Factory sounds stay unchanged. Saving an existing user name in the same category requires a second click on Replace preset. A different name or category creates another copy.

The library uses ~/Music/Ember/Presets across plugin formats and standalone. Show folder opens it for sharing .ember files. Use Import to load a file from elsewhere and Save preset to keep a local copy. Refresh rescans the folder. DAW project state embeds the settings, name and category independently of the file. The preset includes synth, routing and FX parameters. It excludes live MIDI notes and effect tails.

## Play the 1.7 patches

- **Glass Current** pairs a digital saw stack and phase warp through the Tube mixer and a pre-filter high-pass.
- **Copper Fold** combines analog waveforms, the Fold mixer and an envelope-driven Bite high-pass.
- **Phase Bells** feeds FM and additive harmonics through Ring and the feedback return.

## Sound and Signal

Choose Digital in the oscillator menu. Each oscillator has its own tuning, level and Shape. Shape controls detune for Super saw, the split point for Phase warp, partial count for Harmonics, modulation index for FM pair and width for Pulse. LFO 2 shape affects both oscillators. Modulation page Width routes also affect shape.

The mixer menu adds Tube (asymmetric drive), Ring (blend the A and B product with their sum) and Fold (triangle wavefolding). Ring needs both sources audible for a fully wet signal. For host automation Digital bank overrides the original oscillator bank, and Mixer extension overrides the original mixer. This preserves the original choice ranges.

Use Signal to edit the HPF / feedback selector below the Sound mixer. Bypass leaves the new stage out. Pre and Bite process the mixer before the main filter, while Post follows the main filter. The bipolar depth uses the filter envelope. Bite adds saturation and two different resonance colors. Feedback returns a limited copy of the previous oversample to the mixer. It can operate alongside D Overdrive's own feedback. Start low.

## Space

Echo and Reverb have independent engine selectors. New patches use TideEcho II and MoonHall II. The processors and preset data are adapted from the Soundings II source in this repository. They run inside Ember, with echo feeding reverb before master processing. Both offer 32 controls and 16 presets each. Loading an FX preset enables that processor and the rack. Effects provides quick controls. Use Free sync for manual time. Synced pulse gates follow the host beat position when the transport provides it. The delay buffers cap the longest times at approximately 6.2 seconds for echo and 4.2 seconds for reverb pre-delay.

Sessions from before 1.7 restore Classic echo and reverb with the new HPF bypassed. Select the newer engine on Space to opt in. Existing mix, room size and motion controls are shared where applicable. Other detailed parameters keep separate settings. Switching circuits during playback can create a transient. The digital and nonlinear models use 2x processing and extreme settings can still alias.

## Verification

Build against JUCE 8.0.6 using the instructions below. Compile the individual test programs with clang++ -O3 -std=c++17. SignalTest.cpp exercises 2,100 signal paths, high-pass rejection and all 32 effect programs. It writes a stereo 48 kHz float32 audition of the three new patches to stdout. Redirect this to a file. EnvelopeTest.cpp measures segment times and sustain. MidiTest.cpp checks the 28 performance routes. Verify.cpp tests editor bindings, FX recall and state migration.

Open Voice → Voice & Timing → ADSR timing. New patches use Calibrated. Sessions saved before 1.6.1 load in Legacy so you can compare the original behavior or switch to Calibrated without changing the patch.

In Calibrated mode attack reaches peak, decay reaches the sustain level and release reaches zero at the indicated durations. Sustain is a linear envelope value. The preview shows the base curve with minimum widths for short stages and an illustrative hold. D RC Tail can override release. Select Free for independent timing. To isolate ADSR start with Init. Key tracking, tolerance, velocity, MIDI mappings, filter lag and effects can change what you hear.

For the timing tests compile Source/EnvelopeTest.cpp with clang++ -std=c++17 -O3.

## Hardware panels

In 1.9.1 the Sound page uses compact waveform symbols and a row of page keys with an amber indicator. The J OTA and D Cascade envelope amount faders have the same travel as cutoff. The amber centre tick marks zero on bipolar faders. The J envelopes have full-height ADSR and key rate faders.

On Sound, choose oscillators, mixer, filter and both envelopes independently. Load DJP - Honey for an example with three hardware families. The controls follow each selected module. All models share charcoal panels, silver knob caps and amber markings. Knob grips, tick patterns and fader layouts still follow the module. The D Series filter selector beside Drive switches between Ladder and Cascade. The host still identifies the D family as D Ladder for compatibility. The 32 to 2 ft range controls on D oscillators A and B adjust octaves independently of Tune.

The drawings are original interpretations. Existing parameter IDs are unchanged.

## Solar Brass
Choose Solar Brass at the bottom of the preset menu. Play a short chord gently, then hit it hard. Hold a chord and raise the wheel for brightness. Channel pressure adds vibrato.

The patch follows the edited screenshots of HS Strahlemann. Only the first saw is audible in each stack layer. B and C are parked and can be switched on. The feedback mixer adds pink noise. The effects rack starts bypassed. Exact cutoff, noise gain, envelope times, modulation scaling and circuit response are estimates.

## Analog

- Pair allocates two cards per note from a pool of twelve. Pair tune sets the offset on each side of center. Pair pan controls stereo separation. VCO spread scales fixed oscillator offsets across eight repeating calibration patterns. Pitch wander adds slow independent drift. Phase reset at 100% starts each fresh oscillator at zero.
- Select D Series on Sound and Cascade on Analog for the four-stage filter. Slope selects the second or fourth stage. Roughness pushes the stages into saturation. Tolerance also affects oscillator pitch and envelope timing.
- Lag depth sends the squared filter envelope through a smoothing stage to cutoff. For a rounder onset try 25 ms. Env + Wheel on Expression sends the sum of amp envelope and wheel to cutoff. These paths are independent of the regular Env amount dial. Filter env to amp reduces the attack level when negative.

Build the source in a local temporary directory with JUCE 8.0.6. SolarTest.cpp emits the eight-second stereo float32 demonstration at 48 kHz on stdout. Compile with clang++ -std=c++17 -O3. Verify.cpp checks the editor and preset state. Run verify.py from Source after a Release build in Source/build with Unix Makefiles.

An original 12-voice instrument for Apple Silicon, with a mono legato mode. The local build is ad hoc signed. The AU and VST3 appear under Copper Sound. Open Ember.app for standalone use. Choose an audio output and MIDI input in the standalone settings or click the keyboard. In Live, rescan Plug-Ins if needed. In Logic, select AU Instruments → Copper Sound → Ember on a software instrument track.

## Performance controls in 1.4

Drag a knob or fader for a live value popup. It stays visible for about 0.65 seconds after release. Amp and filter ADSR readouts use one decimal place in milliseconds, seconds or percent. The engine retains full precision.

Open Expression to assign note velocity and key position independently to level, cutoff, resonance, drive, pulse width, pan and every stage of both envelopes. The left side follows playing strength, centered on velocity 64. The right side follows pitch, centered on MIDI note 60 and reaching full depth two octaves above or below. A clockwise setting increases the destination on harder or higher notes and reduces it on softer or lower notes. Positive time mappings lengthen that envelope stage. Double-click to clear one mapping.

Try Copper Keys with velocity to cutoff at +25% and key position to amp release at −20%. Play gently, then firmly, then compare low and high notes. Existing velocity, tracking and matrix settings still apply. The 28 new depths start at zero in every factory patch and imported older sessions.

## Quick start

Click **INIT** to start with one saw, an open filter, no active modulation and a bypassed effects rack. Press **Undo** to return to your previous sound, including unsaved edits. Click a dark OFF switch to enable its section. Amber means on. Dimmed controls retain their settings. Drag dials vertically and double-click for the Init setting.

### Original analog modules

The three dropdowns across the top of Sound change the signal path. The two dropdowns beside the envelope displays and the LFO type keys on LFO / ENV select the other four modules. Common controls like cutoff and mix levels follow you between models. Model-specific controls are remembered when hidden. Switching models during a sustained note can create a transient.

| Slot | Choices and controls |
| --- | --- |
| Oscillators | D Triple VCO gives three tuneable sources with C-to-A FM on Voice. J Single DCO shares a timer between saw, pulse and divided sub. Choose PWM source and depth. P Dual VCO adds B-to-A sync, pitch and width modulation and B-to-filter FM. Custom keeps the individually assignable original cores. |
| Mixer | D Overdrive feeds the filter output back into the saturating sum. J High-pass offers bass boost, flat and three cuts ahead of the filter. P Channel VCA saturates the individual oscillator channels with a color control. Linear is the clean alternative. See Sound and Signal for the additional mixers. |
| Filter | D Series offers 12 and 24 dB taps. J OTA uses faders, selectable responses and envelope polarity. P 3320 adds a bipolar velocity-to-cutoff control. Three additional 12 dB modes are also available. |
| Amp and filter envelopes | Choose each separately. D RC offers a free release, one linked to decay, or a short tail. J Digital uses faders and pitch-dependent rates. P Curve changes the response and adds velocity sensitivity. The preview sketches the base contour. |
| LFO 1 and LFO 2 | Analog adds adjustable rate wander. Stepped quantizes the modulation level. Lag smooths transitions. Choose independent shapes, clocks, fades, reset behavior and start phase. The Global reset option uses the Voice setting. |

Use **Voice** for pulse width, pitch range, sub and noise options, mixer balance, drift and tracking. A fixed tracking choice overrides the Key track dial. A muted source stays muted across changes. The J bank uses A for saw and B for pulse. B and C pitch routes only affect independent oscillators.

On **LFO / ENV**, turn ARP on in the header and hold a chord. Host uses project tempo with internal fallback. The pattern starts with the first held note and does not chase transport position. Hold latches a chord until the next chord or Panic. The header FX switch bypasses the whole rack, preserving per-effect switches. Enabling an individual effect also wakes the rack.

**Modulation** has six rows for the three envelopes and three LFOs. Each column controls one destination. Dragging a depth enables the corresponding direct routing and LFO. Try LFO 2 to Width on a pulse. **Matrix** offers six source, destination and amount groups. Env mix uses the Matrix blend knob. LFO mix uses the performance strip blend and keeps the original matrix scaling for muted LFOs. Enable the LFO itself for matrix modulation.

The independent slots draw on the [Diva guide's module workflow](https://u-he.com/downloads/manuals/plugins/diva/Diva-user-guide.pdf#page=31), the cutoff hierarchy in the [Sequential Take 5 guide](https://sequential.com/wp-content/uploads/2022/06/Take-5-Users-Guide-1.1.pdf#page=30) and the faders in the [Roland JUNO-X guide](https://static.roland.com/assets/media/pdf/JUNO-X_Startup_eng01_W.pdf#page=9). Ember uses its own DSP and interface.

## What the circuit models represent

The design combines hardware-inspired behaviors with extensions such as interchangeable waveforms, a third oscillator in poly mode and separate direct modulation paths. The coefficients for drive, current limits, component spread, waveform curvature, resonance compensation and envelope response are engineering choices. No physical unit was measured and no individual model was fitted to isolated hardware recordings. The J voice combines a 106-style clock with a 6-inspired resonance path. The P voice takes Rev 3 as its reference. These are approximate nonlinear models, with shared supporting DSP, 2× voice processing, band-limited step corrections and a half-band decimator. Extreme sync, high pitch and audio-rate modulation can still alias.

- The [Model D manual](https://cdn.inmusicbrands.com/Moog/Model%20D/Minimoog_Model_D_Manual.pdf#page=16) and [service manual](https://www.benmook.com/tech/documents/Schematics%202/Schematics%201/minimoog2.pdf#page=4) informed independent ramp oscillators, pulse variants and the hybrid waveform. The nonlinear ladder uses differences of saturated node signals, drawing on [Huovilainen](https://www.dafx.de/paper-archive/2004/P_061.PDF) and [Levien](https://www.levien.com/ladder.pdf). Ember uses an approximate iterative trapezoidal solve.
- [Roland service notes](https://www.synfo.nl/servicemanuals/Roland/ROLAND_JUNO-106_SERVICE_NOTES_1st.pdf#page=9) and [Electric Druid’s DCO analysis](https://electricdruid.net/roland-juno-dcos/) describe the counter, reset ramp, comparator pulse and sub divider. The timer range selection is simplified. [IR3109 circuit analysis](https://electricdruid.net/roland-filter-designs-with-the-ir3109-or-as3109/) explains the compensating input and limiting feedback OTA.
- The [Prophet-5 Rev 3 service manual](https://seriescircuits.com/wp-content/uploads/2023/12/Sequential-Circuits-Prophet-5-Rev-3-Service-Manual.pdf#page=21) describes B-to-A sync and modulation. [CEM3340 circuit notes](https://electricdruid.net/cem3340-vco-voltage-controlled-oscillator-designs/) and the [CEM3320 datasheet](https://www.synfo.nl/datasheets/CEM3320.pdf) informed waveform shaping and a weak asymmetric gain-cell term. Ember does not reproduce the original chip's distortion specifications.

## Source

Build with CMake, Apple Clang and JUCE 8.0.6. Use a local build directory outside cloud-synced folders to avoid signature metadata problems.

```sh
cmake -S . -B /private/tmp/ember-build -DJUCE_DIR=/path/to/JUCE -DCMAKE_BUILD_TYPE=Release
cmake --build /private/tmp/ember-build -j6
```
