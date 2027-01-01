// UI thread only. The portable build keeps these files next to the executable.
static WCHAR profileId[1024],profileDir[2048];
static int profileDirty,profileError;
static void configureProfiles(LPCWSTR directory){
 if(lstrlenW(directory)<1900)swprintf(profileDir,2048,L"%ls\\VeloraData",directory);
}
static void profilePath(LPCWSTR id,WCHAR *path){
 uint64_t key=14695981039346656037ULL;
 for(;*id;id++)key=(key^(unsigned)towupper(*id))*1099511628211ULL;
 swprintf(path,2048,L"%ls\\%016llx.txt",profileDir,(unsigned long long)key);
}
static int effectButtons(void){
 int bits=0;
 for(int j=0;j<5;j++)if(SendMessage(effects[j],BM_GETCHECK,0,0)==BST_CHECKED)bits|=1<<j;
 return bits;
}
static void saveNow(void){
 KillTimer(win,7);
 if(!profileDirty||!*profileId||!*profileDir)return;
 WCHAR path[2048],temp[2056];
 profilePath(profileId,path);swprintf(temp,2056,L"%ls.tmp",path);
 CreateDirectoryW(profileDir,NULL);
 FILE *f=_wfopen(temp,L"wb");
 int ok=0;
 if(f){
  Settings s=snapshot(&engine);
  // Keep the last imported filters even when a built-in preset is selected.
  fprintf(f,"# VELORA-DEVICE-1 %d %d %d %d\n",autoOn(),(int)engine.mode,effectButtons(),s.preset);
  if(engine.lastImport.size){s.eq=engine.lastImport;s.preset=CUSTOM;}
  ok=exportSettings(f,&s);
  if(fclose(f))ok=0;
  if(ok)ok=MoveFileExW(temp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
  if(!ok)DeleteFileW(temp);
 }
 profileDirty=profileError=!ok;
 if(!ok)SetWindowText(presetHint,L"자동 저장 실패 · 폴더 권한 확인");
 else SetWindowText(presetHint,L"이 장치에 자동 저장됨");
}
static void changed(void){
 if(!*profileId||!*profileDir)return;
 profileDirty=1;
 if(!SetTimer(win,7,450,NULL))saveNow();
}
static int readProfile(LPCWSTR id,Settings *s,int *automatic,int *mode,int *buttons){
 if(!*profileDir)return 0;
 WCHAR path[2048];profilePath(id,path);
 FILE *f=_wfopen(path,L"rb");
 if(!f)return 0;
 char line[100];int selected;
 int ok=fgets(line,sizeof line,f)&&sscanf(line,"# VELORA-DEVICE-1 %2d %2d %2d %2d",automatic,mode,buttons,&selected)==4&&
  *automatic>=0&&*automatic<=1&&*mode>=1&&*mode<=4&&*buttons>=0&&*buttons<32&&
  selected>=0&&selected<PRESET_COUNT&&importSettings(f,s)&&
  (s->preset==selected||s->preset==CUSTOM);
 fclose(f);
 if(ok)s->preset=selected;
 return ok;
}
static void useProfile(LPCWSTR id){
 if(sameID(profileId,id)){applyOutput();return;}
 saveNow();
 int failed=profileError;
 profileDirty=profileError=0;
 lstrcpynW(profileId,id,1024);
 int automatic=1,mode=SPEAKER,buttons=31;
 Settings s={0};
 int loaded=*id&&readProfile(id,&s,&automatic,&mode,&buttons);
 if(!loaded){
  s=(Settings){.preset=BALANCED,.strength=100,.cues=15,.automatic=1};
  automatic=1;mode=SPEAKER;buttons=31;
 }
 if(engine.lastImport.size)SendMessage(presetMenu,CB_DELETESTRING,CUSTOM,0);
 engine.lastImport=(UserEQ){0};
 if(s.eq.size&&s.preset!=CUSTOM){
  SendMessage(presetMenu,CB_ADDSTRING,0,(LPARAM)L"Custom EQ");
  publishEQ(&engine,s.eq);
 }
 restoreSettings(&s);
 for(int i=0;i<5;i++)SendMessage(effects[i],BM_SETCHECK,buttons&(1<<i)?BST_CHECKED:BST_UNCHECKED,0);
 syncEffects(0);
 selectMode(mode);
 SendMessage(autoBox,BM_SETCHECK,automatic?BST_CHECKED:BST_UNCHECKED,0);
 if(automatic)applyOutput();else manual();
 if(loaded)SetWindowText(presetHint,L"이 장치의 설정을 불러왔어요");
 if(failed)SetWindowText(presetHint,L"이전 장치 저장 실패 · 폴더 권한 확인");
}
static int selectedIndex(HWND list){
 int pos=(int)SendMessage(list,CB_GETCURSEL,0,0);
 return pos<0?-1:(int)SendMessage(list,CB_GETITEMDATA,pos,0);
}
static void selectedProfile(void){
 int i=selectedIndex(output);
 useProfile(i>=0&&i<128?ids[i]:L"");
}
