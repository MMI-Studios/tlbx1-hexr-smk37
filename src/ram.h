/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "patch.h"
/* Hardware patches share fixed pages. Reserve capacity before replacing a
 * slot, including its existing pages in the count. Zero denotes free. */
enum { PAGES=320, PAGE_SIZE=256 };
static unsigned char pages[PAGES][PAGE_SIZE] __attribute__((section(".pool")));
static unsigned char owner[PAGES];
static unsigned short size[64];
static unsigned ram_patch(unsigned op,unsigned slot,unsigned char*data,unsigned n){
 if(slot>=64)return 0;
 unsigned id=slot+1;
 if(op==AF_PATCH_SAVE){
  if(!n||n>AF_PATCH_BYTES)return 0;
  unsigned available=0;
  for(unsigned i=0;i<PAGES;i++)if(!owner[i]||owner[i]==id)available+=PAGE_SIZE;
  if(n>available)return 0;
  unsigned j=0;
  for(unsigned i=0;i<PAGES;i++)if(!owner[i]||owner[i]==id){
   owner[i]=j<n?id:0;
   for(unsigned k=0;k<PAGE_SIZE&&j<n;k++)pages[i][k]=data[j++];
  }
  size[slot]=n;
  return n;
 }
 if(op!=AF_PATCH_LOAD)return 0;
 unsigned j=0;
 n=size[slot];
 for(unsigned i=0;i<PAGES&&j<n;i++)if(owner[i]==id)
  for(unsigned k=0;k<PAGE_SIZE&&j<n;k++)data[j++]=pages[i][k];
 return j==n?n:0;
}
