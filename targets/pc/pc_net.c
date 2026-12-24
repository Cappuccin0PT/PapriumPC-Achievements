/* SPDX-License-Identifier: GPL-3.0-or-later
 * Experimental direct netplay by Cappuccin0PT.
 * Original PC port Copyright (C) 2026 Marsupial Solutions LLC.
 * Bounded, nonblocking TCP protocol. Only inputs, state digests, identity hashes
 * and an initial SRAM copy cross the connection; no executable code or ROM.
 * Six delayed frames by default; no prediction/rollback in this first version. */
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <bcrypt.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pc_net.h"

#define MAGIC 0x50415049u
#define PROTOCOL 1u
#define BUFFER 32768u
#define RING 256u
#define HELLO_BYTES (8u + PC_NET_ID + 32u)
enum { PK_HELLO=1, PK_SAVE, PK_INPUT, PK_PING, PK_PONG };
typedef struct Frame { uint32_t at, pad; uint64_t hash; int valid; } Frame;
static SOCKET listener=INVALID_SOCKET, peer=INVALID_SOCKET;
static int state, role, configured, wsa, start_taken, pending, peer_menu, local_menu, peer_hello;
static char identity[PC_NET_ID], key[33], error_text[240];
static uint8_t seed[PC_NET_SAVE], shared_save[PC_NET_SAVE], rx[BUFFER], tx[BUFFER];
static unsigned rx_n, tx_n, delay=6, ping_ms, server_port;
static uint32_t next_frame, remote_next;
static ULONGLONG born, last_rx, last_ping;
static Frame mine[RING], theirs[RING];

static uint32_t r32(const uint8_t *p) {return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
static void w32(uint8_t *p,uint32_t v) {p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;}
static uint64_t r64(const uint8_t *p) {return (uint64_t)r32(p)<<32|r32(p+4);}
static void w64(uint8_t *p,uint64_t v) {w32(p,(uint32_t)(v>>32));w32(p+4,(uint32_t)v);}
/* LAN hosts announce only while waiting. Use the datagram source as the
 * endpoint, never an address supplied by an announcement. */
#define LAN_PORT 27889
#define LAN_TTL 3500
static SOCKET lan=INVALID_SOCKET;
static INTERFACE_INFO adapters[64];
static unsigned adapter_count;
static ULONGLONG next_beacon,seen[PC_LAN_ROWS];
static PcNetAddress rooms[PC_LAN_ROWS];
static int private_ip(uint32_t ip) {
    ip=ntohl(ip);
    return (ip>>24)==10||(ip>>20)==0xac1||(ip>>16)==0xc0a8||(ip>>16)==0xa9fe;
}
static int same_lan(uint32_t ip) {
    if(!private_ip(ip))return 0;
    for(unsigned i=0;i<adapter_count;i++) {
        uint32_t mask=adapters[i].iiNetmask.AddressIn.sin_addr.s_addr;
        uint32_t own=adapters[i].iiAddress.AddressIn.sin_addr.s_addr;
        if(!((own^ip)&mask)&&(ip&~mask)&&(ip&~mask)!=~mask)return 1;
    }
    return 0;
}
static void pc_lan_stop(void) {
    if(lan!=INVALID_SOCKET){closesocket(lan);lan=INVALID_SOCKET;}
    memset(seen,0,sizeof(seen));adapter_count=0;
}
static void sockets_close(void) {
    pc_lan_stop();
    if(peer!=INVALID_SOCKET) {closesocket(peer);peer=INVALID_SOCKET;}
    if(listener!=INVALID_SOCKET) {closesocket(listener);listener=INVALID_SOCKET;}
}
static int fail(const char *why) {
    snprintf(error_text,sizeof(error_text),"%s",why);
    fprintf(stderr,"ONLINE: %s\n",error_text);fflush(stderr);
    sockets_close();state=PC_NET_FAILED;return 0;
}
void pc_net_close(void) {
    sockets_close();state=PC_NET_IDLE;rx_n=tx_n=0;pending=start_taken=0;
    if(wsa) {WSACleanup();wsa=0;}
}
static int begin(int host) {
    WSADATA data;
    pc_net_close();error_text[0]=0;
    if(!configured)return fail("Online is not ready. Prepare your ROM first.");
    if(WSAStartup(MAKEWORD(2,2),&data))return fail("Windows networking could not start.");
    wsa=1;role=host?0:1;peer_menu=peer_hello=0;next_frame=remote_next=0;ping_ms=0;
    memset(mine,0,sizeof(mine));memset(theirs,0,sizeof(theirs));
    born=last_rx=last_ping=GetTickCount64();return 1;
}
static int nonblocking(SOCKET s) {
    u_long on=1;int yes=1;
    if(ioctlsocket(s,FIONBIO,&on))return 0;
    setsockopt(s,IPPROTO_TCP,TCP_NODELAY,(const char*)&yes,sizeof(yes));return 1;
}
static int queue(unsigned type,const void *payload,unsigned length) {
    if(length>PC_NET_SAVE+HELLO_BYTES||tx_n+12u+length>BUFFER)return fail("Online send buffer exceeded.");
    w32(tx+tx_n,MAGIC);w32(tx+tx_n+4,type);w32(tx+tx_n+8,length);
    if(length)memcpy(tx+tx_n+12,payload,length);
    tx_n+=12+length;return 1;
}
static void flush(void) {
    while(tx_n&&peer!=INVALID_SOCKET) {
        int n=send(peer,(const char*)tx,(int)tx_n,0);
        if(n==SOCKET_ERROR) {if(WSAGetLastError()!=WSAEWOULDBLOCK)fail("Connection lost while sending.");return;}
        if(n<=0) {fail("The other player disconnected.");return;}
        memmove(tx,tx+n,tx_n-(unsigned)n);tx_n-=(unsigned)n;
    }
}
static void hello(void) {
    uint8_t body[HELLO_BYTES]={0};
    w32(body,PROTOCOL);w32(body+4,delay);
    memcpy(body+8,identity,PC_NET_ID);
    /* Only the guest proves knowledge of the invitation. Sending the host's
       secret in its greeting would let an unknown connection simply echo it. */
    if(role==1)memcpy(body+8+PC_NET_ID,key,32);
    queue(PK_HELLO,body,sizeof(body));state=PC_NET_HANDSHAKE;born=last_rx=GetTickCount64();
}
int pc_net_parse(const char *text,const char *code,PcNetAddress *out) {
    char copy[256],*colon,*query,*end;unsigned long port;struct in_addr ip;
    if(!text||strlen(text)>=sizeof(copy))return 0;
    memset(out,0,sizeof(*out));
    if(!_strnicmp(text,"connectpapi://",14))text+=14;
    strcpy(copy,text);query=strchr(copy,'?');
    if(query) {*query++=0;if(strncmp(query,"code=",5))return 0;code=query+5;}
    end=copy+strlen(copy);if(end>copy&&end[-1]=='/')*--end=0;
    colon=strchr(copy,':');out->port=PC_NET_DEFAULT_PORT;
    if(colon) {
        *colon++=0;if(!*colon)return 0;
        for(char *p=colon;*p;p++)if(!isdigit((unsigned char)*p))return 0;
        port=strtoul(colon,&end,10);if(*end||port<1024||port>65535)return 0;
        out->port=(unsigned)port;
    }
    if(strlen(copy)>15||inet_pton(AF_INET,copy,&ip)!=1||ip.s_addr==INADDR_ANY||ip.s_addr==INADDR_BROADCAST)return 0;
    strcpy(out->ip,copy);
    if(code&&*code) {
        if(strlen(code)!=32)return 0;
        for(unsigned i=0;i<32;i++) {if(!isxdigit((unsigned char)code[i]))return 0;out->code[i]=(char)tolower((unsigned char)code[i]);}
    }
    return 1;
}
int pc_net_make_invite(const char *ip,int discord,int portuguese,char *out,size_t capacity) {
    PcNetAddress address;char endpoint[80],url[160];int n;
    if(!capacity||!out)return 0;
    out[0]=0;
    if(!ip||role||state<PC_NET_LISTENING||state>PC_NET_PLAYING)return 0;
    n=snprintf(endpoint,sizeof(endpoint),"%s:%u",ip,server_port);
    if(n<0||n>=(int)sizeof(endpoint)||!pc_net_parse(endpoint,key,&address))return 0;
    snprintf(url,sizeof(url),"connectpapi://%s:%u?code=%s",address.ip,address.port,address.code);
    if(!discord)n=snprintf(out,capacity,"%s",url);
    else if(portuguese)n=snprintf(out,capacity,"Vamos jogar Paprium? (BETA 9.2.1 - Online experimental)\n\n`%s`\n\nCopia esta mensagem e escolhe Online > Colar e entrar no Paprium.\nAmbos precisam da BETA 9.2.1 e da sua própria ROM suportada.",url);
    else n=snprintf(out,capacity,"Join me in Paprium! (BETA 9.2.1 - Online experimental)\n\n`%s`\n\nCopy this message and select Online > Paste and join in Paprium.\nBoth players need BETA 9.2.1 and their own supported ROM.",url);
    if(n<0||(size_t)n>=capacity) {out[0]=0;return 0;}
    return 1;
}
void pc_net_configure(const char id[PC_NET_ID],const uint8_t save[PC_NET_SAVE]) {
    memcpy(identity,id,PC_NET_ID);memcpy(seed,save,PC_NET_SAVE);configured=1;
}
void pc_net_seed(const uint8_t save[PC_NET_SAVE]) {if(state==PC_NET_IDLE||state==PC_NET_FAILED)memcpy(seed,save,PC_NET_SAVE);}
int pc_net_host(unsigned port,unsigned frames) {
    uint8_t random[16];struct sockaddr_in a={0};int exclusive=1;
    if(!begin(1))return 0;
    if(port<1024||port>65535||frames<2||frames>12)return fail("Use a port from 1024 to 65535 and a buffer of 2 to 12 frames.");
    if(BCryptGenRandom(NULL,random,sizeof(random),BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0)return fail("Could not generate an invitation code.");
    for(unsigned i=0;i<16;i++)sprintf(key+i*2,"%02x",random[i]);
    delay=frames;server_port=port;memcpy(shared_save,seed,PC_NET_SAVE);
    listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(listener==INVALID_SOCKET)return fail("Could not open the server socket.");
    setsockopt(listener,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,(char*)&exclusive,sizeof(exclusive));
    a.sin_family=AF_INET;a.sin_port=htons((u_short)port);a.sin_addr.s_addr=INADDR_ANY;
    if(bind(listener,(struct sockaddr*)&a,sizeof(a))||listen(listener,1)||!nonblocking(listener))return fail("Cannot host on this port. Close another session or choose a different port.");
    state=PC_NET_LISTENING;return 1;
}
static int lan_open(int host) {
    struct sockaddr_in addr={0};
    DWORD bytes=0;
    u_long on=1;
    int yes=1;
    lan=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
    if(lan==INVALID_SOCKET||ioctlsocket(lan,FIONBIO,&on)||
       WSAIoctl(lan,SIO_GET_INTERFACE_LIST,NULL,0,adapters,sizeof(adapters),&bytes,NULL,NULL))
        return fail("Could not start LAN discovery.");
    for(unsigned i=0;i<bytes/sizeof(*adapters);i++) {
        INTERFACE_INFO a=adapters[i];
        if((a.iiFlags&IFF_UP)&&(a.iiFlags&IFF_BROADCAST)&&a.iiNetmask.AddressIn.sin_addr.s_addr&&
           private_ip(a.iiAddress.AddressIn.sin_addr.s_addr))adapters[adapter_count++]=a;
    }
    if(!adapter_count)return fail("No private IPv4 network found.");
    if(host) {
        next_beacon=0;
        if(setsockopt(lan,SOL_SOCKET,SO_BROADCAST,(char*)&yes,sizeof(yes)))return fail("Cannot announce LAN session.");
    } else {
        addr.sin_family=AF_INET;addr.sin_port=htons(LAN_PORT);
        if(bind(lan,(struct sockaddr*)&addr,sizeof(addr)))return fail("Cannot listen on UDP port 27889.");
    }
    return 1;
}
int pc_lan_host(unsigned port,unsigned frames) {
    return pc_net_host(port,frames)&&lan_open(1);
}
int pc_lan_hosting(void) {return state==PC_NET_LISTENING&&lan!=INVALID_SOCKET;}
int pc_lan_browse(void) {
    if(state!=PC_NET_IDLE&&state!=PC_NET_FAILED)return 0;
    return begin(0)&&lan_open(0);
}
static void announce(ULONGLONG now) {
    uint8_t msg[40];
    struct sockaddr_in dest={0};
    if(now<next_beacon)return;
    next_beacon=now+1000;
    memcpy(msg,"PPL1",4);w32(msg+4,server_port);memcpy(msg+8,key,32);
    dest.sin_family=AF_INET;dest.sin_port=htons(LAN_PORT);
    for(unsigned i=0;i<adapter_count;i++) {
        dest.sin_addr.s_addr=adapters[i].iiAddress.AddressIn.sin_addr.s_addr|
                             ~adapters[i].iiNetmask.AddressIn.sin_addr.s_addr;
        sendto(lan,(char*)msg,sizeof(msg),0,(struct sockaddr*)&dest,sizeof(dest));
    }
}
const PcNetAddress *pc_lan_row(int i) {
    if(i<0||i>=PC_LAN_ROWS||!seen[i]||GetTickCount64()-seen[i]>=LAN_TTL)return NULL;
    return &rooms[i];
}
void pc_lan_refresh(void) {
    if(lan==INVALID_SOCKET||state!=PC_NET_IDLE)return;
    for(int count=0;count<16;count++) {
        uint8_t msg[41];struct sockaddr_in from={0};int size=sizeof(from);
        char ip[16],code[33];PcNetAddress room;
        int n=recvfrom(lan,(char*)msg,sizeof(msg),0,(struct sockaddr*)&from,&size);
        if(n<0)break;
        if(n!=40||memcmp(msg,"PPL1",4)||!same_lan(from.sin_addr.s_addr)||
           !inet_ntop(AF_INET,&from.sin_addr,ip,sizeof(ip)))continue;
        memcpy(code,msg+8,32);code[32]=0;
        if(!pc_net_parse(ip,code,&room)||!room.code[0])continue;
        room.port=r32(msg+4);
        if(room.port<1024||room.port>65535)continue;
        int slot=-1;
        for(int i=0;i<PC_LAN_ROWS;i++) {
            if(!pc_lan_row(i)){if(slot<0)slot=i;continue;}
            if(rooms[i].port==room.port&&!strcmp(rooms[i].ip,ip)){slot=i;break;}
        }
        if(slot>=0){rooms[slot]=room;seen[slot]=GetTickCount64();}
    }
}
int pc_net_join(const char *address,const char *code) {
    PcNetAddress parsed;struct sockaddr_in a={0};int result;
    if(!pc_net_parse(address,code,&parsed))return fail("Use an IPv4 address:port or a connectpapi invitation, with its 32-character session code.");
    if(!begin(0))return 0;
    if(!parsed.code[0])return fail("Paste the full invitation or enter the host's session code.");
    memcpy(key,parsed.code,sizeof(key));
    server_port=parsed.port;
    peer=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(peer==INVALID_SOCKET||!nonblocking(peer))return fail("Could not open the connection socket.");
    a.sin_family=AF_INET;a.sin_port=htons((u_short)parsed.port);inet_pton(AF_INET,parsed.ip,&a.sin_addr);
    result=connect(peer,(struct sockaddr*)&a,sizeof(a));state=PC_NET_CONNECTING;
    if(!result)hello();else if(WSAGetLastError()!=WSAEWOULDBLOCK)return fail("Cannot connect to this address.");
    return 1;
}
static int compare(uint32_t seq) {
    Frame *a=&mine[seq%RING],*b=&theirs[seq%RING];
    if(a->valid&&b->valid&&a->at==seq&&b->at==seq&&a->hash!=b->hash) {
        char message[240];snprintf(message,sizeof(message),"Games diverged at online frame %u. Session stopped to protect progress.",seq);
        return fail(message);
    }
    return 1;
}
static void packet(unsigned type,const uint8_t *p,unsigned n) {
    if(type==PK_HELLO) {
        if(state!=PC_NET_HANDSHAKE||peer_hello||n!=HELLO_BYTES||r32(p)!=PROTOCOL) {fail("Incompatible online protocol.");return;}
        if(memcmp(p+8,identity,PC_NET_ID)) {fail("Build, ROM or game DLL differs. Both players need exactly the same files.");return;}
        if(role==0&&memcmp(p+8+PC_NET_ID,key,32)) {fail("Incorrect invitation code.");return;}
        peer_hello=1;
        if(role==0) {queue(PK_SAVE,shared_save,PC_NET_SAVE);state=PC_NET_READY;}
        else {unsigned d=r32(p+4);if(d<2||d>12) {fail("Invalid input buffer.");return;}delay=d;}
    } else if(type==PK_SAVE) {
        if(role!=1||state!=PC_NET_HANDSHAKE||!peer_hello||n!=PC_NET_SAVE) {fail("Unexpected save packet.");return;}
        memcpy(shared_save,p,PC_NET_SAVE);state=PC_NET_READY;
    } else if(type==PK_INPUT) {
        uint32_t seq;
        if((state!=PC_NET_READY&&state!=PC_NET_PLAYING)||n!=16) {fail("Unexpected input packet.");return;}
        seq=r32(p);
        if(seq!=remote_next||seq>next_frame+64||r32(p+4)&~0xfffu) {fail("Invalid input sequence.");return;}
        theirs[seq%RING]=(Frame){seq,r32(p+4),r64(p+8),1};remote_next++;
        compare(seq);
    } else if(type==PK_PING||type==PK_PONG) {
        if(state<PC_NET_READY||state>PC_NET_PLAYING||n!=8||r32(p+4)>1) {fail("Unexpected heartbeat.");return;}
        peer_menu=(int)r32(p+4);
        if(type==PK_PING) {uint8_t reply[8];memcpy(reply,p,4);w32(reply+4,(unsigned)local_menu);queue(PK_PONG,reply,8);}
        else {unsigned elapsed=(uint32_t)GetTickCount64()-r32(p);if(elapsed<30000)ping_ms=elapsed;}
    } else fail("Unknown online packet.");
}
void pc_net_pump(int menu_open) {
    ULONGLONG now=GetTickCount64();local_menu=!!menu_open;
    if(state==PC_NET_IDLE||state==PC_NET_FAILED)return;
    if(state==PC_NET_LISTENING) {
        if(pc_lan_hosting())announce(now);
        struct sockaddr_in from={0};int size=sizeof(from);
        peer=accept(listener,(struct sockaddr*)&from,&size);
        if(peer==INVALID_SOCKET) {if(WSAGetLastError()!=WSAEWOULDBLOCK)fail("The server could not accept a player.");return;}
        if(pc_lan_hosting()){
            if(!same_lan(from.sin_addr.s_addr)){closesocket(peer);peer=INVALID_SOCKET;return;}
            pc_lan_stop();
        }
        closesocket(listener);listener=INVALID_SOCKET;
        if(!nonblocking(peer)) {fail("Could not configure the connection.");return;}
        hello();
    }
    if(state==PC_NET_CONNECTING) {
        fd_set writefds,errors;struct timeval t={0,0};int err=0,len=sizeof(err);
        FD_ZERO(&writefds);FD_ZERO(&errors);FD_SET(peer,&writefds);FD_SET(peer,&errors);
        int result=select(0,NULL,&writefds,&errors,&t);
        if(result==SOCKET_ERROR){fail("Cannot check connection status. Please reconnect.");return;}
        if(result>0) {
            if(getsockopt(peer,SOL_SOCKET,SO_ERROR,(char*)&err,&len)||err) {fail("Connection refused. Check the IP, port, firewall and router.");return;}
            hello();
        } else if(now-born>15000)fail("Connection timed out. Check the IP, port, firewall and router.");
        if(state==PC_NET_CONNECTING||state==PC_NET_FAILED)return;
    }
    flush();if(state==PC_NET_FAILED)return;
    /* A fixed work budget prevents an abusive peer starving the window's events. */
    for(int budget=0;budget<16;budget++) {
        int n;
        if(rx_n==BUFFER) {fail("Online receive buffer exceeded.");return;}
        n=recv(peer,(char*)rx+rx_n,(int)(BUFFER-rx_n),0);
        if(n==SOCKET_ERROR) {if(WSAGetLastError()!=WSAEWOULDBLOCK)fail("Connection lost while receiving.");break;}
        if(!n) {fail("The other player disconnected.");return;}
        rx_n+=(unsigned)n;
        while(rx_n>=12) {
            unsigned type=r32(rx+4),length=r32(rx+8);
            if(r32(rx)!=MAGIC||length>PC_NET_SAVE+HELLO_BYTES) {fail("Malformed online packet.");return;}
            if(rx_n<12+length)break;
            packet(type,rx+12,length);if(state==PC_NET_FAILED)return;
            memmove(rx,rx+12+length,rx_n-12-length);rx_n-=12+length;last_rx=now;
        }
    }
    if(state==PC_NET_FAILED)return;
    /* hello() may have sampled the clock after this pump began. Refresh before
       unsigned elapsed-time arithmetic, including on the very first poll. */
    now=GetTickCount64();
    if(state>=PC_NET_READY&&now-last_ping>=1000) {
        uint8_t ping[8];w32(ping,(uint32_t)now);w32(ping+4,(unsigned)local_menu);queue(PK_PING,ping,8);last_ping=now;
    }
    flush();
    if(state==PC_NET_HANDSHAKE&&now-born>10000)fail("The connection did not complete its handshake.");
    else if(state>=PC_NET_READY&&now-last_rx>30000)fail("No response from the other player for 30 seconds.");
}
int pc_net_step(uint32_t local_pad,uint64_t digest,uint32_t pads[2]) {
    uint32_t seq=next_frame;Frame *a;
    if(state!=PC_NET_PLAYING)return -1;
    if(!pending) {
        uint8_t body[16];
        mine[seq%RING]=(Frame){seq,local_pad&0xfffu,digest,1};
        if(!compare(seq))return -1;
        w32(body,seq);w32(body+4,local_pad&0xfffu);w64(body+8,digest);
        if(!queue(PK_INPUT,body,sizeof(body)))return -1;
        pending=1;flush();
    }
    if(state!=PC_NET_PLAYING)return -1;
    if(seq<delay) {pads[0]=pads[1]=0;}
    else {
        uint32_t source=seq-delay;Frame *b=&theirs[source%RING];a=&mine[source%RING];
        if(!b->valid||b->at!=source)return 0;
        if(!a->valid||a->at!=source) {fail("Input history was lost.");return -1;}
        pads[role]=a->pad;pads[1-role]=b->pad;
    }
    pending=0;next_frame++;return 1;
}
int pc_net_state(void) {return state;}
int pc_net_role(void) {return role;}
int pc_net_take_start(void) {if(state==PC_NET_READY&&!start_taken) {start_taken=1;return 1;}return 0;}
void pc_net_launch(void) {if(state==PC_NET_READY)state=PC_NET_PLAYING;}
const uint8_t *pc_net_save(void) {return shared_save;}
const char *pc_net_code(void) {return key;}
const char *pc_net_error(void) {return error_text;}
unsigned pc_net_delay(void) {return delay;}
unsigned pc_net_port(void) {return server_port;}
unsigned pc_net_ping(void) {return ping_ms;}
int pc_net_peer_menu(void) {return peer_menu;}
uint32_t pc_net_frame(void) {return next_frame;}
void pc_net_local_ip(char out[16]) {
    WSADATA data;SOCKET s;struct sockaddr_in route={0},own={0};int len=sizeof(own);
    strcpy(out,"127.0.0.1");if(WSAStartup(MAKEWORD(2,2),&data))return;
    s=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);route.sin_family=AF_INET;route.sin_port=htons(53);
    inet_pton(AF_INET,"1.1.1.1",&route.sin_addr);
    /* UDP connect selects a route locally. No packet is sent to this address. */
    if(s!=INVALID_SOCKET) {
        if(!connect(s,(struct sockaddr*)&route,sizeof(route))&&!getsockname(s,(struct sockaddr*)&own,&len))
            inet_ntop(AF_INET,&own.sin_addr,out,16);
        closesocket(s);
    }
    WSACleanup();
}
