/* SPDX-License-Identifier: GPL-3.0-only */
#include "runtime.h"
#ifndef TLBX_VERSION
#define TLBX_VERSION "DEV"
#endif
#include "control.h"
#include "patch.h"
#include "../vendor/tlbx-display/visual.h"
void af_visual_reset(void);
void af_visual_capture(const int32_t*,unsigned);
void af_visual_prepare(unsigned);
Pattern patterns[PATTERNS];
unsigned edit,channel;
static unsigned view,page,shift,playing,position,elapsed,dirty,hold,master;
static unsigned visual,global,sample,cursor,preset,armed,oct,pressed;
static unsigned song,order[8],length,slot,order_cursor,active,midi,chase,ticks;
static unsigned pad_changed,cpu,late,overload[8],keys[4];
static float output[512];
#define PAT patterns[edit]
#define CELL PAT.row[cursor][channel]
static const char*const fields[]={"NOTE","INST","VEL %","PAN","FX1","VALUE","FX2","VALUE"};
static const char*const commands[]={"---","POS","CHANCE","RAND","CENTS","ROLL","GATE","OFF"};
static const uint8_t limits[]={0,100,100,15,198,16,15,0};
static const char*const tone_names[]={"LEVEL","ATTACK MS","DECAY","RELEASE","CUTOFF","TUNE"};
static const char*const fxnames[]={"DRIVE","CHORUS","DELAY","REVERB","LEVEL","PAN","GLIDE"};
static int clip(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
static unsigned clock_age,clock_period,clock_seen;
static unsigned frames(void){if(chase&&clock_period)return clock_period*6u;return FE_RATE*15u/patterns[active].tempo;}
static void copy(void*d,const void*s,unsigned n){
 uint8_t*a=d;const uint8_t*b=s;while(n--)*a++=*b++;
}
static void clear(void*d,unsigned n){uint8_t*a=d;while(n--)*a++=0;}
static void apply(unsigned i){
 Pattern*p=&patterns[i];active=i;
 for(unsigned j=0;j<7;j++)vf_fx_set(j,(int)p->fx[j]-(j==5?64:0));
}
void hx_capture(void){
 for(unsigned i=0;i<7;i++)PAT.fx[i]=vf_fx_get(i)+(i==5?64:0);
}
static int valid(const Pattern*p){
 if(p->tempo<40||p->tempo>240)return 0;
 for(unsigned i=0;i<4;i++)if(p->volume[i]>100)return 0;
 for(unsigned i=0;i<7;i++)if(p->fx[i]>127)return 0;
 for(unsigned i=0;i<16;i++){
  const uint8_t*t=(const uint8_t*)&p->tone[i];
  for(unsigned j=0;j<6;j++)if(t[j]>(j==5?48:100))return 0;
 }
 for(unsigned r=0;r<64;r++)for(unsigned c=0;c<4;c++){
  const Cell*a=&p->row[r][c];
  if(a->note>129||a->inst>16||a->vel>101||a->pan>101)return 0;
  for(unsigned j=0;j<2;j++)if(a->cmd[j]>7||a->arg[j]>limits[a->cmd[j]])return 0;
 }
 return 1;
}
int hx_restore(const uint8_t*data){
 static Pattern candidate;copy(&candidate,data,sizeof candidate);
 if(!valid(&candidate))return 0;
 copy(&PAT,&candidate,sizeof candidate);apply(edit);elapsed=0;return 1;
}
#ifndef AF_HARDWARE
typedef struct {Pattern p[8];unsigned list[8],len,selected,mode;} Project;
static Project project;
unsigned hx_project_size(void){return sizeof project;}
void *hx_project(void){
 hx_capture();copy(project.p,patterns,sizeof patterns);copy(project.list,order,sizeof order);
 project.len=length;project.selected=edit;project.mode=song;return &project;
}
int hx_import(void){
 if(!project.len||project.len>8||project.selected>=8||project.mode>1)return 0;
 for(unsigned i=0;i<8;i++)if(project.list[i]>=8||!valid(project.p+i))return 0;
 af_release();copy(patterns,project.p,sizeof patterns);copy(order,project.list,sizeof order);
 edit=project.selected;length=project.len;song=project.mode;slot=order_cursor=0;apply(edit);dirty=1;return 1;
}
#endif
static unsigned offset(unsigned k){static const uint8_t map[]={0,1,2,3,4,6,5,7};return map[k];}
unsigned hx_cell(unsigned r,unsigned c,unsigned k){
 if(r>=64||c>=4||k>=8)return 0;
 return ((uint8_t*)&PAT.row[r][c])[offset(k)];
}
static unsigned maximum(const Cell*a,unsigned k){
 static const unsigned max[]={129,16,101,101,7,0,7,0};
 return k==5||k==7?limits[a->cmd[(k-5)/2]]:max[k];
}
int hx_write(unsigned r,unsigned c,unsigned k,unsigned value){
 if(r>=64||c>=4||k>=8)return 0;
 Cell*a=&PAT.row[r][c];
 if(value>maximum(a,k))return 0;
 ((uint8_t*)a)[offset(k)]=value;
 if(k==4||k==6)a->arg[(k-4)/2]=value==MICRO?99:value==CHANCE?100:value==ROLL?2:0;
 dirty=1;return 1;
}
const char*vf_preset_name(unsigned i){
 static const char*const titles[]={
 "BYTE CITY","TINY TRAIN","PAPER BOAT","DOT MATRIX","GLASS FROG","FLIP DISK","PULSE TAXI","PICO RUN",
 "KITE STRING","NOON RADIO","REDSHIFT","PIXEL RAIN","LOW ORBIT","RING ROAD","BLUE SHIFT","STAR MAP",
 "IRON PRESS","SLAG","DRILL PIT","RATCHET","NIGHT MILL","STEEL TIDE","WELD","WIRE ROOM",
 "RUST","CINDER","PRESSURE","CUTTER","LATCH","CONVEYOR","DARK GRID","KILN",
 "VAPOUR","LIMINAL","ICE FIELD","MOSS","VEIL","STILL SEA","SALT","COBALT",
 "FAINT LIGHT","FROST","HALO","DUNE","LAGOON","ECHO BAY","DUSK","HORIZON",
 "LASER LINE","DRIVE","CIRCUIT","PILOT","LIFT","BEACON","SOFT RAVE","VECTOR RUN",
 "TUNNEL","NIGHT BUS","FLUX","WAVE RIDER","PHASE","ORBIT","SUBWAY","AFTERGLOW"};
 return i<64?titles[i]:"USER";
}
unsigned vf_preset_count(void){return 64;}
unsigned vf_preset_loaded(void){return preset;}
const char *af_patch_factory_name(unsigned i){return vf_preset_name(i);}
unsigned af_patch_factory_sequence(unsigned i){return i<64;}
static void generate(Pattern*p,unsigned id){
 static const uint8_t scale[]={0,3,5,7,10,12,15,17};
 unsigned b=id/16,k=id%16;
 clear(p,sizeof *p);p->tempo=(unsigned[]){104,120,64,132}[b]+k;
 for(unsigned c=0;c<4;c++)p->volume[c]=85;
 for(unsigned i=0;i<16;i++)p->tone[i]=(Tone){90,0,25,24,95,24};
 p->fx[0]=b==1?42:0;p->fx[2]=b==2?66:18;p->fx[3]=b==2?80:22;p->fx[4]=104;p->fx[5]=64;
 for(unsigned r=0;r<64;r++){
  unsigned bar=r/16,s=r%16,root=48+k%7+(bar==2?5:0);
  Cell*a=p->row[r];
  if(s%(b==2?8:4)==0||(b!=3&&s==11&&k%2))
   a[0]=(Cell){61,b==2?9:1,96,51,{0},{0}};
  if(s%8==4||s==15)a[1]=(Cell){61,b==1?4:b==2?11:2,76,51,{ROLL,0},{s==15?2:1,0}};
  else if(s%2==0)a[1]=(Cell){65,3,42,32+s*2,{CHANCE,0},{b==2?24:88,0}};
  if((s+k)% (b==2?8:4)==2)a[2]=(Cell){root+1+(s==14?7:0),b==1?6:5,86,51,{0},{0}};
  if((s+k)% (b==2?4:2)==0){
   a[3]=(Cell){root+13+scale[(s/2+bar+k*3)%8],(uint8_t)(b==2?14:13+k%4),65,25+(r*13)%52,{MICRO,CHANCE},{93+k,85}};
   if(s==0&&b==3){a[3].cmd[1]=TRANCE;a[3].arg[1]=7;}
  }
 }
}
int af_patch_factory_load(unsigned id){
 if(id>=64)return 0;
 generate(&PAT,id);preset=id;apply(edit);dirty=0;elapsed=0;return 1;
}
int vf_preset_load(unsigned id){return id<64&&af_patch_load(id);}
void af_patch_sound_loaded(unsigned i,int clean){preset=i;dirty=!clean;}
unsigned af_patch_sound_dirty(void){return dirty;}

static void select_pattern(unsigned n){
 if(n==edit)return;
 hx_capture();edit=n;apply(n);dirty=1;
}
static void song_length(int d){
 length=clip((int)length+d,1,8);
 if(order_cursor>=length)order_cursor=length-1;
}
static void row_start(void){
 /* A key release must not cut a later sequencer hit on the same channel. */
 for(unsigned c=0;c<CHANNELS;c++)if(patterns[active].row[position][c].note)keys[c]=0;
 fe_row(active,position,frames());
}
static void advance(void){
 position=(position+1)%64;
 if(!position&&song){slot=(slot+1)%length;select_pattern(order[slot]);}
 row_start();
}
void af_reset_controls(void){shift=pad_changed=0;pressed=16;}
void af_release(void){
 playing=elapsed=position=ticks=0;
 fe_reset();clear(keys,sizeof keys);
}
static void start(void){
 af_release();slot=0;if(song)select_pattern(order[0]);playing=1;row_start();
}
void af_init(void){
 view=V_HOME;edit=active=channel=position=page=shift=cursor=0;
 global=visual=sample=dirty=hold=armed=preset=slot=song=midi=chase=0;clock_seen=clock_period=0;
 length=4;order_cursor=0;master=100;oct=4;pressed=16;
 fe_init();vf_fx_init();af_visual_reset();af_patch_reset();
 for(unsigned i=0;i<8;i++){order[i]=i;generate(patterns+i,i);}
 af_release();apply(0);
}
void af_render_q15(int32_t*out,unsigned n){
 while(n){
  unsigned step=frames(),take=n>32?32:n;
  if(playing&&!chase&&elapsed>=step){elapsed=0;advance();step=frames();}
  if(playing&&!chase&&take>step-elapsed)take=step-elapsed;
  if(chase&&clock_age<FE_RATE)clock_age+=take;
  fe_render(out,take);
  vf_fx_process(out,take,patterns[active].tempo);
  for(unsigned i=0;i<take*2;i++)out[i]=out[i]*(int)master/127;
  af_visual_capture(out,take);
  if(playing){elapsed+=take;if(chase&&elapsed>=step)elapsed=step-1;}
  out+=2*take;n-=take;
 }
}
void af_render(unsigned n){
 int32_t temp[64];if(n>256)n=256;
 for(unsigned at=0;at<n;){unsigned m=n-at>32?32:n-at;af_render_q15(temp,m);
 for(unsigned i=0;i<m*2;i++)output[2*at+i]=temp[i]/32768.f;
 at+=m;}
}
float*af_output(void){return output;}
unsigned af_voice_count(void){return fe_count();}
const int16_t*af_visual_data(void){return tlbx_visual_data();}
const uint16_t*af_visual_bins(void){return tlbx_visual_bins();}
unsigned af_midi_channel(void){return midi;}
int af_octave(void){return (int)oct-4;}
static void note(unsigned n,unsigned v){
 if(n>127)return;
 if(!v){
  for(unsigned c=0;c<4;c++)if(keys[c]==n+1){if(!hold)fe_off(c);keys[c]=0;}
  return;
 }
 keys[channel]=n+1;
 fe_preview(channel,n,sample+1,v>127?100:v*100/127);
 if(view==V_SEQUENCE&&(pressed<16||armed)){
  pad_changed=1;
  unsigned r=pressed<16?cursor:playing?position:cursor;
  Cell*a=&PAT.row[r][channel];a->note=n+1;a->inst=sample+1;a->vel=1+clip(v*100/127,1,100);dirty=1;
  if(!playing&&pressed==16){cursor=(cursor+1)%64;page=cursor/16;}
 }
}
void af_key(unsigned n,unsigned v){if(n<128)note(clip((int)n+12*af_octave(),0,127),v);}
void af_midi(unsigned s,unsigned n,unsigned v){
 if(s>=248){
  if(!chase)return;
  if(s==250)start();
  if(s==252){playing=0;clock_seen=0;fe_reset();clear(keys,sizeof keys);}
  if(s==248){
   if(clock_seen&&clock_age>=FE_RATE/160&&clock_age<=FE_RATE/10)clock_period=clock_age;
   clock_age=0;clock_seen=1;
  }
  if(s==251)playing=1;
  if(s==248&&playing&&++ticks>=6){ticks=elapsed=0;advance();}
  return;
 }
 if(n>127||v>127)return;
 if((s&240)==144||(s&240)==128)note(n,(s&240)==144?v:0);
 if((s&240)==176&&n==123){fe_reset();clear(keys,sizeof keys);}
}
unsigned vf_setting(unsigned i){return i==1?hold:i==5?master:0;}
int vf_set_setting(unsigned i,unsigned v){
 if(i==1&&v<2)hold=v;
 else if(i==5&&v<128)master=v;
 else return 0;
 return 1;
}
float vf_get(unsigned i){return i<6?((uint8_t*)&PAT.tone[sample])[i]:0;}
float vf_meta(unsigned i,unsigned k){return k==1?(i==5?48:100):k==2?1:0;}
const char*vf_label(unsigned i){return i<6?tone_names[i]:"";}
unsigned vf_knob(unsigned k){return k?k-1:6;}
int vf_set(unsigned i,float v){
 if(i>=6||!(v>=0&&v<=vf_meta(i,1)))return 0;
 ((uint8_t*)&PAT.tone[sample])[i]=(uint8_t)v;dirty=1;return 1;
}
int td_analog_motion(unsigned v,unsigned a){return v+4<=a||a+4<=v?(int)v:-1;}
void af_fader(unsigned f,unsigned v){
 if(f<4&&v<128){PAT.volume[f]=v*100/127;dirty=1;}
}
void af_wheel(unsigned i,int v){if(i==1)vf_set(4,clip(v,0,127)*100/127);}
static void select_view(unsigned v){view=v;pressed=16;if(v==V_GLOBAL)global=0;}
void af_button(unsigned b,int down,unsigned ms){
 (void)ms;
 if(b==AC_SHIFT){shift=!!down;return;}
 if(!down)return;
 if(b==AC_PLAY){if(playing)af_release();else start();return;}
 if(af_patch_button(&view,b,shift))return;
 if(b==AC_REC){armed^=1;select_view(V_SEQUENCE);}
 if(b==AC_SEQ)select_view(V_SEQUENCE);
 if(b==AC_PARA&&!shift)select_view(V_SOUND);
 if(b==AC_GLOBE)select_view(shift||view==V_GLOBAL?V_HOME:V_GLOBAL);
 if(b==AC_FX&&!shift)select_view(V_FX);
 if(b==AC_REPEAT&&shift)hold^=1;
 int d=b==AC_LEFT||b==AC_OCT_DOWN?-1:1;
 if(b==AC_OCT_UP||b==AC_OCT_DOWN)oct=clip((int)oct+d,0,7);
 if(b==AC_LEFT||b==AC_RIGHT){
  if(view==V_SEQUENCE){
   if(shift){channel=(channel+4+d)%4;pressed=16;}
   else{page=(page+4+d)%4;cursor=page*16+cursor%16;pressed=16;}
  }else if(view==V_GLOBAL)global=(global+6+d)%6;
  else if(view==AC_VIEW_VIS)visual=(visual+3+d)%3;
  else if(view==V_SOUND)sample=(sample+16+d)%16;
 }
}
void af_pad(unsigned p,int down){
 if(p>=16)return;
 if(!down){
  if(p==pressed){
   if(!pad_changed&&view==V_SEQUENCE){
    if(!CELL.note){CELL.note=61;CELL.inst=sample+1;}
    else clear(&CELL,sizeof CELL);
    dirty=1;
   }
   pressed=16;
  }
  return;
 }
 if(shift||view==V_HOME){
  static const unsigned dest[]={V_SOUND,V_SEQUENCE,V_SOUND,V_MIXER,99,99,99,99,9,V_GLOBAL,99,99,V_FX,99,99,AC_VIEW_VIS};
  if(!shift&&p==6)select_view(V_MIXER);
  else if(!shift&&p==7)select_view(V_SEQUENCE);
  else if(p==8)af_patch_button(&view,AC_PATCH,0);
  else if(dest[p]!=99)select_view(dest[p]);
  return;
 }
 if(af_patch_pad(&view,p))return;
 if(view==V_SEQUENCE){
  cursor=page*16+p;pressed=p;
  /* Defer toggling until release to preserve existing notes during edits. */
  pad_changed=0;
 }else if(view==V_SOUND){sample=p;fe_preview(channel,60,p+1,90);}
}
static int move(int v,int d,int lo,int hi){return clip(v+d,lo,hi);}
void af_encoder(unsigned k,int d){
 if(k>=8||!d)return;
 d=clip(d,-256,256);
 if(af_patch_encoder(view,k,d))return;
 if(view==V_SEQUENCE){
  if(pressed<16||shift){
   pad_changed=1;
   int v=move(hx_cell(cursor,channel,k),d,0,maximum(&CELL,k));
   hx_write(cursor,channel,k,v);
  }else if(!k)channel=move(channel,d,0,3);
  else if(k==1){cursor=move(cursor,d,0,63);page=cursor/16;}
  else if(k==2)sample=move(sample,d,0,15);
  else if(k==3)select_pattern(move(edit,d,0,7));
  else if(k==4){PAT.tempo=move(PAT.tempo,d,40,240);dirty=1;}
  else if(k==5)song=d>0;
  else if(k==6)song_length(d);
  else order[order_cursor]=move(order[order_cursor],d,0,7);
 }else if(view==V_SOUND){
  if(!k)sample=move(sample,d,0,15);
  else if(k<7)vf_set(k-1,move(vf_get(k-1),d,0,vf_meta(k-1,1)));
  else channel=move(channel,d,0,3);
 }else if(view==V_MIXER&&k<4){PAT.volume[k]=move(PAT.volume[k],d,0,100);dirty=1;}
 else if(view==V_FX&&k<6){vf_fx_set(k,move(vf_fx_get(k),d,k==5?-64:0,k==5?63:127));dirty=1;}
 else if(view==V_GLOBAL){
  if(global==0){
   if(!k)master=move(master,d,0,127);
  }else if(global==1&&k==0){PAT.tempo=move(PAT.tempo,d,40,240);dirty=1;}
  else if(global==2){
   if(k==0)select_pattern(move(edit,d,0,7));
   if(k==1)song=d>0;
   if(k==2)song_length(d);
   if(k==3)order_cursor=move(order_cursor,d,0,length-1);
   if(k==4)order[order_cursor]=move(order[order_cursor],d,0,7);
  }else if(global==3){
   if(k==0)midi=move(midi,d,0,15);
   if(k==1){chase=d>0;ticks=clock_period=clock_seen=0;}
  }
 }
}

unsigned af_control_get(unsigned i){
 unsigned values[]={view,channel,page,shift,playing,position,global,armed,edit,cursor,sample,
                    pressed<16,0,PAT.volume[0],PAT.volume[1],PAT.volume[2],PAT.volume[3]};
 return i<sizeof values/sizeof *values?values[i]:0;
}
unsigned af_pad_lights(unsigned ms){
 unsigned m=0;if(af_patch_lights(view,ms,&m))return m;
 if(shift||view==V_HOME)return (shift?0x930e:0x93c1);
 if(view==V_SOUND)return 1u<<sample;
 for(unsigned i=0;i<16;i++){
  if(PAT.row[page*16+i][channel].note!=0)m|=1u<<i;
 }
 if(view==V_SEQUENCE&&playing&&position/16==page)m^=1u<<(position%16);
 return m;
}
unsigned af_button_lights(void){return (armed<<17)|(playing<<16)|(shift<<11)|(hold<<7);}
void af_hardware_metrics(unsigned a,unsigned b){cpu=a;late=b;}
void af_hardware_profile(unsigned a,unsigned b,unsigned c){(void)a;(void)b;(void)c;}
void af_hardware_worker(unsigned a,unsigned b,unsigned c){(void)a;(void)b;(void)c;}
void af_hardware_overload(const uint32_t*x){copy(overload,x,sizeof overload);}
static void row(unsigned i,const char*name,int v,int top){
 char s[16];ui_format(s,v);ui_row(i,name,s,v,0,top);
}
static void note_text(char*s,unsigned n){
 if(n==0||n==129){s[0]=n?'O':'-';s[1]=n?'F':'-';s[2]=s[1];}
 else{n--;s[0]="CCDDEFFGGAAB"[n%12];s[1]="-#-#--#-#-#-"[n%12];s[2]=n<12?'-':'0'+n/12-1;}
 s[3]=0;
}
static void tracker(void){
 if(pressed<16||shift){
  for(unsigned i=0;i<8;i++){
   unsigned v=hx_cell(cursor,channel,i);char s[16];ui_format(s,v);
   if(i==0)note_text(s,v);
   if(i==2||i==3){if(v)ui_format(s,v-1);else{s[0]='-';s[1]=0;}}
   if((i==5||i==7)&&CELL.cmd[(i-5)/2]==MICRO)ui_format(s,(int)v-99);
   ui_row(i,fields[i],i==4||i==6?commands[v]:s,v,0,maximum(&CELL,i)+1);
  }
  ui_text(8,190,224,UI_ORANGE,"ROW");ui_number(60,190,32,UI_INK,cursor+1);return;
 }
 for(unsigned j=0;j<8;j++){
  unsigned r=(cursor+61+j)%64,y=30+18*j;
  if(r==cursor)ui_rect(4,y-2,231,17,UI_DEEP);
  ui_number(6,y,24,r==position&&playing?UI_ORANGE:UI_MUTED,r+1);
  for(unsigned c=0;c<4;c++){
   char s[4];Cell*a=&PAT.row[r][c];note_text(s,a->note);
   ui_text(40+c*50,y,36,c==channel?UI_ORANGE:UI_INK,s);
   if(a->inst)ui_rect(78+c*50,y+3,5,7,UI_PURPLE);
  }
 }
 ui_text(6,178,56,UI_MUTED,"PAT");ui_number(36,178,24,UI_INK,edit+1);
 ui_text(60,178,42,UI_MUTED,"INST");ui_number(100,178,24,UI_INK,sample+1);
 ui_text(126,178,96,UI_INK,fe_sample_name(sample));
 ui_text(6,200,228,UI_MUTED,"HOLD PAD + K1-K8");
}
void af_draw(void){
 if(af_patch_draw(view,playing))return;
 const char*title=view==V_HOME?"HEXR":view==V_SOUND?"INSTRUMENT":view==V_SEQUENCE?"TRACKER":
 view==V_FX?"EFFECTS":view==V_MIXER?"MIXER":view==AC_VIEW_VIS?"SCOPE":
 ((const char*[]){"AUDIO","TIMING","SONG","MIDI","OVERLOAD","ABOUT"})[global];
 ui_begin();ui_header(title,UI_INK,view==V_SEQUENCE?(int)channel:-1,view==V_SEQUENCE?(int)page:-1);
 if(dirty)ui_text(136,4,10,UI_ORANGE,"*");
 if(view==V_SEQUENCE)tracker();
 else if(view==V_SOUND){
  ui_row(0,"SAMPLE",fe_sample_name(sample),sample,0,15);
  for(unsigned i=0;i<6;i++)row(i+1,tone_names[i],(int)vf_get(i)-(i==5?24:0),vf_meta(i,1));
  row(7,"CHANNEL",channel+1,4);
 }else if(view==V_GLOBAL){
  if(!global){
   row(0,"MASTER",master,127);row(1,"VOICES",fe_count(),4);
   row(4,"CPU %",cpu,100);row(5,"LATE",late,100);
  }else if(global==1)row(0,"BPM",PAT.tempo,240);
  else if(global==2){
   row(0,"PATTERN",edit+1,8);row(1,"SONG",song,1);row(2,"LENGTH",length,8);
   row(3,"EDIT ORDER",order_cursor+1,8);row(4,"PLAY PAT",order[order_cursor]+1,8);
   row(5,"NOW PLAYING",playing&&song?slot+1:0,8);
  }else if(global==3){row(0,"OUT CHANNEL",midi+1,16);row(1,"EXT CLOCK",chase,1);}
  else if(global==5){
   ui_text(8,40,224,UI_ORANGE,"TLBX-1 HEXR");
   ui_text(8,60,224,UI_INK,"VERSION " TLBX_VERSION);
   ui_text(8,80,224,UI_INK,"ID SMK-37_988");
  }else for(unsigned i=0;i<8;i++)row(i,((const char*[]){"TOTAL US","RENDER US","SCAN US","USB US","OTHER US","VOICES","LIMIT US","SCAN IRQ"})[i],overload[i],1000);
 }else if(view==AC_VIEW_VIS){af_visual_prepare(visual);ui_plot(visual,8,40,224,164,UI_PURPLE);}
 else if(view==V_FX){for(unsigned i=0;i<6;i++)row(i,fxnames[i],vf_fx_get(i),127);}
 else if(view==V_MIXER){
  for(unsigned i=0;i<4;i++)row(i,((const char*[]){"CH 1","CH 2","CH 3","CH 4"})[i],PAT.volume[i],100);
 }else{
  const char*lines[]={"01 INSTRUMENT","07 MIXER","08 TRACKER","09 PATTERNS","10 GLOBAL","13 FX","16 VISUALIZER"};
  for(unsigned i=0;i<7;i++)ui_text(10,32+i*20,220,UI_INK,lines[i]);
 }
 ui_text(6,UI_FOOT,64,playing?UI_ORANGE:UI_MUTED,playing?"PLAY":"STOP");
 ui_number(68,UI_FOOT,40,UI_INK,position+1);ui_number(120,UI_FOOT,40,UI_INK,PAT.tempo);
 ui_text(168,UI_FOOT,66,UI_ORANGE,armed?"REC":song?"SONG":"LOOP");
}
