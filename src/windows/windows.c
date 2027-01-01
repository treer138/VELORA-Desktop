#define UNICODE
#define _UNICODE
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <commctrl.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include "taskbar.h"
#include "cpu.h"
#include <commdlg.h>
#include <shellapi.h>
#include <wctype.h>
#include "../engine/engine.h"
#ifdef VELORA_ADAPTIVE
#include "../engine/verify.h"
#endif
#include "../engine/probe.h"
static Engine engine;
static int details;
static HWND detailButton,originalButton,enhancedButton;
static void reflectHome(void);
static HWND win,input,output,presetMenu,presetHint,slider[6],value[6],runBtn,status,meter,refresh,matchBox,modeMenu;
static HFONT font;
static HWND effects[5];
static void syncEffects(int reset){
 int mask=0;
 for(int i=0;i<5;i++){
  if(reset)SendMessage(effects[i],BM_SETCHECK,BST_CHECKED,0);
  if(SendMessage(effects[i],BM_GETCHECK,0,0)==BST_CHECKED)mask|=1<<i;
  EnableWindow(effects[i],engine.preset!=STUDIO&&(!i||(mask&1)));
 }
 engine.cues=(mask&1)?mask>>1:0;
}
static HWND autoBox,detected,ab;
static WCHAR ids[128][1024],names[128][512];
static void comparison(int dry){
 engine.compareDry=dry;reflectHome();
 SetWindowText(ab,dry?L"A 원음 듣는 중":L"B 보정 듣는 중");
}
static int hints[128],chosen;
static void applyOutput(void);
static int autoOn(void){return SendMessage(autoBox,BM_GETCHECK,0,0)==BST_CHECKED;}

static HANDLE thread;
static volatile LONG quit;
static int src,dst,running;
static HRESULT error;
#define RELEASE(p) if(p){IUnknown_Release((IUnknown*)p);p=NULL;}
#define TRY(expr) do{hr=(expr);if(FAILED(hr))goto done;}while(0)
static HRESULT devices(IMMDeviceEnumerator **out){
 return CoCreateInstance(&CLSID_MMDeviceEnumerator,NULL,CLSCTX_ALL,&IID_IMMDeviceEnumerator,(void**)out);
}
#include "route.h"
static int knownOutput,recovering;
static void selectedProfile(void);
enum { SETUP_READY, NEED_OUTPUT, NEED_CABLE };
static int setupState;
static void setAvailability(int hasOutput,int hasCable){
 setupState=!hasOutput?NEED_OUTPUT:!hasCable?NEED_CABLE:SETUP_READY;
 EnableWindow(runBtn,!setupState);
 SetWindowText(status,setupState==NEED_OUTPUT?L"스피커나 헤드폰을 연결한 다음 다시 확인하세요.":
  setupState==NEED_CABLE?L"이미 설치했다면 CABLE Input이 활성화되어 있는지 확인하세요.":
  knownOutput?L"준비 완료  ·  시작을 누르면 보정이 켜집니다.":L"상세 설정에서 듣는 장치를 확인한 뒤 시작하세요.");
 reflectHome();
}
static void openSetupPage(void){
 LPCWSTR link=setupState==NEED_OUTPUT?L"ms-settings:sound":L"https://vb-audio.com/Cable/";
 if((INT_PTR)ShellExecuteW(win,L"open",link,NULL,NULL,SW_SHOWNORMAL)<=32)
  SetWindowText(status,setupState==NEED_OUTPUT?L"Windows 설정에서 시스템 > 소리를 열어 주세요.":L"브라우저에서 https://vb-audio.com/Cable/ 을 열어 주세요.");
}
static int scan(void){
 IMMDeviceEnumerator *en=NULL;IMMDeviceCollection *list=NULL;UINT n=0;int found=0;
 SendMessage(input,CB_RESETCONTENT,0,0);SendMessage(output,CB_RESETCONTENT,0,0);
 if(SUCCEEDED(devices(&en))&&SUCCEEDED(IMMDeviceEnumerator_EnumAudioEndpoints(en,eRender,DEVICE_STATE_ACTIVE,&list)))
 IMMDeviceCollection_GetCount(list,&n);
 for(UINT i=0;i<n&&found<128;i++){
  IMMDevice *dev=NULL;IPropertyStore *store=NULL;LPWSTR id=NULL;PROPVARIANT v={0};
  if(SUCCEEDED(IMMDeviceCollection_Item(list,i,&dev))&&SUCCEEDED(IMMDevice_GetId(dev,&id))&&
   SUCCEEDED(IMMDevice_OpenPropertyStore(dev,STGM_READ,&store))&&SUCCEEDED(IPropertyStore_GetValue(store,&PKEY_Device_FriendlyName,&v))&&v.vt==VT_LPWSTR){
   lstrcpynW(ids[found],id,1024);lstrcpynW(names[found],v.pwszVal,512);
   int cable=wcsstr(v.pwszVal,L"VB-Audio")&&wcsstr(v.pwszVal,L"CABLE");
   PROPVARIANT form={0};hints[found]=0;
   if(SUCCEEDED(IPropertyStore_GetValue(store,&PKEY_AudioEndpoint_FormFactor,&form))&&form.vt==VT_UI4){
    if(form.ulVal==Headphones||form.ulVal==Headset)hints[found]=4;
    if(form.ulVal==Speakers)hints[found]=1;
   }
   PropVariantClear(&form);
   HWND cb=cable?input:output;
   LRESULT pos=SendMessage(cb,CB_ADDSTRING,0,(LPARAM)names[found]);SendMessage(cb,CB_SETITEMDATA,pos,found++);
  }
  PropVariantClear(&v);CoTaskMemFree(id);RELEASE(store);RELEASE(dev)
 }
 IMMDevice *defaultDevice=NULL;LPWSTR defaultID=NULL;int selected=0;
 if(en&&SUCCEEDED(IMMDeviceEnumerator_GetDefaultAudioEndpoint(en,eRender,eMultimedia,&defaultDevice)))
  IMMDevice_GetId(defaultDevice,&defaultID);
 for(int j=0;j<SendMessage(input,CB_GETCOUNT,0,0);j++){
  int idx=SendMessage(input,CB_GETITEMDATA,j,0);
  if(idx<0||idx>=found)continue;
  if(wcsstr(names[idx],L"CABLE Input"))selected=j;
  if(defaultID&&!lstrcmpi(ids[idx],defaultID)){selected=j;break;}
 }
 chosen=0;knownOutput=0;int selectedOutput=0;
 for(int j=0;j<SendMessage(output,CB_GETCOUNT,0,0);j++){
  int idx=SendMessage(output,CB_GETITEMDATA,j,0);
  if(idx>=0&&idx<found&&sameID(ids[idx],defaultID)){selectedOutput=j;knownOutput=1;break;}
 }
 CoTaskMemFree(defaultID);RELEASE(defaultDevice);RELEASE(list);RELEASE(en)
 SendMessage(input,CB_SETCURSEL,selected,0);SendMessage(output,CB_SETCURSEL,selectedOutput,0);
 selectedProfile();
 setAvailability(SendMessage(output,CB_GETCOUNT,0,0)>0,SendMessage(input,CB_GETCOUNT,0,0)>0);
 return found;
}
#include "../visualizer/wave.h"
static _Atomic int animate;
static DWORD WINAPI audio(void *unused){
 WaveTap tap={0};
 HRESULT hr=CoInitializeEx(NULL,COINIT_MULTITHREADED);
 if(FAILED(hr)){error=hr;return 1;}
 IMMDeviceEnumerator *en=NULL;IMMDevice *di=NULL,*do_=NULL;
 IAudioClient *a=NULL,*b=NULL;IAudioCaptureClient *cap=NULL;IAudioRenderClient *out=NULL;
 WAVEFORMATEX fmt={WAVE_FORMAT_IEEE_FLOAT,2,RATE,RATE*8,8,32,0};
 UINT32 size=0;
 TRY(devices(&en));
 TRY(IMMDeviceEnumerator_GetDevice(en,ids[src],&di));
 TRY(IMMDeviceEnumerator_GetDevice(en,ids[dst],&do_));
 TRY(IMMDevice_Activate(di,&IID_IAudioClient,CLSCTX_ALL,NULL,(void**)&a));
 TRY(IMMDevice_Activate(do_,&IID_IAudioClient,CLSCTX_ALL,NULL,(void**)&b));
 DWORD cvt=0x80000000u|0x08000000u;
 TRY(IAudioClient_Initialize(a,AUDCLNT_SHAREMODE_SHARED,cvt|AUDCLNT_STREAMFLAGS_LOOPBACK,400000,0,&fmt,NULL));
 TRY(IAudioClient_Initialize(b,AUDCLNT_SHAREMODE_SHARED,cvt,400000,0,&fmt,NULL));
 TRY(IAudioClient_GetService(a,&IID_IAudioCaptureClient,(void**)&cap));
 TRY(IAudioClient_GetService(b,&IID_IAudioRenderClient,(void**)&out));
 TRY(IAudioClient_GetBufferSize(b,&size));
 TRY(IAudioClient_Start(a));TRY(IAudioClient_Start(b));InterlockedExchange(&ready,1);
 while(!InterlockedCompareExchange(&quit,0,0)){
  UINT32 n=0,pad=0;BYTE *buf;DWORD flags;
  for(;;){
   TRY(IAudioCaptureClient_GetNextPacketSize(cap,&n));if(!n)break;
   TRY(IAudioCaptureClient_GetBuffer(cap,&buf,&n,&flags,NULL,NULL));
   push(&engine,(flags&AUDCLNT_BUFFERFLAGS_SILENT)?NULL:(float*)buf,n);
   TRY(IAudioCaptureClient_ReleaseBuffer(cap,n));
  }
  TRY(IAudioClient_GetCurrentPadding(b,&pad));
  if(pad<size){
   n=size-pad;if(n>1920)n=1920;
   TRY(IAudioRenderClient_GetBuffer(out,n,&buf));pull(&engine,(float*)buf,n);if(animate)waveListen(&tap,(const float*)buf,n);else tap=(WaveTap){0};
   TRY(IAudioRenderClient_ReleaseBuffer(out,n,0));
  }
  Sleep(2);
 }
done:
 if(a)IAudioClient_Stop(a);if(b)IAudioClient_Stop(b);
 RELEASE(out);RELEASE(cap);RELEASE(b);RELEASE(a);RELEASE(do_);RELEASE(di);RELEASE(en)
 error=hr;CoUninitialize();return 0;
}
#include "login.h"
#include "tray.h"
static void toggle(int on){
 cancelLoginWait();
 if(on){
  src=SendMessage(input,CB_GETITEMDATA,SendMessage(input,CB_GETCURSEL,0,0),0);
  dst=SendMessage(output,CB_GETITEMDATA,SendMessage(output,CB_GETCURSEL,0,0),0);
  if(src<0||dst<0||src==dst)return;
  if(thread)return;
  HANDLE owner=OpenMutexW(SYNCHRONIZE,FALSE,L"Local\\VELORA.Native.Playback.012");
  if(owner){CloseHandle(owner);SetWindowText(status,L"다른 VELORA를 완전히 종료한 뒤 시작하세요.");return;}
  applyOutput();
  if(!snapshotRoute()){SetWindowText(status,L"기본 출력 확인 실패 · Windows 출력 설정을 확인하세요.");return;}
  switched=ready=restoreFailed=0;
  SetWindowText(status,L"장치 연결 준비 중…");
  comparison(0);flushAudio(&engine);quit=0;error=0;thread=CreateThread(NULL,0,audio,NULL,0,NULL);
  if(!thread){SetWindowText(status,L"오디오 스레드 시작 실패");return;}
 }else if(thread){
  restoreFailed=!restore(route);
  InterlockedExchange(&quit,1);WaitForSingleObject(thread,INFINITE);CloseHandle(thread);thread=NULL;
  SendMessage(meter,PBM_SETPOS,0,0);SetWindowText(status,restoreFailed?L"출력 복원 실패 · Windows에서 직접 출력 장치를 선택하세요.":L"시작을 누르면 Windows 소리가 보정됩니다.");
 }
 running=on;putTray();reflectHome();EnableWindow(input,!on);EnableWindow(output,TRUE);EnableWindow(refresh,!on);SetWindowText(runBtn,on?L"■  정지":L"▶  시작");
}
#include "studio.h"
static HWND add(LPCWSTR cls,LPCWSTR title,DWORD style,int x,int y,int w,int h,int id){
 HWND z=CreateWindow(cls,title,WS_VISIBLE|WS_CHILD|style,x,y,w,h,win,(HMENU)(INT_PTR)id,NULL,NULL);
 SendMessage(z,WM_SETFONT,(WPARAM)font,1);skin(z,cls);return z;
}
#define LABEL(text,x,y,w) add(L"STATIC",text,SS_LEFT,x,y,w,24,0)
#define COMBO(x,y,w,id) add(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,x,y,w,330,id)
static void syncControls(void){
 for(int i=0;i<6;i++){int v=SendMessage(slider[i],TBM_GETPOS,0,0);if(i==5)engine.strength=v;else engine.knob[i]=v;WCHAR t[32];swprintf(t,32,i==5?L"%d %%":i==4?L"%+d %%":L"%+d dB",v);SetWindowText(value[i],t);}
}
static void setPreset(int p){
 if(p<0||p>=PRESET_COUNT||(p==CUSTOM&&!engine.lastImport.size))return;
 engine.preset=p;
 SendMessage(presetMenu,CB_SETCURSEL,p,0);
 const WCHAR *description[]={
  L"풍부한 저음과 선명한 고음",L"목소리와 대사 강조",L"깊고 단단한 저음",L"영화와 타격감",
  L"효과음과 위치감",L"기본 음색과 추가 효과 우회",L"불러온 사용자 필터"};
 SetWindowText(presetHint,description[p]);
 syncEffects(0);comparison(0);
}
static void restoreSettings(const Settings *s){
 if(s->preset==CUSTOM){
  if(!engine.lastImport.size)SendMessage(presetMenu,CB_ADDSTRING,0,(LPARAM)L"Custom EQ");
  publishEQ(&engine,s->eq);
 }
 for(int i=0;i<6;i++)SendMessage(slider[i],TBM_SETPOS,1,i==5?s->strength:s->tone[i]);
 for(int i=0;i<5;i++)SendMessage(effects[i],BM_SETCHECK,(i?(!s->cues||(s->cues&(1<<(i-1)))):s->cues)?BST_CHECKED:BST_UNCHECKED,0);
 engine.automatic=s->automatic;
 SendMessage(matchBox,BM_SETCHECK,s->automatic?BST_CHECKED:BST_UNCHECKED,0);
 syncControls();setPreset(s->preset);
}
static void changed(void);
static void presetFile(int save){
 WCHAR file[2048]={0};
 OPENFILENAMEW of={.lStructSize=sizeof of,.hwndOwner=win,.lpstrFile=file,.nMaxFile=2048,
  .lpstrFilter=L"VELORA / Equalizer APO (*.txt)\0*.txt\0\0",.lpstrDefExt=L"txt",
  .Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST)};
 if(!(save?GetSaveFileNameW(&of):GetOpenFileNameW(&of)))return;
 FILE *f=_wfopen(file,save?L"wb":L"rb");
 Settings s=snapshot(&engine);
 int ok=save?exportSettings(f,&s):importSettings(f,&s);
 if(f&&fclose(f))ok=0;
 if(!ok)MessageBox(win,save?L"저장하지 못했습니다.":L"파일을 읽을 수 없습니다. VELORA 설정 또는 PK, LSC, HSC 필터 1~12개의 APO 텍스트를 선택하세요.",L"VELORA",MB_ICONWARNING);
 else if(!save){restoreSettings(&s);changed();}
}

static void selectMode(int mode){
 if(mode<1||mode>4)return;
 engine.mode=mode;
 SendMessage(modeMenu,CB_SETCURSEL,mode-1,0);
}
static void manual(void){
 SendMessage(autoBox,BM_SETCHECK,BST_UNCHECKED,0);
 SetWindowText(detected,L"수동 설정 유지");
}
static void applyOutput(void){
 if(!autoOn())return;
 int pos=SendMessage(output,CB_GETCURSEL,0,0);
 int idx=SendMessage(output,CB_GETITEMDATA,pos,0);
 if(pos<0||idx<0||idx>=128){SetWindowText(detected,L"출력 장치 없음");return;}
 char text[2048]={0};
 WideCharToMultiByte(CP_UTF8,0,names[idx],-1,text,sizeof text,NULL,NULL);
 int mode=recognize(text,hints[idx]);
 selectMode(mode);
 WCHAR kind[64];
 MultiByteToWideChar(CP_UTF8,0,veloraDeviceTypeNames[mode],-1,kind,64);
 SetWindowText(detected,kind);
}
#include "profiles.h"
#include "recovery.h"
// Follow a deliberate Windows default-output switch after it settles.
// Only a previously selected physical destination can be used for recovery.
static void followOutput(void){
 static WCHAR pending[1024];static ULONGLONG next;
 ULONGLONG now=GetTickCount64();if(now<next)return;next=now+450;
 WCHAR current[1024];
 if(!currentDevice(eMultimedia,current)||sameID(current,ids[src])){pending[0]=0;return;}
 if(!sameID(current,pending)){lstrcpynW(pending,current,1024);return;}
 pending[0]=0;
 if(activePair(ids[src],ids[dst])!=1){lostStream();return;}
 toggle(0);scan();
 if(knownOutput&&IsWindowEnabled(runBtn)&&!restoreFailed)toggle(1);
}
static void reflectHome(void){
 if(!detailButton||details)return;
 int ready=running&&switched;
 SetWindowText(originalButton,setupState?L"다시 확인":L"원음");
 SetWindowText(enhancedButton,setupState==NEED_CABLE?L"VB-CABLE 공식 사이트":setupState==NEED_OUTPUT?L"Windows 소리 설정":L"벨로라");
 EnableWindow(originalButton,setupState||ready);EnableWindow(enhancedButton,setupState||ready);
 ShowWindow(runBtn,setupState?SW_HIDE:SW_SHOWNA);
 ShowWindow(slider[5],setupState?SW_HIDE:SW_SHOWNA);
 ShowWindow(value[5],setupState?SW_HIDE:SW_SHOWNA);
 MoveWindow(status,24,321,setupState?492:353,50,FALSE);
 InvalidateRect(originalButton,NULL,FALSE);InvalidateRect(enhancedButton,NULL,FALSE);
 if(ready&&!restoreFailed){
  SetWindowText(status,engine.compareDry||!engine.strength?
   L"벨로라를 눌러 보정된 소리를 들어보세요.":L"원음을 눌러 차이를 들어보세요.");
 }
 RECT head={22,94,518,385};InvalidateRect(win,&head,FALSE);
}
static void arrange(int expanded){
 details=expanded;
 if(details)refreshLogin();
 int visible=IsWindowVisible(win);if(visible)SendMessage(win,WM_SETREDRAW,FALSE,0);
 for(HWND z=GetWindow(win,GW_CHILD);z;z=GetWindow(z,GW_HWNDNEXT)){
  if(z==detailButton||z==slider[5]||z==value[5]||z==status||z==runBtn)continue;
  int simple=z==originalButton||z==enhancedButton;
  ShowWindow(z,simple!=expanded?SW_SHOWNA:SW_HIDE);
 }
 SetWindowText(detailButton,expanded?L"간편 화면":L"상세 설정");
 if(expanded){
  ShowWindow(runBtn,SW_SHOWNA);ShowWindow(slider[5],SW_SHOWNA);ShowWindow(value[5],SW_SHOWNA);
  MoveWindow(detailButton,548,38,111,42,FALSE);
  MoveWindow(slider[5],502,202,432,30,FALSE);MoveWindow(value[5],835,176,99,24,FALSE);
  MoveWindow(status,26,603,625,24,FALSE);MoveWindow(runBtn,830,38,126,42,FALSE);
 }else{
  MoveWindow(detailButton,411,29,106,36,FALSE);
  MoveWindow(slider[5],44,247,452,44,FALSE);MoveWindow(value[5],369,215,127,28,FALSE);
  MoveWindow(status,24,321,353,50,FALSE);MoveWindow(runBtn,390,325,128,42,FALSE);
 }
 RECT outer,work,client={0,0,expanded?980:540,expanded?646:392};
 GetWindowRect(win,&outer);AdjustWindowRect(&client,GetWindowLong(win,GWL_STYLE),FALSE);
 MONITORINFO mi={sizeof mi};GetMonitorInfo(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi);work=mi.rcWork;
 int w=client.right-client.left,h=client.bottom-client.top;
 int x=max(work.left,min(outer.left,work.right-w)),y=max(work.top,min(outer.top,work.bottom-h));
 SetWindowPos(win,NULL,x,y,w,h,SWP_NOZORDER|SWP_NOACTIVATE);
 if(visible){SendMessage(win,WM_SETREDRAW,TRUE,0);updateAnimation(win,!IsIconic(win));}
 reflectHome();RedrawWindow(win,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_FRAME);
}

static LRESULT CALLBACK events(HWND h,UINT msg,WPARAM w,LPARAM l){
 if(msg==WM_TIMER&&w==7){saveNow();return 0;}
 if(msg==WM_TIMER&&w==6){retryPair(activePair,toggle);return 0;}
 if(msg==WM_POWERBROADCAST&&w==PBT_APMSUSPEND){saveNow();return TRUE;}
 if(msg==WM_POWERBROADCAST&&w==PBT_APMRESUMEAUTOMATIC){
  if(running)lostStream();
  else if(recovering)SetTimer(h,6,1000,NULL);
  return TRUE;
 }
 if(msg==WM_ACTIVATEAPP&&w&&setupState&&!running&&detailButton&&IsWindowVisible(h)){
  SetTimer(h,5,400,NULL);
 }
 if(msg==WM_TIMER&&w==5){
  KillTimer(h,5);
  if(setupState&&!running&&!details&&IsWindowVisible(h))scan();
  return 0;
 }
 if(msg==WM_TIMER&&w==4){
  if(!loginAttempts||running||IsWindowVisible(h)){cancelLoginWait();return 0;}
  scan();
  int idx=SendMessage(input,CB_GETITEMDATA,SendMessage(input,CB_GETCURSEL,0,0),0);
  if(knownOutput&&IsWindowEnabled(runBtn)&&idx>=0&&idx<128&&wcsstr(names[idx],L"CABLE Input")){
   toggle(1);return 0;
  }
  if(++loginAttempts>30){
   cancelLoginWait();putTray();
   if(!setupState)SetWindowText(status,L"상세 설정에서 듣는 장치를 선택하세요.");
  }
  return 0;
 }
 if(msg==WM_CLOSE){
  saveNow();
  if(putTray())ShowWindow(h,SW_HIDE);
  else if(MessageBoxW(h,L"알림 영역 아이콘을 만들 수 없습니다. 벨로라를 완전히 종료할까요?",L"VELORA",MB_YESNO|MB_ICONWARNING)==IDYES)DestroyWindow(h);
  return 0;
 }
 if(msg==WM_SYSCOMMAND&&(w&0xfff0)==FULL_EXIT){DestroyWindow(h);return 0;}
 if(shellRestart&&msg==shellRestart){
  installed=0;attempts=0;putTray();return 0;
 }
 if(msg==WM_TIMER&&w==3){
  attempts++;
  if(!putTray()&&attempts>=10){KillTimer(h,3);if(!IsWindowVisible(h))showPlayer();}
  return 0;
 }
 if(msg==TRAY_EVENT&&w==tray.uID){
  if(l==WM_LBUTTONUP||l==NIN_KEYSELECT)showPlayer();
  if(l==WM_RBUTTONUP||l==WM_CONTEXTMENU)trayPopup();
  return 0;
 }
 if(msg==WM_SHOWWINDOW&&w){cancelLoginWait();if(loginBox)refreshLogin();}
 if(msg==WM_SHOWWINDOW)updateAnimation(h,w&&!IsIconic(h));
 if(msg==WM_SIZE)updateAnimation(h,w!=SIZE_MINIMIZED&&IsWindowVisible(h));

 if(msg==WM_ERASEBKGND)return 1;
 if(msg==WM_PAINT){PAINTSTRUCT ps;HDC d=BeginPaint(h,&ps);RECT wave=waveRect();if(EqualRect(&ps.rcPaint,&wave))paintWave(d);else baseArt(d);EndPaint(h,&ps);return 0;}
 if(msg==WM_CTLCOLORLISTBOX||msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORSTATIC){
  SetTextColor((HDC)w,LIGHT);SetBkColor((HDC)w,FIELD);return (LRESULT)fieldBrush;
 }
 if(msg==WM_COMMAND){
  int id=LOWORD(w);
  if(((id==5||id==6||id==8||(id>=30&&id<=34))&&HIWORD(w)==BN_CLICKED)||
     ((id==7||id==12)&&HIWORD(w)==CBN_SELCHANGE))changed();
  if(id==43&&HIWORD(w)==BN_CLICKED){setLogin(SendMessage(loginBox,BM_GETCHECK,0,0)==BST_CHECKED);return 0;}
  if(id==TRAY_OPEN){showPlayer();return 0;}
  if(id==TRAY_EXIT){DestroyWindow(h);return 0;}
  if(id==TRAY_TOGGLE){
   int wasRunning=running;SendMessage(h,WM_COMMAND,MAKEWPARAM(1,BN_CLICKED),(LPARAM)runBtn);
   if(!running&&(!wasRunning||restoreFailed))showPlayer();
   return 0;
  }
  if(recovering&&(id==2||((id==10||id==11)&&HIWORD(w)==CBN_SELCHANGE)))cancelRetry();
  if(id==40&&HIWORD(w)==BN_CLICKED){arrange(!details);return 0;}
  if(setupState&&!details&&!running&&(id==41||id==42)&&HIWORD(w)==BN_CLICKED){
   if(id==42)openSetupPage();
   else{
    scan();
    if(setupState)SetWindowText(status,setupState==NEED_CABLE?
     L"CABLE Input을 찾지 못했어요. 설치 후 PC를 다시 시작해 보세요.":L"출력 장치가 없어요. 연결 상태와 Windows 소리 설정을 확인하세요.");
    else SetFocus(runBtn);
   }
   return 0;
  }
  if((id==41||id==42)&&HIWORD(w)==BN_CLICKED&&running&&switched){
   if(id==42&&!engine.strength){SendMessage(slider[5],TBM_SETPOS,TRUE,100);syncControls();changed();}
   comparison(id==41);return 0;
  }
  if(id==12&&HIWORD(w)==CBN_SELCHANGE)setPreset((int)SendMessage(presetMenu,CB_GETCURSEL,0,0));
  if((id==3||id==4)&&HIWORD(w)==BN_CLICKED)presetFile(id==4);
  if(id>=30&&id<=34&&HIWORD(w)==BN_CLICKED){syncEffects(0);comparison(0);}
  if(id==13&&HIWORD(w)==BN_CLICKED)comparison(!engine.compareDry);
  if(id==1&&HIWORD(w)==BN_CLICKED){
   if(recovering){int stop=running;cancelRetry();if(stop)toggle(0);return 0;}
   if(!running&&!chosen)scan();
   if(running||IsWindowEnabled(runBtn))toggle(!running);
  }
  if(id==2&&HIWORD(w)==BN_CLICKED&&!running)scan();
  if(id==8&&HIWORD(w)==BN_CLICKED){if(autoOn())applyOutput();else manual();}
  if(id==11&&HIWORD(w)==CBN_SELCHANGE){
   chosen=1;int resume=running;if(resume)toggle(0);selectedProfile();if(resume&&!restoreFailed)toggle(1);
  }
  if(id==7&&HIWORD(w)==CBN_SELCHANGE){manual();selectMode(1+(int)SendMessage(modeMenu,CB_GETCURSEL,0,0));}
  if(id==6&&HIWORD(w)==BN_CLICKED)engine.automatic=SendMessage(matchBox,BM_GETCHECK,0,0)==BST_CHECKED;
  if(id==5){if(engine.lastImport.size){SendMessage(presetMenu,CB_DELETESTRING,CUSTOM,0);engine.lastImport=(UserEQ){0};}syncEffects(1);engine.automatic=1;SendMessage(matchBox,BM_SETCHECK,BST_CHECKED,0);for(int i=0;i<6;i++)SendMessage(slider[i],TBM_SETPOS,1,i==5?100:0);syncControls();setPreset(BALANCED);SendMessage(autoBox,BM_SETCHECK,BST_CHECKED,0);applyOutput();}
  return 0;
 }
 if(msg==WM_HSCROLL){
  changed();
  if((HWND)l==slider[5]){
   int v=SendMessage(slider[5],TBM_GETPOS,0,0),old=engine.strength;
   if(v==old)return 0;
   engine.strength=v;WCHAR t[32];swprintf(t,32,L"%d %%",v);SetWindowText(value[5],t);
   if(engine.compareDry)comparison(0);
   else if(!v||!old)reflectHome();
  }else syncControls();
  return 0;
 }
 if(msg==WM_TIMER&&w==2){waveTick(h);return 0;}
 if(msg==WM_TIMER&&w==1&&thread){
  WCHAR t[160];
  if(WaitForSingleObject(thread,0)==WAIT_OBJECT_0){
   if(switched||recovering||error==AUDCLNT_E_DEVICE_INVALIDATED||
      error==AUDCLNT_E_SERVICE_NOT_RUNNING||error==HRESULT_FROM_WIN32(ERROR_NOT_FOUND)){
    lostStream();return 0;
   }
   toggle(0);swprintf(t,160,L"장치 연결 실패  0x%08lX   ·   출력과 48 kHz 설정을 확인하세요.",(unsigned long)error);}
  else if(!switched){
   if(!InterlockedCompareExchange(&ready,0,0))return 0;
   if(!switchRoute()){if(recovering||activePair(ids[src],ids[dst])==0){lostStream();return 0;}toggle(0);SetWindowText(status,restoreFailed?L"출력 복원 실패 · Windows 출력 확인 필요":L"자동 전환 실패 · 기존 출력 유지");if(!IsWindowVisible(h))showPlayer();return 0;}
   switched=1;cancelRetry();putTray();reflectHome();return 0;
  }
  else{if(streamMissing()){lostStream();return 0;}followOutput();if(!thread||!switched)return 0;if((!details||!animate))return 0;
   SendMessage(meter,PBM_SETPOS,engine.peak,0);swprintf(t,160,L"48 kHz   ·   음량 보상 %ls %+.1f dB   ·   재동기화 %d회",engine.automatic?L"ON":L"OFF",atomic_load(&engine.matchTenths)/10.,atomic_load(&engine.glitch));}
  if(!restoreFailed)SetWindowText(status,t);if(!running&&!IsWindowVisible(h))showPlayer();return 0;
 }
 if(msg==WM_ENDSESSION&&w){saveNow();cancelRetry();toggle(0);return 0;}
 if(msg==WM_DESTROY){saveNow();cancelRetry();dropTray();toggle(0);PostQuitMessage(0);return 0;}
 return DefWindowProc(h,msg,w,l);
}
#include "../../tests/windows-smoke.h"
int WINAPI WinMain(HINSTANCE inst,HINSTANCE prev,LPSTR cmd,int show){
 if(!strncmp(cmd,"--watch=",8)){
  CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);return watchParent(cmd+8);
 }
 if(!strcmp(cmd,"--probe"))SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 int accelerated=0;
#ifdef VELORA_ADAPTIVE
 // Recheck after moving the folder, changing machines, or booting a VM.
 accelerated=detectTarget(strstr(cmd,"--safe")!=NULL)==V_AVX2;
 int supported=accelerated;
 if(accelerated)accelerated=compareEngines(!strcmp(cmd,"--probe"),NULL);
 setVectorMode(accelerated);
#endif
 // Offline install check: no device enumeration, audio routing, UI or settings writes.
 if(!strcmp(cmd,"--probe")){
  int result=probeEngine(&engine);
  if(result)return result;
#ifdef VELORA_ADAPTIVE
  if(!accelerated)return supported?35:34;
#endif
  return 0;
 }
 SetProcessDPIAware();CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
 const int background=!strcmp(cmd,"--background");
 HRESULT processIdResult=SetCurrentProcessExplicitAppUserModelID(appID);
 InitCommonControls();
 const int smoke=!strcmp(cmd,"--smoke");
 HANDLE single=CreateMutexW(NULL,FALSE,smoke?NULL:L"Local\\VELORA.Public.Playback.1");
 if(!single)return 1;
 if(!smoke&&GetLastError()==ERROR_ALREADY_EXISTS){
  HWND other=FindWindowW(L"VeloraPublic",NULL);if(other&&!background){ShowWindow(other,SW_RESTORE);SetForegroundWindow(other);}return 0;
 }
 WCHAR dir[2048];GetModuleFileName(NULL,dir,2048);*wcsrchr(dir,L'\\')=0;SetCurrentDirectory(dir);init(&engine);
 WNDCLASSEX wc={0};wc.cbSize=sizeof wc;wc.hIconSm=LoadImage(inst,MAKEINTRESOURCE(1),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED);wc.hInstance=inst;wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.lpfnWndProc=events;wc.hIcon=LoadIcon(inst,MAKEINTRESOURCE(1));wc.lpszClassName=smoke?L"VeloraPublicTest":L"VeloraPublic";RegisterClassEx(&wc);
 DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
 RECT bounds={0,0,540,392};AdjustWindowRect(&bounds,style,FALSE);
 mark=LoadImage(inst,MAKEINTRESOURCE(2),IMAGE_ICON,64,64,0);
 fieldBrush=CreateSolidBrush(FIELD);
 font=face(15,500,L"Malgun Gothic");boldFont=face(15,700,L"Malgun Gothic");
 bigFont=face(19,700,L"Malgun Gothic");smallFont=face(14,500,L"Malgun Gothic");
 homeFont=face(26,700,L"Segoe UI");logoFont=face(36,700,L"Segoe UI");numFont=face(15,600,L"Consolas");
 win=CreateWindow(wc.lpszClassName,accelerated?L"VELORA    /    Blood 4.0   Beta 3   ·   AVX2":L"VELORA    /    Blood 4.0   Beta 3   ·   x64",style,CW_USEDEFAULT,CW_USEDEFAULT,bounds.right-bounds.left,bounds.bottom-bounds.top,NULL,NULL,inst,NULL);
 HICON large=LoadImage(inst,MAKEINTRESOURCE(1),IMAGE_ICON,GetSystemMetrics(SM_CXICON),GetSystemMetrics(SM_CYICON),0);
 HICON small=LoadImage(inst,MAKEINTRESOURCE(1),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),0);
 SendMessage(win,WM_SETICON,ICON_BIG,(LPARAM)large);
 SendMessage(win,WM_SETICON,ICON_SMALL,(LPARAM)small);
 HRESULT shellResult=taskbarIdentity(win);
 HMODULE dwm=LoadLibraryExW(L"dwmapi.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(dwm){
  HRESULT (WINAPI *attr)(HWND,DWORD,LPCVOID,DWORD)=(void*)GetProcAddress(dwm,"DwmSetWindowAttribute");
  if(attr){BOOL dark=TRUE;COLORREF tint=INK;attr(win,20,&dark,sizeof dark);attr(win,35,&tint,sizeof tint);}
  FreeLibrary(dwm);
 }
 modeMenu=COMBO(134,173,310,7);
 input=COMBO(134,214,310,10);refresh=add(L"BUTTON",L"새로 고침",WS_TABSTOP,353,129,91,31,2);
 output=COMBO(134,255,310,11);
 autoBox=add(L"BUTTON",L"장치 자동 인식",BS_AUTOCHECKBOX|WS_TABSTOP,46,436,155,36,8);
 SendMessage(autoBox,BM_SETCHECK,BST_CHECKED,0);detected=LABEL(L"",209,442,235);
 presetMenu=COMBO(134,296,310,12);
 for(int i=0;i<CUSTOM;i++){
  WCHAR name[64];MultiByteToWideChar(CP_UTF8,0,presetNames[i],-1,name,64);
  SendMessage(presetMenu,CB_ADDSTRING,0,(LPARAM)name);
 }
 ab=add(L"BUTTON",L"B 보정 듣는 중",BS_PUSHBUTTON|WS_TABSTOP,673,38,145,42,13);
 add(L"BUTTON",L"EQ 불러오기",WS_TABSTOP,134,337,150,33,3);
 add(L"BUTTON",L"프리셋 저장",WS_TABSTOP,294,337,150,33,4);
 presetHint=LABEL(L"",134,382,310);
 for(int i=0;i<6;i++){
  int y=i==5?199:245+i*35;
  slider[i]=add(TRACKBAR_CLASS,L"",TBS_NOTICKS|WS_TABSTOP,i==5?502:574,y,i==5?432:282,30,20+i);
  SendMessage(slider[i],TBM_SETRANGE,1,MAKELONG(i==5?0:i==4?-50:i==3?-24:-3,i==5?200:i==4?50:i==3?0:3));
  if(i==5){SendMessage(slider[i],TBM_SETPAGESIZE,0,10);SendMessage(slider[i],TBM_SETLINESIZE,0,1);}
  SendMessage(slider[i],TBM_SETPOS,1,i==5?100:0);value[i]=LABEL(L"",i==5?835:858,i==5?176:y+3,i==5?99:76);
 }
 const WCHAR *titles[]={L"추가 효과",L"공간감",L"악기 분리감",L"저음 질감",L"보컬 입체감"};
 for(int i=0;i<5;i++)effects[i]=add(L"BUTTON",titles[i],BS_AUTOCHECKBOX|WS_TABSTOP,i==0?46:212+(i-1)*183,524,i==0?128:171,46,30+i);
 syncEffects(1);
 syncControls();meter=add(PROGRESS_CLASS,L"",PBS_SMOOTH,727,606,229,19,0);SetWindowLongPtr(meter,GWL_EXSTYLE,GetWindowLongPtr(meter,GWL_EXSTYLE)&~WS_EX_STATICEDGE);SetWindowPos(meter,NULL,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);SendMessage(meter,PBM_SETRANGE32,0,1000);
 status=LABEL(L"",26,603,625);add(L"BUTTON",L"보정 초기화",WS_TABSTOP,825,129,109,31,5);runBtn=add(L"BUTTON",L"▶  시작",WS_TABSTOP,830,38,126,42,1);
 loginBox=add(L"BUTTON",L"Windows 로그인 시 자동 시작",BS_AUTOCHECKBOX|WS_TABSTOP,696,436,238,36,43);
 refreshLogin();
 matchBox=add(L"BUTTON",L"자동 음량 보상",BS_AUTOCHECKBOX|WS_TABSTOP,502,436,180,36,6);
 SendMessage(matchBox,BM_SETCHECK,BST_CHECKED,0);
 const WCHAR *modes[]={L"스피커",L"노트북",L"이어폰",L"헤드폰"};
 for(int i=0;i<4;i++)SendMessage(modeMenu,CB_ADDSTRING,0,(LPARAM)modes[i]);
 selectMode(SPEAKER);setPreset(BALANCED);
 detailButton=add(L"BUTTON",L"상세 설정",WS_TABSTOP,411,29,106,36,40);
 originalButton=add(L"BUTTON",L"원음",WS_TABSTOP,44,155,221,48,41);
 enhancedButton=add(L"BUTTON",L"벨로라",WS_TABSTOP,275,155,221,48,42);
 if(!smoke)configureProfiles(dir);
 scan();arrange(0);SetTimer(win,1,100,NULL);
 if(smoke){
  FILE *report=fopen("smoke.txt","w");if(report){
   fprintf(report,"cpu=%s\n",accelerated?"avx2":"base");
   fprintf(report,"modes=%lld presets=%lld\n",(long long)SendMessage(modeMenu,CB_GETCOUNT,0,0),(long long)SendMessage(presetMenu,CB_GETCOUNT,0,0));
   fprintf(report,"shell=%lx/%lx\n",processIdResult,shellResult);
   fprintf(report,"icons=%d/%d\n",!!SendMessage(win,WM_GETICON,ICON_BIG,0),!!SendMessage(win,WM_GETICON,ICON_SMALL,0));
   for(int j=0;j<2;j++){
    SendMessage(detailButton,BM_CLICK,0,0);
    RECT area;GetClientRect(win,&area);
    fprintf(report,"details=%d size=%ldx%ld\n",details,area.right,area.bottom);
   }
   setAvailability(1,0);
   fprintf(report,"setupCable=%d/%d/%d ",setupState,IsWindowEnabled(runBtn),IsWindowEnabled(enhancedButton));
   arrange(1);arrange(0);
   setAvailability(0,1);
   fprintf(report,"setupOutput=%d/%d ",setupState,IsWindowEnabled(runBtn));
   setAvailability(1,1);
   fprintf(report,"setupReady=%d/%d\n",setupState,IsWindowEnabled(runBtn));
   // Exercise comparison buttons in the hidden UI without routing any audio.
   running=switched=1;reflectHome();
   SendMessage(originalButton,BM_CLICK,0,0);
   int original=engine.compareDry;
   SendMessage(enhancedButton,BM_CLICK,0,0);
   fprintf(report,"comparison=%d/%d\n",original,atomic_load(&engine.compareDry));
   running=switched=0;reflectHome();
   for(int v=0;v<CUSTOM;v++){
    SendMessage(presetMenu,CB_SETCURSEL,v,0);
    SendMessage(win,WM_COMMAND,MAKEWPARAM(12,CBN_SELCHANGE),0);
    if(engine.preset!=v)fprintf(report,"FAIL preset %d\n",v);
   }
   setPreset(BALANCED);
   for(int j=0;j<2;j++){
    SendMessage(effects[0],BM_CLICK,0,0);
    fprintf(report,"effects=%d\n",atomic_load(&engine.cues));
   }
   fprintf(report,"strength=%d",atomic_load(&engine.strength));
   for(int v=0;v<=200;v+=50){
    SendMessage(slider[5],TBM_SETPOS,1,v);
    SendMessage(win,WM_HSCROLL,TB_THUMBTRACK,(LPARAM)slider[5]);
    fprintf(report," %d",atomic_load(&engine.strength));
   }
   SendMessage(win,WM_COMMAND,5,0);
   fprintf(report," reset=%d\n",atomic_load(&engine.strength));
   manual();selectMode(4);applyOutput();fprintf(report,"manual=%d\n",atomic_load(&engine.mode));
   Settings loaded={.preset=CUSTOM,.strength=140,.automatic=1,.eq={.size=1,.bands={{PEAKING,440,1,1}}}};
   restoreSettings(&loaded);
   SendMessage(effects[0],BM_CLICK,0,0);
   Settings result=snapshot(&engine);
   fprintf(report,"custom=%d bands=%d strength=%d reenabled=%d\n",result.preset,result.eq.size,result.strength,result.cues);
   checkDeviceMemory(report,dir);
   fclose(report);}DestroyWindow(win);
 }else{
  initWatcher();initTray(large);if(!background)ShowWindow(win,show);
 }
 if(background){
  loginAttempts=1;SetTimer(win,4,2000,NULL);SendMessage(win,WM_TIMER,4,0);
 }else if(!smoke&&!strstr(cmd,"--paused")&&!running&&IsWindowEnabled(runBtn)){
  int v=SendMessage(input,CB_GETITEMDATA,SendMessage(input,CB_GETCURSEL,0,0),0);
  if(knownOutput&&v>=0&&wcsstr(names[v],L"CABLE Input"))toggle(1);
  else SetWindowText(status,L"듣는 장치를 선택하고 시작하세요. 자동 선택할 기본 장치가 없습니다.");
 }
 MSG msg;while(GetMessage(&msg,NULL,0,0)>0){if(msg.message==WM_KEYDOWN&&msg.wParam==VK_TAB&&IsDialogMessage(win,&msg))continue;TranslateMessage(&msg);DispatchMessage(&msg);}if(route&&restore(route))InterlockedExchange(&route->owned,-1);
 if(watcher){if(route->owned==-1)WaitForSingleObject(watcher,750);CloseHandle(watcher);}
 CloseHandle(single);DeleteObject(font);DeleteObject(boldFont);DeleteObject(smallFont);DeleteObject(bigFont);DeleteObject(homeFont);DeleteObject(logoFont);DeleteObject(numFont);DeleteObject(fieldBrush);DestroyIcon(mark);DestroyIcon(large);DestroyIcon(small);CoUninitialize();return 0;
}
