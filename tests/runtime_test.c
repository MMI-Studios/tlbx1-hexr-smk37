/* SPDX-License-Identifier: GPL-3.0-only */
#include "runtime.h"
#include "control.h"
#include "ram.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void press(unsigned b){af_button(b,1,0);af_button(b,0,0);}
static unsigned audio(unsigned blocks){
 unsigned audible=0;
 while(blocks--){
  af_render(128);
  for(unsigned i=0;i<256;i++){
   float s=af_output()[i];
   assert(s>=-1&&s<=1);
   if(s!=0)audible=1;
  }
 }
 return audible;
}
int main(void){
 af_init();
 for(unsigned i=0;i<64;i++){
  assert(af_patch_load(i));
  press(AC_PLAY);
  assert(audio(120));
  press(AC_PLAY);
  assert(af_patch_save(i));
  unsigned n=ram_patch(AF_PATCH_SAVE,i,af_patch_buffer(),af_patch_bytes());
  assert(n&&af_patch_complete(af_patch_request_id(),1,n));
 }
 assert(af_patch_load(64));
 unsigned n=ram_patch(AF_PATCH_LOAD,0,af_patch_buffer(),0);
 assert(n&&af_patch_complete(af_patch_request_id(),1,n));
 press(AC_SEQ);press(AC_PLAY);
 unsigned saved=hx_cell(0,0,0);
 af_pad(0,1);af_encoder(2,-10);af_pad(0,0);
 assert(saved&&hx_cell(0,0,0)==saved&&hx_cell(0,0,2)==86);
 assert(af_control_get(4));
 assert(!hx_write(64,0,0,1)&&!hx_write(0,4,1,1)&&!hx_write(0,0,4,8));
 assert(hx_write(1,0,0,61)&&hx_write(1,0,4,ROLL)&&hx_write(1,0,5,4));
 assert(hx_write(1,0,6,MICRO)&&hx_write(1,0,7,110));
 assert(hx_cell(1,1,4)!=ROLL);
 assert(audio(160)&&af_control_get(5)>0);
 press(AC_FX);press(AC_RIGHT);assert(af_control_get(0)==V_FX);af_encoder(0,1);
 assert(audio(200));af_draw();
 press(AC_PLAY);assert(!af_control_get(4));
 assert(af_patch_load(65));
 n=ram_patch(AF_PATCH_LOAD,1,af_patch_buffer(),0);
 af_patch_buffer()[9]^=1;
 assert(!af_patch_complete(af_patch_request_id(),1,n));
 assert(hx_cell(1,0,5)==4);
 unsigned char block[AF_PATCH_BYTES]={1};
 for(unsigned i=0;i<64;i++){
  unsigned old=ram_patch(AF_PATCH_LOAD,i,af_patch_buffer(),0);
  if(!ram_patch(AF_PATCH_SAVE,i,block,sizeof block)){
   assert(ram_patch(AF_PATCH_LOAD,i,block,0)==old);
   assert(!memcmp(block,af_patch_buffer(),old));break;
  }
 }
 puts("HexR audio, 64 factory patterns, live cells, FX and RAM storage passed");
 return 0;
}
