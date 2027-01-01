// Native controls retain their input, keyboard, accessibility and notification APIs.
#define INK RGB(14,15,21)
#define CARD RGB(25,26,35)
#define FIELD RGB(36,38,50)
#define EDGE RGB(53,55,70)
#define ACCENT RGB(255,117,100)
#define LIGHT RGB(243,243,249)
#define SOFT RGB(172,176,196)
#define DIM RGB(126,130,151)
static HFONT smallFont,boldFont,logoFont,bigFont,numFont;
static HBRUSH fieldBrush;

static HICON mark;
static HFONT face(int h,int weight,LPCWSTR name){
 return CreateFont(-h,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,name);
}
static void box(HDC dc,int x,int y,int w,int h,int r,COLORREF fill,COLORREF edge){
 HGDIOBJ a=SelectObject(dc,GetStockObject(DC_BRUSH)),b=SelectObject(dc,GetStockObject(DC_PEN));
 SetDCBrushColor(dc,fill);SetDCPenColor(dc,edge);RoundRect(dc,x,y,x+w,y+h,r,r);
 SelectObject(dc,a);SelectObject(dc,b);
}
static void stroke(HDC dc,int x,int y,int u,int v,int weight,COLORREF color){
 HPEN p=CreatePen(PS_SOLID,weight,color);HGDIOBJ old=SelectObject(dc,p);
 MoveToEx(dc,x,y,NULL);LineTo(dc,u,v);SelectObject(dc,old);DeleteObject(p);
}
static void txt(HDC dc,LPCWSTR t,int x,int y,int w,int h,HFONT f,COLORREF color,int align){
 RECT rc={x,y,x+w,y+h};HGDIOBJ old=SelectObject(dc,f);
 SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);
 DrawText(dc,t,-1,&rc,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX|align);
 SelectObject(dc,old);
}
static HFONT homeFont;
static int GetTextExtentWidth(HDC d,LPCWSTR t){
 SIZE sz;HGDIOBJ old=SelectObject(d,font);GetTextExtentPoint32(d,t,lstrlen(t),&sz);SelectObject(d,old);return sz.cx;
}
static void homeArt(HDC d){
 box(d,0,0,540,392,0,INK,INK);
 paintWave(d);
 DrawIconEx(d,24,28,mark,38,38,0,NULL,DI_NORMAL);
 txt(d,L"VELORA",72,26,118,40,homeFont,LIGHT,0);
 box(d,22,94,496,213,26,CARD,RGB(44,46,60));
 if(setupState){
  int cable=setupState==NEED_CABLE;
  txt(d,cable?L"VB-CABLE 연결하기":L"출력 장치 연결하기",44,109,320,34,bigFont,LIGHT,0);
  txt(d,cable?L"2 / 2":L"1 / 2",390,110,106,32,boldFont,ACCENT,DT_RIGHT);
  txt(d,cable?L"VB-CABLE은 Windows 소리를 벨로라로 전달해요.":L"스피커나 헤드폰을 PC에 연결해 주세요.",44,220,455,29,font,LIGHT,0);
  txt(d,cable?L"공식 사이트에서 Windows용 드라이버를 설치하세요.":L"소리 설정에서 실제로 듣는 장치를 기본 출력으로 선택하세요.",44,251,455,29,smallFont,SOFT,0);
  return;
 }
 WCHAR name[512]={0};
 GetWindowText(output,name,512);

 txt(d,*name?name:L"출력 장치 없음",44,110,312,32,bigFont,LIGHT,0);
 int ready=running&&switched,wet=ready&&!engine.compareDry&&engine.strength>0;
 LPCWSTR state=recovering?L"재연결 중":!running?L"정지됨":!ready?L"연결 중":!wet?L"원음 재생":L"보정 중";
 COLORREF c=wet?RGB(102,222,183):SOFT;
 int left=496-GetTextExtentWidth(d,state);
 box(d,left-16,122,8,8,8,c,c);
 txt(d,state,355,110,141,32,font,c,DT_RIGHT);
 txt(d,L"보정 강도",44,215,166,28,boldFont,LIGHT,0);
}

static void baseArt(HDC d){
 if(!details){homeArt(d);return;}
 box(d,0,0,980,646,0,INK,INK);
 paintWave(d);
 DrawIconEx(d,26,32,mark,54,54,0,NULL,DI_NORMAL);
 txt(d,L"VELORA",94,25,190,42,logoFont,LIGHT,0);
 txt(d,L"N A T I V E   A U D I O",96,65,180,20,smallFont,SOFT,0);
 box(d,24,116,442,374,25,CARD,RGB(42,43,55));
 box(d,480,116,476,374,25,CARD,RGB(42,43,55));
 box(d,24,504,932,86,25,CARD,RGB(42,43,55));
 txt(d,L"오디오 설정",46,132,160,25,bigFont,LIGHT,0);
 txt(d,L"음색 조절",502,132,170,25,bigFont,LIGHT,0);
 txt(d,L"장치 유형",46,173,80,32,font,SOFT,0);
 txt(d,L"가상 출력",46,214,80,32,font,SOFT,0);
 txt(d,L"듣는 장치",46,255,80,32,font,SOFT,0);
 txt(d,L"프리셋",46,296,80,32,font,SOFT,0);
 txt(d,L"설정 파일",46,337,80,32,font,SOFT,0);

 txt(d,L"특징",46,378,80,32,font,SOFT,0);
 stroke(d,46,424,444,424,1,EDGE);
 stroke(d,502,236,934,236,1,EDGE);
 stroke(d,502,424,934,424,1,EDGE);
 txt(d,L"보정 강도",502,176,120,26,boldFont,LIGHT,0);
 const WCHAR *knobs[]={L"저음",L"중음",L"고음",L"출력",L"좌우 폭"};
 for(int i=0;i<5;i++)txt(d,knobs[i],502,245+i*35,71,30,font,SOFT,0);
 txt(d,L"OUTPUT",659,602,66,27,smallFont,SOFT,0);
 stroke(d,193,523,193,571,1,EDGE);
}
static void waveGlyph(HDC d,int id,COLORREF col){
 if(id==31){
  for(int i=0;i<2;i++)for(int k=-1;k<=1;k+=2){
   int x=21+k*(5+4*i),h=5+i*4;
   stroke(d,x,23-h,x+2*k,23,2,col);stroke(d,x+2*k,23,x,23+h,2,col);
  }
 }else if(id==32){
  for(int i=0;i<3;i++){
   int x=14+i*7,y=i==1?26:19;
   stroke(d,x,14,x,32,1,col);box(d,x-2,y-2,5,5,5,col,col);
  }
 }else if(id==33){
  for(int i=0;i<2;i++)box(d,12+5*i,14+5*i,19-i*10,19-i*10,19-i*10,i?col:GetPixel(d,7,23),col);
 }else{
  for(int j=0;j<5;j++){
   int h=j==2?10:j%2?6:3,x=13+j*4;
   stroke(d,x,23-h,x,23+h,2,col);
  }
 }
}
static int railX(int width,int pos){return 12+MulDiv(width-24,pos,200);}
static void drawStrength(HDC d,int w,int h,int pos,int hot,int focus){
 int x=railX(w,pos),y=h/2;
 // A fixed waveform keeps the scale legible as the playhead moves.
 for(int i=0;i<=72;i++){
  int u=12+MulDiv(w-24,i,72);
  double t=i/72.,a=.46+.24*sin(t*18-1)+.16*sin(t*36+.3)+.105*cos(t*67);
  int radius=2+(int)((h/2-5)*a);
  COLORREF color=RGB(68,70,89);
  if(u<=x){
   double p=fmin(1,t*1.7),q=fmax(0,(t-.45)/.55);
   color=RGB(255-(int)(98*q),151-(int)(53*p)+(int)(47*q),89+(int)(72*p)+(int)(93*q));
  }else if(i==36)color=DIM;
  box(d,u-1,y-radius,3,2*radius+1,3,color,color);
 }
 int r=hot?9:8;
 box(d,x-r-2,0,2*r+4,h,16,CARD,focus?ACCENT:CARD);
 box(d,x-r,2,2*r,h-4,13,LIGHT,LIGHT);
 for(int k=-2;k<=2;k+=4)stroke(d,x+k,y-5,x+k,y+6,1,RGB(86,70,101));
}
static void seekStrength(HWND z,int px){
 RECT rc;GetClientRect(z,&rc);
 int width=max(1,rc.right-24);
 int v=MulDiv(max(0,min(width,px-12)),200,width);
 if(SendMessage(z,TBM_GETPOS,0,0)==v)return;
 SendMessage(z,TBM_SETPOS,FALSE,v);
 SendMessage(win,WM_HSCROLL,MAKEWPARAM(TB_THUMBTRACK,v),(LPARAM)z);
}

static void drawControl(HWND z,HDC d,int kind){
 RECT r;GetClientRect(z,&r);int w=r.right,h=r.bottom,id=GetDlgCtrlID(z);
 int enabled=IsWindowEnabled(z),focus=GetFocus()==z,hot=GetProp(z,L"Hover")!=NULL;
 COLORREF line=focus?ACCENT:hot&&enabled?DIM:EDGE;
 COLORREF fg=enabled?LIGHT:DIM;
 WCHAR t[520]={0};GetWindowText(z,t,520);
 COLORREF bg=(id==1||id==13||id==40||z==status||z==meter)?INK:CARD;
 box(d,0,0,w,h,0,bg,bg);
 if(kind==1){
  box(d,0,0,w,h,11,hot&&enabled?RGB(44,46,61):FIELD,line);
  txt(d,t,11,0,w-37,h,font,enabled?LIGHT:SOFT,0);
  stroke(d,w-22,h/2-2,w-18,h/2+2,2,SOFT);stroke(d,w-18,h/2+2,w-14,h/2-2,2,SOFT);
 }else if(kind==2){
  int pressed=SendMessage(z,BM_GETSTATE,0,0)&BST_PUSHED;
  if(id==41||id==42){
   int active=enabled&&(setupState?id==42:((id==41)==(engine.compareDry||engine.strength==0)));
   COLORREF fill=active?(id==42?ACCENT:LIGHT):hot&&enabled?EDGE:FIELD;
   box(d,0,0,w,h,16,fill,focus?LIGHT:active?fill:line);
   txt(d,t,0,pressed?1:0,w,h,boldFont,active?INK:fg,DT_CENTER);
  }else if(id==1||id==2||id==3||id==4||id==5||id==13||id==40){
   int primary=id==1&&enabled&&(details||!running);
   COLORREF fill=primary?(hot?RGB(255,146,121):ACCENT):hot&&enabled?EDGE:FIELD;
   if(pressed)fill=primary?RGB(225,92,80):INK;
   box(d,0,0,w,h,14,fill,primary?(focus?LIGHT:fill):line);
   txt(d,t,3,pressed?1:0,w-6,h,primary||id==13?boldFont:smallFont,primary?INK:fg,DT_CENTER);
  }else{
   int on=SendMessage(z,BM_GETCHECK,0,0)==BST_CHECKED;
   int tile=id>=31&&id<=34;
   COLORREF color=enabled&&on?ACCENT:DIM;
   if(tile){
    box(d,0,0,w,h,14,enabled&&on?RGB(54,36,42):FIELD,focus||hot?line:enabled&&on?RGB(108,60,63):EDGE);
    waveGlyph(d,id,color);
   }
   int x=tile?40:0,sx=w-(tile?44:34);
   txt(d,t,x,0,sx-x-1,h,tile?smallFont:font,enabled&&on?LIGHT:SOFT,0);
   box(d,sx,h/2-9,34,18,18,on&&enabled?ACCENT:EDGE,focus?LIGHT:hot&&enabled?SOFT:on&&enabled?ACCENT:EDGE);
   box(d,sx+(on?17:3),h/2-7,14,14,14,enabled?LIGHT:DIM,enabled?LIGHT:DIM);
  }
 }else if(kind==3){
  if(id==25){drawStrength(d,w,h,SendMessage(z,TBM_GETPOS,0,0),hot,focus);return;}
  RECT track;SendMessage(z,TBM_GETCHANNELRECT,0,(LPARAM)&track);
  int lo=SendMessage(z,TBM_GETRANGEMIN,0,0),hi=SendMessage(z,TBM_GETRANGEMAX,0,0);
  int pos=SendMessage(z,TBM_GETPOS,0,0),a=track.left,b=track.right,y=h/2;
  int x=a+MulDiv(pos-lo,b-a,hi-lo),start=id==23?a:a+MulDiv(-lo,b-a,hi-lo);
  int thick=4;
  COLORREF bar=RGB(177,155,250);
  box(d,a,y-thick/2,b-a,thick,thick,EDGE,EDGE);
  if(x!=start)box(d,min(x,start),y-thick/2,abs(x-start)+1,thick,thick,bar,bar);
  int radius=hot||focus?9:7;
  box(d,x-radius,y-radius,2*radius,2*radius,2*radius,focus?bar:LIGHT,focus?bar:LIGHT);
 }else if(kind==4){
  int v=SendMessage(z,PBM_GETPOS,0,0);
  for(int i=0;i<38;i++){
   COLORREF c=i*1000<38*v?(i>31?ACCENT:RGB(104,222,190)):EDGE;
   box(d,i*6,4,4,11,2,c,c);
  }
 }else{
  if(z==status&&!details){
   LPCWSTR hint=t;
   HGDIOBJ old=SelectObject(d,smallFont);SetBkMode(d,TRANSPARENT);SetTextColor(d,SOFT);
   RECT size=r;DrawText(d,hint,-1,&size,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
   r.top=max(0,(h-size.bottom)/2);DrawText(d,hint,-1,&r,DT_WORDBREAK|DT_END_ELLIPSIS|DT_NOPREFIX);
   SelectObject(d,old);return;
  }
  int strength=z==value[5],info=z==status||z==detected||z==presetHint;
  txt(d,t,0,0,w,h,strength?bigFont:info?smallFont:numFont,strength?ACCENT:info?SOFT:LIGHT,(z==status||z==presetHint)?0:DT_RIGHT);
 }
}
static LRESULT CALLBACK skinProc(HWND z,UINT m,WPARAM w,LPARAM l,UINT_PTR tag,DWORD_PTR kind){
 // A STATIC control otherwise draws its native text synchronously on WM_SETTEXT.
 if(kind==5&&m==WM_SETTEXT){
  WCHAR old[520];GetWindowText(z,old,520);
  if(l&&!lstrcmp(old,(LPCWSTR)l))return TRUE;
  LRESULT rc=DefWindowProc(z,m,w,l);
  InvalidateRect(z,NULL,FALSE);return rc;
 }
 if(kind==3&&GetDlgCtrlID(z)==25){
  if(m==WM_LBUTTONDOWN||m==WM_LBUTTONDBLCLK){
   static ULONGLONG lastDown;static POINT last;
   ULONGLONG now=GetTickCount64();
   int x=(short)LOWORD(l),y=(short)HIWORD(l);
   int twice=m==WM_LBUTTONDBLCLK||(lastDown&&now-lastDown<=GetDoubleClickTime()&&
     abs(x-last.x)<=GetSystemMetrics(SM_CXDOUBLECLK)/2&&abs(y-last.y)<=GetSystemMetrics(SM_CYDOUBLECLK)/2);
   lastDown=twice?0:now;last=(POINT){x,y};
   SetFocus(z);
   if(twice){RECT rc;GetClientRect(z,&rc);seekStrength(z,rc.right/2);}
   else{SetCapture(z);seekStrength(z,(short)LOWORD(l));}
   return 0;
  }
  if(m==WM_MOUSEMOVE&&GetCapture()==z){seekStrength(z,(short)LOWORD(l));return 0;}
  if(m==WM_LBUTTONUP&&GetCapture()==z){
   seekStrength(z,(short)LOWORD(l));ReleaseCapture();
   SendMessage(win,WM_HSCROLL,TB_ENDTRACK,(LPARAM)z);return 0;
  }
  if(m==WM_CANCELMODE&&GetCapture()==z)ReleaseCapture();
 }
 // The native dirty thumb rectangle excludes our fill, outline and grip.
 if(kind==3&&m==WM_PAINT)InvalidateRect(z,NULL,FALSE);

 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT||m==WM_PRINTCLIENT){
  PAINTSTRUCT ps;HDC dst=m==WM_PAINT?BeginPaint(z,&ps):(HDC)w;
  RECT r;GetClientRect(z,&r);HDC dc=CreateCompatibleDC(dst);
  HBITMAP bm=CreateCompatibleBitmap(dst,r.right,r.bottom);HGDIOBJ old=SelectObject(dc,bm);
  drawControl(z,dc,(int)kind);
  BitBlt(dst,0,0,r.right,r.bottom,dc,0,0,SRCCOPY);
  SelectObject(dc,old);DeleteObject(bm);DeleteDC(dc);
  if(m==WM_PAINT)EndPaint(z,&ps);return 0;
 }
 if(kind!=5&&m==WM_MOUSEMOVE&&!GetProp(z,L"Hover")){
  TRACKMOUSEEVENT e={sizeof e,TME_LEAVE,z,0};TrackMouseEvent(&e);
  SetProp(z,L"Hover",(HANDLE)1);InvalidateRect(z,NULL,FALSE);
 }
 if(m==WM_MOUSELEAVE||m==WM_NCDESTROY)RemoveProp(z,L"Hover");
 LRESULT result=DefSubclassProc(z,m,w,l);
 if((kind!=5&&m==WM_MOUSELEAVE)||m==WM_SETTEXT||m==WM_ENABLE||m==WM_SETFOCUS||m==WM_KILLFOCUS||
    m==WM_LBUTTONUP||m==WM_LBUTTONDOWN||m==CB_SETCURSEL||m==BM_SETCHECK||m==BM_SETSTATE||
    (kind==3&&m==TBM_SETPOS)||(kind==4&&m==PBM_SETPOS)||m==WM_KEYUP)InvalidateRect(z,NULL,FALSE);
 return result;
}
static void skin(HWND z,LPCWSTR cls){
 if(!lstrcmp(cls,L"EDIT"))return;
 int k=!lstrcmp(cls,L"COMBOBOX")?1:!lstrcmp(cls,L"BUTTON")?2:!lstrcmp(cls,TRACKBAR_CLASS)?3:!lstrcmp(cls,PROGRESS_CLASS)?4:5;
 if(k==1){SendMessage(z,CB_SETITEMHEIGHT,-1,28);SendMessage(z,CB_SETDROPPEDWIDTH,360,0);}
 SetWindowSubclass(z,skinProc,1,k);
}
