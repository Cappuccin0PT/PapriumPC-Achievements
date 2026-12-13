/* SPDX-License-Identifier: GPL-3.0-or-later
 * Synthetic integration of the production adapter/profile and real SDK.
 * Named pipe stands in for RecompLauncher. No ROM or real player data.
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "pc_recomp.h"
#include "pc_achievements_game.h"

static HANDLE listening, finished;
static char received[1000000];
static DWORD WINAPI serve(LPVOID unused)
{
    DWORD got, sent; size_t length=0;
    (void)unused;
    if (!ConnectNamedPipe(listening,NULL) && GetLastError()!=ERROR_PIPE_CONNECTED) return 1;
    const char *reply="{\"t\":\"quiet\"}\n{\"t\":\"list\",\"achievements\":[]}\n";
    assert(WriteFile(listening,reply,(DWORD)strlen(reply),&sent,NULL));
    while (length<sizeof(received)-1 && ReadFile(listening,received+length,(DWORD)(sizeof(received)-1-length),&got,NULL) && got) length+=got;
    received[length]=0;SetEvent(finished);return 0;
}
static int occurrences(const char *text, const char *part)
{
    int n=0;while((text=strstr(text,part))) {++n;text+=strlen(part);}return n;
}
static void pump(void) { for(int i=0;i<30;i++) {pc_recomp_frame();Sleep(2);} }
int main(int argc,char **argv)
{
    PcAchievements p;size_t n;char path[2048],pipe[120];
    assert(argc==3);
    const PcAchievementDef *defs=pc_achievements_definitions(&n);assert(n==51);
    snprintf(path,sizeof(path),"%s/profile.dat",argv[1]);
    assert(!pc_achievements_open(&p,defs,n,path,NULL,NULL));
    assert(pc_achievements_event(&p,"boss_01",0,1)==1);
    if(!strcmp(argv[2],"pipe")) {
        snprintf(pipe,sizeof(pipe),"\\\\.\\pipe\\PapriumTest-%lu",GetCurrentProcessId());
        listening=CreateNamedPipeA(pipe,PIPE_ACCESS_DUPLEX,PIPE_TYPE_BYTE|PIPE_READMODE_BYTE|PIPE_WAIT,1,4096,4096,0,NULL);
        assert(listening!=INVALID_HANDLE_VALUE);finished=CreateEventW(NULL,TRUE,FALSE,NULL);
        assert(CreateThread(NULL,0,serve,NULL,0,NULL));
        assert(!_putenv_s("RL_SESSION",pipe));
    }
    pc_recomp_start(&p,1);pump();
    if(!strcmp(argv[2],"pipe"))assert(pc_recomp_quiet());else assert(!pc_recomp_quiet());
    /* Earlier local unlock still produces one fresh live event on a re-earn. */
    assert(pc_achievements_event(&p,"boss_01",0,2)==0);
    assert(pc_achievements_event(&p,"boss_01",0,3)==0);
    for(size_t i=1;i<n;i++) assert(pc_achievements_event(&p,defs[i].event,0,4)==1);
    /* Travel reports Casual but sends no achievement. A later real rule may
       re-earn a diagnostic event from the already-recorded QA profile. */
    pc_recomp_teleport();pc_recomp_simulated_prerequisites();pump();
    assert(pc_achievements_event(&p,"boss_01",0,4)==0);
    /* Assisted/historical decisions are suppressed, including SDK side effects. */
    pc_recomp_assisted();pc_recomp_assisted();pc_achievements_assisted(&p);
    assert(pc_achievements_event(&p,"boss_02",0,5)==0);
    assert(pc_achievements_event(&p,"boss_03",1,5)==0);
    pump();pc_recomp_shutdown();pc_achievements_close(&p);
    if(!strcmp(argv[2],"pipe")) {
        assert(WaitForSingleObject(finished,5000)==WAIT_OBJECT_0);
        assert(strstr(received,"\"game\":\"papriumpc-achievements\""));
        assert(strstr(received,"\"version\":\"0.7.8-alpha\""));
        assert(strstr(received,"\"t\":\"save_loaded\""));
        assert(occurrences(received,"\"name\":\"boss_01\"")==3);
        assert(occurrences(received,"\"earlier\":true")==1);
        assert(occurrences(received,"\"t\":\"event\"")==53);
        assert(occurrences(received,"qa_teleport")==1);
        assert(occurrences(received,"qa_simulated_prerequisites")==1);
        assert(occurrences(received,"experimental_detectors")==1);
        assert(occurrences(received,"cheats_or_debug")==1);
        for(size_t i=1;i<n;i++) {char pattern[120];snprintf(pattern,sizeof(pattern),"\"name\":\"%s\"",defs[i].event);assert(occurrences(received,pattern)==1);}
        DisconnectNamedPipe(listening);CloseHandle(listening);CloseHandle(finished);
    }
    puts("PASS: real adapter + SDK, 51 live IDs, historical re-earn, Casual, assisted exclusion and toast ownership");return 0;
}
