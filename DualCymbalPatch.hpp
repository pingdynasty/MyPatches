#ifndef __DualCymbalPatch_hpp__
#define __DualCymbalPatch_hpp__

#include "StompBox.h"
#include "SmoothValue.h"
#include "BiquadFilter.h"
#include "Envelope.h"
#include "Oscillator.h"
#include "NoiseOscillator.h"
#include "Oscillators.hpp"
#include "ExponentialDecayEnvelope.hpp"
#include "Cymbal.hpp"

class DualCymbalPatch : public Patch {
private:
  CymbalVoice* cymbal[2];
  int buttonstate = false;
public:
  DualCymbalPatch(){
    registerParameter(PARAMETER_A, "Tone");
    registerParameter(PARAMETER_B, "Decay");
    registerParameter(PARAMETER_C, "Filter");
    registerParameter(PARAMETER_D, "FM");
    cymbal[0] = new CymbalVoice(getSampleRate());
    cymbal[1] = new CymbalVoice(getSampleRate());
  }
  ~DualCymbalPatch(){
  }
  void processAudio(AudioBuffer& buffer){
    float tone = 60*powf(2, getParameterValue(PARAMETER_A)*6);
    float decay = getParameterValue(PARAMETER_B);
    float fc = getParameterValue(PARAMETER_C)*0.498f+0.01f;
    float fm = getParameterValue(PARAMETER_D);
    FloatArray left = buffer.getSamples(LEFT_CHANNEL);
    FloatArray right = buffer.getSamples(RIGHT_CHANNEL);
    cymbal[0]->setFrequency(tone);
    cymbal[0]->setFilter(fc);
    cymbal[0]->setDecay(decay);
    cymbal[0]->setFmAmount(fm);
    cymbal[1]->setFrequency(tone);
    cymbal[1]->setFilter(fc);
    cymbal[1]->setDecay(decay/4);
    cymbal[1]->setFmAmount(fm);
    if(left.getMinValue() < -0.4f){
      if(!(buttonstate & 0x02))
    	cymbal[0]->gate(true, left.getMinIndex());
      buttonstate |= 0x02;
    }else{
      if(buttonstate & 0x02)
      	cymbal[0]->gate(false, 0);
      buttonstate &= ~0x02;
    }
    if(right.getMinValue() < -0.4f){
      if(!(buttonstate & 0x04))
    	cymbal[1]->trigger(true, right.getMinIndex());
      buttonstate |= 0x04;
    }else{
      // if(buttonstate & 0x04)
      // 	cymbal[1]->trigger(false, 0);
      buttonstate &= ~0x04;
    }
    // if(buttonstate != isButtonPressed(PUSHBUTTON)){
    //   buttonstate = isButtonPressed(PUSHBUTTON);
    //   cymbal[0]->gate(buttonstate, getSamplesSinceButtonPressed(PUSHBUTTON));
    //   cymbal[1]->trigger(buttonstate, getSamplesSinceButtonPressed(PUSHBUTTON));
    // }
    cymbal[0]->getSamples(left);
    cymbal[1]->getSamples(right);
  }
};

#endif   // __DualCymbalPatch_hpp__
