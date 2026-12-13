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
 assert(n==47);pc_qa_init(&q);memcpy(before,ram,sizeof(ram));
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
 b(0x98dc,6);scene(0x4328c,2);b(0x9989,1);
 for(unsigned i=0;i<59;i++)assert(!pc_qa_frame(&q,ram,1));
 assert(pc_qa_frame(&q,ram,1)==3&&q.active&&q.phase==2);
 assert(r(0x9a26)==0x3d&&r(0x9a27)==0xb2&&r(0x9b02)==0&&r(0x9989)==0);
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
 scene(0x4447c,3);assert(pc_qa_frame(&q,ram,1)==3&&q.phase==5&&q.active);
 assert(r(0x9932)==0x12&&r(0x9933)==0x34); /* no camera jump: stream naturally */
 assert(r(0x872e)==0x28&&r(0x872f)==0); /* actual player repositioned, not replaced */
 scene(0x4447c,3);memcpy(before,ram,sizeof(ram));
 assert(!pc_qa_frame(&q,ram,1)&&!memcmp(before,ram,sizeof(ram)));
 scene(0x4447c,4);b(0x8a11,36);b(0x9995,1);
 assert(pc_qa_frame(&q,ram,1)==3&&q.phase==6&&r(0x8a11)==0&&r(0x9995)==0);
 assert(r(0x9932)==0x12&&r(0x9933)==0x34&&r(0x872e)==0x38&&r(0x872f)==0&&r(0x8730)==0x0a);
 scene(0x4447c,7);assert(!pc_qa_frame(&q,ram,1)&&q.active); /* wait for actual boss */
 b(0x7b35,16);assert(!pc_qa_frame(&q,ram,1)); /* invalid actor reference */
 b(0x7b35,4);b(0x8a11,36);b(0x8a99,20);assert(!pc_qa_frame(&q,ram,1));
 b(0x8a11,81);b(0x8a99,0);assert(!pc_qa_frame(&q,ram,1)); /* no dead/absent boss */
 b(0x8a99,128);memcpy(before,ram,sizeof(ram));
 assert(pc_qa_frame(&q,ram,1)==2&&!q.active&&strstr(q.status,"Bion Mart"));
 assert(!memcmp(before,ram,sizeof(ram))); /* arrival never damages a boss */
 assert(r(0x8811)==2&&r(0x8911)==3&&r(0x8798)==0x12&&r(0x8799)==0x34);
 assert(r(0x98e8)==0x12&&r(0x98e9)==0x34&&r(0x8109)==0x40);
 /* The intro projection fix applies to Mart interiors/storefront too. */
 for(unsigned target=25;target<=37;target+=12){
  for(unsigned character=1;character<=7;character++){
   b(0x8711,character);assert(pc_qa_request(&q,target,1,1));
   b(0x98dc,6);assert(pc_qa_frame(&q,ram,1)==1);
   b(0x98dc,6);scene(0x4328c,2);b(0x9989,1);
   for(unsigned i=0;i<59;i++)assert(!pc_qa_frame(&q,ram,1));
   assert(pc_qa_frame(&q,ram,1)==2&&r(0x9989)==0&&r(0x8711)==character);
   assert(r(0x8798)==0x12&&r(0x8799)==0x34&&r(0x8109)==0x40);
  }
 }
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
 for(unsigned i=0;i<3601;i++)assert(!pc_qa_frame(&q,ram,1));
 assert(!q.active&&strstr(q.status,"timed out"));
 /* Explicit Rondo setup never runs for a normal profile, menu, Arcade or a
    different stage. Only its prerequisite bytes and copied Arena bit change. */
 assert(pc_qa_trial(44)==PC_QA_TRIAL_RONDO&&pc_qa_trial(45)==PC_QA_TRIAL_ROYALE);
 assert(pc_qa_trial(46)==PC_QA_TRIAL_FUNICULUS&&!pc_qa_trial(3)&&!pc_qa_trial(999));
 assert(pc_qa_request(&q,44,0,1)&&q.difficulty==1);pc_qa_init(&q);
 b(0x98dc,6);b(0x98ec,0);b(0x98e2,24);b(0x8109,0xff);b(0x98f2,3);
 b(0x8044,0x5f);b(0x8045,0xaa);
 for(unsigned i=1;i<=7;i++){b(0x7069+i*32,0xa5);b(0x80aa+i*12,i);}
 memcpy(before,ram,sizeof(ram));
 assert(!pc_qa_prepare_trial(ram,PC_QA_TRIAL_RONDO,0)&&!memcmp(before,ram,sizeof(ram)));
 assert(!pc_qa_prepare_trial(ram,999,1)&&!memcmp(before,ram,sizeof(ram)));
 b(0x98ec,1);memcpy(before,ram,sizeof(ram));assert(!pc_qa_prepare_trial(ram,1,1)&&!memcmp(before,ram,sizeof(ram)));b(0x98ec,0);
 b(0x98dc,1);memcpy(before,ram,sizeof(ram));assert(!pc_qa_prepare_trial(ram,1,1)&&!memcmp(before,ram,sizeof(ram)));b(0x98dc,6);
 b(0x98e2,1);memcpy(before,ram,sizeof(ram));assert(!pc_qa_prepare_trial(ram,1,1)&&!memcmp(before,ram,sizeof(ram)));b(0x98e2,24);
 memcpy(before,ram,sizeof(ram));assert(pc_qa_prepare_trial(ram,1,1));
 assert(r(0x8109)==0xbf&&r(0x98f2)==3); /* clears, never grants Arena/ending */
 for(unsigned i=1;i<=7;i++)assert(r(0x7069+i*32)==(i<=2?0xa5:0xa4));
 assert(r(0x80a8+12)==1&&r(0x80a8+24)==3&&r(0x80aa+12)==3&&r(0x80aa+24)==3);
 for(unsigned a=0;a<65536;a++){
  unsigned logical=a^1u;int allowed=logical==0x8109||(logical>=0x8040&&logical<0x8044);
  for(unsigned i=1;i<=7;i++)allowed|=logical==0x7069+i*32;
  for(unsigned i=1;i<=2;i++)allowed|=logical==0x7072+i*32||logical==0x80a8+i*12||logical==0x80aa+i*12;
  assert(allowed||ram[a]==before[a]);
 }
 memcpy(before,ram,sizeof(ram));assert(pc_qa_prepare_trial(ram,2,1)&&!memcmp(before,ram,sizeof(ram)));
 assert(pc_qa_prepare_trial(ram,3,1)&&!memcmp(before,ram,sizeof(ram)));
 for(unsigned i=0;i<n;i++)if(d[i].scene){assert(d[i].stage>=1&&d[i].stage<=24&&d[i].scene>=0x39000&&d[i].scene<0x77000);}
 puts("PASS: isolated QA travel, Mart boss arena preparation, tribute interiors, gated Rondo prerequisites, route trials preserve RAM/HP");return 0;
}
