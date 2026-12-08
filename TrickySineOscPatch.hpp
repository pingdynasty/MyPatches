#ifndef __TrickySineOscPatch_hpp__
#define __TrickySineOscPatch_hpp__

#include "StompBox.h"
#include "VoltsPerOctave.h"

/*
 * Digitally controlled non-linear oscillator based on the function
 * sin(x)^2 + sin(x^2), x=-6.127 to 6.400
 * Left input: pitch
 * Right input: amplitude
 * Left/right output: tricky wave
 */
class TrickySineOscPatch : public Patch {
private:
  const float mul;
  float pos = 0.0f;
  VoltsPerOctave hz;
  const float HALFPERIOD = 6.2635;
  const float OFFSET = 0.1365;
  float wave(float x){
    x = x*HALFPERIOD + OFFSET;
    float sx = sinf(x);
    return sx*sx+sinf(x*x);
  }
public:
  TrickySineOscPatch() : mul(1.0f/getSampleRate()) {
    registerParameter(PARAMETER_A, "Tune");
    registerParameter(PARAMETER_B, "Octave");
    registerParameter(PARAMETER_D, "Gain");
  }
  void processAudio(AudioBuffer &buffer) {
    float tune = getParameterValue(PARAMETER_A)*2.0f - 1.0f;
    int octave = round(getParameterValue(PARAMETER_B)*8)-6;
    float gain = getParameterValue(PARAMETER_D);
    gain = gain*gain*0.8f;
    FloatArray left = buffer.getSamples(LEFT_CHANNEL);
    FloatArray right = buffer.getSamples(RIGHT_CHANNEL);
    hz.setTune(tune+octave);
    for(int n = 0; n<buffer.getSize(); n++){
      float frequency = hz.getFrequency(left[n]);
      float amp = hz.sampleToVolts(right[n]);
      amp = gain + amp*amp*0.5f;
      left[n] = amp*wave(pos);
      right[n] = left[n];
      pos += frequency*mul;
      if(pos > 1.0f)
	pos -= 2.0f;
    }
  }
};

#endif   // __TrickySineOscPatch_hpp__
