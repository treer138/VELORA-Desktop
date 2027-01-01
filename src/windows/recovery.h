// Keep the original endpoint pair while the stream is absent. No automatic
// fallback from a headset to an unrelated speaker. The timer runs on the UI.
static WCHAR lostOutput[1024],lostCable[1024];
static unsigned failedOpens,misses;
static int resumeDry;
static ULONGLONG nextEndpointCheck;
static int activePair(LPCWSTR cable,LPCWSTR sink){
 IMMDeviceEnumerator *en=NULL;
 if(FAILED(devices(&en)))return -1;
 LPCWSTR pair[]={cable,sink};
 int active=1;
 for(int i=0;i<2;i++){
  IMMDevice *d=NULL;DWORD state=0;
  if(FAILED(IMMDeviceEnumerator_GetDevice(en,pair[i],&d))||
    FAILED(IMMDevice_GetState(d,&state))||!(state&DEVICE_STATE_ACTIVE))active=0;
  RELEASE(d)
 }
 RELEASE(en)
 return active;
}
static void cancelRetry(void){
 KillTimer(win,6);
 int waiting=recovering;
 recovering=failedOpens=misses=0;
 nextEndpointCheck=0;
 if(waiting&&!running){
  SetWindowText(runBtn,L"▶  시작");
  SetWindowText(status,restoreFailed?L"Windows 소리 설정에서 출력을 확인하세요.":L"자동 재연결을 취소했어요.");
  putTray();reflectHome();
 }
}
static int retryDelay(void){
 return misses>=5?5000:misses>=2?2500:1000;
}
static void waitForPair(void){
 recovering=1;
 SetWindowText(runBtn,L"재연결 취소");
 SetWindowText(status,restoreFailed?L"이전 출력 복원 대기 중 · 장치를 다시 연결하세요.":L"연결이 끊겼어요. 같은 장치가 돌아오면 자동으로 다시 시작해요.");
 putTray();reflectHome();
 if(!SetTimer(win,6,retryDelay(),NULL))cancelRetry();
}
static void lostStream(void){
 if(!running)return;
 if(!recovering){
  lstrcpynW(lostCable,ids[src],1024);
  lstrcpynW(lostOutput,ids[dst],1024);
  resumeDry=engine.compareDry;
  failedOpens=misses=0;
 }
 toggle(0);
 if(failedOpens>=5){
  cancelRetry();SetWindowText(status,L"연결 실패 · 48 kHz 설정을 확인하고 다시 시작하세요.");
  if(!IsWindowVisible(win))showPlayer();
  return;
 }
 waitForPair();
}
static int retryMatches(void){
 int a=selectedIndex(input),b=selectedIndex(output);
 return a>=0&&a<128&&b>=0&&b<128&&sameID(ids[a],lostCable)&&sameID(ids[b],lostOutput);
}
static void retryPair(int (*available)(LPCWSTR,LPCWSTR),void (*start)(int)){
 KillTimer(win,6);
 if(!recovering||running)return;
 if(!retryMatches()){cancelRetry();return;}
 if(available(lostCable,lostOutput)!=1){
  if(misses<5)misses++;
  failedOpens=0;
  waitForPair();return;
 }
 if(restoreFailed&&route&&route->owned&&!restore(route)){
  misses=5;waitForPair();return;
 }
 restoreFailed=0;
 failedOpens++;
 start(1);
 if(!running){
  if(failedOpens<5)waitForPair();
  else{cancelRetry();SetWindowText(status,L"출력 장치를 확인하고 다시 시작하세요.");}
 }else if(resumeDry)comparison(1);
}
static int streamMissing(void){
 ULONGLONG now=GetTickCount64();
 if(now<nextEndpointCheck)return 0;
 nextEndpointCheck=now+1500;
 return activePair(ids[src],ids[dst])==0;
}
