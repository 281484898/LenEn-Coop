// The launcher draws into a double buffer. The game owns the window,
// keyboard, controller, mouse and the handoff to the original input loop.

static BOOL CALLBACK locate(HWND hwnd,LPARAM param){
 DWORD pid;RECT r;
 GetWindowThreadProcessId(hwnd,&pid);
 if(pid==GetCurrentProcessId()&&GetClientRect(hwnd,&r)&&r.right>=320&&r.bottom>=240
     &&!(GetWindowLongW(hwnd,GWL_STYLE)&WS_CHILD)){
    *(HWND*)param=hwnd;return FALSE;
 }
 return TRUE;
}
static int key(int vk){return !!(GetAsyncKeyState(vk)&0x8000);}
#include "Window.h"
static int menuInput(Obj o,int editing){
 int v=(editing?readPad(o):physical(o))&63;
 if(!active())return 0;
 if(key(VK_RETURN)||((editing||!controls[0].custom)&&key('Z')))v|=16;
 if(key(VK_ESCAPE)||((editing||!controls[0].custom)&&key('X')))v|=32;
 if(editing&&key(VK_DELETE))v|=1<<20;
 const unsigned char nav[]={VK_DOWN,VK_LEFT,VK_RIGHT,VK_UP};
 for(int i=0;i<4;i++)if(key(nav[i])&&(editing||!controls[0].custom||!memchr(controls[0].keys,nav[i],8)))v|=1<<i;
 if(key(VK_LBUTTON))v|=64;
 if(key(VK_BACK))v|=128;
 if(key(VK_CONTROL)&&key('V'))v|=256;
 if(key(VK_CONTROL)&&key('C'))v|=512;
 for(int j=0;j<=9;j++)if(key('0'+j)||key(VK_NUMPAD0+j))v|=1<<(10+j);
 return v;
}
#define BUFSIZE (640*480*4)
static void menu(Obj o){
 wchar_t path[128],options[80];
 swprintf(path,128,L"Local\\LenMenu_%ls",lobbyId);
 HANDLE file=OpenFileMappingW(FILE_MAP_READ|FILE_MAP_WRITE,FALSE,path);
 if(!file)ExitProcess(28);
 volatile LONG* view=MapViewOfFile(file,FILE_MAP_READ|FILE_MAP_WRITE,0,0,128+2*BUFSIZE);
 if(!view)ExitProcess(28);
 CloseHandle(file);
 HWND hwnd=NULL;EnumWindows(locate,(LPARAM)&hwnd);
 if(!hwnd)ExitProcess(29);
 BITMAPINFO bi={0};
 bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=640;bi.bmiHeader.biHeight=-480;
 bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
 LONG last=0,previous=0;DWORD painted=0;
 view[13]=1;
 while(!view[1]){
    if(!IsWindow(hwnd)||((int(*)(void))A(0x6ca970))()!=0)ExitProcess(0);
    if((DWORD)(GetTickCount()-view[2])>20000)ExitProcess(28);
    loadBindings(view);
    if(!view[29])windowInput(hwnd,view);
    N(0x407220,o);
    RECT r;GetClientRect(hwnd,&r);
    int v=captureBinding(view)?0:menuInput(o,view[12]!=0);
    POINT p;GetCursorPos(&p);ScreenToClient(hwnd,&p);
    view[6]=r.right?MulDiv(p.x,640,r.right):-1;
    view[7]=r.bottom?MulDiv(p.y,480,r.bottom):-1;
    view[8]=v;InterlockedOr(view+9,v&~previous);previous=v;
    int seq=view[0];
    if(!IsIconic(hwnd)&&seq>0&&r.right>0&&r.bottom>0&&(last!=seq||GetTickCount()-painted>110)){
       MemoryBarrier();
       void *data=(unsigned char*)view+128+(seq&1)*BUFSIZE;
       HDC dc=GetDC(hwnd);
       if(dc){
          SetStretchBltMode(dc,COLORONCOLOR);
          int ok=StretchDIBits(dc,0,0,r.right,r.bottom,0,0,640,480,data,&bi,DIB_RGB_COLORS,SRCCOPY);
          if(view[14])view[15]=GetPixel(dc,r.right/2,r.bottom/2);
          ReleaseDC(hwnd,dc);
          if(ok>0){view[10]=seq;last=seq;painted=GetTickCount();}
       }
    }
    Sleep(8);
 }
 MemoryBarrier();loadBindings(view);int cmd=view[1];
 if(cmd==1){
    swprintf(options,80,L"2,%d,%d",(int)view[4],(int)view[5]);
    SetEnvironmentVariableW(L"LEN_LOCAL",options);
 }else if(cmd==2){
    swprintf(path,128,L"Local\\LenCoop_%ls",lobbyId);
    SetEnvironmentVariableW(L"LEN_ROOM",path);
 }else ExitProcess(0);
 init();
 swprintf(path,128,L"%.94ls   /   LenCoop %dP - %d",baseTitle,me+1,n);
 SetWindowTextW(hwnd,path);
 view[11]=me+1;
 UnmapViewOfFile((void*)view);
 memset(o+20,0,256);
 lobbyId[0]=0;
}
