# Volt Arp • 1.0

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
| Gate | 8–100% of each subdivision, with a small retrigger gap |
| Same | Reuses the previous chord tone without advancing the arpeggio |
| Chance | Probability for the whole step |
| Late | Delays an individual step by up to 35% of the grid interval |

Copy page duplicates the visible half into the other half and sets a 32-step loop. Rot moves the active loop by one step. Vary changes existing hits away from four-step boundaries. Undo swaps the most recent edit and its prior state. Save the device preset in Live to keep a variation.

## Extras

The audition plays Kick Pocket, Acid Teeth, Split Rail and Chrome Run for two bars each, starting at 0, 3.84, 7.68 and 11.52 seconds. The separate MIDI pack contains two-bar examples of all 11 presets. Drop those clips directly on an instrument track without Volt Arp to avoid processing them twice.

Run python3 build.py on macOS with Live 12 Suite installed to regenerate the patch. Run node test.js to simulate the MIDI and panel callbacks. Pass an existing directory as the first argument to export clips and event data. The tests do not exercise the Max runtime or measure real-time scheduler jitter.
