/* SPDX-License-Identifier: GPL-3.0-or-later
 * Automatic UPnP NAT and invitation helpers by Cappuccin0PT.
 * Original PC port Copyright (C) 2026 Marsupial Solutions LLC. */
#ifndef PC_NAT_H
#define PC_NAT_H
#include <stddef.h>
#define PC_NAT_LEASE 600u
enum { PC_NAT_OFF, PC_NAT_DISCOVERING, PC_NAT_CHECKING, PC_NAT_READY,
       PC_NAT_REMOVING, PC_NAT_DONE, PC_NAT_FAILED };
enum { PC_NAT_OK, PC_NAT_NO_ROUTER, PC_NAT_NO_PUBLIC_IP, PC_NAT_CONFLICT,
       PC_NAT_ROUTER_ERROR, PC_NAT_PERMANENT_ONLY, PC_NAT_VERIFY_FAILED,
       PC_NAT_OWNER_CHANGED, PC_NAT_CLEANUP_FAILED };
typedef struct PcNatInfo {
    int state, reason, router_code;
    unsigned port, lease_seconds, generation;
    char public_ip[16];
} PcNatInfo;
int pc_nat_start(unsigned port);
void pc_nat_cancel(void); /* nonblocking; worker checks ownership before removal */
void pc_nat_snapshot(PcNatInfo *out);
void pc_nat_shutdown(void);
int pc_nat_gateway_url(const char *url,const char *gateway);
int pc_nat_public_ip(const char *ip);
#ifdef PC_NAT_TEST
/* Synthetic HTTP router fixtures only; absent in a normal build. */
int pc_nat_test_router(const char *root_url,const char *client,unsigned renew_ms);
#endif
#endif
