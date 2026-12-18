/* SPDX-License-Identifier: GPL-3.0-or-later
 * Bounded Windows connects for the vendored MiniUPnPc build. */
#ifndef PC_NAT_SOCKET_H
#define PC_NAT_SOCKET_H
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include "../../third_party/miniupnpc/src/receivedata.h"
int pc_nat_connect(SOCKET s,const struct sockaddr *address,int length);
int pc_nat_receive(SOCKET s,char *data,int length,int timeout,unsigned int *scope);
/* Winsock declarations have already been read, so only vendor calls are wrapped. */
#define connect pc_nat_connect
#ifndef PC_NAT_NO_RECEIVE_REMAP
#define receivedata pc_nat_receive
#endif
#endif
