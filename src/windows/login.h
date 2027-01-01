// Per-user opt-in. Never remove a command owned by another executable.
static const WCHAR runPath[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const WCHAR runName[]=L"Velora.Public";
static HWND loginBox;
static int loginAttempts;
static int loginCommand(WCHAR *cmd){
 WCHAR file[260];
 DWORD n=GetModuleFileNameW(NULL,file,260);
 if(!n||n>=260||n+15>=260)return 0;
 swprintf(cmd,260,L"\"%ls\" --background",file);return 1;
}
static LONG loginState(int *on){
 WCHAR cmd[260],current[512];DWORD bytes=sizeof current;
 *on=0;
 if(!loginCommand(cmd))return ERROR_FILENAME_EXCED_RANGE;
 LONG rc=RegGetValueW(HKEY_CURRENT_USER,runPath,runName,RRF_RT_REG_SZ,NULL,current,&bytes);
 if(rc==ERROR_FILE_NOT_FOUND)return ERROR_SUCCESS;
 if(rc!=ERROR_SUCCESS)return rc;
 if(lstrcmpiW(cmd,current))return ERROR_ALREADY_EXISTS;
 *on=1;return ERROR_SUCCESS;
}
static void refreshLogin(void){
 int on;loginState(&on);
 SendMessage(loginBox,BM_SETCHECK,on?BST_CHECKED:BST_UNCHECKED,0);
}
static void setLogin(int want){
 int on;LONG rc=loginState(&on);
 if(!rc&&on!=want){
  WCHAR cmd[260];HKEY key;
  if(!loginCommand(cmd))rc=ERROR_FILENAME_EXCED_RANGE;
  else rc=RegCreateKeyExW(HKEY_CURRENT_USER,runPath,0,NULL,0,KEY_SET_VALUE,NULL,&key,NULL);
  if(!rc){
   if(want)rc=RegSetValueExW(key,runName,0,REG_SZ,(const BYTE*)cmd,(lstrlenW(cmd)+1)*sizeof(WCHAR));
   else rc=RegDeleteValueW(key,runName);
   RegCloseKey(key);
  }
 }
 refreshLogin();
 if(rc||SendMessage(loginBox,BM_GETCHECK,0,0)!=want){
  WCHAR message[200];
  swprintf(message,200,L"자동 시작 설정을 저장할 수 없습니다. (오류 %ld)",rc);
  MessageBoxW(win,rc==ERROR_ALREADY_EXISTS?L"다른 위치의 벨로라가 이미 등록되어 있습니다. 기존 앱에서 자동 시작을 먼저 꺼 주세요.":message,L"VELORA",MB_OK|MB_ICONWARNING);
 }
}
static void cancelLoginWait(void){
 if(loginAttempts){KillTimer(win,4);loginAttempts=0;}
}
