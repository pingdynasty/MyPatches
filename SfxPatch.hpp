#ifndef __SfxPatch_hpp__
#define __SfxPatch_hpp__

#include "Sequence.h"

/*
  sfxr is a generator for simple sound effects, created by DrPetter (http://www.drpetter.se). You can use it to create easy retro sounds for remixing or video games.
  Ref: https://github.com/grimfang4/sfxr
*/

/*
  Ported to the OWL by Martin Klang Feb 2016.
  Ref: http://github.com/marsus/MyPatches
*/

#include "StompBox.h"

#define rnd(n) (rand()%(n+1))

#ifndef PI
#define PI 3.14159265f
#endif


class SfxPatch : public Patch {
private:
  Sequence<uint32_t> seq[3];

  float frnd(float range)
  {
    return (float)rnd(10000)/10000*range;
  }

  int wave_type;

  float p_base_freq;
  float p_freq_limit;
  float p_freq_ramp;
  float p_freq_dramp;
  float p_duty;
  float p_duty_ramp;

  float p_vib_strength;
  float p_vib_speed;
  float p_vib_delay;

  float p_env_attack;
  float p_env_sustain;
  float p_env_decay;
  float p_env_punch;

  bool filter_on;
  float p_lpf_resonance;
  float p_lpf_freq;
  float p_lpf_ramp;
  float p_hpf_freq;
  float p_hpf_ramp;

  float p_pha_offset;
  float p_pha_ramp;

  float p_repeat_speed;

  float p_arp_speed;
  float p_arp_mod;

  float sound_vol=0.5f;


  bool playing_sample=false;
  int phase;
  double fperiod;
  double fmaxperiod;
  double fslide;
  double fdslide;
  int period;
  float square_duty;
  float square_slide;
  int env_stage;
  int env_time;
  int env_length[3];
  float env_vol;
  float fphase;
  float fdphase;
  int iphase;
  float phaser_buffer[1024];
  int ipp;
  float noise_buffer[32];
  float fltp;
  float fltdp;
  float fltw;
  float fltw_d;
  float fltdmp;
  float fltphp;
  float flthp;
  float flthp_d;
  float vib_phase;
  float vib_speed;
  float vib_amp;
  int rep_time;
  int rep_limit;
  int arp_time;
  int arp_limit;
  double arp_mod;

  void ResetParams()
  {
    wave_type=0;

    p_base_freq=0.3f;
    p_freq_limit=0.0f;
    p_freq_ramp=0.0f;
    p_freq_dramp=0.0f;
    p_duty=0.0f;
    p_duty_ramp=0.0f;

    p_vib_strength=0.0f;
    p_vib_speed=0.0f;
    p_vib_delay=0.0f;

    p_env_attack=0.0f;
    p_env_sustain=0.3f;
    p_env_decay=0.4f;
    p_env_punch=0.0f;

    filter_on=false;
    p_lpf_resonance=0.0f;
    p_lpf_freq=1.0f;
    p_lpf_ramp=0.0f;
    p_hpf_freq=0.0f;
    p_hpf_ramp=0.0f;
	
    p_pha_offset=0.0f;
    p_pha_ramp=0.0f;

    p_repeat_speed=0.0f;

    p_arp_speed=0.0f;
    p_arp_mod=0.0f;
  }

  void ResetSample(bool restart)
  {
    if(!restart)
      phase=0;
    fperiod=100.0f/(p_base_freq*p_base_freq+0.001f);
    period=(int)fperiod;
    fmaxperiod=100.0f/(p_freq_limit*p_freq_limit+0.001f);
    fslide=1.0f-pow((double)p_freq_ramp, 3.0f)*0.01f;
    fdslide=-pow((double)p_freq_dramp, 3.0f)*0.000001f;
    square_duty=0.5f-p_duty*0.5f;
    square_slide=-p_duty_ramp*0.00005f;
    if(p_arp_mod>=0.0f)
      arp_mod=1.0f-pow((double)p_arp_mod, 2.0f)*0.9f;
    else
      arp_mod=1.0f+pow((double)p_arp_mod, 2.0f)*10.0f;
    arp_time=0;
    arp_limit=(int)(powf(1.0f-p_arp_speed, 2.0f)*20000+32);
    if(p_arp_speed==1.0f)
      arp_limit=0;
    if(!restart)
      {
	// reset filter
	fltp=0.0f;
	fltdp=0.0f;
	fltw=powf(p_lpf_freq, 3.0f)*0.1f;
	fltw_d=1.0f+p_lpf_ramp*0.0001f;
	fltdmp=5.0f/(1.0f+powf(p_lpf_resonance, 2.0f)*20.0f)*(0.01f+fltw);
	if(fltdmp>0.8f) fltdmp=0.8f;
	fltphp=0.0f;
	flthp=powf(p_hpf_freq, 2.0f)*0.1f;
	flthp_d=1.0f+p_hpf_ramp*0.0003f;
	// reset vibrato
	vib_phase=0.0f;
	vib_speed=powf(p_vib_speed, 2.0f)*0.01f;
	vib_amp=p_vib_strength*0.5f;
	// reset envelope
	env_vol=0.0f;
	env_stage=0;
	env_time=0;
	env_length[0]=(int)(p_env_attack*p_env_attack*100000.0f);
	env_length[1]=(int)(p_env_sustain*p_env_sustain*100000.0f);
	env_length[2]=(int)(p_env_decay*p_env_decay*100000.0f);

	fphase=powf(p_pha_offset, 2.0f)*1020.0f;
	if(p_pha_offset<0.0f) fphase=-fphase;
	fdphase=powf(p_pha_ramp, 2.0f)*1.0f;
	if(p_pha_ramp<0.0f) fdphase=-fdphase;
	iphase=abs((int)fphase);
	ipp=0;
	for(int i=0;i<1024;i++)
	  phaser_buffer[i]=0.0f;

	for(int i=0;i<32;i++)
	  noise_buffer[i]=frnd(2.0f)-1.0f;

	rep_time=0;
	rep_limit=(int)(powf(1.0f-p_repeat_speed, 2.0f)*20000+32);
	if(p_repeat_speed==0.0f)
	  rep_limit=0;
      }
  }

  void PlaySample()
  {
    ResetSample(false);
    playing_sample=true;
  }

  void SynthSample(int length, float* buffer)
  {
    for(int i=0;i<length;i++)
      {
	if(!playing_sample)
	  break;

	rep_time++;
	if(rep_limit!=0 && rep_time>=rep_limit)
	  {
	    rep_time=0;
	    ResetSample(true);
	  }

	// frequency envelopes/arpeggios
	arp_time++;
	if(arp_limit!=0 && arp_time>=arp_limit)
	  {
	    arp_limit=0;
	    fperiod*=arp_mod;
	  }
	fslide+=fdslide;
	fperiod*=fslide;
	if(fperiod>fmaxperiod)
	  {
	    fperiod=fmaxperiod;
	    if(p_freq_limit>0.0f)
	      playing_sample=false;
	  }
	float rfperiod=fperiod;
	if(vib_amp>0.0f)
	  {
	    vib_phase+=vib_speed;
	    rfperiod=fperiod*(1.0f+sinf(vib_phase)*vib_amp);
	  }
	period=(int)rfperiod;
	if(period<8) period=8;
	square_duty+=square_slide;
	if(square_duty<0.0f) square_duty=0.0f;
	if(square_duty>0.5f) square_duty=0.5f;		
	// volume envelope
	env_time++;
	if(env_time>env_length[env_stage])
	  {
	    env_time=0;
	    env_stage++;
	    if(env_stage==3)
	      playing_sample=false;
	  }
	if(env_stage==0)
	  env_vol=(float)env_time/env_length[0];
	if(env_stage==1)
	  env_vol=1.0f+powf(1.0f-(float)env_time/env_length[1], 1.0f)*2.0f*p_env_punch;
	if(env_stage==2)
	  env_vol=1.0f-(float)env_time/env_length[2];

	// phaser step
	fphase+=fdphase;
	iphase=abs((int)fphase);
	if(iphase>1023) iphase=1023;

	if(flthp_d!=0.0f)
	  {
	    flthp*=flthp_d;
	    if(flthp<0.00001f) flthp=0.00001f;
	    if(flthp>0.1f) flthp=0.1f;
	  }

	float ssample=0.0f;
	for(int si=0;si<8;si++) // 8x supersampling
	  {
	    float sample=0.0f;
	    phase++;
	    if(phase>=period)
	      {
		//				phase=0;
		phase%=period;
		if(wave_type==3)
		  for(int i=0;i<32;i++)
		    noise_buffer[i]=frnd(2.0f)-1.0f;
	      }
	    // base waveform
	    float fp=(float)phase/period;
	    switch(wave_type)
	      {
	      case 0: // square
		if(fp<square_duty)
		  sample=0.5f;
		else
		  sample=-0.5f;
		break;
	      case 1: // sawtooth
		sample=1.0f-fp*2;
		break;
	      case 2: // sine
		sample=(float)sin(fp*2*PI);
		break;
	      case 3: // noise
		sample=noise_buffer[phase*32/period];
		break;
	      }
	    // lp filter
	    float pp=fltp;
	    fltw*=fltw_d;
	    if(fltw<0.0f) fltw=0.0f;
	    if(fltw>0.1f) fltw=0.1f;
	    if(p_lpf_freq!=1.0f)
	      {
		fltdp+=(sample-fltp)*fltw;
		fltdp-=fltdp*fltdmp;
	      }
	    else
	      {
		fltp=sample;
		fltdp=0.0f;
	      }
	    fltp+=fltdp;
	    // hp filter
	    fltphp+=fltp-pp;
	    fltphp-=fltphp*flthp;
	    sample=fltphp;
	    // phaser
	    phaser_buffer[ipp&1023]=sample;
	    sample+=phaser_buffer[(ipp-iphase+1024)&1023];
	    ipp=(ipp+1)&1023;
	    // final accumulation and envelope application
	    ssample+=sample*env_vol;
	  }

	ssample*=sound_vol;

	*buffer++=ssample;
      }
  }

  void play(int i){
    switch(i)
      {
      case 0: // pickup/coin
	ResetParams();
	p_base_freq=0.4f+frnd(0.5f);
	p_env_attack=0.0f;
	p_env_sustain=frnd(0.1f);
	p_env_decay=0.1f+frnd(0.4f);
	p_env_punch=0.3f+frnd(0.3f);
	if(rnd(1))
	  {
	    p_arp_speed=0.5f+frnd(0.2f);
	    p_arp_mod=0.2f+frnd(0.4f);
	  }
	break;
      case 1: // laser/shoot
	ResetParams();
	wave_type=rnd(2);
	if(wave_type==2 && rnd(1))
	  wave_type=rnd(1);
	p_base_freq=0.5f+frnd(0.5f);
	p_freq_limit=p_base_freq-0.2f-frnd(0.6f);
	if(p_freq_limit<0.2f) p_freq_limit=0.2f;
	p_freq_ramp=-0.15f-frnd(0.2f);
	if(rnd(2)==0)
	  {
	    p_base_freq=0.3f+frnd(0.6f);
	    p_freq_limit=frnd(0.1f);
	    p_freq_ramp=-0.35f-frnd(0.3f);
	  }
	if(rnd(1))
	  {
	    p_duty=frnd(0.5f);
	    p_duty_ramp=frnd(0.2f);
	  }
	else
	  {
	    p_duty=0.4f+frnd(0.5f);
	    p_duty_ramp=-frnd(0.7f);
	  }
	p_env_attack=0.0f;
	p_env_sustain=0.1f+frnd(0.2f);
	p_env_decay=frnd(0.4f);
	if(rnd(1))
	  p_env_punch=frnd(0.3f);
	if(rnd(2)==0)
	  {
	    p_pha_offset=frnd(0.2f);
	    p_pha_ramp=-frnd(0.2f);
	  }
	if(rnd(1))
	  p_hpf_freq=frnd(0.3f);
	break;
      case 2: // explosion
	ResetParams();
	wave_type=3;
	if(rnd(1))
	  {
	    p_base_freq=0.1f+frnd(0.4f);
	    p_freq_ramp=-0.1f+frnd(0.4f);
	  }
	else
	  {
	    p_base_freq=0.2f+frnd(0.7f);
	    p_freq_ramp=-0.2f-frnd(0.2f);
	  }
	p_base_freq*=p_base_freq;
	if(rnd(4)==0)
	  p_freq_ramp=0.0f;
	if(rnd(2)==0)
	  p_repeat_speed=0.3f+frnd(0.5f);
	p_env_attack=0.0f;
	p_env_sustain=0.1f+frnd(0.3f);
	p_env_decay=frnd(0.5f);
	if(rnd(1)==0)
	  {
	    p_pha_offset=-0.3f+frnd(0.9f);
	    p_pha_ramp=-frnd(0.3f);
	  }
	p_env_punch=0.2f+frnd(0.6f);
	if(rnd(1))
	  {
	    p_vib_strength=frnd(0.7f);
	    p_vib_speed=frnd(0.6f);
	  }
	if(rnd(2)==0)
	  {
	    p_arp_speed=0.6f+frnd(0.3f);
	    p_arp_mod=0.8f-frnd(1.6f);
	  }
	break;
      case 3: // powerup
	ResetParams();
	if(rnd(1))
	  wave_type=1;
	else
	  p_duty=frnd(0.6f);
	if(rnd(1))
	  {
	    p_base_freq=0.2f+frnd(0.3f);
	    p_freq_ramp=0.1f+frnd(0.4f);
	    p_repeat_speed=0.4f+frnd(0.4f);
	  }
	else
	  {
	    p_base_freq=0.2f+frnd(0.3f);
	    p_freq_ramp=0.05f+frnd(0.2f);
	    if(rnd(1))
	      {
		p_vib_strength=frnd(0.7f);
		p_vib_speed=frnd(0.6f);
	      }
	  }
	p_env_attack=0.0f;
	p_env_sustain=frnd(0.4f);
	p_env_decay=0.1f+frnd(0.4f);
	break;
      case 4: // hit/hurt
	ResetParams();
	wave_type=rnd(2);
	if(wave_type==2)
	  wave_type=3;
	if(wave_type==0)
	  p_duty=frnd(0.6f);
	p_base_freq=0.2f+frnd(0.6f);
	p_freq_ramp=-0.3f-frnd(0.4f);
	p_env_attack=0.0f;
	p_env_sustain=frnd(0.1f);
	p_env_decay=0.1f+frnd(0.2f);
	if(rnd(1))
	  p_hpf_freq=frnd(0.3f);
	break;
      case 5: // jump
	ResetParams();
	wave_type=0;
	p_duty=frnd(0.6f);
	p_base_freq=0.3f+frnd(0.3f);
	p_freq_ramp=0.1f+frnd(0.2f);
	p_env_attack=0.0f;
	p_env_sustain=0.1f+frnd(0.3f);
	p_env_decay=0.1f+frnd(0.2f);
	if(rnd(1))
	  p_hpf_freq=frnd(0.3f);
	if(rnd(1))
	  p_lpf_freq=1.0f-frnd(0.6f);
	break;
      case 6: // blip/select
	ResetParams();
	wave_type=rnd(1);
	if(wave_type==0)
	  p_duty=frnd(0.6f);
	p_base_freq=0.2f+frnd(0.4f);
	p_env_attack=0.0f;
	p_env_sustain=0.1f+frnd(0.1f);
	p_env_decay=frnd(0.2f);
	p_hpf_freq=0.1f;
	break;
      default:
	break;
      }
  }

  void randomize(){
    p_base_freq=powf(frnd(2.0f)-1.0f, 2.0f);
    if(rnd(1))
      p_base_freq=powf(frnd(2.0f)-1.0f, 3.0f)+0.5f;
    p_freq_limit=0.0f;
    p_freq_ramp=powf(frnd(2.0f)-1.0f, 5.0f);
    if(p_base_freq>0.7f && p_freq_ramp>0.2f)
      p_freq_ramp=-p_freq_ramp;
    if(p_base_freq<0.2f && p_freq_ramp<-0.05f)
      p_freq_ramp=-p_freq_ramp;
    p_freq_dramp=powf(frnd(2.0f)-1.0f, 3.0f);
    p_duty=frnd(2.0f)-1.0f;
    p_duty_ramp=powf(frnd(2.0f)-1.0f, 3.0f);
    p_vib_strength=powf(frnd(2.0f)-1.0f, 3.0f);
    p_vib_speed=frnd(2.0f)-1.0f;
    p_vib_delay=frnd(2.0f)-1.0f;
    p_env_attack=powf(frnd(2.0f)-1.0f, 3.0f);
    p_env_sustain=powf(frnd(2.0f)-1.0f, 2.0f);
    p_env_decay=frnd(2.0f)-1.0f;
    p_env_punch=powf(frnd(0.8f), 2.0f);
    if(p_env_attack+p_env_sustain+p_env_decay<0.2f)
      {
	p_env_sustain+=0.2f+frnd(0.3f);
	p_env_decay+=0.2f+frnd(0.3f);
      }
    p_lpf_resonance=frnd(2.0f)-1.0f;
    p_lpf_freq=1.0f-powf(frnd(1.0f), 3.0f);
    p_lpf_ramp=powf(frnd(2.0f)-1.0f, 3.0f);
    if(p_lpf_freq<0.1f && p_lpf_ramp<-0.05f)
      p_lpf_ramp=-p_lpf_ramp;
    p_hpf_freq=powf(frnd(1.0f), 5.0f);
    p_hpf_ramp=powf(frnd(2.0f)-1.0f, 5.0f);
    p_pha_offset=powf(frnd(2.0f)-1.0f, 3.0f);
    p_pha_ramp=powf(frnd(2.0f)-1.0f, 3.0f);
    p_repeat_speed=frnd(2.0f)-1.0f;
    p_arp_speed=frnd(2.0f)-1.0f;
    p_arp_mod=frnd(2.0f)-1.0f;
  }

  void mutate(){
    if(rnd(1)) p_base_freq+=frnd(0.1f)-0.05f;
    //		if(rnd(1)) p_freq_limit+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_freq_ramp+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_freq_dramp+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_duty+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_duty_ramp+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_vib_strength+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_vib_speed+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_vib_delay+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_env_attack+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_env_sustain+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_env_decay+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_env_punch+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_lpf_resonance+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_lpf_freq+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_lpf_ramp+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_hpf_freq+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_hpf_ramp+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_pha_offset+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_pha_ramp+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_repeat_speed+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_arp_speed+=frnd(0.1f)-0.05f;
    if(rnd(1)) p_arp_mod+=frnd(0.1f)-0.05f;
  }

public:
  SfxPatch(){
    registerParameter(PARAMETER_A, "Sound");
    registerParameter(PARAMETER_B, "Volume");
    registerParameter(PARAMETER_AA, "Trigger");
    registerParameter(PARAMETER_AB, "Tempo");
    setParameterValue(PARAMETER_A, 0.5);
    setParameterValue(PARAMETER_B, 0.8);
    setParameterValue(PARAMETER_AB, 0.8);
    registerParameter(PARAMETER_C, "S1:Steps");
    registerParameter(PARAMETER_D, "S1:Beats");
    registerParameter(PARAMETER_AD, "S1>");
    setParameterValue(PARAMETER_C, 0.5);
    setParameterValue(PARAMETER_D, 0.5);
    registerParameter(PARAMETER_E, "S2:Steps");
    registerParameter(PARAMETER_F, "S2:Beats");
    setParameterValue(PARAMETER_E, 0.5);
    setParameterValue(PARAMETER_F, 0.5);
    registerParameter(PARAMETER_AF, "S2>");
    registerParameter(PARAMETER_G, "LFO1");
    registerParameter(PARAMETER_H, "LFO2");
    registerParameter(PARAMETER_AG, "LFO1>");
    registerParameter(PARAMETER_AH, "LFO2>");
    setParameterValue(PARAMETER_G, 0.5);
    setParameterValue(PARAMETER_H, 0.5);
  }
  void processAudio(AudioBuffer &buffer) {
    int category = getParameterValue(PARAMETER_A)*10;
    sound_vol = getParameterValue(PARAMETER_B)*0.05f;
    FloatArray left = buffer.getSamples(LEFT_CHANNEL);
    FloatArray right = buffer.getSamples(RIGHT_CHANNEL);
    int size = buffer.getSize();

    int steps = 16;
    int fills;
    steps = getParameterValue(PARAMETER_C)*16;
    fills = getParameterValue(PARAMETER_D)*steps;
    seq[0].calculate(steps, fills);    
    steps = getParameterValue(PARAMETER_E)*16;
    fills = getParameterValue(PARAMETER_F)*steps;
    seq[1].calculate(steps, fills);
    float tempo = getParameterValue(PARAMETER_AB)*16 + 0.5f;
    static float lfo0 = 0;
    if(lfo0 > 1.0f){
      lfo0 = 0;
      if(seq[0].next())
	setParameterValue(PARAMETER_AD, 0.5);
      else
	setParameterValue(PARAMETER_AD, 0.0);
      if(seq[1].next())
	setParameterValue(PARAMETER_AF, 0.5);
      else
	setParameterValue(PARAMETER_AF, 0.0);
    }
    lfo0 += tempo * getBlockSize() / getSampleRate();
    static float lfo1 = 0;
    if(lfo1 > 1.0f){
      lfo1 = 0;
    }else{
    }
    // lfo1 += 2 * getBlockSize() / getSampleRate();
    tempo = getParameterValue(PARAMETER_G)*4+0.01f;
    lfo1 += tempo * getBlockSize() / getSampleRate();
    setParameterValue(PARAMETER_AG, lfo1*0.4f);
    static float lfo2 = 0;
    if(lfo2 > 1.0f){
      lfo2 = 0;
    }else{
    }
    tempo = getParameterValue(PARAMETER_H)*4+0.01f;
    lfo2 += tempo * getBlockSize() / getSampleRate();
    setParameterValue(PARAMETER_AH, lfo2*0.4f);

    // if(isButtonPressed(PUSHBUTTON) && !playing_sample){
    if(getParameterValue(PARAMETER_AA) > 0.1f && !playing_sample){
      switch(category){
      case 7:
	randomize();
	break;
      case 8:
	mutate();
	break;
      case 9:
	break;
      default:
	play(category);
      }
      PlaySample();
    }else{
      SynthSample(size, left);
    }
    right.copyFrom(left);
  }
};

#endif   // __SfxPatch_hpp__
