/* SPDX-License-Identifier: GPL-3.0-or-later
 * Test the real registration functions with HKCU redirected to a private key.
 * No connectpapi association is installed for the real Windows user. */
#include "pc_frontend.c"
int main(void)
{
 HKEY sandbox=NULL,k;wchar_t location[180],value[PATHN*3];DWORD bytes,kind;int result=1;
 _snwprintf(location,180,L"Software\\PapriumNetRegistrationTest-%lu",GetCurrentProcessId());
 if(RegCreateKeyExW(HKEY_CURRENT_USER,location,0,NULL,0,KEY_ALL_ACCESS,NULL,&sandbox,NULL))return 2;
 if(RegOverridePredefKey(HKEY_CURRENT_USER,sandbox))goto cleanup;
 lang=1;wcscpy(program,L"C:\\Example\\Paprium Preview");wcscpy(data_folder,L"C:\\Example\\Player Data");
 online_links(1);
 if(!strstr(net_message,"enabled"))goto restore;
 if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Classes\\connectpapi\\shell\\open\\command",0,KEY_ALL_ACCESS,&k))goto restore;
 bytes=sizeof(value);kind=0;
 if(RegQueryValueExW(k,NULL,NULL,&kind,(BYTE*)value,&bytes)||kind!=REG_SZ) {RegCloseKey(k);goto restore;}
 if(wcscmp(value,L"\"C:\\Example\\Paprium Preview\\Paprium.exe\" --frontend --frontend-data \"C:\\Example\\Player Data\" \"%1\"")) {RegCloseKey(k);goto restore;}
 /* Removal must preserve another installation's handler. */
 const wchar_t *other=L"\"C:\\Other\\Paprium.exe\" \"%1\"";
 RegSetValueExW(k,NULL,0,REG_SZ,(const BYTE*)other,(DWORD)((wcslen(other)+1)*sizeof(wchar_t)));RegCloseKey(k);
 online_links(0);if(!strstr(net_message,"preserved"))goto restore;
 online_links(1);online_links(0);if(!strstr(net_message,"removed"))goto restore;
 if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Classes\\connectpapi",0,KEY_READ,&k)==ERROR_SUCCESS) {RegCloseKey(k);goto restore;}
 result=0;
restore:
 RegOverridePredefKey(HKEY_CURRENT_USER,NULL);
cleanup:
 RegCloseKey(sandbox);RegDeleteTreeW(HKEY_CURRENT_USER,location);
 if(!result)puts("PASS: exact quoted URI handler, per-user registration/removal, foreign handler preserved; real association untouched");
 return result;
}
