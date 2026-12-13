/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "pc_qa.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[65536],before[65536];
static void b(unsigned a,unsigned v){ram[a^1]=(uint8_t)v;}
static unsigned r(unsigned a){return ram[a^1];}
static void scene(unsigned value,unsigned step){b(0x9a24,value>>24);b(0x9a25,value>>16);b(0x9a26,value>>8);b(0x9a27,value);b(0x9b02,step);}
int main(void)
{
 PcQa q;size_t n;const PcQaDestination *d=pc_qa_destinations(&n);
 assert(n==44);pc_qa_init(&q);memcpy(before,ram,sizeof(ram));
 assert(!pc_qa_request(&q,1,0,0));assert(!pc_qa_request(&q,999,0,1));
 assert(!pc_qa_request(&q,1,4,1));
 assert(pc_qa_request(&q,1,2,1));assert(!pc_qa_frame(&q,ram,1));
 assert(!memcmp(before,ram,sizeof(ram))); /* no menu/demo mutation */
 b(0x9903,2);b(0x98dc,6);b(0x98e2,1);b(0x98ec,1);b(0x8711,1);
 memcpy(before,ram,sizeof(ram));assert(!pc_qa_frame(&q,ram,1));assert(!memcmp(before,ram,sizeof(ram)));
 b(0x98ec,0);b(0x98e8,0x12);b(0x98e9,0x34);b(0x8109,0x40);b(0x8798,0x12);b(0x8799,0x34);
 assert(pc_qa_frame(&q,ram,1)==1);assert(r(0x98dc)==17&&r(0x98e2)==2&&r(0x98ed)==3);
 assert(r(0x98e8)==0x12&&r(0x98e9)==0x34&&r(0x8109)==0x40); /* progress untouched */
 b(0x98dc,6);b(0x9a24,0);b(0x9a25,3);b(0x9a26,0xb0);b(0x9a27,0x5c);
 b(0x9a26,0x95);b(0x9a27,0x88);
 for(unsigned i=0;i<180;i++)assert(!pc_qa_frame(&q,ram,1));
 assert(q.frames==0);
 b(0x9a26,0xb0);b(0x9a27,0x5c);
 b(0x9903,4);b(0x8811,2);b(0x8911,3);b(0x8a11,74);b(0x8a99,40);
 b(0x98dc,17);for(unsigned i=0;i<30;i++)assert(!pc_qa_frame(&q,ram,1));assert(q.frames==0);b(0x98dc,6);
 for(unsigned i=0;i<59;i++)assert(!pc_qa_frame(&q,ram,1));
 assert(pc_qa_frame(&q,ram,1)==2);assert(r(0x9a25)==3&&r(0x9a26)==0xc4&&r(0x9a27)==0xa0&&r(0x9b02)==0);
 assert(r(0x8798)==0x12&&r(0x8799)==0x34&&r(0x98e8)==0x12&&r(0x98e9)==0x34);
 assert(r(0x8811)==2&&r(0x8911)==3&&r(0x8a11)==0&&r(0x8a99)==40);
 assert(!q.active&&strstr(q.status,"Intercom"));
 assert(pc_qa_request(&q,2,0,1));memcpy(before,ram,sizeof(ram));assert(!pc_qa_frame(&q,ram,0));
 assert(!q.active&&!memcmp(before,ram,sizeof(ram)));
 /* Mart must run the resource transition, not stop at the old approach or
    jump straight into the partial-map initializer. Preserve player data and
    flags at every intermediate boundary. */
 assert(d[3].scene==0x4447c&&pc_qa_request(&q,3,0,1));
 b(0x98dc,6);assert(pc_qa_frame(&q,ram,1)==1);
 b(0x98dc,6);scene(0x4328c,3);
 for(unsigned i=0;i<59;i++)assert(!pc_qa_frame(&q,ram,1));
 assert(pc_qa_frame(&q,ram,1)==3&&q.active&&q.phase==2);
 assert(r(0x9a26)==0x3d&&r(0x9a27)==0xb2&&r(0x9b02)==0);
 scene(0x43db2,2);memcpy(before,ram,sizeof(ram));
 assert(!pc_qa_frame(&q,ram,1)&&!memcmp(before,ram,sizeof(ram)));
 scene(0x43db2,3);b(0x9932,0x12);b(0x9933,0x34);b(0x9934,0x05);b(0x9935,0x60);
 b(0x8a11,74);b(0x9995,1);b(0x9b32,2);
 assert(pc_qa_frame(&q,ram,1)==3&&q.phase==3&&r(0x9b02)==12);
 assert(r(0x8a11)==0&&r(0x9995)==0&&r(0x9b32)==0);
 assert(r(0x99d4)==0x12&&r(0x99d5)==0x34&&r(0x99d9)==0x34&&r(0x99db)==0x60);
 scene(0x43db2,13);memcpy(before,ram,sizeof(ram));
 assert(!pc_qa_frame(&q,ram,1)&&!memcmp(before,ram,sizeof(ram)));
 scene(0x43db2,14);b(0x8a11,42);b(0x9995,1);
 assert(pc_qa_frame(&q,ram,1)==3&&q.phase==4&&r(0x8a11)==0&&r(0x9995)==0);
 scene(0x4447c,2);assert(!pc_qa_frame(&q,ram,1)&&q.active);
 scene(0x4447c,3);assert(pc_qa_frame(&q,ram,1)==2&&!q.active&&strstr(q.status,"Bion Mart"));
 assert(r(0x8811)==2&&r(0x8911)==3&&r(0x8798)==0x12&&r(0x8799)==0x34);
 assert(r(0x98e8)==0x12&&r(0x98e9)==0x34&&r(0x8109)==0x40);
 /* Both tribute interiors are now selectable; QA itself sets no entry bit. */
 assert(d[32].scene==0x4ec7e&&d[33].scene==0x5eb42);
 for(unsigned id=32;id<=33;id++){
  assert(pc_qa_request(&q,id,0,1));assert(pc_qa_frame(&q,ram,1)==1);
  b(0x98dc,6);scene(id==32?0x4d51c:0x5d74a,3);
  for(unsigned i=0;i<59;i++)assert(!pc_qa_frame(&q,ram,1));
  assert(pc_qa_frame(&q,ram,1)==2&&!q.active&&r(0x9b02)==0);
  assert(r(0x98e7)==0&&r(0x98e8)==0x12&&r(0x98e9)==0x34);
 }
 assert(pc_qa_request(&q,3,0,1));assert(pc_qa_frame(&q,ram,1)==1);
 b(0x98dc,6);scene(0x39588,3);
 for(unsigned i=0;i<1801;i++)assert(!pc_qa_frame(&q,ram,1));
 assert(!q.active&&strstr(q.status,"timed out"));
 for(unsigned i=0;i<n;i++)if(d[i].scene){assert(d[i].stage>=1&&d[i].stage<=24&&d[i].scene>=0x39000&&d[i].scene<0x77000);}
 puts("PASS: isolated QA travel, invalid targets, Original-only gate, staged loading, no actor health/progress mutation");return 0;
}
