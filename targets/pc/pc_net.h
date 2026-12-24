/* SPDX-License-Identifier: GPL-3.0-or-later
 * Experimental direct netplay by Cappuccin0PT.
 * Original PC port Copyright (C) 2026 Marsupial Solutions LLC. */
#ifndef PC_NET_H
#define PC_NET_H
#include <stddef.h>
#include <stdint.h>
#define PC_NET_SAVE 8192
#define PC_NET_ID 192
#define PC_NET_DEFAULT_PORT 27888
enum { PC_NET_IDLE, PC_NET_LISTENING, PC_NET_CONNECTING, PC_NET_HANDSHAKE,
       PC_NET_READY, PC_NET_PLAYING, PC_NET_FAILED };
typedef struct PcNetAddress { char ip[16], code[33]; unsigned port; } PcNetAddress;
int pc_net_parse(const char *text, const char *code, PcNetAddress *out);
int pc_net_make_invite(const char *ip,int discord,int portuguese,char *out,size_t capacity);
void pc_net_configure(const char identity[PC_NET_ID], const uint8_t save[PC_NET_SAVE]);
void pc_net_seed(const uint8_t save[PC_NET_SAVE]);
int pc_net_host(unsigned port, unsigned delay);
#define PC_LAN_ROWS 4
int pc_lan_host(unsigned port,unsigned frames);
int pc_lan_hosting(void);
int pc_lan_browse(void);
const PcNetAddress *pc_lan_row(int index);
void pc_lan_refresh(void);
int pc_net_join(const char *address, const char *code);
void pc_net_pump(int menu_open);
void pc_net_close(void);
int pc_net_state(void);
int pc_net_role(void); /* host 0, guest 1; each uses their local P1 controls */
int pc_net_take_start(void);
void pc_net_launch(void);
const uint8_t *pc_net_save(void);
const char *pc_net_code(void);
const char *pc_net_error(void);
unsigned pc_net_delay(void);
unsigned pc_net_port(void);
unsigned pc_net_ping(void);
int pc_net_peer_menu(void);
uint32_t pc_net_frame(void);
void pc_net_local_ip(char out[16]);
/* No allocations or blocking I/O. 1: a pair of inputs, 0: wait, -1: closed/error.
 * Repeated calls while waiting retain the original input/hash for this frame. */
int pc_net_step(uint32_t local_pad, uint64_t digest, uint32_t pads[2]);
#endif
