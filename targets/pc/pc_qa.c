/* SPDX-License-Identifier: GPL-3.0-or-later
 * Launcher and achievement QA: Cappuccin0PT.
 * Addresses are interface facts from the supported image, not ROM contents.
 * Each scene starts at step zero; the game initializes its own room/encounter.
 */
#include "pc_qa.h"
#include <stdio.h>
#include <string.h>
#define B(n,name,scene) {name,"Defeat the encounter, then wait for successful results.",PC_QA_BOSSES,n,n-1,scene}
static const PcQaDestination destinations[]={
 B(1,"Block 888",0x03a28c),B(2,"Intercom",0x03c4a0),B(3,"MTS",0x0408ac),
 B(4,"Bion Mart",0x04447c),B(5,"Roof-Top",0x0464b0),B(6,"Police HQ",0x049e96),
 B(7,"Ice Factory",0x04bea6),B(8,"Reformatory",0x04e222),B(9,"Sanophix PU",0x051622),
 B(10,"Central Park",0x053bd6),B(11,"Green Cross",0x056e00),B(12,"The Docks",0x0596e6),
 B(13,"Golden Of Seas / Pang",0x05c9c0),B(14,"Deep Storage",0x05e2de),B(15,"Aquaworld",0x060240),
 B(16,"Blue Bar",0x062ae0),B(17,"Powder-Zone",0x063fb8),B(18,"Bhopal B-2",0x066792),
 B(19,"Juvenium",0x0686fe),B(20,"Sky Spa",0x06b5c4),B(21,"Digniti KTV",0x06d620),
 B(22,"The Vault",0x06fa64),B(23,"Sanophix Labs",0x07388a),B(24,"The Solarium",0x0762a4),
 {"Block 888: stairs segment","Break the door by the stairs and ENTER it. This loads the segment outside the secret room.",PC_QA_SECRETS,1,0,0x039cd4},
 {"Bion Mart: storefront segment","Find the discount storefront and enter it; the entrance still needs a live test.",PC_QA_SECRETS,4,3,0x043db2},
 {"Roof-Top: ladder segment","Break the X-marked pillar and climb the ladder; verify the entrance in play.",PC_QA_SECRETS,5,4,0x0464b0},
 {"Police HQ: entrance segment","Find the breakable hidden-room door. This is a search segment, not a room-entry award.",PC_QA_SECRETS,6,5,0x048582},
 {"Central Park: wall / sax segment","Find the X/Dead! wall or meet the saxophonist. His survival challenge still needs the stage clear.",PC_QA_SECRETS,10,9,0x053198},
 {"Aquaworld: glass segment","Find and break the floor glass, then descend. Verify the entrance in play.",PC_QA_SECRETS,15,14,0x05f324},
 {"Juvenium: first hallway","Find and enter the hidden ward. Verify the entrance in play.",PC_QA_SECRETS,19,18,0x06765a},
 {"Digniti KTV: VIP segment","Find and enter the VIP doorway. Verify the entrance in play.",PC_QA_SECRETS,21,20,0x06c5de},
 {"Reformatory: tribute passage","Exact entrance segment is not mapped yet.",PC_QA_SECRETS,8,7,0},
 {"Deep Storage: tribute passage","Exact entrance segment is not mapped yet.",PC_QA_SECRETS,14,13,0},
 {"L.Ektra encounter","Defeat L.Ektra for a NEW recruitment flag. Old save flags are not reset.",PC_QA_RECRUITS,17,5,0x06435a},
 {"Ba Ba encounter","Defeat Ba Ba for a NEW recruitment flag. Old save flags are not reset.",PC_QA_RECRUITS,12,7,0x05a556}
};
#undef B
const PcQaDestination *pc_qa_destinations(size_t *n){*n=sizeof(destinations)/sizeof(*destinations);return destinations;}
static unsigned rb(const uint8_t *ram,unsigned a){return ram[a^1u];}
static unsigned rw(const uint8_t *ram,unsigned a){return rb(ram,a)*256u+rb(ram,a+1);}
static void wb(uint8_t *ram,unsigned a,unsigned v){ram[a^1u]=(uint8_t)v;}
static void ww(uint8_t *ram,unsigned a,unsigned v){wb(ram,a,v>>8);wb(ram,a+1,v);}
void pc_qa_init(PcQa *q){memset(q,0,sizeof(*q));}
int pc_qa_request(PcQa *q,unsigned destination,unsigned difficulty,int isolated)
{
    if(!isolated || destination>=sizeof(destinations)/sizeof(*destinations) ||
       !destinations[destination].scene || difficulty>3)return 0;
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
        wb(ram,0x98e2,d->stage);ww(ram,0x98e4,d->stage-1);
        wb(ram,0x98ed,q->difficulty+1);wb(ram,0x9985,q->difficulty+1);
        wb(ram,0x98dc,17);q->phase=1;q->frames=0;
        snprintf(q->status,sizeof(q->status),"Loading stage: %s...",d->name);return 1;
    }
    if(++q->age>1800){q->active=0;snprintf(q->status,sizeof(q->status),"Travel timed out. Resume normal play or choose another target.");return 0;}
    if(state!=6 || stage!=d->stage || mode!=0 || !player)return 0;
    scene=(rw(ram,0x9a24)<<16)|rw(ram,0x9a26);
    if(scene && scene!=0x394f0 && ++q->frames>=180){
        ww(ram,0x98e4,d->section);ww(ram,0x9a24,d->scene>>16);ww(ram,0x9a26,d->scene);
        wb(ram,0x9b02,0);ww(ram,0x7b34,0);ww(ram,0x7b36,0);
        q->active=0;snprintf(q->status,sizeof(q->status),"%s - play the encounter. Teleported QA trial.",d->name);return 2;
    }
    return 0;
}
