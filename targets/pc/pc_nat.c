/* SPDX-License-Identifier: GPL-3.0-or-later
 * UPnP NAT by Cappuccin0PT. Uses MiniUPnPc by Thomas Bernard (BSD-3-Clause).
 * A separate worker owns the entire mapping lifecycle. Only the default
 * gateway can be used. Existing mappings are never overwritten or removed.
 * New entries have a finite 10-minute lease, renewed while hosting. */
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <bcrypt.h>
#include <process.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MINIUPNP_STATICLIB
#include "../../third_party/miniupnpc/include/miniupnpc.h"
#include "../../third_party/miniupnpc/include/upnpcommands.h"
#include "../../third_party/miniupnpc/src/addr_is_reserved.h"
#include "../../third_party/miniupnpc/src/receivedata.h"
#include "pc_nat.h"

static INIT_ONCE once=INIT_ONCE_STATIC_INIT;
static CRITICAL_SECTION mutex;
static HANDLE worker,stop_event;
static PcNatInfo info;
static unsigned generation;
/* MiniUPnPc's sockets remain blocking for HTTP, but their connect phase gets a
   bounded wait too. This wrapper is selected only for the vendor compilation. */
int pc_nat_connect(SOCKET s,const struct sockaddr *address,int length) {
    u_long nonblock=1;int result,error=0,bytes=sizeof(error);fd_set writes,errors;
    struct timeval limit={2,0};
    if(ioctlsocket(s,FIONBIO,&nonblock))return SOCKET_ERROR;
    result=connect(s,address,length);
    if(result==SOCKET_ERROR&&WSAGetLastError()==WSAEWOULDBLOCK) {
        FD_ZERO(&writes);FD_ZERO(&errors);FD_SET(s,&writes);FD_SET(s,&errors);
        result=select(0,NULL,&writes,&errors,&limit);
        if(result>0) {if(getsockopt(s,SOL_SOCKET,SO_ERROR,(char*)&error,&bytes)||error)result=SOCKET_ERROR;else result=0;}
        else {error=result==0?WSAETIMEDOUT:WSAGetLastError();result=SOCKET_ERROR;}
    } else if(result==SOCKET_ERROR)error=WSAGetLastError();
    nonblock=0;ioctlsocket(s,FIONBIO,&nonblock);
    if(result==SOCKET_ERROR)WSASetLastError(error?error:WSAECONNREFUSED);
    return result;
}
int pc_nat_receive(SOCKET s,char *data,int length,int timeout,unsigned int *scope) {
    return receivedata(s,data,length,timeout>2000?2000:timeout,scope);
}
#ifdef PC_NAT_TEST
static char test_url[1024],test_client[16];
static unsigned test_renew;
#endif
static BOOL CALLBACK initialize(PINIT_ONCE a,PVOID b,PVOID *c) {
    (void)a;(void)b;(void)c;InitializeCriticalSection(&mutex);return TRUE;
}
static void init(void) {InitOnceExecuteOnce(&once,initialize,NULL,NULL);}
static int stopped(void) {return WaitForSingleObject(stop_event,0)==WAIT_OBJECT_0;}
static void publish(int state,int reason,int code,unsigned lease,const char *ip) {
    EnterCriticalSection(&mutex);
    info.state=state;info.reason=reason;info.router_code=code;info.lease_seconds=lease;
    if(ip)snprintf(info.public_ip,sizeof(info.public_ip),"%s",ip);
    LeaveCriticalSection(&mutex);
}
int pc_nat_gateway_url(const char *url,const char *gateway) {
    const char *end,*p;size_t n;
    if(!url||!gateway||strncmp(url,"http://",7)||strlen(url)>1023)return 0;
    p=url+7;end=strpbrk(p,":/");if(!end)return 0;n=(size_t)(end-p);
    if(n!=strlen(gateway)||strncmp(p,gateway,n))return 0;
    if(*end==':') {
        char *tail;unsigned long port=strtoul(end+1,&tail,10);
        if(tail==end+1||*tail!='/'||port<1||port>65535)return 0;
        for(p=end+1;p<tail;p++)if(*p<'0'||*p>'9')return 0;
    }
    for(p=url;*p;p++)if((unsigned char)*p<33||*p=='@'||*p=='#')return 0;
    return 1;
}
int pc_nat_public_ip(const char *ip) {
    struct in_addr a;
    return ip&&inet_pton(AF_INET,ip,&a)==1&&!addr_is_reserved(ip);
}
static int default_route(char gateway[16],char client[16]) {
    MIB_IPFORWARDROW route;SOCKET s;struct sockaddr_in to={0},own={0};int size=sizeof(own);
    if(GetBestRoute(inet_addr("1.1.1.1"),0,&route)!=NO_ERROR||!route.dwForwardNextHop)return 0;
    struct in_addr a;a.s_addr=route.dwForwardNextHop;
    if(!inet_ntop(AF_INET,&a,gateway,16))return 0;
    s=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);if(s==INVALID_SOCKET)return 0;
    to.sin_family=AF_INET;to.sin_port=htons(1900);to.sin_addr=a;
    /* Selects the local interface without sending a datagram. */
    int good=!connect(s,(struct sockaddr*)&to,sizeof(to))&&!getsockname(s,(struct sockaddr*)&own,&size);
    if(good)good=inet_ntop(AF_INET,&own.sin_addr,client,16)!=NULL;
    closesocket(s);return good;
}
static int entry(const struct UPNPUrls *urls,const struct IGDdatas *data,const char *port,
                 const char *client,const char *owner,unsigned *lease,int *same) {
    char got_client[16]={0},got_port[6]={0},description[128]={0},enabled[4]={0},duration[16]={0};
    int code=UPNP_GetSpecificPortMappingEntryExt(urls->controlURL,data->first.servicetype,port,"TCP",NULL,
        got_client,got_port,description,sizeof(description),enabled,duration);
    /* Vendor getters use bounded copies; a hostile/invalid long value may fill
       the whole destination. Terminate before any local string operation. */
    got_client[sizeof(got_client)-1]=0;got_port[sizeof(got_port)-1]=0;
    description[sizeof(description)-1]=0;enabled[sizeof(enabled)-1]=0;duration[sizeof(duration)-1]=0;
    *same=0;*lease=0;
    if(!code) {
        char *end;unsigned long seconds=strtoul(duration,&end,10);
        *same=!strcmp(got_client,client)&&!strcmp(got_port,port)&&!strcmp(description,owner);
        if(*duration&&!*end&&seconds<=PC_NAT_LEASE&&(!strcmp(enabled,"1")||!strcmp(enabled,"true")))*lease=(unsigned)seconds;
    }
    return code;
}
static unsigned __stdcall run(void *unused) {
    WSADATA wsa;struct UPNPUrls urls={0};struct IGDdatas data={0};struct UPNPDev *devices=NULL;
    char gateway[16]={0},client[16]={0},external[40]={0},port[6],owner[64],root[1024]={0};
    unsigned lease=0,renew=180000;int code=0,same=0,attempted=0,reason=PC_NAT_OK;
    PcNatInfo state;(void)unused;pc_nat_snapshot(&state);snprintf(port,sizeof(port),"%u",state.port);
    uint8_t random[12];
    if(WSAStartup(MAKEWORD(2,2),&wsa)) {publish(PC_NAT_FAILED,PC_NAT_ROUTER_ERROR,-1,0,NULL);return 0;}
    if(BCryptGenRandom(NULL,random,sizeof(random),BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0) {reason=PC_NAT_ROUTER_ERROR;goto done;}
    strcpy(owner,"Paprium-82-");for(unsigned i=0;i<sizeof(random);i++)sprintf(owner+11+i*2,"%02x",random[i]);
    if(stopped())goto done;
#ifdef PC_NAT_TEST
    if(test_url[0]) {
        snprintf(root,sizeof(root),"%s",test_url);snprintf(client,sizeof(client),"%s",test_client);
        struct in_addr a;const char *host=root+7;const char *end=strpbrk(host,":/");
        if(!end||end-host>15) {reason=PC_NAT_NO_ROUTER;goto done;}
        memcpy(gateway,host,(size_t)(end-host));gateway[end-host]=0;
        if(inet_pton(AF_INET,gateway,&a)!=1) {reason=PC_NAT_NO_ROUTER;goto done;}
        if(test_renew)renew=test_renew;
    } else
#endif
    {
        int discovery_error;
        if(!default_route(gateway,client)) {reason=PC_NAT_NO_ROUTER;goto done;}
        devices=upnpDiscover(1200,client,NULL,0,0,2,&discovery_error);
        for(struct UPNPDev *d=devices;d;d=d->pNext)if(pc_nat_gateway_url(d->descURL,gateway)) {
            snprintf(root,sizeof(root),"%s",d->descURL);break;
        }
    }
    if(stopped())goto done;
    if(!root[0]||!pc_nat_gateway_url(root,gateway)||!UPNP_GetIGDFromUrl(root,&urls,&data,client,sizeof(client))||
       !urls.controlURL||!pc_nat_gateway_url(urls.controlURL,gateway)||
       (strcmp(data.first.servicetype,"urn:schemas-upnp-org:service:WANIPConnection:1")&&
        strcmp(data.first.servicetype,"urn:schemas-upnp-org:service:WANIPConnection:2")&&
        strcmp(data.first.servicetype,"urn:schemas-upnp-org:service:WANPPPConnection:1")&&
        strcmp(data.first.servicetype,"urn:schemas-upnp-org:service:WANPPPConnection:2"))) {
        reason=PC_NAT_NO_ROUTER;goto done;
    }
    publish(PC_NAT_CHECKING,PC_NAT_OK,0,0,NULL);
    if(stopped())goto done;
    code=UPNP_GetExternalIPAddress(urls.controlURL,data.first.servicetype,external);
    external[sizeof(external)-1]=0;
#ifdef PC_NAT_TEST
    /* Only the fake router's client address is overridden; its public WAN
       classification is tested through the same production function. */
    if(test_url[0])snprintf(client,sizeof(client),"%s",test_client);
#endif
    if(code||!pc_nat_public_ip(external)) {reason=code?PC_NAT_ROUTER_ERROR:PC_NAT_NO_PUBLIC_IP;goto done;}
    if(stopped())goto done;
    code=entry(&urls,&data,port,client,owner,&lease,&same);
    if(code!=714) {reason=code?PC_NAT_ROUTER_ERROR:PC_NAT_CONFLICT;goto done;}
    if(stopped())goto done;
    attempted=1;
    code=UPNP_AddPortMapping(urls.controlURL,data.first.servicetype,port,port,client,owner,"TCP",NULL,"600");
    if(code) {reason=code==725?PC_NAT_PERMANENT_ONLY:PC_NAT_ROUTER_ERROR;goto done;}
    if(stopped())goto done;
    code=entry(&urls,&data,port,client,owner,&lease,&same);
    if(code||!same||!lease) {reason=PC_NAT_VERIFY_FAILED;goto done;}
    publish(PC_NAT_READY,PC_NAT_OK,0,lease,external);
    for(;;) {
        unsigned wait_ms=lease*1000u/3u;if(wait_ms>renew)wait_ms=renew;if(wait_ms<100)wait_ms=100;
        if(WaitForSingleObject(stop_event,wait_ms)!=WAIT_TIMEOUT)break;
        code=entry(&urls,&data,port,client,owner,&lease,&same);
        if(code||!same||!lease) {reason=PC_NAT_OWNER_CHANGED;break;}
        if(stopped())break;
        code=UPNP_AddPortMapping(urls.controlURL,data.first.servicetype,port,port,client,owner,"TCP",NULL,"600");
        if(code) {reason=PC_NAT_ROUTER_ERROR;break;}
        if(stopped())break;
        code=entry(&urls,&data,port,client,owner,&lease,&same);
        if(code||!same||!lease) {reason=PC_NAT_VERIFY_FAILED;break;}
        publish(PC_NAT_READY,PC_NAT_OK,0,lease,external);
    }
done:
    if(attempted&&urls.controlURL) {
        int owns=0,check;unsigned left;
        publish(PC_NAT_REMOVING,reason,code,0,NULL);
        check=entry(&urls,&data,port,client,owner,&left,&owns);
        if(!check&&owns) {
            check=UPNP_DeletePortMapping(urls.controlURL,data.first.servicetype,port,"TCP",NULL);
            if(!check)check=entry(&urls,&data,port,client,owner,&left,&owns);
            if(check!=714) {reason=PC_NAT_CLEANUP_FAILED;code=check;}
        } else if(check!=714&&check) {reason=PC_NAT_CLEANUP_FAILED;code=check;}
    }
    if(devices)freeUPNPDevlist(devices);
    FreeUPNPUrls(&urls);WSACleanup();
    publish(reason==PC_NAT_OK?PC_NAT_DONE:PC_NAT_FAILED,reason,code,0,NULL);return 0;
}
int pc_nat_start(unsigned port) {
    init();if(port<1024||port>65535)return 0;
    if(worker) {if(WaitForSingleObject(worker,0)!=WAIT_OBJECT_0)return 0;CloseHandle(worker);CloseHandle(stop_event);worker=stop_event=NULL;}
    EnterCriticalSection(&mutex);memset(&info,0,sizeof(info));info.state=PC_NAT_DISCOVERING;info.port=port;info.generation=++generation;LeaveCriticalSection(&mutex);
    stop_event=CreateEventW(NULL,TRUE,FALSE,NULL);if(!stop_event) {publish(PC_NAT_FAILED,PC_NAT_ROUTER_ERROR,-1,0,NULL);return 0;}
    worker=(HANDLE)_beginthreadex(NULL,0,run,NULL,0,NULL);
    if(!worker) {CloseHandle(stop_event);stop_event=NULL;publish(PC_NAT_FAILED,PC_NAT_ROUTER_ERROR,-1,0,NULL);return 0;}
    return 1;
}
void pc_nat_cancel(void) {init();if(stop_event)SetEvent(stop_event);}
void pc_nat_snapshot(PcNatInfo *out) {init();EnterCriticalSection(&mutex);*out=info;LeaveCriticalSection(&mutex);}
void pc_nat_shutdown(void) {
    pc_nat_cancel();
    if(worker&&WaitForSingleObject(worker,10000)==WAIT_OBJECT_0) {CloseHandle(worker);CloseHandle(stop_event);worker=stop_event=NULL;}
}
#ifdef PC_NAT_TEST
int pc_nat_test_router(const char *root_url,const char *client,unsigned renew_ms) {
    if(worker&&WaitForSingleObject(worker,0)!=WAIT_OBJECT_0)return 0;
    if(strlen(root_url)>=sizeof(test_url)||strlen(client)>=sizeof(test_client))return 0;
    strcpy(test_url,root_url);strcpy(test_client,client);test_renew=renew_ms;return 1;
}
#endif
