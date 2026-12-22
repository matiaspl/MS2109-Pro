# MS2109 FD02 timing control

At 1080p30 the measured interval immediately following the CC40 write best matches the new horizontal total. The model uses 1125 lines, divider 6 and a nominal 480 MHz clock. Each extra horizontal count adds 675 ticks at 48 MHz. These open-loop measurements do not establish HDMI genlock.

**RAM diagnostics only. Do not flash.** The streaming and horizontal-total checks cannot independently validate the input mode. The diagnostics use scratch RAM and leave only two code bytes free.

Run `sh verify.sh` here with Python 3, make and SDCC 4.6.0. The offline checks replay both captures, rebuild the overlays in a temporary directory, match the staged hashes and run instruction tests using the repository ROM and the saved EP0 configuration fixture. They make no device accesses. The live Mac capture setup is excluded.

The latency table columns give lag in frames, interval count, mean ticks for 0x42 and 0x43, mean absolute error in ticks and the number classified on the wrong side of the midpoint. The settled window rows give starting IRQ, register counts, PTS fps, USB fps and unreadable counter count. Treat whole-run clock estimates in the JSON as descriptive only because both experiments change the output period.

## Live FD02 timing steps at 1080p30

The [RAM diagnostic](stepctl/irq_entry.c) alternated FD02 every 128 output IRQs during one 30-second MJPEG capture with 48 kHz stereo. It skipped E160 reads and added FD00=1 after each change starting at IRQ 512. The initial 0x42 baseline measured 30.004695 fps. Mean [settled PTS rates](stepctl-live3/windows.txt) exclude that baseline and the incomplete final window. Each fit used 112 frames.

| FD02 | Horizontal total | FD02 alone (fps) | With FD00=1 (fps) |
| --- | ---: | ---: | ---: |
| 0x42 | 2370 | 30.004692 | 30.004668 |
| 0x43 | 2371 | 29.991998 | 29.992058 |

USB packet timing independently showed the same direction and magnitude. The first four-frame IRQ interval after each of six measurable changes already matched the new period within 70 ticks per frame at 48 MHz. The extra apply write was unnecessary under these conditions. This test did not clear FD00 or establish the exact latch edge.

[Capture analysis](stepctl-live3/result.json) showed 898 callbacks for 898 EOF groups, zero USB video or audio errors and one invalid startup counter. All 895 measured counter advances were two source ticks. All 14 audio pulse intervals were 96,000 stereo sample frames. The mixed-rate average cannot establish long-term drift. [Restoration](stepctl-live3/status.json) verified the factory image and EP0 after reset.


## Per-frame FD02 latency at 1080p30

The [1,994-byte RAM diagnostic](altctl/irq_entry.c) wrote FD02 on each streaming CC40 IRQ with timing guards, without FD00 or E160 access. In each 256-frame cycle the first half alternated 0x42/0x43 and the second inverted the alternation every eight frames to distinguish even delays. All 256 retained readbacks matched. The device timer was sampled after each write at 256-tick resolution.

[Latency fits](altctl-live1/latency.txt) compare write n to the interval from IRQ n+lag to IRQ n+lag+1. For the marked segment mean absolute errors were 100, 587 and 243 ticks at lag 0, 1 and 2. Across all 255 intervals lag 0 correctly classified 241 by nearest nominal duration. Strict alternation averaged 1,599,748 and 1,600,426.67 ticks, a 14.14 µs difference at 48 MHz. Use zero extra frame delay in the model. The exact latch scanline and the cause of the 14 atypical intervals remain unresolved.

[30-second capture](altctl-live1/result.json) had 898 callbacks and EOFs, one invalid startup counter, 895 normal counter advances and zero USB audio/video errors. At 48 kHz pulses 7 to 8 were 96,048 stereo sample frames apart, the other 13 gaps were 96,000. The 1 ms offset persisted. Its origin is unknown. This was an open-loop test. [Factory restoration](altctl-live1/status.json) passed after reset.
