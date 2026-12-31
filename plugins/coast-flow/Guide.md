# Coast Flow • Phase Loom

## Play a held pad

Put Coast Flow after the synth. Start playback and hold a chord through four bars. The initial settings are Wind down, Cycle, Sync, 1/64, Length 1 bar and Every 2 bars. Each odd bar pulses and each even bar sustains in 4/4. The gate needs incoming audio throughout.

The listening example uses a loop of the sustained part of a Serum test note. Each four-second section uses Input triggering. Listen for Coast to Hold at 0s, Amber Rhythm at 4s and Velvet Pulse at 8s.

## Clock and envelope

- **Wind down** starts at the chosen rate and decelerates continuously. A higher Slowdown value brakes earlier. Every sets the interval for Cycle. When Every is shorter than Length, the next cycle interrupts the first.
- **LFO** repeats at a steady rate. Sync uses note divisions with straight, triplet or dotted timing. Free uses Hz. Auto snaps within 3.5% of the chosen rhythmic family. At 120 BPM, try 7.9 Hz for a 1/16 pulse. Cycle follows transport. Free and Auto run continuously from their start position.
- **Fraction** divides each step into 1, 2, 3, 4, 6 or 8 pulses. Click a number in each column. Set Step to 1/4 and Steps to 8 for two bars of 4/4. Try 8, 6, 4, 3, 2, 2, 1, 1. This gives a stepped slowdown.
- **MIDI hit** plays one envelope per note-on. Start with Length 1/8, Velocity 75%, Width 100% and Shape 0. Higher Key track shortens the hit above middle C and lengthens it below. The next trigger restarts the single shared envelope.

Drag the purple dot horizontally for Skew and vertically for Curve. Shape morphs from triangle through sine to a rounded square. Width can be a proportion or a fixed number of milliseconds. Phase rotates the waveform. Smooth softens the edges. The displayed envelope is the shape before smoothing. In Max, drag the pink dot for Skew and Curve. Click the rate below the dial to pick a division or drag the dial vertically. Drag numbers to change values, hold Shift for fine adjustments and Option-click to reset. Click % or ms beside Width to switch units. In the VST3 double-click a numeric control to reset it.

## Inline controls in Max for Live

Click Wind, LFO, Fraction or MIDI hit to switch clocks. Brake controls the slowdown in Wind. Drag across the Fraction grid to paint a pattern. The mint preview shows the pattern before smoothing. The orange graph shows one pulse. In milliseconds mode it shows the initial width relative to the pulse period.

Click a colored circle to enable or bypass that module. A filled circle means active. Switching a module back on recalls the prior range. Click the filter menu to choose a filter type. Turning off Volume lets the original level through while the other effects follow the envelope.

Map 8 replaces only the four effects columns. The dial and envelope remain editable. Click FX to return. If Live has the older device loaded, save your work and load a fresh instance from the User Library.

## MIDI controller setup in Live

Enable Remote for your controller input in Live’s MIDI settings. Press Cmd+M, click a blue field in the right-hand strip, move a hardware knob or press a pad, then press Cmd+M again. Try a knob on Brake and a pad on Fire with Manual selected. Use Coast Link for note velocity and pitch triggering.

The right strip mirrors the panel. Timing selects Sync, Free or Auto for Wind and LFO. Rate sets the Sync division. Hz sets Free speed and the Auto target. Feel selects straight, triplet or dotted divisions. Width controls percentage mode. Use the Map button beside Fire to arm the next empty slot, then click a parameter on another device. Press Map again while waiting to cancel.

For a filter sweep, choose LP 12, set Low Hz to 300, High Hz to 6400 and Res to 20. Turn Volume off to hear the sweep alone. Try LP 24 for a steeper cutoff. Max also includes HP 12, Band, Comb, HP 24 and BP 24. The endpoints follow the envelope and can be reversed.

## Check tempo sync

Use LFO, Cycle, Sync, Straight and 1/1. At 125 BPM in 4/4 the display should read 0.52 Hz and 1.920 s per cycle. The 1/4 setting gives 2.08 Hz and 0.480 s. Width controls how long the pulse stays open within that period. Input and Sidechain retrigger the LFO whenever the detector rearms and crosses the threshold. Choose Cycle for a steady grid even when the signal contains short notes.

Load a fresh device after updating. Older instances may keep their embedded patch and previous engine. Keep old support files for older Sets.

## Dotted timing in Max

Choose Sync in Wind or LFO and click the number under the rate dial. The three columns are straight, triplet (T) and dotted (D). Choosing 1/8D sets Rate to 1/8 and Feel to Dotted together. You can also use those two MIDI controls independently. At 120 BPM this gives one pulse every 375 ms. Wind starts at that rate and slows continuously. LFO repeats it unchanged.

Length, Every and Fraction Step each offer 1/64D through 1/1D. These are independent durations. For example, set Wind to 1/32D, Length to 1/4D and Every to 1/2D. The gate slows for 1.5 beats and holds for 1.5 beats. Dotted durations stay fixed in quarter notes when the time signature changes.

## Trigger options

Cycle follows transport. Input listens to your instrument's level and rearms when it falls 6 dB below Threshold. Play runs at transport start. Manual waits for Fire. For independent restarts of the LFO or Fraction, choose Manual or MIDI instead of Cycle.

**Max for Live** — Search the User Library for Coast Flow.amxd. Add Coast Link.amxd before a synth or on a separate MIDI track and select MIDI as the trigger, or use MIDI hit. Add Coast Key.amxd to a kick or ghost track for Sidechain. Each helper passes its source through and broadcasts to all listening Coast Flow Max instances. Use one sender of each type. The Max helpers use a shared bus.

**VST3** — On an empty MIDI track set MIDI To to the track holding Coast Flow, then select Coast Flow in the second menu. Select MIDI in the plug-in. For sidechain, enable Sidechain in Live’s device panel and choose the source under Audio From. Set Trigger to Sidechain. The VST3 has host automation for its own parameters. Fire automation responds to a rising edge.

## Effects and mapping

Each module has a Min at the bottom of the envelope and Max at the top. Drag Min above Max to invert it. The Curve control bends the response. Try Drive Max 35%, LP 12 at 300–6400 Hz, Volume Min −21 dB, Reverb Min 25% and Max 3%. Reverb controls the send so tails can ring past the pulse. Filter defaults to Off, and equal zero endpoints disable Drive or Reverb.

**Map in Max for Live** — Put Auto Filter after Coast Flow. Open Map 8, click + Map, then click Auto Filter Frequency. If it was already selected, click another parameter before arming Map and try again. Set Min to 22% and Max to 100%. Click the target name to release it. Each of eight slots can have its own range. Set Mix to 0% to use just the mapping signal.

## Backup and setup

Built for Apple silicon. The original Coast and Coast Arp are separate devices. The VST3 goes under ~/Library/Audio/Plug-Ins/VST3 and the six .vstpreset files under ~/Library/Audio/Presets/Phase Loom/Coast Flow. Preset loading depends on the host. Keep Coast Flow.amxd, coast_flow4.js and plcoastflow4~.mxo together in the same Max Audio Effect folder. Put Coast Key there too. Coast Link belongs in Max MIDI Effect. Rescan plug-ins or reopen Live after saving your Set if the new devices have not appeared.
