/* SPDX-License-Identifier: GPL-3.0-or-later
 * Synthetic peers: no game, ROM, user save or achievement service. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "pc_net.h"
static uint32_t buttons(uint32_t frame,unsigned role) {return ((frame*13u+(role+1)*127u)^(frame>>2))&0xfffu;}
int main(int argc,char **argv) {
    char identity[PC_NET_ID];uint8_t save[PC_NET_SAVE];ULONGLONG start=GetTickCount64();
    PcNetAddress parsed;uint64_t digest=0x9384491234ull;int host;
    memset(identity,'a',sizeof(identity));for(unsigned i=0;i<sizeof(save);i++)save[i]=(uint8_t)(i*17u);
    if(argc==2&&!strcmp(argv[1],"parse")) {
        const char *code="0123456789abcdef0123456789abcdef";
        assert(pc_net_parse("connectpapi://127.0.0.1:27888?code=0123456789abcdef0123456789abcdef",NULL,&parsed));
        assert(parsed.port==27888&&!strcmp(parsed.ip,"127.0.0.1")&&!strcmp(parsed.code,code));
        assert(pc_net_parse("192.168.1.4",code,&parsed)&&parsed.port==27888);
        assert(pc_net_parse("CONNECTPAPI://10.2.3.4:6000/",code,&parsed));
        const char *bad[]={"",":27888","127.0.0.1:0","127.0.0.1:65536","127.0.0.1:22","127.0.0.1:27888evil","127.0.0.1: 27888","127.0.0.1:27888?x=y","127.0.0.1:27888?code=bad","127.0.0.1:27888?code=0123456789abcdef0123456789abcdef&x=1","connectpapi://127.0.0.1:27888\" --key-script bad","0.0.0.0","255.255.255.255","::1","https://127.0.0.1"};
        for(unsigned i=0;i<sizeof(bad)/sizeof(*bad);i++)assert(!pc_net_parse(bad[i],code,&parsed));
        puts("PASS parse: invitations, IPv4, ports, invalid and injected arguments");return 0;
    }
    if(argc<5)return 2;
    host=!strcmp(argv[1],"host");
    if(!strcmp(argv[4],"identity")&&!host)identity[10]='b';
    pc_net_configure(identity,save);
    if(host) {
        if(!pc_net_host((unsigned)atoi(argv[2]),6))return 3;
        {
            char url[256],message[1024],tiny[8];PcNetAddress address;
            assert(pc_net_make_invite("127.0.0.1",0,0,url,sizeof(url)));
            assert(pc_net_parse(url,NULL,&address)&&!strcmp(address.code,pc_net_code()));
            assert(pc_net_make_invite("127.0.0.1",1,0,message,sizeof(message))&&strstr(message,url)&&strstr(message,"Paste and join"));
            assert(pc_net_make_invite("127.0.0.1",1,1,message,sizeof(message))&&strstr(message,url)&&strstr(message,"Colar e entrar"));
            assert(!pc_net_make_invite("127.0.0.1",1,0,tiny,sizeof(tiny))&&!tiny[0]);
        }
        FILE *f=fopen(argv[3],"wb");if(!f)return 3;fprintf(f,"%s",pc_net_code());fclose(f);
    } else if(!pc_net_join(argv[2],argv[3]))return 3;
    while(pc_net_state()!=PC_NET_READY) {
        pc_net_pump(0);
        if(pc_net_state()==PC_NET_FAILED) {printf("REJECT: %s\n",pc_net_error());pc_net_close();return 5;}
        if(GetTickCount64()-start>20000)return 4;
        Sleep(1);
    }
    assert(!memcmp(pc_net_save(),save,sizeof(save)));pc_net_launch();
    for(unsigned frame=0;frame<900;frame++) {
        uint32_t pads[2];int result;
        uint64_t hash=digest;
        if(!host&&!strcmp(argv[4],"desync")&&frame==77)hash^=1;
        for(;;) {
            pc_net_pump(0);result=pc_net_step(buttons(frame,host?0:1),hash,pads);
            if(result<0) {printf("STOP: %s\n",pc_net_error());pc_net_close();return 6;}
            if(result>0)break;
            if(GetTickCount64()-start>25000)return 4;
            Sleep(1);
        }
        for(unsigned role=0;role<2;role++)assert(pads[role]==(frame<pc_net_delay()?0:buttons(frame-pc_net_delay(),role)));
        digest=(digest*1099511628211ull)^pads[0]^((uint64_t)pads[1]<<32);
        if(!strcmp(argv[4],"slow")&&frame%9==0)Sleep(3);
    }
    printf("PASS frames=900 digest=%016llx role=%u\n",(unsigned long long)digest,pc_net_role());fflush(stdout);
    start=GetTickCount64();while(GetTickCount64()-start<200) {pc_net_pump(0);Sleep(1);}
    pc_net_close();return 0;
}
