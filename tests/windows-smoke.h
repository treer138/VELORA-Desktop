static int simulatedOnline,simulatedStarts;
static int simulatedPair(LPCWSTR cable,LPCWSTR device){
 return simulatedOnline&&sameID(cable,L"source")&&sameID(device,L"sink");
}
static void simulatedStart(int on){
 simulatedStarts++;
 running=on;switched=0;comparison(0);
}
// Only run inside the hidden --smoke host. No live devices or route changes.
static void checkDeviceMemory(FILE *report,LPCWSTR dir){
 WCHAR temp[2048];
 if(lstrlenW(dir)>1840){fprintf(report,"FAIL path\n");return;}
 swprintf(temp,2048,L"%ls\\check-%lu-%llu",dir,GetCurrentProcessId(),GetTickCount64());
 if(!CreateDirectoryW(temp,NULL)){fprintf(report,"FAIL test directory\n");return;}
 configureProfiles(temp);
 profileId[0]=0;
 useProfile(L"sample-speaker");
 Settings imported={.preset=CUSTOM,.strength=137,.tone={-1,1,3,-5,22},.cues=5,.automatic=0,
  .eq={.size=1,.preamp=-3,.bands={{PEAKING,440,1,1}}}};
 restoreSettings(&imported);manual();selectMode(SPEAKER);
 changed();
 useProfile(L"sample-headset"); // immediate switch flushes a pending save
 if(engine.preset!=BALANCED||engine.strength!=100||!autoOn()||engine.lastImport.size)
  fprintf(report,"FAIL device isolation\n");
 SendMessage(presetMenu,CB_SETCURSEL,VOCAL,0);
 SendMessage(win,WM_COMMAND,MAKEWPARAM(12,CBN_SELCHANGE),0);
 SendMessage(slider[5],TBM_SETPOS,1,82);
 SendMessage(win,WM_HSCROLL,TB_THUMBTRACK,(LPARAM)slider[5]);
 SendMessage(win,WM_TIMER,7,0);
 if(profileDirty)fprintf(report,"FAIL timer save\n");
 useProfile(L"sample-speaker");
 Settings s=snapshot(&engine);
 if(s.preset!=CUSTOM||s.strength!=137||s.tone[3]!=-5||s.tone[4]!=22||s.cues!=5||s.automatic||
    s.eq.size!=1||s.eq.bands[0].hz!=440||autoOn()||engine.mode!=SPEAKER)fprintf(report,"FAIL reload A\n");
 useProfile(L"sample-headset");
 if(engine.preset!=VOCAL||engine.strength!=82||engine.lastImport.size||!autoOn())fprintf(report,"FAIL reload B\n");
 fprintf(report,"deviceA=%d deviceB=%d\n",s.strength,(int)engine.strength);
 WCHAR a[2048],b[2048];profilePath(L"sample-speaker",a);profilePath(L"sample-headset",b);
 FILE *bad=_wfopen(a,L"wb");if(bad){fputs("truncated",bad);fclose(bad);}
 useProfile(L"sample-speaker");
 if(engine.preset!=BALANCED||engine.strength!=100)fprintf(report,"FAIL damaged profile\n");
 profileDir[0]=profileId[0]=0;
 DeleteFileW(a);DeleteFileW(b);
 WCHAR sub[2048];swprintf(sub,2048,L"%ls\\VeloraData",temp);RemoveDirectoryW(sub);RemoveDirectoryW(temp);
 // No audio thread or watcher exists. Simulate loss and cancellation.
 src=0;dst=1;running=switched=1;
 lstrcpyW(ids[0],L"source");lstrcpyW(ids[1],L"sink");
 HWND lists[]={input,output};
 for(int i=0;i<2;i++){
  SendMessage(lists[i],CB_RESETCONTENT,0,0);
  SendMessage(lists[i],CB_ADDSTRING,0,(LPARAM)L"Test");
  SendMessage(lists[i],CB_SETITEMDATA,0,i);
  SendMessage(lists[i],CB_SETCURSEL,0,0);
 }
 comparison(1);
 lostStream();
 for(int i=0;i<6;i++)retryPair(simulatedPair,simulatedStart);
 if(running||!recovering||simulatedStarts||retryDelay()!=5000)fprintf(report,"FAIL offline wait\n");
 simulatedOnline=1;
 retryPair(simulatedPair,simulatedStart);
 if(!running||simulatedStarts!=1||!engine.compareDry)fprintf(report,"FAIL reopen\n");
 switched=1;cancelRetry();
 fprintf(report,"resumed=%d dry=%d\n",simulatedStarts,(int)engine.compareDry);
 lostStream();lstrcpyW(ids[1],L"other");
 retryPair(simulatedPair,simulatedStart);
 if(running||recovering||simulatedStarts!=1)fprintf(report,"FAIL unexpected endpoint\n");
 lstrcpyW(ids[1],L"sink");
 running=switched=1;
 lostStream();
 if(!recovering||running||retryDelay()!=1000)fprintf(report,"FAIL retry state\n");
 SendMessage(win,WM_COMMAND,1,0);
 SendMessage(win,WM_TIMER,6,0);
 if(running||recovering)fprintf(report,"FAIL stop while waiting\n");
 fprintf(report,"retryCancelled=%d\n",!running&&!recovering);
}
