# UsbFrameTest

Tests that an OWL's USB audio drops or repeats no frames, at a CPU load you set.

The patch outputs a signal in which a lost or repeated frame is obvious:
- **Left:** a ramp that rises by exactly 8/32768 a sample.
- **Right:** a 1 kHz sine with a marker at the start of each block.

After computing each block it waits until knob A's fraction of the block's time has passed, from 0 to 98%. The
firmware's CPU figure counts the wait as used, so the reported load is the knob's.

`usbframes.py` records the device's USB audio and reports the frames lost and repeated, with their times:

```sh
make PATCHSOURCE=../MyPatches/UsbFrameTest PATCHNAME=UsbFrameTest PLATFORM=OWL3 load   # in OwlProgram
python usbframes.py RECORD 10 --device GENIUS --out rec.wav
python usbframes.py ANALYSE rec.wav
```

Set the load with knob A, or by MIDI CC 20 after CC 26 = 127 (MIDI remote control). Sweep it, e.g. 20, 50, 80, 95
and 98%, to find the load at which USB audio starts to glitch. A clean recording reports 0 glitches and block markers
evenly spaced at the block size.

The left channel's ramp is a 23 Hz sawtooth at -12 dB, and the right channel a 1 kHz tone: keep the outputs quiet.
