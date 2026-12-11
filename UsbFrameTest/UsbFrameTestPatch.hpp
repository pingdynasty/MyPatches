#ifndef __UsbFrameTestPatch_hpp__
#define __UsbFrameTestPatch_hpp__

#include "Patch.h"

/**
 * UsbFrameTest: a signal in which a lost or repeated frame is obvious, at a CPU load set by a knob, to test that USB
 * audio drops no frames under load. usbframes.py records the device and counts the glitches.
 *
 * Left: a ramp that rises by exactly 8/32768 a sample from -0.25 and wraps after 2048 samples, so the recording's
 * sample-to-sample step is 8 LSB (16-bit) everywhere but the wrap: twice that marks a lost frame, 0 a repeated one. The
 * step is 8 LSB, not 1, so that a conversion's rounding or a gain on the way cannot pass for a glitch.
 * Right: a 1 kHz sine at 0.25 (48 samples a period at 48 kHz), with the first sample of each block at -0.5: the block
 * markers.
 * A Load: after the block is computed, the patch waits until this fraction of the block's time has passed (the
 * firmware's CPU figure counts it as used); 0 to 0.98.
 */
class UsbFrameTestPatch : public Patch {
  uint32_t n = 0;
  float phase = 0;
public:
  UsbFrameTestPatch(){
    registerParameter(PARAMETER_A, "Load");
    setParameterValue(PARAMETER_A, 0.5);
  }
  void processAudio(AudioBuffer& buffer) override {
    int size = buffer.getSize();
    float* left = buffer.getSamples(LEFT_CHANNEL).getData();
    float* right = buffer.getSamples(RIGHT_CHANNEL).getData();
    float step = 2 * M_PI * 1000 / getSampleRate();
    for(int i = 0; i < size; ++i){
      left[i] = (float)(((int)(n++ & 2047) - 1024) * 8) / 32768;
      right[i] = 0.25f * sinf(phase);
      phase += step;
      if(phase >= 2 * M_PI)
        phase -= 2 * M_PI;
    }
    right[0] = -0.5f;
#ifdef ARM_CORTEX
    // the firmware zeroes the cycle counter before each block, and counts the block's time as
    // CPU clock / sample rate cycles a sample (its CPU figure)
#ifdef ARM_MATH_CM7
    const float clock = 480e6f; // OWL3: STM32H7
#else
    const float clock = 168e6f; // OWL1, OWL2: STM32F4
#endif
    float load = getParameterValue(PARAMETER_A);
    if(load > 0.98f)
      load = 0.98f;
    unsigned int target = (unsigned int)(load * clock / getSampleRate() * size);
    while((unsigned int)getElapsedCycles() < target);
#endif
  }
};

#endif // __UsbFrameTestPatch_hpp__
