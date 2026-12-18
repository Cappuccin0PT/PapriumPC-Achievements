/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Cappuccin0PT
 * Launcher entry point by Cappuccin0PT. The runtime keeps pc_port.exe because
 * locally generated game DLLs import that module name. This windowless entry
 * forwards arguments, environment and output, then waits for the runtime.
 */
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <wchar.h>
#include <stdlib.h>
#include <shellapi.h>

/* A browser-supplied URI is data, never a source of runtime command-line flags.
   Only the exact registered activation form (or a sole URI) is accepted. */
static int valid_activation(void)
{
    int count=0,uri=-1;wchar_t **args=CommandLineToArgvW(GetCommandLineW(),&count);
    if(!args)return 0;
    for(int i=1;i<count;i++)if(!_wcsnicmp(args[i],L"connectpapi:",12)) {if(uri>=0){LocalFree(args);return 0;}uri=i;}
    if(uri>=0) {
        int form=(count==2&&uri==1)||(count==5&&uri==4&&!wcscmp(args[1],L"--frontend")&&!wcscmp(args[2],L"--frontend-data"));
        const wchar_t *url=args[uri];
        if(!form||wcslen(url)>255||_wcsnicmp(url,L"connectpapi://",14)) {LocalFree(args);return 0;}
        for(const wchar_t *p=url;*p;p++)if(!((*p>=L'a'&&*p<=L'z')||(*p>=L'A'&&*p<=L'Z')||(*p>=L'0'&&*p<=L'9')||wcschr(L":/.?=",*p))) {LocalFree(args);return 0;}
    }
    LocalFree(args);return 1;
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE previous,PWSTR arguments,int show)
{
    wchar_t runtime[32768];
    STARTUPINFOW startup={0};PROCESS_INFORMATION child={0};DWORD result=2;
    (void)instance;(void)previous;(void)show;
    if(!valid_activation())return 2;
    DWORD length=GetModuleFileNameW(NULL,runtime,32768);
    if(!length||length>=32768)return 2;
    wchar_t *slash=wcsrchr(runtime,L'\\');if(!slash)return 2;
    if((size_t)(slash-runtime)+13>=32768)return 2;
    wcscpy(slash+1,L"pc_port.exe");
    size_t count=wcslen(runtime)+wcslen(arguments)+5;
    if(count>32767)return 2;
    wchar_t *command=calloc(count,sizeof(wchar_t));if(!command)return 2;
    _snwprintf(command,count,L"\"%ls\" %ls",runtime,arguments);
    startup.cb=sizeof(startup);
    startup.dwFlags=STARTF_USESTDHANDLES;
    startup.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
    startup.hStdOutput=GetStdHandle(STD_OUTPUT_HANDLE);
    startup.hStdError=GetStdHandle(STD_ERROR_HANDLE);
    HANDLE job=CreateJobObjectW(NULL,NULL);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits={0};
    limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if(!job||!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof(limits))) {
        if(job)CloseHandle(job);
        free(command);return 2;
    }
    if(CreateProcessW(runtime,command,NULL,NULL,TRUE,CREATE_SUSPENDED,NULL,NULL,&startup,&child)) {
        if(!AssignProcessToJobObject(job,child.hProcess)) {
            TerminateProcess(child.hProcess,2);CloseHandle(child.hThread);
            CloseHandle(child.hProcess);CloseHandle(job);free(command);return 2;
        }
        ResumeThread(child.hThread);CloseHandle(child.hThread);
        if(WaitForSingleObject(child.hProcess,INFINITE)==WAIT_OBJECT_0)
            GetExitCodeProcess(child.hProcess,&result);
        CloseHandle(child.hProcess);
        /* Soft Reset can hand off to another runtime in the same job. Stay
           alive for it too, so the launcher's play session covers the game. */
        JOBOBJECT_BASIC_ACCOUNTING_INFORMATION accounting;
        while(QueryInformationJobObject(job,JobObjectBasicAccountingInformation,&accounting,sizeof(accounting),NULL)&&accounting.ActiveProcesses)
            Sleep(50);
    } else {
        const wchar_t *headless=wcsstr(arguments,L"--prepare-content");
        if(!headless)MessageBoxW(NULL,L"pc_port.exe could not be started. Extract the complete PapriumPC-Achievements ZIP.",L"Paprium",MB_OK|MB_ICONERROR);
    }
    CloseHandle(job);free(command);return (int)result;
}
