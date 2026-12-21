// AutoProfile v7 - presses Left Shift the moment VODKA's profile screen appears.
// First launch: press F9 on the profile screen. The plugin saves a small
// fingerprint of it (AutoProfile.fp, plus AutoProfile_capture.bmp to look at).
// Later launches: it watches the game window and presses Shift as soon as the
// window matches that fingerprint. Mode=timer in the INI restores v4 behaviour.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#define GW 128
#define GH 72
#define CELLS (GW*GH)

static wchar_t base[1024];      /* plugin path without ".asi" */
static wchar_t logpath[1024];
static void file(wchar_t *out,const wchar_t *ext){ lstrcpyW(out,base); lstrcatW(out,ext); }
static void note(const char *s){
 HANDLE f=CreateFileW(logpath,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_ALWAYS,0,NULL);
 if(f!=INVALID_HANDLE_VALUE){DWORD n; WriteFile(f,s,lstrlenA(s),&n,NULL);CloseHandle(f);}
}
static void notef(const char *fmt,int a,int b){ char s[256]; wsprintfA(s,fmt,a,b); note(s); }

/* ---------- input ---------- */
typedef struct { DWORD packet; WORD buttons; BYTE triggers[2]; SHORT sticks[4]; } Pad;
typedef DWORD (WINAPI *ReadPad)(DWORD,Pad*);
static int manual(void){
 if((GetAsyncKeyState('F')|GetAsyncKeyState(VK_SHIFT)|GetAsyncKeyState(VK_RETURN)|
     GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_MENU))&0x8000)return 1;
 HMODULE x=GetModuleHandleW(L"xinput1_4.dll");
 if(!x)return 0;
 ReadPad read=(ReadPad)GetProcAddress(x,"XInputGetState");
 if(read)for(int i=0;i<4;i++){
  Pad p={0};
  if(read(i,&p)==0 && p.buttons)return 1;
 }
 return 0;
}
static int shift(void){
 INPUT key={0};key.type=INPUT_KEYBOARD;
 key.ki.wScan=42;key.ki.dwFlags=KEYEVENTF_SCANCODE;
 if(!SendInput(1,&key,sizeof(key))){note("Shift rejected by Windows\r\n");return 0;}
 Sleep(280);
 key.ki.dwFlags|=KEYEVENTF_KEYUP;
 if(!SendInput(1,&key,sizeof(key)))keybd_event(VK_LSHIFT,42,KEYEVENTF_KEYUP,0);
 return 1;
}

/* ---------- screen capture ---------- */
/* Shrinks the game window's client area to GW x GH. Reads from the screen,
   because a game's own window DC is usually black under DirectX 12. */
static int grab(HWND w,DWORD *rgb,BYTE *gray){
 RECT r; POINT p={0,0};
 if(!GetClientRect(w,&r)||r.right<100||r.bottom<100||!ClientToScreen(w,&p)) return 0;
 HDC s=GetDC(NULL); if(!s) return 0;
 HDC m=CreateCompatibleDC(s);
 BITMAPINFO bi; ZeroMemory(&bi,sizeof(bi));
 bi.bmiHeader.biSize=sizeof(bi.bmiHeader); bi.bmiHeader.biWidth=GW; bi.bmiHeader.biHeight=-GH;
 bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32; bi.bmiHeader.biCompression=BI_RGB;
 void *bits=0; int ok=0;
 HBITMAP b=CreateDIBSection(m,&bi,DIB_RGB_COLORS,&bits,NULL,0);
 if(b&&m){
  HGDIOBJ old=SelectObject(m,b);
  SetStretchBltMode(m,HALFTONE); SetBrushOrgEx(m,0,0,NULL);
  ok=StretchBlt(m,0,0,GW,GH,s,p.x,p.y,r.right,r.bottom,SRCCOPY|CAPTUREBLT);
  GdiFlush();
  if(ok){
   DWORD *px=(DWORD*)bits;
   for(int i=0;i<CELLS;i++){
    DWORD c=px[i]; if(rgb) rgb[i]=c;
    gray[i]=(BYTE)((((c>>16)&255)*77+((c>>8)&255)*150+(c&255)*29)>>8);
   }
  }
  SelectObject(m,old); DeleteObject(b);
 }
 if(m) DeleteDC(m);
 ReleaseDC(NULL,s);
 return ok;
}
static int diff(const BYTE *a,const BYTE *b){        /* mean abs difference, 0-255 */
 unsigned long t=0;
 for(int i=0;i<CELLS;i++) t+=a[i]>b[i]?a[i]-b[i]:b[i]-a[i];
 return (int)(t/CELLS);
}
static int spread(const BYTE *g){                     /* rough contrast, 0 = flat */
 unsigned long t=0; for(int i=0;i<CELLS;i++) t+=g[i];
 int mean=(int)(t/CELLS); t=0;
 for(int i=0;i<CELLS;i++) t+=g[i]>mean?g[i]-mean:mean-g[i];
 return (int)(t/CELLS);
}

/* ---------- fingerprint files ---------- */
static int loadfp(BYTE *fp){
 wchar_t p[1024]; file(p,L".fp");
 HANDLE f=CreateFileW(p,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
 if(f==INVALID_HANDLE_VALUE) return 0;
 DWORD n=0; int ok=ReadFile(f,fp,CELLS,&n,NULL)&&n==CELLS;
 CloseHandle(f); return ok;
}
static int savefp(const BYTE *fp,const DWORD *rgb){
 wchar_t p[1024]; DWORD n; int ok=0;
 file(p,L".fp");
 HANDLE f=CreateFileW(p,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);
 if(f!=INVALID_HANDLE_VALUE){ ok=WriteFile(f,fp,CELLS,&n,NULL)&&n==CELLS; CloseHandle(f); }
 /* a picture of what was captured, so you can check it isn't black */
 file(p,L"_capture.bmp");
 f=CreateFileW(p,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);
 if(f!=INVALID_HANDLE_VALUE){
  BITMAPFILEHEADER fh; BITMAPINFOHEADER ih;
  ZeroMemory(&fh,sizeof(fh)); ZeroMemory(&ih,sizeof(ih));
  fh.bfType=0x4D42; fh.bfOffBits=sizeof(fh)+sizeof(ih); fh.bfSize=fh.bfOffBits+CELLS*4;
  ih.biSize=sizeof(ih); ih.biWidth=GW; ih.biHeight=-GH; ih.biPlanes=1; ih.biBitCount=32;
  WriteFile(f,&fh,sizeof(fh),&n,NULL); WriteFile(f,&ih,sizeof(ih),&n,NULL); WriteFile(f,rgb,CELLS*4,&n,NULL);
  CloseHandle(f);
 }
 return ok;
}

/* ---------- main ---------- */
static HWND gamewindow(void){
 HWND w=GetForegroundWindow(); DWORD pid=0; RECT r;
 if(!w) return NULL;
 GetWindowThreadProcessId(w,&pid);
 if(pid!=GetCurrentProcessId()||!GetClientRect(w,&r)||r.right<800||r.bottom<480) return NULL;
 return w;
}
static BYTE fp[CELLS],cur[CELLS];
static DWORD rgb[CELLS];

#ifdef AP_TEST
/* test build only: F9 and Shift are simulated, the window is found by class */
__declspec(dllexport) volatile LONG ap_test_learn;
__declspec(dllexport) volatile LONG ap_test_presses;
#define gamewindow() FindWindowW(L"APTestWin",NULL)
#define shift() (InterlockedIncrement(&ap_test_presses),1)
#define GetForegroundWindow() gamewindow()
#define manual() 0
#endif
static int learnpressed(int key){
 static int was=1;                                   /* ignore a key already held at start */
#ifdef AP_TEST
 if(InterlockedExchange(&ap_test_learn,0)) return 1;
#endif
 int down=(GetAsyncKeyState(key)&0x8000)!=0;
 int edge=down&&!was; was=down;
 return edge;
}

static void timer_mode(DWORD delay){                 /* v4 behaviour */
 DWORD start=GetTickCount(),first=0; HWND target=NULL;
 while(GetTickCount()-start<45000){
  Sleep(50);
  HWND w=gamewindow();
  if(!target&&!w) continue;
  if(!target){target=w;first=GetTickCount();note("game focused, timer started\r\n");}
  if(manual()){note("manual input, cancelled\r\n");return;}
  if(w!=target){note("focus lost, cancelled\r\n");return;}
  if(GetTickCount()-first<delay) continue;
  if(shift()) note("sent Shift once\r\n");
  return;
 }
}

static void learn_mode(int key){
 note("no fingerprint yet: open the profile screen and press F9 (LearnKey) to teach it\r\n");
 DWORD start=GetTickCount();
 while(GetTickCount()-start<600000){                 /* up to 10 minutes */
  Sleep(50);
  if(!learnpressed(key)) continue;
  HWND w=gamewindow();
  if(!w){ note("learn key pressed, but the game window isn't in front\r\n"); continue; }
  if(!grab(w,rgb,cur)){ note("screen capture failed\r\n"); continue; }
  int sp=spread(cur);
  if(sp<4){ notef("capture looks blank (contrast %d). Try borderless/windowed mode, then press F9 again\r\n",sp,0); continue; }
  if(savefp(cur,rgb)){
   notef("profile screen learned (contrast %d). Saved AutoProfile.fp and AutoProfile_capture.bmp\r\n",sp,0);
   MessageBeep(MB_OK);
   return;
  }
  note("could not write AutoProfile.fp next to the plugin\r\n");
 }
 note("learn timeout\r\n");
}

static void watch_mode(int tol,DWORD timeout){
 note("watching for the profile screen\r\n");
 DWORD start=GetTickCount(),lastlog=0;
 HWND target=NULL; int hits=0,best=255,presses=0;
 while(GetTickCount()-start<timeout){
  Sleep(100);
  HWND w=gamewindow();
  if(!target&&!w) continue;
  if(!target){target=w;note("game focused\r\n");}
  if(w!=target) continue;                            /* wait until it's in front again */
  if(manual()){note("manual input, cancelled\r\n");return;}
  if(!grab(w,NULL,cur)) continue;
  int d=diff(cur,fp);
  if(d<best) best=d;
  DWORD now=GetTickCount();
  if(now-lastlog>=5000){ lastlog=now; notef("closest so far: %d (match needs %d or less)\r\n",best,tol); }
  hits=d<=tol?hits+1:0;
  if(hits<3) continue;                               /* ~300 ms steady match */
  if(GetForegroundWindow()!=target||manual()){note("cancelled before input\r\n");return;}
  if(!shift()) return;
  presses++;
  notef("profile screen detected (difference %d), sent Shift #%d\r\n",d,presses);
  /* make sure it took: if the screen is still there 2 s later, press once more */
  Sleep(2000);
  if(presses>=2||!grab(target,NULL,cur)||diff(cur,fp)>tol){ note("screen passed\r\n"); return; }
  note("profile screen still showing\r\n");
  hits=0;
 }
 notef("timeout, profile screen not seen (closest %d, needed %d or less)\r\n",best,tol);
}

static DWORD WINAPI watch(void *unused){
 HMODULE hold; wchar_t ini[1024];
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,(LPCWSTR)&watch,&hold))return 0;
 DWORD len=GetModuleFileNameW(hold,base,1000);
 if(len<5||len>=1000)FreeLibraryAndExitThread(hold,0);
 base[len-4]=0;
 file(ini,L".ini"); file(logpath,L".log");
 wchar_t mode[32];
 GetPrivateProfileStringW(L"AutoProfile",L"Mode",L"detect",mode,32,ini);
 DWORD delay=GetPrivateProfileIntW(L"AutoProfile",L"DelayMs",5000,ini);
 if(delay<1000||delay>30000)delay=5000;
 int tol=GetPrivateProfileIntW(L"AutoProfile",L"MatchTolerance",12,ini);
 if(tol<1||tol>60) tol=12;
 DWORD timeout=GetPrivateProfileIntW(L"AutoProfile",L"TimeoutMs",120000,ini);
 if(timeout<10000||timeout>600000) timeout=120000;
 int key=GetPrivateProfileIntW(L"AutoProfile",L"LearnKey",VK_F9,ini);
 note("v7 started\r\n");
 if(!lstrcmpiW(mode,L"timer")) timer_mode(delay);
 else if(loadfp(fp)) watch_mode(tol,timeout);
 else learn_mode(key);
 note("stopped\r\n");
 FreeLibraryAndExitThread(hold,0);
 return 0;
}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID reserved){
 if(reason==DLL_PROCESS_ATTACH){
  HANDLE thread=CreateThread(NULL,0,watch,NULL,0,NULL);
  if(thread)CloseHandle(thread);
 }
 return TRUE;
}
