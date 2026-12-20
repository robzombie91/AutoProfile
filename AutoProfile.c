#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static wchar_t path[1024];
static void note(char *s){
 HANDLE f=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_ALWAYS,0,NULL);
 if(f!=INVALID_HANDLE_VALUE){DWORD n; WriteFile(f,s,lstrlenA(s),&n,NULL);CloseHandle(f);}
}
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
static int action(DWORD age,DWORD elapsed,DWORD delay,int focused,int cancel){
 if(cancel||age>=45000||!focused)return -1;
 return elapsed>=delay;
}
static DWORD WINAPI watch(void *unused){
 HMODULE hold;
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,(LPCWSTR)&watch,&hold))return 0;
 DWORD len=GetModuleFileNameW(hold,path,1000);
 if(len<5||len>=1000)FreeLibraryAndExitThread(hold,0);
 lstrcpyW(path+len-4,L".ini");
 DWORD delay=GetPrivateProfileIntW(L"AutoProfile",L"DelayMs",5000,path);
 if(delay<1000||delay>30000)delay=5000;
 lstrcpyW(path+len-4,L".log");
 note("v4 started, waiting for game focus\r\n");
 DWORD start=GetTickCount(),first=0;
 HWND target=NULL;
 while(GetTickCount()-start<45000){
  Sleep(50);
  HWND w=GetForegroundWindow();
  DWORD pid=0;
  RECT r;
  if(w)GetWindowThreadProcessId(w,&pid);
  int focused=pid==GetCurrentProcessId() && GetClientRect(w,&r) && r.right>=800 && r.bottom>=480;
  if(!target && !focused)continue;
  if(!target){target=w;first=GetTickCount();note("game focused, timer started\r\n");}
  DWORD now=GetTickCount();
  int cancel=manual();
  int a=action(now-start,now-first,delay,focused && w==target,cancel);
  if(a<0){note(cancel?"manual input, cancelled\r\n":"focus lost or timeout, cancelled\r\n");break;}
  if(!a)continue;
  if(GetForegroundWindow()!=target || manual()){note("cancelled before input\r\n");break;}
  INPUT key={0};key.type=INPUT_KEYBOARD;
  key.ki.wScan=42;key.ki.dwFlags=KEYEVENTF_SCANCODE;
  if(!SendInput(1,&key,sizeof(key))){note("Shift rejected by Windows\r\n");break;}
  Sleep(280);
  key.ki.dwFlags|=KEYEVENTF_KEYUP;
  if(!SendInput(1,&key,sizeof(key)))keybd_event(VK_LSHIFT,42,KEYEVENTF_KEYUP,0);
  note("sent Shift once\r\n");
  break;
 }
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


