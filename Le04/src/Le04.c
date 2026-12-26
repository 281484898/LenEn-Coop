#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
typedef unsigned char *Obj;
#define EXPORT __declspec(dllexport)
#undef THIS
#define THIS __attribute__((thiscall))
#define A(v) ((Obj)GetModuleHandleW(NULL)+((v)-0x400000))
#define PTR(p,k) (*(Obj*)((p)+(k)))
#define INT(p,k) (*(int*)((p)+(k)))
#define FLT(p,k) (*(float*)((p)+(k)))
#define BODY(p) PTR(p,0)
#define POS(p) PTR(BODY(p),0)
#define STATE(p) INT(BODY(p),0x54)
#define LIFE(p) INT(BODY(p),0x48)
#define BOMB(p) INT(BODY(p),0x60)
#define SCORE(p) INT(BODY(p),0x58)
#define N(fn,o) ((void(THIS *)(Obj))A(fn))(o)
typedef Obj(THIS *Maker)(Obj,Obj,int,int,int);
static int n=2,me,frame,steps,scene,picks[4]={4095,0x654,0x987,0xcba};
static Obj pad,pl[4],world;
static int held[4][16],idle[4][16],input[4];
static void trace(const char *fmt,...){
#ifdef QA
 FILE *f=fopen("test.log","a");if(!f)return;
 va_list v;va_start(v,fmt);vfprintf(f,fmt,v);va_end(v);fclose(f);
#endif
}
static void buttons(int i,int b){
 input[i]=b;
 for(int j=0;j<8;j++){
    int k=INT(pad,0x114+4*j);
    if((unsigned)k>=16)continue;
    if(b&(1<<j)){held[i][k]++;idle[i][k]=0;}
    else {held[i][k]=0;idle[i][k]++;}
 }
}
static void setpad(int i){
 memcpy(pad+20,held[i],64);memcpy(pad+84,idle[i],64);memcpy(pad+148,pad+20,128);
}
static volatile LONG *net;
static int seed=191,delay=4,guestDraw,ready,play,hash;
static int out[4],leader,teamScore,mode,units=2,assistKey=96,autoDir=-1;
typedef int (*Pilot)(Obj,Obj,int,int,int);
static Pilot steer;
typedef void (*SetQueue)(int*,int);
static SetQueue sendQueue;
static int cast[4],cool,enableFlash=1;
#define FLASH 47
static int decodeInput(int j,int v){cast[j]=(v&FLASH)==FLASH;return cast[j]?v&~FLASH:v;}
#ifdef FLASHQA
static void (*fixture)(int);
#endif
static void plugin(){
 wchar_t path[MAX_PATH];
 DWORD length=GetEnvironmentVariableW(L"LEN_PILOT",path,MAX_PATH);
 if(length>=MAX_PATH)ExitProcess(27);
 if(length){
    HMODULE h=LoadLibraryW(path);
    if(h)steer=(Pilot)GetProcAddress(h,"Plan");
    if(!steer)ExitProcess(27);
    enableFlash=GetPrivateProfileIntW(L"Control",L"AutoFlash",1,L".\\Pilot.ini")!=0;
#ifdef FLASHQA
    fixture=(void(*)(int))GetProcAddress(h,"Fixture");
#endif
    sendQueue=(SetQueue)GetProcAddress(h,"Queue");
    assistKey=GetPrivateProfileIntW(L"Control",L"HoldKey",96,L".\\Pilot.ini");
 }
}
static int active(){
 DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
 return pid==GetCurrentProcessId();
}
// Hold the original profile until all peers agree on the starting data.
static Obj deferred;
EXPORT int THIS LeLoad(Obj data){
 if(GetEnvironmentVariableA("LEN_MENU",NULL,0)){deferred=data;return 0;}
 return ((int(THIS*)(Obj))A(0x404300))(data);
}
static int validShip(int i,int v){
 if(i==0&&v==4095)return 1;
 int a=v&15,b=(v>>4)&15,c=v>>8;
 return a>=1&&a<=13&&b>=1&&b<=13&&c>=1&&c<=13&&a!=b&&a!=c&&b!=c;
}
static void init(){
 plugin();
 wchar_t options[80];
 if(GetEnvironmentVariableW(L"LEN_LOCAL",options,80)){
   int team=0;
   if(swscanf(options,L"%d,%d,%d",&n,&team,&units)!=3||n<1||n>2||units<2||units>8)ExitProcess(23);
   mode=n==2;
#ifndef QA
   if(mode)seed=(int)GetTickCount();
#endif
   if(mode)for(int i=0;i<n;i++){picks[i]=(team>>(12*i))&4095;if(!validShip(i,picks[i]))ExitProcess(24);}
 }
 wchar_t name[128];
 if(GetEnvironmentVariableW(L"LEN_ROOM",name,128)){
   HANDLE map=OpenFileMappingW(FILE_MAP_READ|FILE_MAP_WRITE,FALSE,name);
   if(!map)ExitProcess(21);
   net=(volatile LONG*)MapViewOfFile(map,FILE_MAP_WRITE|FILE_MAP_READ,0,0,12288);CloseHandle(map);
   if(!net)ExitProcess(22);
   mode=1;units=net[23];if(units<2||units>8)units=2;
   me=net[0]-1;delay=net[1];seed=net[2];n=net[10];
   if(n<2||n>4||me<0||me>=n||delay<0||delay>8)ExitProcess(23);
   for(int i=0;i<n;i++){picks[i]=net[24+i];if(!validShip(i,picks[i]))ExitProcess(24);}
 }
 if(deferred){
   if(net&&((Obj)net)[9216]){
     Obj flags=(Obj)net+9216;
     if(net[2303]!=280)ExitProcess(24);
     for(int i=0;i<128;i++)if(flags[i]>1)ExitProcess(24);
     for(int i=128;i<280;i+=2)if(*(unsigned short*)(flags+i)>9999)ExitProcess(24);
     memcpy(A(0x1ad6d80),flags+2,278);
   }else if(!GetEnvironmentVariableA("LEN_FRESH",NULL,0)){
     if(((int(THIS*)(Obj))A(0x404300))(deferred)){
       N(0x6152d0,deferred);N(0x610f90,deferred);
     }
   }
   if(INT(A(0x2fb058c),0)&1)((void(*)(void))A(0x407bd0))();
   deferred=NULL;
 }
 trace("start %d/%d seed %d\n",me+1,n,seed);
}

static wchar_t lobbyId[48],baseTitle[174];
static int hiddenCheck;
#ifdef QA
static LONG CALLBACK fault(EXCEPTION_POINTERS* e){
 if(e->ExceptionRecord->ExceptionCode==0xc0000005)
   trace("access violation at %x\n",e->ContextRecord->Eip-(unsigned)A(0x400000)+0x400000);
 return EXCEPTION_CONTINUE_SEARCH;
}
#endif
EXPORT int LeTitle(const wchar_t *name){
#if defined(QA) || defined(SIZEQA)
 hiddenCheck=1;AddVectoredExceptionHandler(1,fault);SetErrorMode(3);
#else
 hiddenCheck=GetEnvironmentVariableA("LEN_CHECK",NULL,0)!=0;
#endif
 wchar_t title[240];ready=1;
 SetProcessDPIAware();

 DWORD length=GetEnvironmentVariableW(L"LEN_MENU",lobbyId,48);
 if(length==32){
    swprintf(baseTitle,174,L"%.160ls",name);
    #ifdef QA
    swprintf(title,240,L"%.160ls   /   LenCoop QA %lu",name,(unsigned long)GetCurrentProcessId());
#else
    swprintf(title,240,L"%.160ls   /   LenCoop",name);
#endif
    return ((int(*)(const wchar_t*))A(0x6cfee0))(title);
 }
 lobbyId[0]=0;init();

 if(n==1)swprintf(title,240,L"%.160ls   /   LenPilot04",name);
 else swprintf(title,240,L"%.160ls   /   LenCoop %dP - %d",name,me+1,n);

 return ((int(*)(const wchar_t*))A(0x6cfee0))(title);
}
static int readPad(Obj pad){
 int b=0;
 for(int i=0;i<8;i++){
   int k=INT(pad,0x114+4*i);
   if((unsigned)k<16&&INT(pad,20+k*4)>0)b|=1<<i;
 }
 return b;
}
static int local2(){
 int b=0;const int k[]={'S','A','D','W','J','L',0,'K'};
 for(int i=0;i<8;i++)if(k[i]&&(GetAsyncKeyState(k[i])&0x8000))b|=1<<i;
 return b;
}
static int skipTick(void){
 Obj s=A(0x2fb0234);int d=INT(s,8),phase=INT(s,16);
 return s[4]&&d>0&&!((phase==0&&INT(s,12)%d==0)||(phase==1&&INT(s,12)%d==d-1));
}
static void exchange(int value,int skipped){
 int k=256+3*(me*128+(frame&127));
 net[k+1]=value;net[k+2]=hash;
 InterlockedExchange(net+k,frame);InterlockedExchange(net+3,frame);
 int f=frame-delay;unsigned word=0;
 if(f>0){
   int pos=256+3*(512+(f&127));DWORD t=GetTickCount();
   while(net[pos]!=f){
     if(net[4]||GetTickCount()-t>45000){trace("stop %d error %d\n",frame,(int)net[4]);ExitProcess(25);}
     MSG msg;while(PeekMessageW(&msg,NULL,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)ExitProcess(0);TranslateMessage(&msg);DispatchMessageW(&msg);}Sleep(1);
   }
   MemoryBarrier();
   if(net[pos+2]!=net[256+3*(me*128+(f&127))+2]){InterlockedExchange(net+4,f);ExitProcess(26);}
   word=(unsigned)net[pos+1];
 }
 if(skipped)return;
 for(int j=0;j<n;j++)buttons(j,decodeInput(j,(word>>(8*j))&(j?191:255)));
}
#include "../../controls/Bindings.h"
#include "Menu.h"
static int slot;
#define HP(p) INT(BODY(p),0xb4)
#define SH(p) INT(BODY(p),0xc0)
#define POW(p) INT(BODY(p),0xa4)
static int usePilot;
// Le04 advances one logical tick per input poll. A vertical blank on a
// high-refresh monitor is shorter than the game's 1/60 s reference tick.
// Use absolute deadlines to include rendering and network wait time.
#if !defined(QA) || defined(FRAME_TEST)
static void paceFrame(void){
 static LONGLONG frequency,deadline,carry;
 static HANDLE timer;
 LARGE_INTEGER now;
 if(!frequency){
   LARGE_INTEGER f;
   QueryPerformanceFrequency(&f);frequency=f.QuadPart;
   timer=CreateWaitableTimerExW(NULL,NULL,2 /* high resolution */,SYNCHRONIZE|TIMER_MODIFY_STATE);
   if(!timer)timer=CreateWaitableTimerW(NULL,FALSE,NULL);
   QueryPerformanceCounter(&now);deadline=now.QuadPart;return;
 }
 carry+=frequency;deadline+=carry/60;carry%=60;
 QueryPerformanceCounter(&now);
 // Loading, task switching and late packets must not trigger a catch-up burst.
 if(now.QuadPart-deadline>=frequency/60){
   deadline=now.QuadPart;carry=0;return;
 }
 while(now.QuadPart<deadline){
   LONGLONG remaining=deadline-now.QuadPart;
   if(remaining>frequency/4000){
     LARGE_INTEGER due;due.QuadPart=-(remaining*10000000/frequency-1500);
     if(timer&&SetWaitableTimer(timer,&due,0,NULL,NULL,FALSE))
        WaitForSingleObject(timer,20);
     else Sleep(1);
   }else YieldProcessor();
   QueryPerformanceCounter(&now);
 }
 if(now.QuadPart-deadline>=frequency/60){deadline=now.QuadPart;carry=0;}
}
#endif
EXPORT void THIS LeInput(Obj o){
 INT(A(0xc204a8),0)=1;pad=o; HWND h=(HWND)PTR(A(0xc1c9dc),0);
 if(hiddenCheck&&h&&IsWindowVisible(h))ShowWindow(h,SW_HIDE);
 if(lobbyId[0])menu(o);
#ifdef FRAME_TEST
 if(!getenv("LEN_UNCAPPED"))paceFrame();
#elif !defined(QA)
 paceFrame();
#endif
#ifndef QA
 windowInput(h,NULL);
#endif
 static int raw[64];if((n>1||steer)&&frame)memcpy(o+20,raw,256);
 if(n>1||hiddenCheck)*A(0x2fafec8)=0;
 N(0x407220,o);frame++;
 memcpy(raw,o+20,256);
#ifdef FRAME_TEST
 static LARGE_INTEGER start,clockRate,battle;LARGE_INTEGER now;
 QueryPerformanceCounter(&now);
 if(frame==60){start=now;QueryPerformanceFrequency(&clockRate);}
 if(frame==360)trace("pace menu: 300 updates, %.3f s, %.2f fps\n",(now.QuadPart-start.QuadPart)/(double)clockRate.QuadPart,300.0*clockRate.QuadPart/(now.QuadPart-start.QuadPart));
 if(steps==90)battle=now;
 if(steps==(net?990:390)&&battle.QuadPart){
    double count=steps-90;
    trace("pace battle: %.0f steps, %.3f s, %.2f fps\n",count,(now.QuadPart-battle.QuadPart)/(double)clockRate.QuadPart,count*clockRate.QuadPart/(now.QuadPart-battle.QuadPart));
    ExitProcess(0);
 }
#endif
 int b=physical(o),skip=skipTick();usePilot=steer&&active()&&(GetAsyncKeyState(assistKey)&0x8000);
#ifdef QA
 if(frame<=3||frame%30==0)trace("frame %d steps %d q %d %d %d %d\n",frame,steps,INT(o,0x114),INT(o,0x124),INT(o,0x128),INT(o,0x130));
 b=!steps?(frame%16==0?16:frame>260&&frame%53==0?1:0):16|((steps/80+me)%2?2:4);
 if(steps&&getenv("LEN_QA_SIDE"))b=16|((me==0)==(getenv("LEN_QA_SIDE")[0]=='L')?2:4);
 if(getenv("LEN_QA_SAME")&&steps)b=16|((steps/80)%2?2:4);
 if(world&&steps&&INT(world,0x7af8)!=2)b=frame%7==0?16:0;
 if(getenv("LEN_QA_LONG")?(frame>=18700||steps>=16500):(frame>=4600||steps>=3600))ExitProcess(steps?0:32);
 usePilot=steer!=NULL;
#endif

 if(usePilot&&autoDir>=0)b=(b&~15)|(autoDir&15);
 if(!skip&&cool)cool--;
 if((b&FLASH)==FLASH)b&=~15;
 if(!skip&&enableFlash&&usePilot&&autoDir>=0&&(autoDir&256)&&!(b&96)&&!(input[me]&32)&&!cool){b=(b&144)|FLASH;cool=delay+4;}
 if(net)exchange(b,skip);
 else if(!skip){
 buttons(0,decodeInput(0,b));
 if(n>1)buttons(1,active()?secondInput():0);
#ifdef QA
 if(n>1)buttons(1,getenv("LEN_QA_SAME")?b:steps?16|((steps/80)%2?4:2):0);
#endif
 }
 if(n>1||usePilot||hiddenCheck){
 setpad(0);
 int keymap[]={208,203,205,200,44,45,1,42};
 for(int i=0;i<8;i++){int k=INT(pad,0x114+4*i);if((unsigned)k<16)INT(A(0x2fb4e84),keymap[i]*4)=held[0][k];}
 }
#ifdef QA
 if(frame%240==0)trace("team=%d %d %d %d key%d f%d\n",INT(A(0x2fb2f0c),0),INT(A(0x2fb2f10),0),INT(A(0x2fb2f14),0),INT(A(0x2fb2f18),0),INT(pad,36),*A(0x2fafec8));
#endif
}
#include "Grazes.h"
static void refreshAim(Obj w);
#include "Events.h"
EXPORT Obj THIS LeConstruct(Obj w){
 if(n>1){
    roundNo++;cellNo=0;haveRandom=0;INT(A(0x2fb2f24),0)=seed;
    if(picks[0]!=4095)for(int j=0;j<3;j++)INT(A(0x2fb2f10),j*4)=((picks[0]>>(j*4))&15)-1;
 }
#ifdef QA
 if(getenv("LEN_QA_LONG")&&!net)units=4;
 if(getenv("LEN_QA_SHORTBOSS"))units=2;
 trace("init units %d difficulty %d upgrade %d\n",units,INT(A(0x2fb2f0c),0),*A(0x1ad6dfe));
 if(getenv("LEN_QA_HARD"))INT(A(0x2fb2f0c),0)=3;
#endif
 return ((Obj(THIS*)(Obj))A(0x612040))(w);
}
EXPORT int LeSeed(int old){
 if(n>1)old=INT(A(0x2fb2f24),0)=seed;
 trace("seed %d\n",old);
 return ((int(*)(int))A(0x6a2850))(old);
}
typedef Obj(THIS *CreateFn)(Obj,Obj,int,int,int,int,int);
static unsigned revivals;
EXPORT Obj THIS LeCreate(Obj o,Obj rect,int a,int b,int c,int d,int e){
 revivals=0;resetGrazes();steps=0;autoDir=-1;hash=teamScore=cool=leader=0;memset(cast,0,sizeof(cast));
 trace("make %d %d %d %d %d\n",a,b,c,d,e);
 for(int i=0;i<n;i++){
 Obj q=i?((Obj(*)(int))A(0x864674))(0x520):o;
 int main=a,sub=b,help=c;

if(i){
   main=(picks[i]&15)-1;sub=((picks[i]>>4)&15)-1;help=(picks[i]>>8)-1;
 }
 trace("ship %d = %d %d %d\n",i,main,sub,help);
 pl[i]=((CreateFn)A(0x61d710))(q,rect,main,sub,help,d,(main==a?e:main));out[i]=0;
 trace("made %d life%d hp%d sh%d pow%d %.1f %.1f\n",i,LIFE(q),HP(q),SH(q),POW(q),FLT(q,28),FLT(q,32));
 }
 teamScore=SCORE(pl[0]);return pl[0];
}
EXPORT void THIS LeEnd(Obj p){
 for(int i=n-1;i>=0;i--){N(0x611760,pl[i]);if(i)((void(*)(Obj))A(0x863ab4))(pl[i]);pl[i]=NULL;}
 steps=hash=0;world=NULL;autoDir=-1;
}
EXPORT void THIS LeWorld(Obj w){world=w;
 int credits=INT(BODY(pl[0]),0xa0),before=INT(w,0x7af8);
 nextBattle(w);
 N(0x6542d0,w);
 saveBattle();
#ifdef QA
 if(INT(w,0x7af8)!=before)trace("scene %d->%d s%d credits%d->%d\n",before,INT(w,0x7af8),steps,credits,INT(BODY(pl[0]),0xa0));
#endif
 if(n<2)return;
 if(before==7&&INT(BODY(pl[0]),0xa0)==credits-1){
  for(int i=0;i<n;i++){out[i]=0;pl[i][0x49a]=0;STATE(pl[i])=8;INT(BODY(pl[i]),0xa0)=credits-1;SCORE(pl[i])=0;cast[i]=0;}
  revivals=0;leader=teamScore=0;trace("continued %d\n",credits-1);
 }
}
static void localPanel(Obj w){
 Obj panel=PTR(w,20),q=pl[me],b=BODY(q);
 INT(panel,0x18)=LIFE(q);INT(panel,0x1c)=INT(b,0xbc);INT(panel,32)=HP(q);INT(panel,36)=INT(b,0xb8);INT(panel,40)=SH(q);INT(panel,44)=INT(b,0xc4);
 INT(panel,48)=((int(THIS*)(Obj))A(0x639a40))(q);
 ((void(THIS*)(Obj,Obj))A(0x63bed0))(panel,b+96);
 INT(panel,0x5c)=INT(b,0x90);INT(panel,0x94)=POW(q);INT(panel,0x98)=INT(b,0xa8);INT(panel,0x9c)=INT(b,0xac);INT(panel,0xa0)=INT(b,0x5c);
 }
// Discard projectiles in this ship's own pool. A frozen shot must not
// resume damaging enemies when the player comes back.
static void retire(int i){
 Obj q=pl[i],pool=PTR(q,8);
 out[i]=1;cast[i]=0;q[0x49a]=0;BODY(q)[0xb0]=0;
 if(pool)for(Obj r=PTR(pool,0x1b0);r<PTR(pool,0x1b4);r+=4){
    Obj shot=BODY(r);
    if(shot&&BODY(shot))INT(BODY(shot),8)=0;
 }
}
static Obj targetPoint(Obj p){
 return p[0x4e8]&&PTR(p,0x4f0)?PTR(p,0x4f0):POS(p);
}
// During a cell transition the native enemy update can be skipped.
// Hand over its cached target immediately, even on those frames.
static void refreshAim(Obj w){
 if(n<2||out[leader])return;
 Obj point=targetPoint(pl[leader]);
 if(INT(w,0x4c)==1)PTR(PTR(w,8),0x1c)=point;
 else if(INT(w,0x4c)==0)PTR(PTR(w,4),0x2cc)=point;
}
static void chooseLeader(void){
 leader=0;
 for(int i=0;i<n;i++)if(!out[i]){leader=i;break;}
}
// A pickup may occur halfway through the rotating collision pass.
// Commit all revivals at its end, with the correct ship and input bound.
static void finishRevivals(Obj w){
 if(!revivals)return;
 for(int i=0;i<n;i++)if(revivals&(1u<<i)){
    Obj q=pl[i];slot=i;PTR(w,0)=q;setpad(i);
    N(0x61fff0,q);
    HP(q)=INT(BODY(q),0xb8);SH(q)=INT(BODY(q),0xc4);
    out[i]=0;q[0x49a]=0;cast[i]=0;
    trace("revive %d step%d\n",i,steps);
 }
 revivals=0;chooseLeader();refreshAim(w);slot=0;PTR(w,0)=pl[0];setpad(0);
}
EXPORT void THIS LeMove(Obj p){
 steps++;
 int first=n;
 for(int i=0;i<n;i++){
 Obj q=pl[i];if(out[i])continue;if(i){
 INT(q,0x484)=INT(p,0x484);memcpy(q+0x4b8,p+0x4b8,16);q[0x4a1]=p[0x4a1];q[0x4a2]=p[0x4a2];
 PTR(world,0)=q;N(0x64a130,world);
 INT(q,0x488)=INT(p,0x488);q[0x49b]=p[0x49b];q[0x4a8]=p[0x4a8];BODY(q)[0x34d]=BODY(p)[0x34d];BODY(q)[0x34e]=BODY(p)[0x34e];}
 if(n>1){setpad(i);PTR(world,0)=q;}
 slot=i;N(0x62a2d0,q);
#ifdef QA
 if(getenv("LEN_QA_KO")&&steps==300+240*i){q[0x49a]=1;LIFE(q)=0;HP(q)=0;SH(q)=0;STATE(q)=8;}
#endif
 if(i&&BODY(q)[0xb0])PTR(world,8)[0x108]=1;
 if(n>1&&q[0x49a]){retire(i);trace("out %d step%d\n",i,steps);}else if(i<first)first=i;
 }
 if(n>1){PTR(world,0)=p;setpad(0);int old=leader;leader=first<n?first:0;if(first==n)p[0x49a]=1;else if(leader||old!=leader)refreshAim(world);}
}
EXPORT void THIS LeHit(Obj w){
 if(n>1){
 Obj e=PTR(w,4),b=PTR(w,8);
 prepareGrazes(0,PTR(e,12),0);prepareGrazes(1,PTR(b,20),0);
 prepareGrazes(2,PTR(e,16),1);prepareGrazes(3,PTR(b,24),1);
 }
 unsigned h=steps;
 if(net){h=h*31+eventsOf(w);h=h*31+masksOf(w);h=h*31+cellNo;h=h*31+eventNo;}int64_t sum=teamScore;
 h=h*31+INT(BODY(PTR(w,8)),88);h=h*31+INT(BODY(PTR(w,8)),68);h=h*31+INT(w,0x30);h=h*31+INT(w,0xa8);h=h*31+INT(w,0xac);h=h*31+INT(w,0xb8);

 // Native hits consume bullets. Rotate first contact when seats overlap.
 for(int j=0;j<n;j++){
 int i=(steps+j)%n;
 Obj p=pl[i];if(out[i])continue;slot=i;PTR(w,0)=p;if(n>1)setpad(i);
 if(n>1)grazeSeat(i,0);
 N(0x643a00,w);
 if(n>1)grazeSeat(i,1);
 h=h*31+INT(BODY(p),0x90);h=h*31+BOMB(p);

 h=h*31+INT(POS(p),0);h=h*31+INT(POS(p),4);h=h*31+LIFE(p);h=h*31+HP(p);h=h*31+SH(p);h=h*31+POW(p);h=h*31+STATE(p);
 #ifdef QA
 if(steps%120==0||steps<3){
 Obj pool=PTR(p,8);int fired=0;
 for(Obj r=PTR(pool,0x1b0);r<PTR(pool,0x1b4);r+=4)if(INT(BODY(BODY(r)),8)>0)fired++;
 trace("fire=%d speed=%.2f hit%.2f fb=%d b=%d coord=%d,%d,%d,%d flags=%d,%d ",fired,FLT(p,0xbc+INT(p,0xac)*4),FLT(p,0xf8+INT(p,0xac)*4),INT(BODY(p),0x90),BOMB(p),INT(w,0x30),INT(w,0x7a08),INT(w,0x7a0c),INT(w,0x7a10),p[0x498],p[0x49b]);
 trace("s%d %dP x%.1f y%.1f life%d hp%d sh%d pow%d st%d input%d scene%d cell%d type%d hash%x\n",steps,i+1,FLT(POS(p),0),FLT(POS(p),4),LIFE(p),HP(p),SH(p),POW(p),STATE(p),input[i],INT(w,0x7af8),INT(w,0x44),INT(w,0x4c),h);}
#endif
 }
 PTR(w,0)=pl[0];if(n>1){
 setpad(0);
 for(int j=0;j<n;j++)sum+=(int64_t)SCORE(pl[j])-teamScore;
 teamScore=sum<0?0:sum>999999999?999999999:(int)sum;
 for(int j=0;j<n;j++)SCORE(pl[j])=teamScore;
 }
 finishRevivals(w);
 if(net){
    h=h*31+leader;
    for(int j=0;j<n;j++){
      h=h*31+out[j];h=h*31+LIFE(pl[j]);h=h*31+STATE(pl[j]);
      h=h*31+HP(pl[j]);h=h*31+SH(pl[j]);
    }
 }
 hash=h;autoDir=-1;
 if(usePilot&&!out[me]&&INT(w,0x7af8)==2){
 int ahead=0,cmd[8]={0};
 if(net&&sendQueue){
 static int prev;int div=frame-prev;prev=frame;
 if(div<1||div>8||!(*A(0x2fb0238)))div=1;
 for(int j=0;j<delay;j++){
 if((j+1)%div)continue;
 int f=frame-delay+j+1,k=256+3*(me*128+(f&127));int v=f>0&&net[k]==f?net[k+1]:0;
 cmd[ahead++]=(v&FLASH)==FLASH?v&~FLASH:v;
 }
 sendQueue(cmd,ahead);
 }
 autoDir=steer(w,pl[me],ahead,(input[me]&128)!=0,steps);
 }
}
// The engine submits the host's three effect layers before LeDraw.
EXPORT void THIS LeFx(Obj q){if(!out[0])N(0x629080,q);}
EXPORT void THIS LeFire(Obj pool,int a,int b){
 if(!out[0])((void(THIS*)(Obj,int,int))A(0x62b310))(pool,a,b);
}
EXPORT void THIS LeAux(Obj q){if(!out[0])N(0x5a33a0,q);}
EXPORT int LeAlpha(int mode,int alpha){return ((int(*)(int,int))A(0x67ef60))(guestDraw&&!mode?1:mode,guestDraw?(mode?alpha*45/100:115):alpha);}
EXPORT void THIS LeDraw(Obj p){
 for(int i=0;i<n;i++){
  if(out[i])continue;Obj q=pl[i];guestDraw=i!=me;
  if(i){N(0x629080,q);((void(THIS *)(Obj,int,int))A(0x62b310))(PTR(q,8),0,0);N(0x5a33a0,PTR(q,4));}
  if(guestDraw)LeAlpha(1,255);N(0x6252c0,q);if(guestDraw){guestDraw=0;LeAlpha(0,0);}
 }
}

EXPORT void THIS LeStage(Obj p){for(int i=0;i<n;i++)N(0x61fff0,pl[i]);}
EXPORT void THIS LePickup(Obj p,int type){
 for(int i=0;i<n;i++){
 Obj q=pl[i];int old=SCORE(q),life=LIFE(q);((void(THIS*)(Obj,int))A(0x621d50))(q,type);
 if(q!=p)SCORE(q)=old;
 if(out[i]&&LIFE(q)>life&&!(revivals&(1u<<i))){LIFE(q)--;revivals|=1u<<i;}

 }
}



EXPORT void THIS LeAction(Obj p){
#ifdef QA
 if(getenv("LEN_QA_ACTION")&&steps==325&&slot==1){INT(BODY(p),0x90)=4000;cast[slot]=1;}
#endif
 int trycast=cast[slot];cast[slot]=0;
 if(!trycast||STATE(p)!=0||INT(BODY(p),0x90)!=4000||p[0x49b]||p[0x4a8]||BODY(p)[0x8c]){N(0x623070,p);return;}
 int k=INT(pad,0x128);if((unsigned)k>=16){N(0x623070,p);return;}
 int slow=p[0x498],old=INT(pad,20+4*k);p[0x498]=0;INT(pad,20+4*k)=1;
 N(0x623070,p);
 INT(pad,20+4*k)=old;p[0x498]=slow;
 trace("auto-flash %d %d gauge%d bomb%d\n",steps,slot,INT(BODY(p),0x90),BOMB(p));
}
EXPORT void THIS LeRoute(Obj w){
 PTR(w,0)=pl[leader];N(0x63ed40,w);PTR(w,0)=pl[0];
#ifdef QA
 if(steps%300==0||INT(w,0x7a08)<3)trace("route s%d leader%d x%.1f progress %d %d %d %d %d %d\n",steps,leader,FLT(POS(pl[leader]),0),INT(w,0x30),INT(w,0xa8),INT(w,0xac),INT(w,0xb8),INT(w,0x7a08),INT(w,0x7a10));
#endif
}
EXPORT void THIS LeBomb(Obj p){for(int j=0;j<n;j++)if(!out[j])N(0x625fb0,pl[j]);}
EXPORT void THIS LeEnemies(Obj m){
 if(leader)PTR(m,0x2cc)=targetPoint(pl[leader]);
 N(0x5d3f90,m);
}
EXPORT Obj THIS LeLock(Obj p){
 if(leader){
   p=pl[leader];
   PTR(PTR(world,8),0x1c)=targetPoint(p);
 }
 return ((Obj(THIS*)(Obj))A(0x6390e0))(p);
}
EXPORT void THIS LeBoss(Obj m){
 Obj b=BODY(m);int old=INT(b,84),hp=INT(b,88),phase=INT(b,68);
 N(0x44bd70,m);b=BODY(m);
#ifdef QA
 if(INT(b,8)>0&&(old!=INT(b,84)||INT(b,68)!=phase||steps%300==0||INT(b,88)>hp))
 trace("leader hp s%d ph%d->%d st%d->%d hp%d/%d from%d\n",steps,phase,INT(b,68),old,INT(b,84),INT(b,88),INT(b,92),hp);
#endif
 if(n>1&&units>2&&INT(b,8)>0&&INT(b,84)==1&&INT(b,88)>0&&INT(b,88)<100000000&&INT(b,88)==INT(b,92)&&(old!=1||INT(b,68)!=phase||hp<=0)){
 INT(b,88)=INT(b,92)=(int)(((int64_t)INT(b,88)*units+1)/2);trace("boss %d health%d\n",INT(b,68),INT(b,88));
 }
}
static Obj attracting;
static float absorbLine;
static int upper;
EXPORT float LeAim(float dy,float dx){
 if(attracting){
  Obj ref=PTR(attracting,24);
  float x=FLT(ref,0)-dx,y=FLT(ref,4)-dy,nearest=1.e20f;
  for(int j=0;j<n;j++){
    if(out[j])continue;
    Obj q=POS(pl[j]);
    if(upper&&FLT(q,4)>=absorbLine)continue;
    float a=FLT(q,0)-x,b=FLT(q,4)-y,d=a*a+b*b;
    if(d<nearest){dx=a;dy=b;nearest=d;}
  }
 }
 return ((float(*)(float,float))A(0x40d9f0))(dy,dx);
}
EXPORT void THIS LeItems(Obj m){
 if(n<2){N(0x5a0530,m);return;}
 float line=100*FLT(A(*A(0x2fb03d9)?0x2fb0500:0x2fb0504),0);
 Obj old=PTR(m,24);int highest=leader;
 for(int j=0;j<n;j++)if(!out[j]&&FLT(POS(pl[j]),4)<FLT(POS(pl[highest]),4))highest=j;
 int top=FLT(POS(pl[highest]),4)<line;
 PTR(m,24)=POS(pl[top?highest:leader]);
 for(int k=0;k<=INT(m,32)&&k<(PTR(m,8)-PTR(m,4))/4;k++){
 Obj a=PTR(PTR(m,4),4*k);if(!a||!a[60])continue;
 if(top)INT(a,56)=2;
 }
 attracting=m;absorbLine=line;upper=top;
 N(0x5a0530,m);attracting=NULL;
 PTR(m,24)=old;
}

EXPORT void THIS LeScene(Obj w){
 // Local gauges belong to rendering only. Never feed one seat's HUD
 // back into the shared world update, including the game-over transition.
 Obj panel=PTR(w,20);
 int local=n>1&&me&&pl[me]&&panel&&INT(w,0x7af8)==2;
 unsigned char gauges[0x48],power[0x10];
 if(local){
   memcpy(gauges,panel+0x18,sizeof(gauges));memcpy(power,panel+0x94,sizeof(power));
   localPanel(w);
 }
 N(0x64f630,w);
 if(local){
   memcpy(panel+0x18,gauges,sizeof(gauges));memcpy(panel+0x94,power,sizeof(power));
 }
 if(n<2||!pl[0]||INT(w,0x7af8)!=2)return;
 static int font=-1;
 if(font<0)font=((int(*)(const wchar_t*,int,int,int,int,int,int,int))A(0x691f00))(L"Consolas",13,5,3,-1,1,0,-1);
 int (*print)(int,int,int,int,const wchar_t*,...)= (void*)A(0x6924c0);
 const int color[4]={0xffdb74,0x75faff,0xff97b9,0xaeff88};
 Obj rect=PTR(pl[0],24);int x=(int)FLT(rect,0),y=(int)FLT(rect,4);
 ((int(*)(int,int,int,int))A(0x67ec50))(0,0,640,480);
 for(int i=0;i<n;i++){
  Obj p=pl[i];int u=x+i*400/n;
  if(out[i]){print(u,2,0x999999,font,L"%dP OUT",i+1);continue;}
  print(u,2,color[i],font,L"%dP L%d B%d",i+1,LIFE(p),BOMB(p));
  int a=x+(int)FLT(POS(p),0),b=y+(int)FLT(POS(p),4);
  print(a-5,b+13,color[i],font,L"%d",i+1);
 }
 if(!out[me]&&(input[me]&128)){
  Obj pos=POS(pl[me]);print(x+(int)FLT(pos,0)-4,y+(int)FLT(pos,4)-7,0xffffff,font,L"\x25cf");
 }
}
