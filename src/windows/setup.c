// Offline per-user installer. Keep this host x86 baseline: no audio DLL import.
#define UNICODE
#define _UNICODE
#define COBJMACROS
#include <windows.h>
#include <shlobj.h>
#include <stdio.h>
#include "cpu.h"
#define TITLE L"VELORA Desktop Beta 3 · Windows"
typedef struct {const BYTE *bytes;DWORD len;} Payload;
static Payload loadFile(int id){
 HRSRC r=FindResourceW(NULL,MAKEINTRESOURCEW(id),RT_RCDATA);
 if(!r)return (Payload){0};
 HGLOBAL h=LoadResource(NULL,r);
 return (Payload){h?LockResource(h):NULL,SizeofResource(NULL,r)};
}
static int fail(LPCWSTR text,DWORD e){
 WCHAR msg[600];
 swprintf(msg,600,L"%ls\n\n오류 코드 0x%08lX",text,e);
 MessageBoxW(NULL,msg,TITLE,MB_OK|MB_ICONERROR);
 return 1;
}
static int sameFile(LPCWSTR file,Payload p){
 HANDLE f=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
 if(f==INVALID_HANDLE_VALUE)return 0;
 LARGE_INTEGER size;
 int ok=GetFileSizeEx(f,&size)&&size.QuadPart==p.len;
 BYTE buf[8192];
 for(DWORD i=0;ok&&i<p.len;){
  DWORD n=p.len-i,got=0;if(n>sizeof buf)n=sizeof buf;
  ok=ReadFile(f,buf,n,&got,NULL)&&got==n&&!memcmp(buf,p.bytes+i,n);
  i+=n;
 }
 CloseHandle(f);return ok;
}
// Only replace a file matching a known payload. VeloraData is never modified.
static DWORD installFile(LPCWSTR path,Payload p,Payload alt){
 DWORD flags=GetFileAttributesW(path),mode=MOVEFILE_WRITE_THROUGH;
 if(flags!=INVALID_FILE_ATTRIBUTES){
  if(flags&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))return ERROR_ACCESS_DENIED;
  if(sameFile(path,p))return 0;
  if(!alt.bytes||!sameFile(path,alt))return ERROR_ALREADY_EXISTS;
  mode|=MOVEFILE_REPLACE_EXISTING;
 }
 WCHAR tmp[MAX_PATH];swprintf(tmp,MAX_PATH,L"%ls.%lu.tmp",path,GetCurrentProcessId());
 HANDLE f=CreateFileW(tmp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
 if(f==INVALID_HANDLE_VALUE)return GetLastError();
 DWORD written=0,err=0;
 if(!WriteFile(f,p.bytes,p.len,&written,NULL)||!FlushFileBuffers(f))err=GetLastError();
 if(!err&&written!=p.len)err=ERROR_WRITE_FAULT;
 CloseHandle(f);
 if(!err&&!sameFile(tmp,p))err=ERROR_CRC;
 if(!err&&!MoveFileExW(tmp,path,mode))err=GetLastError();
 if(err)DeleteFileW(tmp);
 return err;
}
static DWORD runApp(LPCWSTR path,LPCWSTR dir,int check){
 WCHAR cmd[400];swprintf(cmd,400,L"\"%ls\"%ls",path,check?L" --probe":L"");
 STARTUPINFOW si={.cb=sizeof(si)};PROCESS_INFORMATION pi={0};
 if(!CreateProcessW(path,cmd,NULL,NULL,FALSE,0,NULL,dir,&si,&pi))return GetLastError();
 CloseHandle(pi.hThread);
 DWORD result=0;
 if(check){
  DWORD w=WaitForSingleObject(pi.hProcess,20000);
  if(w!=WAIT_OBJECT_0)result=w==WAIT_TIMEOUT?ERROR_TIMEOUT:GetLastError();
  else if(!GetExitCodeProcess(pi.hProcess,&result))result=GetLastError();
 }
 CloseHandle(pi.hProcess);return result;
}
static int shortcut(LPCWSTR path,LPCWSTR dir){
 WCHAR programs[MAX_PATH],link[MAX_PATH];
 if(FAILED(SHGetFolderPathW(NULL,CSIDL_PROGRAMS,NULL,0,programs))||lstrlenW(programs)>220)return 0;
 swprintf(link,MAX_PATH,L"%ls\\VELORA Desktop Beta 3.lnk",programs);
 if(GetFileAttributesW(link)!=INVALID_FILE_ATTRIBUTES)return 0;
 if(FAILED(CoInitializeEx(NULL,COINIT_APARTMENTTHREADED)))return 0;
 IShellLinkW *sl=NULL;IPersistFile *pf=NULL;
 HRESULT hr=CoCreateInstance(&CLSID_ShellLink,NULL,CLSCTX_INPROC_SERVER,&IID_IShellLinkW,(void**)&sl);
 if(SUCCEEDED(hr))hr=IShellLinkW_SetPath(sl,path);
 if(SUCCEEDED(hr))hr=IShellLinkW_SetWorkingDirectory(sl,dir);
 if(SUCCEEDED(hr))hr=IShellLinkW_QueryInterface(sl,&IID_IPersistFile,(void**)&pf);
 if(SUCCEEDED(hr))hr=IPersistFile_Save(pf,link,TRUE);
 if(pf)IPersistFile_Release(pf);
 if(sl)IShellLinkW_Release(sl);
 CoUninitialize();return SUCCEEDED(hr);
}
int WINAPI WinMain(HINSTANCE h,HINSTANCE prev,LPSTR cmd,int show){
 SetProcessDPIAware();
 enum VTarget target=detectTarget(!strcmp(cmd,"--safe"));
 if(!strcmp(cmd,"--probe")){
  for(int i=201;i<=204;i++)if(!loadFile(i).bytes)return 30;
  return target==V_UNSUPPORTED?31:target==V_AVX2?0:34;
 }
 if(target==V_UNSUPPORTED)return fail(L"이 PC에서 Windows x64 앱을 실행할 수 없습니다. 설치하지 않았습니다.",ERROR_BAD_EXE_FORMAT);
 WCHAR base[MAX_PATH],dir[MAX_PATH],exe[MAX_PATH],core[MAX_PATH],legal[MAX_PATH];
 if(FAILED(SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA,NULL,0,base))||!base[0]||lstrlenW(base)>195)
  return fail(L"사용자 설치 경로를 확인할 수 없습니다.",ERROR_BAD_PATHNAME);
 swprintf(dir,MAX_PATH,L"%ls\\VELORA Desktop Beta 3",base);
 swprintf(exe,MAX_PATH,L"%ls\\Velora.exe",dir);
 swprintf(core,MAX_PATH,L"%ls\\core.dll",dir);
 swprintf(legal,MAX_PATH,L"%ls\\Notices.txt",dir);
 HANDLE lock=CreateMutexW(NULL,FALSE,L"Local\\VELORA.Setup.Beta3");
 if(!lock||GetLastError()==ERROR_ALREADY_EXISTS)return fail(L"다른 설치 창을 닫고 다시 시도하세요.",ERROR_BUSY);
 HANDLE app=OpenMutexW(SYNCHRONIZE,FALSE,L"Local\\VELORA.Public.Playback.1");
 if(app||GetLastError()==ERROR_ACCESS_DENIED)return fail(L"트레이에서 기존 벨로라를 완전히 종료한 뒤 다시 실행하세요.",ERROR_BUSY);
 Payload pkg[4];
 for(int i=0;i<4;i++){
  pkg[i]=loadFile(201+i);
  if(!pkg[i].bytes||!pkg[i].len)return fail(L"설치 파일을 다시 받아 주세요.",ERROR_RESOURCE_DATA_NOT_FOUND);
 }
 WCHAR text[900];
 swprintf(text,900,L"이 PC에 맞는 %ls 버전을 설치할까요?\n\n%ls\n\n설치 후 소리를 출력하지 않고 엔진을 검사합니다. 기존 휴대용 앱 폴더와 설정은 그대로 둡니다.\n\nVB-CABLE 드라이버는 별도입니다.",target==V_AVX2?L"x64 + AVX2":L"기본 x64",dir);
 if(MessageBoxW(NULL,text,TITLE,MB_OKCANCEL|MB_ICONINFORMATION)!=IDOK)return 0;
 if(!CreateDirectoryW(dir,NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return fail(L"설치 폴더를 만들 수 없습니다.",GetLastError());
 DWORD flags=GetFileAttributesW(dir);
 if(!(flags&FILE_ATTRIBUTE_DIRECTORY)||(flags&FILE_ATTRIBUTE_REPARSE_POINT))return fail(L"설치 경로가 올바르지 않습니다.",ERROR_BAD_PATHNAME);
 DWORD error=installFile(core,pkg[2],(Payload){0});
 if(!error)error=installFile(legal,pkg[3],(Payload){0});
 if(error)return fail(L"기존 파일이나 폴더 권한을 확인하세요. 다른 버전은 덮어쓰지 않습니다.",error);
 for(;;){
  int fast=target==V_AVX2;
  error=installFile(exe,pkg[fast],pkg[!fast]);
  if(error)return fail(L"실행 파일을 설치할 수 없습니다. 기존 앱을 종료하고 경로를 확인하세요.",error);
  error=runApp(exe,dir,1);
  if(!error)break;
  if(!fast||error==ERROR_TIMEOUT)return fail(L"엔진 실행 검사에 실패했습니다. 오디오 설정은 변경하지 않았습니다.",error);
  target=V_BASE;
 }
 int added=shortcut(exe,dir);
 swprintf(text,900,L"%ls 실행 검사에 통과했습니다.\n%ls\n%ls\n\n지금 실행할까요? VB-CABLE이 연결돼 있으면 기본 출력이 바뀔 수 있습니다.",target==V_AVX2?L"x64 + AVX2":L"기본 x64",added?L"시작 메뉴에 바로가기를 만들었습니다.":L"실행 파일 위치",exe);
 if(MessageBoxW(NULL,text,TITLE,MB_YESNO|MB_ICONINFORMATION)==IDYES){
  error=runApp(exe,dir,0);
  if(error)return fail(L"앱을 실행할 수 없습니다.",error);
 }
 return 0;
}
