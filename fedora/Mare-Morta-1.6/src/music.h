// Maré Morta | Autoria: calielfpinheiro12-sketch
// Vento do Mucuripe. Sixteen bars in 2/4 at approximately 112 BPM.
enum { STEP_SAMPLES=2953, STEPS_PER_BAR=8, BARS=16, SONG_SAMPLES=STEP_SAMPLES*STEPS_PER_BAR*BARS };
static int16_t song[SONG_SAMPLES],effect[5000];
static int cursor,playing,muted,effectPos,effectLen;
// Precomputed chiptune voices keep waveform synthesis outside the audio callback.
enum { VOICE_N=12000 };
static int16_t voices[3][2][VOICE_N];
static const int16_t *voice;
static int voiceAt,voiceEnd,voiceGain;
static void compose_voices(void){
 const float pitches[]={103,178,69};unsigned noise=73;
 for(int b=0;b<3;b++)for(int bite=0;bite<2;bite++){
   int len=bite?5300:VOICE_N;float phase=0,rough=0;
   for(int n=0;n<len;n++){
     float u=(float)n/len,env=fminf(1,u*(bite?65:12))*fminf(1,(1-u)*6);
     noise=noise*1664525u+1013904223u;rough=.82f*rough+.18f*((noise>>16)/32768.f-1);
     float hz=pitches[b]*(bite?1.6f-u:.92f+.12f*sinf(7*u))*(1+.05f*sinf(62*u));
     phase+=hz/22050.f;phase-=floorf(phase);
     float wave=.45f*sinf(6.283f*phase)+.36f*(phase<.3f?1.f:-.43f)+.19f*sinf(18.85f*phase);
     voices[b][bite][n]=(int16_t)(env*((bite?2300:1250)*wave+(bite?2000:800)*rough));
   }
 }
}
static void zvoice(int breed,int bite,float gain){
 if(!audioDev||!audioOn)return;
 SDL_LockAudioDevice(audioDev);
 voice=voices[breed][bite];voiceAt=0;voiceEnd=bite?5300:VOICE_N;voiceGain=(int)(gain*256);
 SDL_UnlockAudioDevice(audioDev);
}
static void compose(void){
 compose_voices();
 static const int melody[BARS][8]={
 {74,0,-1,78,81,0,78,-1},{76,78,0,76,74,0,69,-1},
 {71,0,74,-1,78,76,74,0},{73,0,-1,76,69,0,73,0},
 {74,0,78,81,83,0,81,-1},{79,78,0,74,71,0,74,0},
 {76,0,-1,73,69,73,76,79},{78,76,74,0,0,-1,69,73},
 {81,0,-1,85,86,0,81,78},{83,0,79,-1,78,76,74,0},
 {79,0,83,86,85,83,79,-1},{81,0,76,73,76,0,69,0},
 {78,81,0,83,81,78,74,0},{79,0,78,74,71,0,74,78},
 {76,73,69,0,73,76,79,0},{78,0,76,73,74,0,0,-1}};
 static const int roots[]={50,50,47,45,50,43,45,50,50,47,43,45,50,43,45,50};
 float hz[100];for(int i=0;i<100;i++)hz[i]=440.f*exp2f((i-69)/12.f);
 unsigned noise=213;int lead=-1;float lp=0,bp=0,kp=0,age=0;
 for(int n=0;n<SONG_SAMPLES;n++){
   int step=n/STEP_SAMPLES,bar=step/8,beat=step%8,sub=n%STEP_SAMPLES;
   float t=sub/(float)STEP_SAMPLES;
   if(!sub){int note=melody[bar][beat];if(note){lead=note;age=0;lp=0;}bp=0;kp=0;}
   float sample=0;
   if(lead>0){
     lp+=hz[lead]/22050;lp-=floorf(lp);
     float env=fminf(1,age/80)*fmaxf(.5f,1-age/14000);
     if(melody[(step+1)%128/8][(beat+1)%8]!=0)env*=fminf(1,(STEP_SAMPLES-sub)/160.f);
     sample+=(lp<.32f?1.f:-.47f)*env*1050;age++;
   }
   if(beat==0||beat==3||beat==4||beat==6){
     bp+=hz[roots[bar]+(beat>=4?7:0)]/22050;bp-=floorf(bp);
     sample+=(1-4*fabsf(bp-.5f))*950*(1-t)*fminf(1,t*45);
   }
   noise=noise*1664525u+1013904223u;float hiss=((noise>>16)/32768.f)-1;
   if(beat==0||beat==3){kp+=(51+85*(1-t)*(1-t))/22050;sample+=sinf(6.283185f*kp)*1400*(1-t)*(1-t);}
   if(beat==4)sample+=hiss*1000*(1-t)*(1-t);
   // Short metallic offbeats imitate the opening and closing of a triangle.
   if(beat%2){float phase=sub*0.117f;float ring=(sinf(phase)+.55f*sinf(phase*1.51f)+.28f*sinf(phase*2.32f));
     sample+=ring*(beat==7?340:235)*(1-t)*(1-t);}
   song[n]=(int16_t)sample;
 }
}
static void mix_audio(void *unused,uint8_t *bytes,int length){
 (void)unused;int16_t *out=(int16_t*)bytes;
 for(int i=0;i<length/2;i++){
   int s=0;
   if(!muted){
     if(playing){s=song[cursor];if(++cursor==SONG_SAMPLES)cursor=0;}
     if(effectPos<effectLen)s+=effect[effectPos++];
     if(playing&&voiceAt<voiceEnd)s+=voice[voiceAt++]*voiceGain/256;
   }
   out[i]=s;
 }
}
static void audio_state(void){
 if(!audioDev)return;
 SDL_LockAudioDevice(audioDev);
 playing=mode==PLAY;muted=!audioOn;
 if(!playing||muted)voiceAt=voiceEnd;
 if(mode==PAUSE||muted)effectPos=effectLen;
 SDL_UnlockAudioDevice(audioDev);
}
