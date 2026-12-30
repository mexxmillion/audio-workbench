# Audio Workbench

Personal archive of macOS plugins, Max for Live devices and Ableton controller scripts.

**[Download the Mac builds](https://github.com/mexxmillion/audio-workbench/releases)** · [Max for Live](ableton/max-for-live) · [Remote scripts](ableton/remote-scripts)

| Project | Contents |
|---|---|
| [Soundings](plugins/soundings) | TideEcho and MoonHall, original versions for older Sets |
| [Soundings II](plugins/soundings-ii) | TideEcho II and MoonHall II with modelling, damping and rhythmic gates |
| [StillRoom](plugins/stillroom) | Static stereo room simulator with freeze and three-band decay |
| [Coast Flow](plugins/coast-flow) | Continuous wind-down, rhythmic gates and eight Max for Live mappings · [Mac release](https://github.com/mexxmillion/audio-workbench/releases/tag/coast-flow-v1.0.0) |
| [Pulsefold](plugins/pulsefold) | Sequenced multi-effect |
| [Contour Lab](plugins/contour-lab) | Tempo-synced modulation |
| [Ember](plugins/ember) | Synthesizer and standalone Mac app |
| [Aurora Chords](plugins/aurora-chords) | MIDI chord performance |
| [Prism Chords](plugins/prism-chords) | Chord editor and MIDI tools |
| [Prism Voices](ableton/midi-tools/PrismVoices) | Inline Clip View MIDI Generator for extended chords and voicing |
| [Volt Arp](ableton/max-for-live/VoltArp) | MIDI arpeggiator with step repeats, octave jumps and legato slides |
| [Prism Steps](ableton/max-for-live/PrismSteps) | Original and version 4 Max MIDI sequencers |
| [Launchkey Mini MK4](ableton/remote-scripts) | Aligned, OLED, Quantize and Shortcuts variants |

![StillRoom tone controls](docs/StillRoom.png)

## Restore on a Mac

1. Download the [Mac archive](https://github.com/mexxmillion/audio-workbench/releases/tag/archive-2026-12-28) and compare its SHA-256 with the release checksum. Copy the contents of VST3 and Components into their matching folders under `~/Library/Audio/Plug-Ins/`. Keep existing versions backed up. The Standalone folder contains Ember.
2. For Prism Steps, keep each .amxd beside its JavaScript file in Live’s User Library under Presets/MIDI Effects/Max MIDI Effect.
3. For the five inline audio devices, install their VST3s first. From the repo root run `./make-live.sh` with Python 3 and Live 12 Suite installed. This writes account-specific .amxd files alongside the panels in ableton/max-for-live. Copy the Soundings, SoundingsII and StillRoomLive folders into Presets/Audio Effects/Max Audio Effect in the User Library.
4. Copy the desired Launchkey script folder to the User Library’s Remote Scripts folder. Restart Live and select the corresponding control surface.

The release is a snapshot of locally installed builds. Individual project guides describe their original packages. Local signatures and architecture may limit use on a different Mac. No Live Sets or third-party plugins are included.

## Develop

Each plugin directory is an independent CMake project. For Soundings, StillRoom and Ember use JUCE 8.0.6 via JUCE_DIR. Pulsefold and Coast Flow use JUCE_PATH. The chord projects and Contour Lab can fetch JUCE through CMake.

```sh
cmake -S plugins/stillroom -B build/stillroom -DJUCE_DIR=/path/to/JUCE -DCMAKE_BUILD_TYPE=Release
cmake --build build/stillroom -j 6
./check.sh
```

The checks use Node and Python 3 for simulated panel controls, sequencer tests and Python syntax. They do not run an audio host. See the [original guide](docs/Guide.md), [II guide](docs/Soundings-II.md) and [StillRoom guide](docs/StillRoom.md) for sound design notes.

## Keep the archive current

This is a snapshot. Editing an installed plugin or a separate project folder will not update GitHub. Work in this clone or copy revised source here, run the checks, review the changes with git status and git diff, then commit and push. Keep compiled bundles in versioned releases.
