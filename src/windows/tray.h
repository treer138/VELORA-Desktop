// The notification icon belongs to the existing audio window, never a second engine.
enum { TRAY_EVENT=WM_APP+70, TRAY_OPEN=501, TRAY_TOGGLE, TRAY_EXIT, FULL_EXIT=0x1e10 };
static NOTIFYICONDATAW tray;
static UINT shellRestart;
static int installed,attempts;
static void showPlayer(void){
 ShowWindow(win,IsIconic(win)?SW_RESTORE:SW_SHOW);
 SetForegroundWindow(win);
}
static int putTray(void){
 if(!tray.hWnd)return 0;
 lstrcpynW(tray.szTip,recovering?L"VELORA  ·  재연결 중":running?(switched?L"VELORA  ·  실행 중":L"VELORA  ·  연결 중"):L"VELORA  ·  정지됨",128);
 installed=(installed&&Shell_NotifyIconW(NIM_MODIFY,&tray))||Shell_NotifyIconW(NIM_ADD,&tray);
 if(installed){KillTimer(win,3);attempts=0;}
 else if(attempts<10)SetTimer(win,3,1500,NULL);
 return installed;
}
static void initTray(HICON icon){
 shellRestart=RegisterWindowMessageW(L"TaskbarCreated");
 tray.cbSize=sizeof tray;tray.hWnd=win;tray.uID=1;tray.uCallbackMessage=TRAY_EVENT;
 tray.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;tray.hIcon=icon;
 HMENU menu=GetSystemMenu(win,FALSE);
 AppendMenuW(menu,MF_SEPARATOR,0,NULL);
 AppendMenuW(menu,MF_STRING,FULL_EXIT,L"벨로라 완전 종료");
 putTray();
}
static void trayPopup(void){
 HMENU popup=CreatePopupMenu();
 if(!popup)return;
 AppendMenuW(popup,MF_STRING,TRAY_OPEN,L"벨로라 열기");
 AppendMenuW(popup,MF_STRING|((running||IsWindowEnabled(runBtn))?0:MF_GRAYED),
             TRAY_TOGGLE,recovering?L"재연결 취소":running?L"정지하고 원래 출력으로 전환":L"보정 시작");
 AppendMenuW(popup,MF_SEPARATOR,0,NULL);
 AppendMenuW(popup,MF_STRING,TRAY_EXIT,L"완전 종료");
 SetMenuDefaultItem(popup,TRAY_OPEN,FALSE);
 POINT pt;GetCursorPos(&pt);SetForegroundWindow(win);
 UINT choice=TrackPopupMenu(popup,TPM_RIGHTBUTTON|TPM_RETURNCMD|TPM_NONOTIFY,
                            pt.x,pt.y,0,win,NULL);
 DestroyMenu(popup);PostMessage(win,WM_NULL,0,0);
 if(choice)PostMessage(win,WM_COMMAND,choice,0);
}
static void dropTray(void){
 KillTimer(win,3);
 if(tray.hWnd)Shell_NotifyIconW(NIM_DELETE,&tray);
 tray.hWnd=NULL;installed=0;
}
static void updateAnimation(HWND h,int visible){
 atomic_store(&animate,visible);
 if(visible){SetTimer(h,2,16,NULL);InvalidateRect(h,NULL,FALSE);}
 else KillTimer(h,2);
}
