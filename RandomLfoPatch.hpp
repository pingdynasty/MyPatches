#ifndef __RandomLfoPatch_hpp__
#define __RandomLfoPatch_hpp__

#include "Patch.h"
#include "NoiseOscillator.h"
#include "VoltsPerOctave.h"

#define P1      0
#define m2      1
#define M2      2
#define m3      3
#define M3      4
#define P4      5
#define d5      6
#define A4      6
#define P5      7
#define m6      8
#define M6      9
#define m7      10
#define M7      11
#define P8      0
#define SEMI    1
#define WHOLE   2

/*
 * Random LFO generates a random excursion LFO at a given rate and range 
 * on the left output channel.
 * If the rate is zero, the LFO can only be incremented by external trigger.
 * The right channel has a pitch quantizer which quantizes an input voltage
 * (assumed 1v/oct) to:
 * - no quantization
 * - chromatic (semitones)
 * - major scale
 * - harmonic minor
 * - melodic minor
 * The quantizer then adds a fixed semitone offset, effectively
 * changing the root note of the scale.
 * Tips: 
 * - feed the left output back into the right input for quantized random LFO
 * - feed some of the left output into rate
 */
class RandomLfoPatch : public Patch {
private:
  const int scales[3][12] = {
    {P1, P1, M2, M2, M3, P4, P4, P5, P5, M6, M6, M7 }, // Major scale
    {P1, P1, M2, m3, m3, P4, P4, P5, m6, m6, M7, M7 }, // Harmonic Minor scale
    {P1, P1, M2, m3, m3, P4, P4, P5, P5, M6, M7, M7 }, // Melodic Minor scale
  };
  const int maxrate;
  const int minrate;
  float origin, current, target;
  Oscillator* noise;
  FloatParameter range;
  IntParameter rate;
  VoltsPerOctave hz;
  IntParameter scale;
  IntParameter offset;
public:
  RandomLfoPatch() : maxrate(getSampleRate()/2),
		     minrate(maxrate/2048),
		     origin(0), current(0), target(0) {
    // noise = WhiteNoiseOscillator::create();
    noise = new NoiseOscillator();
    range = getFloatParameter("Range", 0.01, 1.0, 1.0);
    rate = getIntParameter("Rate", 0, maxrate, 0);
    scale = getIntParameter("Scale", 0, 5, 0);
    offset = getIntParameter("Root", -11, 12, 0);
  }
  float getIncrement(){
    if(rate <= minrate)
      return 0.0f;
    return (target-origin)/(maxrate-rate);
  }
  float quantize(float volts){
    switch(scale){
    case 0:
      return volts; // no quantization
    case 1:
      return roundf(volts*12)/12.0f;
    default:
      int octave = (int)volts;
      int semitone = ((int)round(volts*12) % 12 + 12) % 12; // keep index in [0,11]
      return scales[scale-2][semitone] + octave + offset/12.0f;
    }
  }
  void buttonChanged(PatchButtonId bid, uint16_t value, uint16_t samples){
    if(bid == PUSHBUTTON && value){
      // skip straight to target
      current = target;
    }
  }
  void processAudio(AudioBuffer &buffer) {
    FloatArray left = buffer.getSamples(LEFT_CHANNEL);
    FloatArray right = buffer.getSamples(RIGHT_CHANNEL);
    for(int i = 0; i<buffer.getSize(); i++){
      float inc = getIncrement();
      if(abs(current-target) < 0.01f){
	current = target;
	origin = target;
	target = noise->generate()*range;
      }
      left[i] = current;
      current += getIncrement();
      right[i] = hz.voltsToSample(quantize(hz.sampleToVolts(right[i])));
    }
    debugMessage("origin/target/current", origin, target, current);
  }
};

#endif   // __RandomLfoPatch_hpp__
