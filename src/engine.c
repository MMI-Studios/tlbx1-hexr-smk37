/* SPDX-License-Identifier: GPL-3.0-only */
#include "engine.h"
#define LENGTH 4096
extern const int8_t kit[SAMPLES][LENGTH];
const char *const names[SAMPLES]={"KICK","SNARE","HAT","CLANK","SUB","ACID","BELL","KEYS","TOM","RIM","AIR","CRASH","REED","CHIME","PLUCK","GLASS"};
typedef struct {
 unsigned instrument,velocity,pan,gate[2],gate_phase[2],period[2];
 unsigned sample,live,release,rolls,interval,until,length;
 const int8_t *pcm;
 float decay_step;
 float pos,start,step,level,env,filter;
 Tone tone;
} Voice;
static Voice voice[4];
#ifdef AF_HARDWARE
static int8_t user_pcm[SAMPLES][LENGTH] __attribute__((section(".pool")));
static unsigned user_frames[SAMPLES];
extern int af_audio_read(unsigned slot,unsigned offset,void *dst,unsigned n);
/* Called with rendering paused. Retire rolls as well as sustained hits. */
void af_audio_load(unsigned slot,unsigned bytes){
 if(slot>=SAMPLES)return;
 for(unsigned c=0;c<4;c++)if(voice[c].sample==slot)voice[c].live=voice[c].rolls=0;
 user_frames[slot]=0;
 if(bytes>=2&&bytes<=LENGTH&&!af_audio_read(slot,0,user_pcm[slot],bytes))
  user_frames[slot]=bytes;
}
#endif
const char *fe_sample_name(unsigned slot){
 if(slot>=SAMPLES)return "";
#ifdef AF_HARDWARE
 static const char user[][5]={"U01","U02","U03","U04","U05","U06","U07","U08","U09","U10","U11","U12","U13","U14","U15","U16"};
 if(user_frames[slot])return user[slot];
#endif
 return names[slot];
}
static uint32_t rng;
static unsigned random8(void){rng=rng*1664525u+1013904223u;return rng>>24;}
static float ratio(int cents){
 float v=1;
 while(cents>=1200){v*=2;cents-=1200;}
 while(cents<0){v*=.5f;cents+=1200;}
 while(cents>=100){v*=1.059463094f;cents-=100;}
 return v*(1+cents*(.00057762265f+cents*.0000001668f));
}
void fe_init(void){
 rng=987654;
 fe_reset();
}
void fe_reset(void){
 for(unsigned c=0;c<4;c++)voice[c]=(Voice){.instrument=c+1,.velocity=100,.pan=50};
}
static void trigger(Voice*v,unsigned inst,int note,unsigned vel,unsigned pos,int cents,unsigned p){
 v->sample=inst-1;v->tone=patterns[p].tone[inst-1];
 v->pcm=kit[v->sample];v->length=LENGTH;
#ifdef AF_HARDWARE
 if(user_frames[v->sample]){
  v->pcm=user_pcm[v->sample];v->length=user_frames[v->sample];
 }
#endif
 v->decay_step=1.f/v->length;
 v->pos=v->start=pos*(v->length*.01f);
 v->step=.25f*ratio((note-60+(int)v->tone.pitch-24)*100+cents);
 v->level=vel*.01f*v->tone.level*.01f;
 v->env=v->tone.attack?0:1;v->filter=0;
 v->release=v->rolls=0;v->live=pos<100;
}
void fe_preview(unsigned c,unsigned note,unsigned inst,unsigned vel){
 trigger(&voice[c],inst,note,vel,0,0,edit);
}
void fe_off(unsigned c){voice[c].release=1;voice[c].rolls=0;}
unsigned fe_count(void){unsigned n=0;for(unsigned i=0;i<4;i++)n+=voice[i].live;return n;}
void fe_row(unsigned p,unsigned row,unsigned frames){
 for(unsigned c=0;c<4;c++){
  Cell *a=&patterns[p].row[row][c];Voice*v=&voice[c];
  unsigned pos=0,chance=100,radius=0,roll=1;
  int cents=0;
  for(unsigned j=0;j<2;j++){
   unsigned value=a->arg[j];
   switch(a->cmd[j]){
    case POS:pos=value;break;
    case CHANCE:chance=value;break;
    case RANDOM_INST:radius=value;break;
    case MICRO:cents=(int)value-99;break;
    case ROLL:roll=value?value:1;break;
    case TRANCE:v->gate[j]=1;v->period[j]=frames*16/(value+1);v->gate_phase[j]=0;break;
    case CANCEL:v->gate[j]=0;break;
   }
  }
  if(a->inst)v->instrument=a->inst;
  if(a->pan)v->pan=a->pan-1;
  if(a->vel)v->velocity=a->vel-1;
  if(!a->note||random8()*100>=chance*256)continue;
  if(a->note==129){fe_off(c);continue;}
  unsigned inst=v->instrument;
  if(radius){
   unsigned lo=inst>radius?inst-radius:1,hi=inst+radius>SAMPLES?SAMPLES:inst+radius;
   inst=lo+random8()%(hi-lo+1);
  }
  trigger(v,inst,a->note-1,v->velocity,pos,cents,p);
  v->rolls=roll-1;v->until=v->interval=frames/roll;
 }
}
void fe_render(int32_t*out,unsigned n){
 for(unsigned i=0;i<n;i++){
  float l=0,r=0;
  for(unsigned c=0;c<4;c++){
   Voice*v=&voice[c];unsigned open=1;
   for(unsigned j=0;j<2;j++)if(v->gate[j]){
    if(v->gate_phase[j]>=v->period[j]/2)open=0;
    if(++v->gate_phase[j]>=v->period[j])v->gate_phase[j]=0;
   }
   if(v->rolls&&!v->until){
    v->rolls--;v->until=v->interval;v->pos=v->start;v->env=v->tone.attack?0:1;v->live=1;
   }
   if(v->rolls)v->until--;
   if(!v->live||v->pos>=v->length){v->live=0;continue;}
   unsigned at=(unsigned)v->pos;
   const int8_t*s=v->pcm;
   float x=s[at]+((at+1<v->length?s[at+1]:0)-s[at])*(v->pos-at);
   v->pos+=v->step;
   if(v->release)v->env-=1.f/(1+44*v->tone.release);
   else if(v->env<1){v->env+=1.f/(1+44*v->tone.attack);if(v->env>1)v->env=1;}
   if(v->env<=0){v->live=0;continue;}
   v->filter+=(x-v->filter)*(.01f+.0099f*v->tone.cutoff);
   if(!open)continue;
   float y=v->filter*v->env*v->level*(1-at*v->decay_step*v->tone.decay*.01f)*patterns[edit].volume[c]*.01f;
   l+=y*(100-v->pan);r+=y*v->pan;
  }
  out[2*i]=(int32_t)l;out[2*i+1]=(int32_t)r;
 }
}
