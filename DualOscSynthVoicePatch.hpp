#ifndef __DualOscSynthVoicePatch_hpp__
#define __DualOscSynthVoicePatch_hpp__

#include "StompBox.h"
#include "VoltsPerOctave.h"
#include "PolyBlepOscillator.h"
#include "BiquadFilter.h"
#include "SmoothValue.h"
#include "Control.h"

/*
 * A: Pitch
 * C: Fc exp
 * D: Resonance
 * E: Waveshape
 * Left: Pitch
 * Right: Fc lin
 */
class DualOscSynthVoicePatch : public Patch {
private:
  PolyBlepOscillator osc1, osc2;
  VoltsPerOctave hz;
  BiquadFilter* filter;
  IntParameter tune, detune;
  FloatParameter cutoff, q, shape;
  int basenote = 0;
  Control<PARAMETER_F> mix1;
  Control<PARAMETER_G> mix2;
public:
  DualOscSynthVoicePatch() : osc1(getSampleRate()), osc2(getSampleRate()) {
    tune = getIntParameter("Tune", -3*12, 14, 0, 0, 0.5);
    detune = getIntParameter("Detune", -12, 13, 0, 0, 0.5);
    cutoff = getFloatParameter("Cutoff", 0, 1);
    q = getFloatParameter("Resonance", 0.6, 2.5);
    shape = getFloatParameter("Waveshape", 0, 2);
    registerParameter(PARAMETER_F, "Mix1");
    registerParameter(PARAMETER_G, "Mix2");
    filter = BiquadFilter::create(getSampleRate(), 4); // 8-pole filter 48dB
    resetPatch();
    // hz.offset = -0.0577;
    // hz.multiplier = -4.32958;
    hz.offset = -0.0565f;
    hz.multiplier = -4.348f;
  }
  ~DualOscSynthVoicePatch(){
    BiquadFilter::destroy(filter);
  }
  void resetPatch(){
    mix1 = 0.5;
    mix2 = 0.5;    
  }
  void buttonChanged(PatchButtonId bid, uint16_t value, uint16_t samples){
    if(bid == PUSHBUTTON){
      resetPatch();
    }
  }
  void processMidi(MidiMessage msg){
    // v23.1 removed the MIDI_NOTE_BUTTON->button mapping; notes arrive via processMidi
    if(msg.isNoteOn())
      basenote = msg.getNote() - 60;
  }
  void processAudio(AudioBuffer &buffer) {
    float pw = 0.5;
    if(shape > 1.0f){
      pw += 0.49f*(shape-1.0f); // pw 0.5 to 0.99
      osc1.setShape(1.0); // square wave
      osc1.setPulseWidth(pw);
      osc2.setShape(1.0);
      osc2.setPulseWidth(pw);
    }else{
      osc1.setShape(shape);
      osc2.setShape(shape);
    }
    FloatArray left = buffer.getSamples(LEFT_CHANNEL);
    FloatArray right = buffer.getSamples(RIGHT_CHANNEL);
    // vco1
    hz.setTune((basenote+tune)/12.0);
    hz.getFrequency(left, left);
    osc1.getSamples(left, left);
    left.multiply(mix1);
    // vco2
    hz.setTune((basenote+tune+detune)/12.0);
    hz.getFrequency(right, right);
    osc2.getSamples(right, right);
    right.multiply(mix2);
    right.add(left);
    // vcf
    // v23.1: cutoff is in Hz now (ae2e342); old normalised fc == fc*(sr/2) Hz.
    float fc = (cutoff*cutoff*0.9f+0.01f)*(getSampleRate()/2);
    filter->setLowPass(fc, q);
    filter->process(right);
    right.multiply(.5f*(1-q*0.3f)); // gain compensation for high q
    left.multiply(.5);
  }
};

#endif   // __DualOscSynthVoicePatch_hpp__
