/* Windows playback routing. IPolicyConfig is an undocumented Windows COM ABI.
   The watcher inherits only the route snapshot, never any audio samples. */
typedef struct {
 WCHAR cable[1024],prior[3][1024];
 volatile LONG owned;
} Route;
static Route *route;
static HANDLE mapping,watcher;
static volatile LONG ready;
static int switched,restoreFailed;
static int sameID(LPCWSTR a,LPCWSTR b){return a&&b&&*a&&*b&&!lstrcmpiW(a,b);}
static int currentDevice(int role,WCHAR *out){
 IMMDeviceEnumerator *en=NULL;IMMDevice *dev=NULL;LPWSTR id=NULL;out[0]=0;
 if(SUCCEEDED(devices(&en))&&SUCCEEDED(IMMDeviceEnumerator_GetDefaultAudioEndpoint(en,eRender,(ERole)role,&dev))&&
    SUCCEEDED(IMMDevice_GetId(dev,&id)))lstrcpynW(out,id,1024);
 CoTaskMemFree(id);RELEASE(dev);RELEASE(en);return *out!=0;
}
static int setDevice(int role,LPCWSTR id){
 static const GUID cls={0x870af99c,0x171d,0x4f9e,{0xaf,0x0d,0xe6,0x3d,0xf4,0x0c,0x2b,0xc9}};
 static const GUID iid={0xf8679f50,0x850a,0x41cf,{0x9c,0x72,0x43,0x0f,0x29,0x02,0x90,0xc8}};
 typedef HRESULT (STDMETHODCALLTYPE *SetEndpoint)(void*,LPCWSTR,ERole);
 typedef struct {void *preceding[13];SetEndpoint set;} PolicyTable;
 typedef struct {PolicyTable *table;} Policy;
 Policy *policy=NULL;
 if(FAILED(CoCreateInstance(&cls,NULL,CLSCTX_INPROC_SERVER,&iid,(void**)&policy)))return 0;
 HRESULT hr=policy->table->set(policy,id,(ERole)role);
 RELEASE(policy);
 if(FAILED(hr))return 0;
 WCHAR now[1024];
 for(int i=0;i<12;i++){if(currentDevice(role,now)&&sameID(now,id))return 1;Sleep(20);}
 return 0;
}
static int restore(Route *r){
 if(!r)return 1;
 WCHAR now[1024];int mask=0;
 for(int i=0;i<3;i++)if(r->owned&(1<<i)){
  if(!currentDevice(i,now))continue;
  if(sameID(now,r->cable))mask|=1<<i;
  else InterlockedAnd(&r->owned,~(1<<i)); // manual changes take priority
 }
 for(int i=0;i<3;i++)if(mask&(1<<i)){
  if(setDevice(i,r->prior[i]))InterlockedAnd(&r->owned,~(1<<i));
 }
 return !r->owned;
}
static int watchParent(const char *arg){
 unsigned long pid=0;unsigned long long raw=0;
 if(sscanf(arg,"%lu,%llu",&pid,&raw)!=2)return 2;
 HANDLE parent=OpenProcess(SYNCHRONIZE,FALSE,pid);
 Route *r=MapViewOfFile((HANDLE)(uintptr_t)raw,FILE_MAP_WRITE,0,0,sizeof(Route));
 if(!r||!parent)return 3;
 while(WaitForSingleObject(parent,250)==WAIT_TIMEOUT){
  if(InterlockedCompareExchange(&r->owned,0,0)==-1)return 0;
 }
 if(r->owned>0)restore(r);
 UnmapViewOfFile(r);CloseHandle(parent);return 0;
}
static int initWatcher(void){
 SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};
 mapping=CreateFileMappingW(INVALID_HANDLE_VALUE,&sa,PAGE_READWRITE,0,sizeof(Route),NULL);
 if(!mapping)return 0;
 route=MapViewOfFile(mapping,FILE_MAP_WRITE,0,0,sizeof(Route));
 if(!route)return 0;
 WCHAR exe[2048],cmd[2200];GetModuleFileNameW(NULL,exe,2048);
 swprintf(cmd,2200,L"\"%ls\" --watch=%lu,%llu",exe,GetCurrentProcessId(),(unsigned long long)(uintptr_t)mapping);
 STARTUPINFOW si={.cb=sizeof(si)};PROCESS_INFORMATION pi={0};
 if(!CreateProcessW(exe,cmd,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,NULL,&si,&pi))return 0;
 CloseHandle(pi.hThread);watcher=pi.hProcess;return 1;
}
static int snapshotRoute(void){
 if(!route||!watcher||WaitForSingleObject(watcher,0)!=WAIT_TIMEOUT)return 0;
 if(route->owned&&!restore(route))return 0;
 lstrcpynW(route->cable,ids[src],1024);
 for(int i=0;i<3;i++){
  if(!currentDevice(i,route->prior[i]))return 0;
  if(i==eMultimedia&&sameID(route->prior[i],route->cable))return 0;
 }
 return 1;
}
static int switchRoute(void){
 WCHAR now[1024];
 if(WaitForSingleObject(watcher,0)!=WAIT_TIMEOUT)return 0;
 int mask=0;
 for(int i=0;i<3;i++){
  if(!currentDevice(i,now))return 0;
  if(i==2&&!sameID(route->prior[i],route->prior[1]))continue;
  if(!sameID(now,route->prior[i])&&!sameID(now,route->cable))return 0;
  if(!sameID(route->prior[i],route->cable))mask|=1<<i;
 }
 InterlockedExchange(&route->owned,mask);
 for(int i=0;i<3;i++)if(mask&(1<<i)){
  if(!currentDevice(i,now)||(!sameID(now,route->cable)&&!setDevice(i,route->cable)))return 0;
 }
 return 1;
}
