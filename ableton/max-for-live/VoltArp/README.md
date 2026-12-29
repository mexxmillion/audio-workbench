# Volt Arp • 1.2

## Acid quick start

On a fresh MIDI track put Volt Arp first and Soundings VoltCore second. Start Live, click the gold name, choose Acid Flux in the bottom row and click PLAY C1. Stop with PANIC. If an older instance still shows three rows, add a fresh instance. Saved patterns keep their own notes, so select Acid Teeth again to hear the revision.

Click Accent at bottom right, then click the value under a step to switch between 88 and 122. Gold means accented. Slide connects the marked step to the next played pitch on the adjacent step. Choose different pitches for a glide. Try switching the first slide off and on in Acid Flux. A rest breaks that connection. Use Gate for short notes and Repeat for doubles. The ACID interval palette by itself changes only two pitch rows.

In the seven bottom-row presets and Acid Teeth, first attacks keep the programmed accent class when you play softly. Repeats lose ten velocity units per hit. Changed pitches overlap by up to 10 ms. The synth sets the glide speed independently. Use VoltCore’s Cutoff and Envelope to adjust brightness, Resonance for squelch and Glide for pitch travel.


## Quick play

Put Volt Arp before a synth. Start Live at 125 BPM. Click PLAY G1 on the left. Click the gold preset name, then pick any tile. The arrows also change patterns during playback. Press STOP in the device to end the audition. A real MIDI note takes over immediately. Stop and restart the preview if you want the demo root back.

The top seven tiles are Naxos, Archon, Medusa, Colossus, Apollo, Pyre and Cerberus. The first two tiles below them are Akkad and Basalt. The remaining tiles are the original bank. Existing saved patterns keep their preset numbers. Reload the device if the old controls are still visible.

The nine transcriptions use the visible piano-roll grids and repeat the bar twice for the MIDI exports. The seven bass roots use a playable bass octave in Live. Velocities and gates are estimates. The stabs use G#1 and D#1 inferred from the keyboard markings, with even velocity. Use a short pluck or chord-stab instrument for these single-note triggers. All nine patterns transpose to your incoming note. Octave mode adds +10 and +15 for the passing notes. The new Gate range supports 100, 200, 300 and 400 percent for one to four sixteenth steps at the default rate. A new attack ends the preceding note.

For the MIDI clips, drag one onto a synth track without Volt Arp. Clip playback follows the Set tempo.

## Keyboard mode

Put Volt Arp before an instrument on a MIDI track in Live 12 Suite. Start Live’s transport, then hold C1 or draw a long C1 in a looping clip. For the first test choose Acid Teeth at 125 BPM. Use a mono synth with legato glide around 60 ms, a resonant low-pass filter and velocity routed to filter envelope amount. The device generates MIDI on channel 1 and passes controller data through. It makes no sound by itself.

For manual installation, keep Volt Arp.amxd and volt_arp.js together under User Library → Presets → MIDI Effects → Max MIDI Effect → Volt Arp.

## Play

- Bass always uses the lowest held note. Up, Down, Bounce and Scatter select among held notes. Try Split Rail with C1, E♭1 and G1. Only a played step advances the chord. Repeats stay on that pitch. Same reuses the last chord tone before applying the step interval.
- Latch holds the last group after release. Release all keys before playing a replacement chord. Panic clears held notes and scheduled events. Stop clears the latch memory. Restart playback and play again.
- The playhead follows Live’s song position. Click arrows to change presets. Click the rate to switch between eighths, sixteenths and thirty-seconds. Drag Loop or click a step number for a 1–32 step loop. Swing delays alternate steps by up to 40% of a step. Oct shifts the whole pattern ±2 octaves.
- For a kick-friendly start try Kick Pocket. For a moving bassline try Tunnel 15 against a four-beat kick. Its 15-step length changes where the bass lands each bar.

## Edit

Click or paint the grid. Click a lit cell to erase it. The pitch labels are semitones relative to the current chord tone. The bottom-left selector changes the two extra intervals. Fifth gives +7 and +19, Minor +3 and +15, Dark +5 and +10, Acid +1 and +13, Major +4 and +16. These are interval pairs, not scale quantizers.

Select a lane at the bottom and change a value just above it. Click to toggle or increment, Shift-click to decrement, or drag vertically. Gold notes have high programmed velocity. Coral tails mark slides. White dots indicate Same.

| Lane | What it does |
|---|---|
| Velocity | 1–127, scaled by how hard you play |
| Repeat | 1–4 attacks within the step, with softer echoes |
| Slide | Extends the last hit into an adjacent step. A new pitch starts before the previous note ends. Repeated pitches retrigger. Enable legato glide on the instrument. |
| Gate | 8–400% for a single hit, up to 100% for repeated hits, with a small retrigger gap |
| Same | Reuses the previous chord tone without advancing the arpeggio |
| Chance | Probability for the whole step |
| Late | Delays an individual step by up to 35% of the grid interval |

Copy page duplicates the visible half into the other half and sets a 32-step loop. Rot moves the active loop by one step. Vary changes existing hits away from four-step boundaries. Undo swaps the most recent edit and its prior state. Save the device preset in Live to keep a variation.

## Extras

The original v1.0 audition plays Kick Pocket, Acid Teeth, Split Rail and Chrome Run for two bars each, starting at 0, 3.84, 7.68 and 11.52 seconds. The v1.1 photo pack has the nine new patterns. The original pack has 11 patterns. Drop those clips directly on an instrument track without Volt Arp to avoid processing them twice.

Run python3 build.py on macOS with Live 12 Suite installed to regenerate the patch. Run node test.js to simulate the MIDI and panel callbacks. Pass an existing directory as the first argument to export clips and event data. The tests do not exercise the Max runtime or measure real-time scheduler jitter.
