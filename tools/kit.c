/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdio.h>
#include "../src/engine.h"
#define LENGTH 4096
static int8_t kit[SAMPLES][LENGTH];
static uint32_t rng;
static unsigned random8(void){rng=rng*1664525u+1013904223u;return rng>>24;}
static float tri(float p){p-= (int)p;return p<.5f?4*p-1:3-4*p;}

int main(void){
 rng=987654;
 for(unsigned k=0;k<SAMPLES;k++){
  float phase=0;
  for(unsigned i=0;i<LENGTH;i++){
   float t=i*(1.f/LENGTH),a=1-t,noise=(int)random8()/128.f-1;
   float f=k<4?.005f:k==4?.011865f:k==8?.013f:.02373f;
   phase+=f+((k==0||k==8)?.045f/(1+i*.07f):0);
   float x=tri(phase),y=tri(phase*(1.5f+.08f*k));
   switch(k){
    case 0:x*=a;break;
    case 1:x=(.32f*tri(phase*3)+.68f*noise)*a*a;break;
    case 2:x=noise*a*a*a*a*a*a*a*a;break;
    case 3:x=tri(phase*11)*y*a*a;break;
    case 4:break;
    case 5:x=2*(phase-(int)phase)-1;break;
    case 6:x=.6f*x+.4f*tri(phase*3.51f);break;
    case 7:x=.5f*x+.3f*tri(2*phase)+.2f*tri(phase*3);break;
    case 8:x*=a*a;break;
    case 9:x=(.5f*noise+.5f*tri(phase*6))*a*a*a*a*a;break;
    case 10:x=noise*t*3;break;
    case 11:x=.6f*noise+.4f*tri(phase*13)*y;break;
    case 12:x=x>0?.8f:-.8f;break;
    case 13:x=.5f*x+.5f*y;break;
    case 14:x*=a*a*a;break;
    case 15:x=tri(phase+.25f*y);break;
   }
   kit[k][i]=(int8_t)(120*x*a);
  }
 }

 puts("const int8_t kit[SAMPLES][LENGTH]={");
 for(unsigned i=0;i<SAMPLES;i++){
  puts("{");
  for(unsigned j=0;j<LENGTH;j++)printf("%d,%s",kit[i][j],j%32==31?"\n":"");
  puts("},");
 }
 puts("};");
 return 0;
}
