# Contour Lab

Contour Lab is a tempo-synced modulation effect for Apple silicon Macs running macOS 12 or later. It comes as a VST3 audio effect and an AU MIDI-controlled effect.

![Contour Lab showing the Filter lane and active effects](docs/contour-lab.png)

## Start shaping

1. Load **Contour Lab** and play audio. Open **Factory presets** for 22 presets across Essentials, Trance, and Lo-Fi. Try **Supersaw Gate** for pads, **Acid Climb** on a synth loop, or **Dusty Sampler** on drums.
2. Every **Active** lane runs at the same time. Tabs select a lane to edit. Use **Lane enabled** to bypass or restore that lane at its existing **Depth**. Lanes with zero depth show **Off**.
3. Pick a **Shape** template, then click the grid to add points. Drag a point vertically to change its value or horizontally to move it to another grid slot. Right-click an interior point to remove it. Endpoints stay at the start and end of the cycle. **Length** and **Interpolation** are set per lane.
4. Use **Mix** for the global audio blend. **Save** and **Open** write and read custom `.contour` presets. DAW sessions store the curves, settings and lane switches. Presets from v0.1 still open with their saved curves.

## Filter and repeat

The **Filter** lane offers **LP12**, **LP18**, **HP12**, **HP18**, and **Band-Pass**. The numbers are slopes in dB per octave. Set **Freq at 0%** to the frequency at the bottom of the graph and **Freq at 100%** to the frequency at the top. Use the same value for a fixed cutoff or center frequency. Reverse the values to invert the sweep. **Resonance** adjusts emphasis around that frequency.

The **Repeat** lane records the first quarter of each cycle, up to two seconds, and replays it during the remaining three quarters. The curve and **Depth** set how much captured audio you hear. Try **Drop Stutter** and **Triplet Roll** for trance, or **Tape Skip** for a softer lo-fi repeat. **Volume** can make rhythmic gates alongside repeats. **Pan** balances stereo audio, **Drive** adds saturation, and **MIDI CC** shapes outgoing controller values.

## MIDI routing

| Control | Behavior |
| --- | --- |
| **Transport** | Follows song position while the host plays and provides a running preview while stopped. |
| **Note Retrigger** | Restarts the curves at each matching note-on and loops after release. |
| **Note Gate** | Restarts the curves at note-on and applies modulation while any matching note is held. Try **Keyed Chops**. |
| **CC Depth** | Uses a matching CC to scale every lane's depth. CC value 0 gives zero modulation and 127 gives the set depth. |
| **IN CH** and **IN CC** | Filter incoming notes and CC by channel 1–16 or Omni. **IN CC** sets the controller number in CC Depth mode. |
| **MIDI CC**, **OUT CH**, **OUT CC** | A nonzero MIDI CC lane depth sends controller values on the chosen channel and controller. Try **CC Sweep**. Mix applies to audio only. |

The host must expose MIDI routing to and from effect plug-ins. Ableton Live collapses internally routed MIDI to channel 1 and does not expose direct AU MIDI output. Use VST3 for outgoing CC in a host that exposes the effect's MIDI event output. [Ableton MIDI routing guide](https://help.ableton.com/hc/en-us/articles/209070189-Accessing-the-MIDI-output-of-a-VST-plug-in)

In Logic Pro, add a software instrument track and look in the instrument slot under **AU MIDI-controlled Effects → Contour Lab Audio → Contour Lab**. In Logic's plug-in header, choose the audio track or bus in **Side Chain**. Set Contour Lab's **Audio Source** to **Sidechain**, then send or record notes and CC on the software instrument track. [Logic setup for AU MIDI-controlled effects](https://support.soundtoys.com/article/90-midi-control)

## Install

Build the plug-in bundles as described below. Put `Contour Lab.vst3` in `~/Library/Audio/Plug-Ins/VST3` and `Contour Lab.component` in `~/Library/Audio/Plug-Ins/Components`. Reopen or rescan in the DAW and search for **Contour Lab**.

## Build and validate

The CMake configuration fetches a pinned [JUCE](https://github.com/juce-framework/JUCE) release. Build with Xcode command-line tools and CMake 3.24 or later.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --output-on-failure
```

Find the bundles in `build/ContourLab_artefacts/Release/AU` and `build/ContourLab_artefacts/Release/VST3`. GitHub Actions builds both formats and runs the processor checks on Apple silicon.

Install the AU and run `auval -v aumf Cntr CtLb` to validate it. [Pluginval](https://github.com/Tracktion/pluginval) can validate the VST3.
