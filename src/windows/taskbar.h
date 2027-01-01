// Keep the taskbar identity stable even when the portable exe is updated.
#include <stdio.h>
#include <shobjidl.h>
#include <propkey.h>
static const WCHAR appID[]=L"Velora.Audio.Public";
static HRESULT shellString(IPropertyStore *store,const PROPERTYKEY *key,LPCWSTR text){
 PROPVARIANT v={0};v.vt=VT_LPWSTR;v.pwszVal=(LPWSTR)text;
 return IPropertyStore_SetValue(store,key,&v);
}
static HRESULT taskbarIdentity(HWND hwnd){
 WCHAR path[2048],icon[2060],cmd[2060],label[2060];
 DWORD n=GetModuleFileNameW(NULL,path,2048);
 if(!n||n>=2048)return E_FAIL;
 swprintf(cmd,2060,L"\"%ls\"",path);
 swprintf(icon,2060,L"%ls,0",path);
 swprintf(label,2060,L"@%ls,-101",path);
 IPropertyStore *props=NULL;
 HRESULT hr=SHGetPropertyStoreForWindow(hwnd,&IID_IPropertyStore,(void**)&props);
 if(FAILED(hr))return hr;
 hr=shellString(props,&PKEY_AppUserModel_RelaunchCommand,cmd);
 if(SUCCEEDED(hr))hr=shellString(props,&PKEY_AppUserModel_RelaunchDisplayNameResource,label);
 if(SUCCEEDED(hr))hr=shellString(props,&PKEY_AppUserModel_RelaunchIconResource,icon);
 if(SUCCEEDED(hr))hr=shellString(props,&PKEY_AppUserModel_ID,appID);
 IPropertyStore_Release(props);
 return hr;
}
