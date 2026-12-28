# Soundings • Apple Silicon • 1.0

In Live 12 Suite, press Cmd-F and search for TideEcho or MoonHall. Choose the .amxd result for inline controls. Both devices live in User Library → Presets → Audio Effects → Max Audio Effect → Soundings. Keep each JS file beside its matching device. The patch loads its matching VST3 from this Mac’s user plug-in folder. Loading the AU or VST3 directly gives a resizable editor and individually automatable controls. The compact device stores a single group of settings and has no individual automation lanes.

## First listening session

- For vocals, try TideEcho’s Vocal Slap into MoonHall’s Vocal Plate. Raise Duck to keep the words clear while tails fill gaps.
- For dub, start with Dub Spring. Raise Feedback gradually. Drive rounds the repeats and Motion bends pitch. Offset pushes the entire repeat interval earlier or later.
- For pads, try Glass Bounce into Slow Orbit. Pull down the high cut for a darker wash. Width above 100% emphasizes stereo differences.
- On a return, turn Mix to 100% and engage Mix Lock before browsing. Keep the two effects on separate returns for independent sends.

## Device View

Click arrows to step through ten presets per device. Click a mode, colour or clock field to cycle. Drag vertically on a knob, hold Shift for fine changes, or double-click to restore that preset’s knob value. Dragging Time switches to free milliseconds. D means dotted and T means triplet. Sync follows the tempo supplied by the host, with 120 BPM as fallback. In the full editor the dimmed time is the stored free-time setting. Changing delay time or room size during audio can bend pitch.

TideEcho offers stereo, alternating ping pong, dual-time and multi-tap cascade routing. Tape and Bucket soften and filter repeats. Digital with zero drive and motion gives the cleanest repeats. MoonHall uses a modulated eight-line feedback network. Chamber and Plate shorten the internal paths, Cathedral extends them. Velvet is warmest, PCM is brighter and Clear has the most bandwidth.

## Backup and build

The archive contains locally signed arm64 builds for this Mac. Restore .component bundles to ~/Library/Audio/Plug-Ins/Components and .vst3 bundles to ~/Library/Audio/Plug-Ins/VST3. Keep the Soundings folder intact. For another account regenerate the Max devices with live.py to set the paths.

From Source with JUCE 8.0.6 and CMake, run
```
python3 bank.py
cmake -B build -DJUCE_DIR=/absolute/path/to/JUCE -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 6
python3 test.py
python3 live.py
node controls.js
```
Apple validation logs and impulse tests are under Tests. Each impulse row records sample rate, zero-based preset, wet energy after the initial sample and first detected wet sample. The controller tests simulate Max callbacks. The full Live hosting path still needs an in-session check.
