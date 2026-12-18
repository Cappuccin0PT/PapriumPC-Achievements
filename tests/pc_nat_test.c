/* SPDX-License-Identifier: GPL-3.0-or-later
 * The production worker against a synthetic HTTP UPnP router. */
#include <windows.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pc_nat.h"
int main(int argc,char **argv) {
    if(argc==2&&!strcmp(argv[1],"parse")) {
        assert(pc_nat_gateway_url("http://192.168.1.1:1900/root.xml","192.168.1.1"));
        assert(pc_nat_gateway_url("http://192.168.1.1/control","192.168.1.1"));
        const char *bad[]={"http://192.168.1.1.evil/root","http://192.168.1.1@8.8.8.8/root","http://8.8.8.8/root","https://192.168.1.1/root","http://192.168.1.1:0/root","http://192.168.1.1:90000/root","http://192.168.1.1/root\r\nX: yes","http://192.168.1.1:80evil/root","http://192.168.1.1:+80/root"};
        for(unsigned i=0;i<sizeof(bad)/sizeof(*bad);i++)assert(!pc_nat_gateway_url(bad[i],"192.168.1.1"));
        assert(pc_nat_public_ip("8.8.8.8"));
        const char *private[]={"0.0.0.0","10.0.0.1","127.0.0.1","172.16.0.2","192.168.1.1","100.64.0.1","100.127.255.255","169.254.1.2","224.0.0.1","255.255.255.255","203.0.113.1","::1"};
        for(unsigned i=0;i<sizeof(private)/sizeof(*private);i++)assert(!pc_nat_public_ip(private[i]));
        puts("PASS NAT: exact gateway URL scope and public/private/CGNAT IPv4 classification");return 0;
    }
    if(argc<4)return 2;
    int expected=atoi(argv[2]),cancelled=0;PcNatInfo info;
    ULONGLONG start=GetTickCount64(),ready_at=0;
    assert(pc_nat_test_router(argv[1],"192.168.50.10",100));
    assert(pc_nat_start(27888));assert(GetTickCount64()-start<200);
    if(!strcmp(argv[3],"instant-cancel")) {pc_nat_cancel();cancelled=1;}
    for(;;) {
        pc_nat_snapshot(&info);
        if(info.state==PC_NAT_READY&&!ready_at) {
            assert(info.port==27888&&info.lease_seconds>0&&info.lease_seconds<=PC_NAT_LEASE&&pc_nat_public_ip(info.public_ip));ready_at=GetTickCount64();
        }
        if(!cancelled&&!strcmp(argv[3],"cancel")&&info.state==PC_NAT_CHECKING) {Sleep(100);pc_nat_cancel();cancelled=1;}
        if(ready_at&&!cancelled&&expected!=PC_NAT_OWNER_CHANGED&&GetTickCount64()-ready_at>450) {pc_nat_cancel();cancelled=1;}
        if(info.state==PC_NAT_DONE||info.state==PC_NAT_FAILED)break;
        if(GetTickCount64()-start>12000) {pc_nat_cancel();pc_nat_shutdown();fprintf(stderr,"timeout state=%d reason=%d code=%d\n",info.state,info.reason,info.router_code);return 3;}
        Sleep(2);
    }
    pc_nat_shutdown();pc_nat_snapshot(&info);
    if(info.reason!=expected||info.state!=(expected?PC_NAT_FAILED:PC_NAT_DONE)) {
        fprintf(stderr,"NAT state=%d reason=%d expected=%d router=%d\n",info.state,info.reason,expected,info.router_code);return 4;
    }
    printf("PASS NAT worker: reason=%d completed without blocking caller\n",info.reason);return 0;
}
