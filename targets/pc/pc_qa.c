/* SPDX-License-Identifier: GPL-3.0-or-later
 * Launcher and achievement QA: Cappuccin0PT.
 * Addresses are interface facts from the supported image, not ROM contents.
 * Scenes run the game's own initializers. Bion Mart also needs its transition.
 */
#include "pc_qa.h"
#include <stdio.h>
#include <string.h>
#define B(n,name,scene) {name,"Defeat the encounter, then wait for successful results.",PC_QA_BOSSES,n,n-1,scene}
static const PcQaDestination destinations[]={
 B(1,"Block 888",0x03a28c),B(2,"Intercom",0x03c4a0),B(3,"MTS",0x0408ac),
 {"Bion Mart","Wait for the arena preparation, then defeat the live boss. No walking through the earlier segment is needed.",PC_QA_BOSSES,4,3,0x04447c},B(5,"Roof-Top",0x0464b0),B(6,"Police HQ",0x049e96),
 B(7,"Ice Factory",0x04bea6),B(8,"Reformatory",0x04e222),B(9,"Sanophix PU",0x051622),
 B(10,"Central Park",0x053bd6),B(11,"Green Cross",0x056e00),B(12,"The Docks",0x0596e6),
 B(13,"Golden Of Seas / Pang",0x05c9c0),B(14,"Deep Storage",0x05e2de),B(15,"Aquaworld",0x060240),
 B(16,"Blue Bar",0x062ae0),B(17,"Powder-Zone",0x063fb8),B(18,"Bhopal B-2",0x066792),
 B(19,"Juvenium",0x0686fe),B(20,"Sky Spa",0x06b5c4),B(21,"Digniti KTV",0x06d620),
 B(22,"The Vault",0x06fa64),B(23,"Sanophix Labs",0x07388a),B(24,"The Solarium",0x0762a4),
 {"Block 888: inside secret room","Direct interior test. Move after arrival; existing save flags remain historical.",PC_QA_SECRETS,1,0,0x03aa64},
 {"Bion Mart: inside secret room","Direct interior test. Move after arrival; existing save flags remain historical.",PC_QA_SECRETS,4,3,0x044c76},
 {"Roof-Top: inside secret room","Direct interior test. Move after arrival; existing save flags remain historical.",PC_QA_SECRETS,5,4,0x04758e},
 {"Police HQ: inside secret room","Direct interior test. Move after arrival; existing save flags remain historical.",PC_QA_SECRETS,6,5,0x0498b4},
 {"Central Park: inside secret room","Direct interior test. Move after arrival; existing save flags remain historical.",PC_QA_SECRETS,10,9,0x05566e},
 {"Aquaworld: inside secret room","Direct interior test. Move after arrival; existing save flags remain historical.",PC_QA_SECRETS,15,14,0x061102},
 {"Juvenium: inside secret room","Direct interior test. Move after arrival; existing save flags remain historical.",PC_QA_SECRETS,19,18,0x06942a},
 {"Digniti KTV: inside secret room","Direct interior test. Move after arrival; existing save flags remain historical.",PC_QA_SECRETS,21,20,0x06d234},
 {"Streets of Nostalgia: inside secret area","Direct Reformatory tribute-area test. Move after arrival; existing save flags remain historical.",PC_QA_SECRETS,8,7,0x04ec7e},
 {"Forgotten Desert: inside secret area","Direct Deep Storage tribute-area test. Move after arrival; existing save flags remain historical.",PC_QA_SECRETS,14,13,0x05eb42},
 {"L.Ektra encounter","Defeat L.Ektra for a NEW recruitment flag. Old save flags are not reset.",PC_QA_RECRUITS,17,5,0x06435a},
 {"Ba Ba encounter","Defeat Ba Ba for a NEW recruitment flag. Old save flags are not reset.",PC_QA_RECRUITS,12,7,0x05a556},
 {"Block 888: stairs segment","Break the door by the stairs and ENTER it. This loads the segment outside the secret room.",PC_QA_SECRETS,1,0,0x039cd4},
 {"Bion Mart: storefront segment","Find the discount storefront and enter it; the entrance still needs a live test.",PC_QA_SECRETS,4,3,0x043db2},
 {"Roof-Top: ladder segment","Break the X-marked pillar and climb the ladder; verify the entrance in play.",PC_QA_SECRETS,5,4,0x0464b0},
 {"Police HQ: entrance segment","Find the breakable hidden-room door. This is a search segment, not a room-entry award.",PC_QA_SECRETS,6,5,0x048582},
 {"Central Park: wall / sax segment","Find the X/Dead! wall or meet the saxophonist. His survival challenge still needs the stage clear.",PC_QA_SECRETS,10,9,0x053198},
 {"Aquaworld: glass segment","Find and break the floor glass, then descend. Verify the entrance in play.",PC_QA_SECRETS,15,14,0x05f324},
 {"Juvenium: first hallway","Find and enter the hidden ward. Verify the entrance in play.",PC_QA_SECRETS,19,18,0x06765a},
 {"Digniti KTV: VIP segment","Find and enter the VIP doorway. Verify the entrance in play.",PC_QA_SECRETS,21,20,0x06c5de},
 {"Rondo: simulated prerequisites","QA save only: Low/Underground thrones and missions prepared, Arena cleared. Defeat Solarium on Hard or above.",PC_QA_FINAL_TRIALS,24,23,0x0762a4},
 {"Royale A: simulated route history","Earlier route history is simulated. Defeat Solarium; this tests the final detector, not the complete route.",PC_QA_FINAL_TRIALS,24,23,0x0762a4},
 {"Funiculus: simulated route history","Earlier route history is simulated. Defeat Solarium; this tests the final detector, not the complete route.",PC_QA_FINAL_TRIALS,24,23,0x0762a4}
};
#undef B
const PcQaDestination *pc_qa_destinations(size_t *n){*n=sizeof(destinations)/sizeof(*destinations);return destinations;}
static unsigned rb(const uint8_t *ram,unsigned a){return ram[a^1u];}
static unsigned rw(const uint8_t *ram,unsigned a){return rb(ram,a)*256u+rb(ram,a+1);}
static void wb(uint8_t *ram,unsigned a,unsigned v){ram[a^1u]=(uint8_t)v;}
static void ww(uint8_t *ram,unsigned a,unsigned v){wb(ram,a,v>>8);wb(ram,a+1,v);}
unsigned pc_qa_trial(unsigned destination)
{
    return destination>=44 && destination<=46 ? destination-43 : PC_QA_TRIAL_NONE;
}
int pc_qa_prepare_trial(uint8_t ram[65536],unsigned trial,int isolated)
{
    if(!ram || !isolated || trial<PC_QA_TRIAL_RONDO || trial>PC_QA_TRIAL_FUNICULUS ||
       rb(ram,0x98dc)!=6 || rb(ram,0x98ec)!=0 || rb(ram,0x98e2)!=24)return 0;
    if(trial==PC_QA_TRIAL_RONDO){
        if(rw(ram,0x8044)!=0x5faau)return 0;
        /* These are simulated prerequisite facts, not an earned throne or
           Arena unlock. Only the already-isolated test copy may be changed. */
        for(unsigned i=1;i<=7;i++){
            unsigned throne=0x7068+i*32;
            wb(ram,throne+1,rb(ram,throne+1)&~1u);
        }
        for(unsigned i=1;i<=2;i++){
            unsigned type=i==1?1:3, throne=0x7068+i*32, record=0x80a8+i*12;
            wb(ram,throne+1,rb(ram,throne+1)|1u);wb(ram,throne+10,type);
            wb(ram,record,type);wb(ram,record+2,3);
        }
        wb(ram,0x8109,rb(ram,0x8109)&~0x40u);
        /* Current-save header: sum and XOR of the following 126 big-endian
           words. Keep the isolated prepared record valid for normal results. */
        unsigned sum=0,parity=0;
        for(unsigned a=0x8044;a<0x8140;a+=2){unsigned word=rw(ram,a);sum+=word;parity^=word;}
        ww(ram,0x8040,sum);ww(ram,0x8042,parity);
    }
    return 1;
}
static void retire_room(uint8_t *ram)
{
    /* Preserve all actual player slots, HP, inventory and save/world flags. */
    unsigned first=rb(ram,0x9903);if(first<2||first>4)first=4;
    for(unsigned k=first;k<=15;k++){
        unsigned a=0x8610+k*256;
        ww(ram,a,0);ww(ram,a+72,0);ww(ram,a+76,0);
        ww(ram,a+118,rw(ram,a+118)&~1u);
    }
    ww(ram,0x9994,0);wb(ram,0x9b32,0);wb(ram,0x9b33,0);
    for(unsigned a=0x7b02;a<=0x7b36;a+=2)ww(ram,a,0);
}
/* Only the isolated Mart boss shortcut uses these two intermediate landings.
   The game still loads each map/resource and runs the final encounter script.
   Do not copy a player state, HP, boss damage or completion flags. */
static void place_mart_players(uint8_t *ram,unsigned x,unsigned y)
{
    unsigned first=rb(ram,0x9903);if(first<2||first>4)first=4;
    for(unsigned k=1;k<first;k++){
        unsigned a=0x8610+k*256,id=rw(ram,a);
        if(id>=1 && id<=7){ww(ram,a+30,(x+16*(k-1))*8);ww(ram,a+32,y*8);}
    }
}
static int mart_boss_ready(const uint8_t *ram)
{
    for(unsigned ref=0x7b34;ref<=0x7b36;ref+=2){
        unsigned slot=rw(ram,ref);if(slot<1||slot>15)continue;
        unsigned a=0x8610+slot*256,id=rw(ram,a);
        if((id==81||id==82) && (int16_t)rw(ram,a+136)>0)return 1;
    }
    return 0;
}
static int finish(PcQa *q,const PcQaDestination *d)
{
    unsigned trial=pc_qa_trial(q->destination);
    q->active=0;
    snprintf(q->status,sizeof(q->status),trial?"SIMULATED PREREQUISITES: %s. Defeat Solarium to test the final condition.":"%s - play the encounter. Teleported QA trial.",d->name);
    return 2;
}
void pc_qa_init(PcQa *q){memset(q,0,sizeof(*q));}
int pc_qa_request(PcQa *q,unsigned destination,unsigned difficulty,int isolated)
{
    if(!isolated || destination>=sizeof(destinations)/sizeof(*destinations) ||
       !destinations[destination].scene || difficulty>3)return 0;
    if(pc_qa_trial(destination) && difficulty==0)difficulty=1;
    q->active=1;q->phase=q->frames=q->age=0;q->destination=destination;q->difficulty=difficulty;
    snprintf(q->status,sizeof(q->status),"Queued: %s. Start Original Mode and choose your character.",destinations[destination].name);
    return 1;
}
int pc_qa_frame(PcQa *q,uint8_t ram[65536],int isolated)
{
    const PcQaDestination *d;
    unsigned state,stage,mode,player=0;
    uint32_t scene;
    if(!q->active)return 0;
    if(!isolated){q->active=0;snprintf(q->status,sizeof(q->status),"Travel requires the isolated assisted-test profile.");return 0;}
    d=&destinations[q->destination];state=rb(ram,0x98dc);stage=rb(ram,0x98e2);mode=rb(ram,0x98ec);
    for(unsigned i=1;i<=3;i++)player|=rw(ram,0x8610+i*256);
    if(!q->phase){
        /* Don't convert Arcade/demo/title into Original Mode or invent a player.
           Only an actual live Original game can start this transition. */
        if(state!=6 || mode!=0 || !player || !stage || stage>24)return 0;
        if(pc_qa_trial(q->destination)==PC_QA_TRIAL_RONDO && rw(ram,0x8044)!=0x5faau){
            q->active=0;snprintf(q->status,sizeof(q->status),"Rondo trial needs a valid Original Mode save slot. Select one and try again.");return 0;
        }
        wb(ram,0x98e2,d->stage);ww(ram,0x98e4,d->stage-1);
        wb(ram,0x98ed,q->difficulty+1);wb(ram,0x9985,q->difficulty+1);
        wb(ram,0x98dc,17);q->phase=1;q->frames=0;
        snprintf(q->status,sizeof(q->status),"Loading stage: %s...",d->name);return 1;
    }
    if(++q->age>(q->destination==3?3600u:1800u)){q->active=0;snprintf(q->status,sizeof(q->status),"Travel timed out. Resume normal play or choose another target.");return 0;}
    if(state!=6 || stage!=d->stage || mode!=0 || !player)return 0;
    scene=(rw(ram,0x9a24)<<16)|rw(ram,0x9a26);
    /* The final Mart scene only replaces part of the map. Its preceding
       transition loads the additional graphics; skipping that work corrupts
       scenery and sprites. Wait for the street initializer/scripted walk,
       skip its fight gates in QA, and let the game finish the actual scenery
       transition. Do not copy VRAM, award a clear or write progress flags. */
    if(q->phase==2){
        if(scene==0x043db2 && rb(ram,0x9b02)==3){
            retire_room(ram);
            /* Complete only the skipped street camera gate at its current
               position. The final room initializer installs its own bounds. */
            ww(ram,0x99d4,rw(ram,0x9932));ww(ram,0x99d8,rw(ram,0x9932));
            ww(ram,0x99d6,rw(ram,0x9934));ww(ram,0x99da,rw(ram,0x9934));
            wb(ram,0x9b02,12);q->phase=3;return 3;
        }
        return 0;
    }
    if(q->phase==3){
        if(scene==0x043db2 && rb(ram,0x9b02)==14){
            /* Resource loading and the transition's object setup completed.
               Retire those approach objects before the final room begins. */
            retire_room(ram);q->phase=4;return 3;
        }
        return 0;
    }
    if(q->phase==4){
        if(scene==d->scene && rb(ram,0x9b02)==3){
            /* Skip approach waves; let normal tracking stream the camera/map. */
            retire_room(ram);
            place_mart_players(ram,1280,240);
            q->phase=5;return 3;
        }
        return 0;
    }
    if(q->phase==5){
        if(scene==d->scene && rb(ram,0x9b02)==4){
            /* The game has installed the arena bounds. Reposition the real
               players inside them, then let its resource/cutscene steps run. */
            retire_room(ram);
            place_mart_players(ram,1792,320);
            q->phase=6;return 3;
        }
        return 0;
    }
    if(q->phase==6){
        if(scene==d->scene && rb(ram,0x9b02)==7 && mart_boss_ready(ram))return finish(q,d);
        return 0;
    }
    static const uint32_t entries[]={0x39588,0x3b05c,0x3ec06,0x4328c,0x45552,0x47e1c,0x4b1f8,0x4d51c,0x4f3f6,0x5248a,0x561dc,0x579f4,0x5aff2,0x5d74a,0x5f324,0x61858,0x633e6,0x64e92,0x6765a,0x69800,0x6c0c2,0x6e224,0x71c40,0x73f28,0x76a00};
    if(scene>=entries[d->stage-1] && scene<entries[d->stage] && ++q->frames>=60){
        retire_room(ram);
        /* Stage 4 starts with an isometric intro projection. Its normal intro
           exit clears this byte; QA skips that exit. Every Mart destination
           must restore normal actor projection before its room initializes. */
        if(d->stage==4)wb(ram,0x9989,0);
        uint32_t target=q->destination==3?0x043db2:d->scene;
        ww(ram,0x98e4,d->section);ww(ram,0x9a24,target>>16);ww(ram,0x9a26,target);
        wb(ram,0x9b02,0);ww(ram,0x7b34,0);ww(ram,0x7b36,0);
        if(q->destination==3){
            q->phase=2;
            snprintf(q->status,sizeof(q->status),"Bion Mart: preparing the boss arena...");return 3;
        }
        if(pc_qa_trial(q->destination) && !pc_qa_prepare_trial(ram,pc_qa_trial(q->destination),1)){
            q->active=0;snprintf(q->status,sizeof(q->status),"Trial prerequisites could not be prepared. Choose a valid Original save slot.");return 0;
        }
        return finish(q,d);
    }
    return 0;
}
