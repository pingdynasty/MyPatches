#ifndef __SplitFilterPatch_hpp__
#define __SplitFilterPatch_hpp__

#include "StompBox.h"
#include "BiquadFilter.h"

class SplitFilterPatch : public Patch {
private:
  BiquadFilter* leftFilter;
  BiquadFilter* rightFilter;
public:
  SplitFilterPatch(){
    registerParameter(PARAMETER_A, "Frequency");
    registerParameter(PARAMETER_B, "Resonance");
    registerParameter(PARAMETER_C, "Spread");
    registerParameter(PARAMETER_D, "Gain");
    leftFilter = BiquadFilter::create(getSampleRate(), 1);
    rightFilter = BiquadFilter::create(getSampleRate(), 1);
  }
  void processAudio(AudioBuffer &buffer){
    float fc = getParameterValue(PARAMETER_A);
    // fc = 0.25*powf(2, fc);
    float q = getParameterValue(PARAMETER_B);
    float spread = getParameterValue(PARAMETER_C)*0.004f - 0.002f;
    spread = 0;
    float gain = getParameterValue(PARAMETER_D)*2.0f;
    leftFilter->setHighPass((fc+spread)*getSampleRate()*0.5f, q); // 0..1 knob = fraction of Nyquist; filter wants Hz
    rightFilter->setLowPass((fc-spread)*getSampleRate()*0.5f, q);
    int size = buffer.getSize();
    float buf[size];
    FloatArray left = buffer.getSamples(0);
    FloatArray right = buffer.getSamples(1);
    leftFilter->process(left, buf, size);
    left.copyFrom(FloatArray(buf, size));
    rightFilter->process(right, buf, size);
    right.copyFrom(FloatArray(buf, size));
    left.multiply(gain);
    right.multiply(gain);
  }
};

#endif // __SplitFilterPatch_hpp__
