/* SPDX-License-Identifier: GPL-3.0-or-later
 * Included by pc_frontend.c before opening any profile or game files. */
static int portable_dir(const wchar_t *dir) {
 if(CreateDirectoryW(dir,NULL))return 1;
 DWORD a=GetFileAttributesW(dir);
 return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY)&&!(a&FILE_ATTRIBUTE_REPARSE_POINT);
}

static int portable_move(const wchar_t *src,const wchar_t *dst) {
 /* Same-volume rename is atomic. Never replace an existing destination. */
 if(MoveFileExW(src,dst,MOVEFILE_WRITE_THROUGH))return 1;
 if(GetLastError()!=ERROR_NOT_SAME_DEVICE)return 0;
 wchar_t tmp[PATHN];
 if(_snwprintf(tmp,PATHN,L"%ls.import-%lu",dst,GetCurrentProcessId())<0)return 0;
 HANDLE in=CreateFileW(src,GENERIC_READ|DELETE,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,NULL);
 if(in==INVALID_HANDLE_VALUE)return 0;
 HANDLE out=CreateFileW(tmp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
 if(out==INVALID_HANDLE_VALUE){CloseHandle(in);return 0;}
 unsigned char bytes[65536]; DWORD n,w; int ok=1;
 for(;;){
  if(!ReadFile(in,bytes,sizeof bytes,&n,NULL)){ok=0;break;}
  if(!n)break;
  if(!WriteFile(out,bytes,n,&w,NULL)||w!=n){ok=0;break;}
 }
 if(ok)ok=FlushFileBuffers(out);
 CloseHandle(out);
 if(ok)ok=MoveFileExW(tmp,dst,MOVEFILE_WRITE_THROUGH);
 if(ok){
  FILE_DISPOSITION_INFO remove={TRUE};
  if(!SetFileInformationByHandle(in,FileDispositionInfo,&remove,sizeof remove))
   fprintf(stderr,"Original kept after copying to game folder.\n");
 }else DeleteFileW(tmp);
 CloseHandle(in);
 return ok;
}

static int portable_setup(const wchar_t *standard,int prepare,int hidden) {
 static const wchar_t *files[]={
  L"paprium.sav",L"paprium.sav.bak",L"paprium.sav.bak.kept",L"online-host.sav",
  L"online-host.sav.bak",L"conquistas.dat",L"conquistas.dat.events.log",
  L"paprium_pc.cfg",L"frontend_ui.cfg",
  L"paprium.bin",L"build_record.txt",L"pc_game.dll"
 };
 enum { TOTAL=sizeof files/sizeof files[0], CACHE=TOTAL-3 };
 wchar_t app[PATHN],old[PATHN],cache[PATHN],work[PATHN],from[PATHN],to[PATHN],
         marker[PATHN],pending[PATHN],oldwork[PATHN];
 int selected[TOTAL]={0},count=0,legacy=0;
 HWND panel=NULL,bar=NULL;
 if(!portable_dir(data_folder))goto error;
 /* Custom profiles, previews outside the installation and test folders stay isolated. */
 size_t len=wcslen(data_folder);
 while(len>3&&(data_folder[len-1]==L'\\'||data_folder[len-1]==L'/'))data_folder[--len]=0;
 if(_wcsicmp(standard,data_folder))return 1;
 path(marker,data_folder,L".migrated-v1");
 if(exists(marker))return 1;
 DWORD size=GetEnvironmentVariableW(L"LOCALAPPDATA",app,PATHN);
 if(!size||size>PATHN-100||len>PATHN-100)return 1;
 path(pending,data_folder,L".migrating-v1");
 int resume=exists(pending);
 if(resume){
  FILE *f=_wfopen(pending,L"rb");if(!f)goto error;
  int c=fgetc(f);fclose(f);
  if(c!='0'&&c!='1')goto error;
  legacy=c=='1';
 }
 path(cache,data_folder,L"cache");path(work,cache,L"Paprium PC");
 /* Never combine an established portable profile with another user's cache or saves. */
 if(!resume)for(int i=0;i<TOTAL;i++){
  path(to,i<CACHE?data_folder:work,files[i]);
  if(exists(to))return 1;
 }
 for(;legacy<2;legacy++){
  path(old,app,legacy?L"Paprium PC":L"Paprium PC Local");
  if(legacy)wcscpy(oldwork,old);
  else path(oldwork,old,L"cache\\Paprium PC");
  /* The original standalone port's DLL has a different host. Rebuild from its ROM. */
  for(int i=0;i<(legacy?CACHE+1:TOTAL);i++){
   path(from,i<CACHE?old:oldwork,files[i]);
   path(to,i<CACHE?data_folder:work,files[i]);
   if(exists(from)&&!exists(to)){
    if(GetFileAttributesW(from)&FILE_ATTRIBUTE_REPARSE_POINT)goto error;
    selected[i]=1;count++;
   }
  }
  if(count||resume)break;
 }
 if(!count&&!resume)return 1;
 if(!portable_dir(cache)||!portable_dir(work))goto error;
 if(!resume){
  HANDLE h=CreateFileW(pending,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
  if(h==INVALID_HANDLE_VALUE)goto error;
  DWORD written;
  int ok=WriteFile(h,legacy?"1":"0",1,&written,NULL)&&written==1&&FlushFileBuffers(h);
  CloseHandle(h);if(!ok){DeleteFileW(pending);goto error;}
 }
 if(!hidden&&!prepare&&count){
  panel=CreateWindowExW(WS_EX_APPWINDOW,L"STATIC",L"Paprium",WS_CAPTION|WS_POPUP,
    (GetSystemMetrics(SM_CXSCREEN)-420)/2,(GetSystemMetrics(SM_CYSCREEN)-135)/2,
    420,135,NULL,NULL,GetModuleHandleW(NULL),NULL);
  if(!panel)goto error;
  CreateWindowW(L"STATIC",L"Atualizar",WS_CHILD|WS_VISIBLE|SS_CENTER,10,14,390,25,panel,NULL,NULL,NULL);
  CreateWindowW(L"STATIC",NULL,WS_CHILD|WS_VISIBLE|SS_GRAYRECT,24,55,360,16,panel,NULL,NULL,NULL);
  bar=CreateWindowW(L"STATIC",NULL,WS_CHILD|WS_VISIBLE|SS_BLACKRECT,24,55,1,16,panel,NULL,NULL,NULL);
  ShowWindow(panel,SW_SHOW);UpdateWindow(panel);
 }
 int done=0;
 for(int i=0;i<TOTAL;i++)if(selected[i]){
  path(from,i<CACHE?old:oldwork,files[i]);
  path(to,i<CACHE?data_folder:work,files[i]);
  if(!portable_move(from,to))goto error;
  done++;
  if(prepare){printf("progress 0.%03d Atualizar\n",40*done/count);fflush(stdout);}
  if(panel){
   SetWindowPos(bar,HWND_TOP,24,55,360*done/count,16,SWP_NOACTIVATE);
   RedrawWindow(panel,NULL,NULL,RDW_INVALIDATE|RDW_UPDATENOW|RDW_ALLCHILDREN);
   Sleep(600/count);
  }
 }
 if(!MoveFileExW(pending,marker,MOVEFILE_WRITE_THROUGH))goto error;
 if(panel)DestroyWindow(panel);
 return 1;
error:
 if(panel)DestroyWindow(panel);
 fprintf(stderr,"Cannot update recompdata. Check folder permissions, space and open files.\n");
 if(!prepare&&!hidden)MessageBoxW(NULL,L"Não foi possível atualizar a pasta recompdata. Feche outras sessões e verifique o espaço e as permissões. Volte a abrir para continuar.",L"Paprium",MB_ICONERROR);
 return 0;
}
