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
#define CHR(p) INT(p,0x98)
#define FRONT(p) (INT(BODY(p),0x44)&1)
#define FORM(p) (CHR(p)*2+FRONT(p))
#define STATE(p) INT(BODY(p),0x54)
#define LIFE(p) INT(BODY(p),0x48)
#define BOMB(p) INT(BODY(p),0x60)
#define CREDITS(p) INT(BODY(p),0x78)
#define GAUGE(p) INT(BODY(p),0x6c)
#define THRILL(p) INT(BODY(p),0x5c)
#define SCORE(p) INT(BODY(p),0x58)
#define N(fn,o) ((void(THIS *)(Obj))A(fn))(o)
typedef Obj(THIS *Maker)(Obj,Obj,int,int,int);
static int n=2,me,frame,steps,scene,picks[4]={0,1,0,1};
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
 for(int j=0;j<9;j++){
    int k=INT(pad,0x84+4*j);
    if((unsigned)k>=16)continue;
    if(b&(1<<j)){held[i][k]++;idle[i][k]=0;}
    else {held[i][k]=0;idle[i][k]++;}
 }
}
static void setpad(int i){
 memcpy(pad+4,held[i],64);memcpy(pad+68,idle[i],64);
}
static volatile LONG *net;
static int seed=191,delay=4,guestDraw,ready,play,hash;
#define POWER(p) INT(BODY(p),0x7c+4*FRONT(p))
#define BONUS(p) INT(p,0x388)
static int out[4],leader,teamScore,mode,units=2,assistKey=96,autoDir=-1;
static int previousStage,autosteps;
#define SOULS(p) INT(BODY(p),0x94)
static int initialized,sharedSouls;
typedef int (*Pilot)(Obj,Obj,int,int,int);
static Pilot steer;
typedef void (*SetQueue)(int*,int);
static SetQueue sendQueue;
#include "Flash.h"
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
static void regroup(int i){
 Obj p=pl[i],support=PTR(p,24);
 if(support){FLT(support,0x60)=FLT(POS(p),0);FLT(support,0x64)=FLT(POS(p),4);}
}
static void revive(int i){
 Obj p=pl[i];out[i]=0;p[0x382]=0;
 STATE(p)=2;INT(p,0x374)=150;INT(p,0x378)=0;
 INT(BODY(p),8)=1;INT(BODY(p),0xc)=0;
 FLT(POS(p),0)=FLT(p,0x20)*.5f;FLT(POS(p),4)=FLT(p,0x24)-48;
 BOMB(p)=INT(p,0xc0+4*CHR(p));
 regroup(i);
 trace("revive %d at %d\n",i+1,steps);
}
static void stock(int i,int add){
 if(add<=0)return;
 if(out[i]){revive(i);add--;}
 LIFE(pl[i])+=add;
}
EXPORT void THIS LePickup(Obj p,int kind,int reserve);
#include "Items.h"
#include "Grazes.h"
static void resetTeam(){

 clearFlash();resetDrops();resetGrazes();
 initialized=sharedSouls=0;memset(out,0,sizeof(out));leader=0;hash=teamScore=steps=0;previousStage=-1;autoDir=-1;play=0;
}
static void distribute(){
 int gain=0,bonus=0;
 for(int i=0;i<n;i++){
    Obj p=pl[i];gain+=SCORE(p)-teamScore;
    if(BONUS(p)>bonus)bonus=BONUS(p);
 }
 teamScore+=gain;
 for(int i=0;i<n;i++){
    Obj p=pl[i];SCORE(p)=teamScore;
    int add=bonus-BONUS(p);BONUS(p)=bonus;stock(i,add);
 }
}
static void clearShots(Obj p){
 Obj pool=PTR(p,8);
 for(Obj x=PTR(pool,4);x<PTR(pool,8);x+=4){Obj shot=PTR(x,0);if(shot&&BODY(shot))INT(BODY(shot),8)=0;}
}

static void init(){
 plugin();
 wchar_t options[80];
 if(GetEnvironmentVariableW(L"LEN_LOCAL",options,80)){
   int team=0;
   if(swscanf(options,L"%d,%d,%d",&n,&team,&units)!=3||n<1||n>2||units<2||units>8)ExitProcess(23);
   mode=n==2;
   for(int i=0;i<n;i++){picks[i]=((team>>(4*i))&15)-1;if(mode&&(unsigned)picks[i]>3)ExitProcess(24);}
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
   for(int i=0;i<n;i++){picks[i]=((net[11]>>(i*4))&15)-1;if(picks[i]<0||picks[i]>3)ExitProcess(24);}
 }
 trace("start %d/%d seed %d\n",me+1,n,seed);
}
#ifdef CARDS
static int stageId,shipId,diffId,phaseId,cardSeed,focusMode;
#endif
static wchar_t lobbyId[48],baseTitle[174];
static int hiddenCheck;
EXPORT int LeTitle(const wchar_t *name){
#if defined(QA) || defined(SIZEQA)
 hiddenCheck=1;
#else
 hiddenCheck=GetEnvironmentVariableA("LEN_CHECK",NULL,0)!=0;
#endif
 wchar_t title[240];ready=1;
 SetProcessDPIAware();
#ifdef CARDS
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 char args[128];
 if(!GetEnvironmentVariableA("LEN_CARD",args,sizeof(args))||sscanf(args,"%d,%d,%d,%d,%d,%d",&stageId,&shipId,&diffId,&phaseId,&cardSeed,&focusMode)!=6)ExitProcess(61);
#endif
 DWORD length=GetEnvironmentVariableW(L"LEN_MENU",lobbyId,48);
 if(length==32){
    swprintf(baseTitle,174,L"%.160ls",name);
    #ifdef QA
    swprintf(title,240,L"%.160ls   /   LenCoop QA %lu",name,(unsigned long)GetCurrentProcessId());
#else
    swprintf(title,240,L"%.160ls   /   LenCoop",name);
#endif
    return ((int(*)(const wchar_t*))A(0x55d460))(title);
 }
 lobbyId[0]=0;init();
#ifdef CARDS
 if(focusMode>=82&&focusMode<=85){n=focusMode==85?4:focusMode-80;units=focusMode==85?3:n*2;}
 swprintf(title,240,L"Le03 card QA %lu",(unsigned long)GetCurrentProcessId());
#else
 if(n==1)swprintf(title,240,L"%.160ls   /   LenPilot03",name);
 else swprintf(title,240,L"%.160ls   /   LenCoop %dP - %d",name,me+1,n);
#endif
 return ((int(*)(const wchar_t*))A(0x55d460))(title);
}
#ifdef BENCH
static int hits,sinceHit=-500,aliveFrames;
#endif
EXPORT int LeSeed(int old){
#ifdef CARDS
 INT(A(0xf0a548),0)=stageId;*A(0xf0a550)=stageId==7;*A(0xf0a551)=1;
#endif
#ifdef BENCH
 INT(A(0xf0a53c),0)=LEVEL;INT(A(0xf0a540),0)=SHIP;
 INT(A(0xf0a54c),0)=SEED;return ((int(*)(int))A(0x4fbfc0))(SEED);
#endif
 #if defined(QA) && !defined(EXTRAQA)
 INT(A(0xf0a53c),0)=3;
#endif
 if(!mode)return ((int(*)(int))A(0x4fbfc0))(old);
 *A(0xf0a579)=0;INT(A(0xf0a540),0)=picks[0];INT(A(0xf0a544),0)=0;INT(A(0xf0a54c),0)=seed;
 return ((int(*)(int))A(0x4fbfc0))(seed);
}
EXPORT int LeAlpha(int mode,int alpha){
 return ((int(*)(int,int))A(0x50df90))(mode,guestDraw?alpha*45/100:alpha);
}
static int readPad(Obj pad){
 int b=0;
 for(int i=0;i<8;i++){
   int k=INT(pad,0x84+4*i);
   if((unsigned)k<16&&INT(pad,4+k*4)>0)b|=1<<i;
 }
 return b;
}
static int local2(){
 int b=0;const int k[]={'S','A','D','W','J','L',0,'K'};
 for(int i=0;i<8;i++)if(k[i]&&(GetAsyncKeyState(k[i])&0x8000))b|=1<<i;
 return b;
}
static int skipTick(void){
 int div=INT(A(0xf04674),0);
 return div>1&&INT(A(0xf04678),0)%div!=0;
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
// A pending DxLib load can skip the first world update on just one peer.
// Drain it with the same message pump as the original loading screen.
EXPORT int LeLoaded(void){
 int pending=((int(*)(void))A(0x558780))();
 if(!net||pending<=0)return pending;
 trace("asset wait frame %d pending %d\n",frame,pending);
 DWORD begin=GetTickCount();
 do {
   if(net[4]||GetTickCount()-begin>44000)ExitProcess(25);
   if(((int(*)(void))A(0x557ef0))()!=0)ExitProcess(0);
   Sleep(1);
   pending=((int(*)(void))A(0x558780))();
 }while(pending>0);
 return pending;
}
#include "../../controls/Bindings.h"
#include "Menu.h"
#ifdef REGRESS
static void report(int);
#include "../test/Regress.h"
#endif
#ifdef CONTINUEQA
#include "../test/ContinueCases.h"
#endif
#ifdef EXTRAQA
#include "../test/ExtraCases.h"
#endif
EXPORT void THIS LeInput(Obj o){
 INT(A(0xa955c0),0)=1;
 pad=o;
 if(hiddenCheck){
    HWND qaWindow=(HWND)PTR(A(0xa91af4),0);
    if(qaWindow&&IsWindowVisible(qaWindow))ShowWindow(qaWindow,SW_HIDE);
 }
 if(lobbyId[0])menu(o);
#ifndef QA
 windowInput((HWND)PTR(A(0xa91af4),0),NULL);
#endif
 // The native poll returns without touching the pad during slow motion.
 // Restore local counters first, never the host pad used by menus.
 static int raw[32];
 int skipped=n>1&&skipTick();
 if(n>1&&frame)memcpy(o+4,raw,sizeof(raw));
 N(0x4018a0,o);frame++;
 if(!ready){init();ready=1;}
 if(frame==1&&n>1){
    // Le03 stores 4 x 7 x 10 practice flags in its local save object.
    if(net&&net[2303]==280)memcpy(A(0xf0745d),(Obj)(net+2304),280);
    memset(A(0xf07357),1,6);
    // Character exchange affects the simulation and must agree across machines.
    *A(0xf07a18)=0;*A(0xf0a579)=0;
 }
 int v=physical(o);
#ifdef QA
 if(frame%120==0||frame<12)trace("frame %d steps %d scene %d hash %x\n",frame,steps,scene,hash);
 #ifdef BENCH
 if(frame>=LENGTH+1600||steps>=LENGTH){trace("RESULT steps=%d frames=%d hits=%d exposed=%d auto=%d flash=%d\n",steps,frame,hits,aliveFrames,autosteps,flashCount);ExitProcess(0);}
 if(steps&&pl[0]&&LIFE(pl[0])<2)LIFE(pl[0])=3;
 v=!steps?(frame%20==0?16:0):16|(SLOW?128:0);
#else
 #ifdef LONGRUN
 if(steps>2&&pl[me]&&steps%3==0)for(int i=0;i<n;i++)LIFE(pl[i])=8;
 #ifdef REGRESS
 if(frame>=16500||steps>=15000)
 #else
 if(frame>=12500||steps>=11000||(steps>2000&&world&&INT(PTR(world,8),40)==2&&steps%240==0))
 #endif
#else
 if(frame>=2200||steps>=1300)
#endif
 {
#ifdef LONGRUN
    trace("REGRESS FAIL no natural slow phase\n");ExitProcess(39);
#else
#ifdef CONTINUEQA
    demand(castChecked&&grazeChecked&&accepted==2&&!expectedResume&&steps>=1300,"two continues");
    trace("TEAM PASS credits=%d\n",CREDITS(pl[0]));
#endif
    trace("end auto=%d stage=%d\n",autosteps,world&&PTR(world,8)?INT(PTR(world,8),40):-1);ExitProcess(0);
#endif
 }
 v=!steps?(frame%20==0?16:0):(16|(steps%180<40?(me%2?4:2):steps%180>=90&&steps%180<130?(me%2?2:4):0));
 if(me==1&&steps>=820&&steps<=830)v=160;
#endif
#endif
#ifdef EXTRAQA
 v=extraInput(v);
#endif
#ifdef REGRESS
 v=regressPoll(o,skipped,v);
#endif
 if(n>1)memcpy(raw,o+4,sizeof(raw));
 int want=active()&&steer&&play&&autoDir>=0&&(GetAsyncKeyState(assistKey)&0x8000);
#ifdef QA
 if(steer&&play&&autoDir>=0&&steps>0)want=1;
#endif
 if(want){v=(v&~15)|(autoDir&15);autosteps++;}
#ifdef CONTINUEQA
 v=teamInput(v);want=0;
#endif
 int wire=wireInput(v,want,skipTick());
 if(net)exchange(wire,skipped);else if(n==1){
    request[0]=(wire&CAST_CODE)==CAST_CODE;
    if(want)for(int j=0;j<4;j++){int k=INT(pad,0x84+4*j);if((unsigned)k<16)INT(pad,4+4*k)=(v>>j)&1;}
#ifdef QA
    buttons(0,v);setpad(0);
#endif
    input[0]=v;return;
 }else if(!skipped){buttons(0,decodeInput(0,wire));buttons(1,active()?secondInput():0);}
 setpad(0);
}
EXPORT Obj THIS LeCreate(Obj o,Obj rect,int pick,int difficulty,int side){
 Maker make=(Maker)A(0x4df2c0);
 resetTeam();
 trace("create %d pick %d difficulty %d\n",frame,pick,difficulty);
 pl[0]=make(o,rect,mode?picks[0]:pick,difficulty,mode?0:side);
 for(int i=1;i<n;i++){
    Obj p=((Obj(*)(int))A(0x6eb0cf))(0x3c0);
    pl[i]=make(p,rect,picks[i],difficulty,0);
 }
 teamScore=SCORE(pl[0]);return pl[0];
}
EXPORT void THIS LeEnd(Obj p){
 world=NULL;play=0;autoDir=-1;
 for(int i=n-1;i>0;i--)if(pl[i]){
   N(0x4d84f0,pl[i]);((void(*)(Obj))A(0x6ea7c8))(pl[i]);pl[i]=NULL;
 }
 N(0x4d84f0,p);pl[0]=NULL;resetTeam();
}
#ifdef CARDS
#include "../test/Cards.h"
#endif
EXPORT void THIS LeWorld(Obj w){
 world=w;scene=INT(w,0x124);if(n==1||!skipTick())play=0;
 if(n>1&&(scene==2||scene==3)&&pl[leader])PTR(w,0)=pl[leader];
#ifdef CARDS
 if(scene==2&&pl[0]){cardRun(w);return;}
#endif
 // The native Continue menu only updates the current actor. Always use
 // seat one as its credit owner even when the last survivor was a guest.
 int menu=n>1&&scene==7&&pl[0];
 int credits=menu?CREDITS(pl[0]):0;
 if(menu)PTR(w,0)=pl[0];
 N(0x4f68b0,w);
 if(menu&&pl[0]&&CREDITS(pl[0])==credits-1&&
    (INT(w,0x124)==2||INT(w,0x124)==3)){
    // Let state 6 run Le03's own continue routine on the next movement
    // tick. It restores stock, power, effects and each ship's bomb count.
    leader=0;teamScore=0;autoDir=-1;play=0;initialized=0;
    clearFlash();resetDrops();
    for(int i=0;i<n;i++){
       Obj p=pl[i];out[i]=0;p[0x382]=0;p[0x383]=0;
       CREDITS(p)=credits-1;STATE(p)=6;BONUS(p)=0;
       BODY(p)[0x68]=0;INT(BODY(p),0x70)=0;
    }
#ifdef CONTINUEQA
    accepted++;expectedResume=1;
#endif
    trace("continue accepted frame=%d seats=%d remaining=%d\n",frame,n,credits-1);
 }
 if(pl[0])PTR(w,0)=pl[0];
 if(steps&&INT(w,0x124)!=2&&INT(w,0x124)!=3)play=0;
}
EXPORT void THIS LeStage(Obj p){
 trace("stage %d\n",frame);
 for(int i=0;i<n;i++){
    N(0x4dffa0,pl[i]);regroup(i);if(out[i])STATE(pl[i])=6;
 }
 clearFlash();resetDrops();resetGrazes();previousStage=-1;autoDir=-1;
}
static void report(int i){
 Obj p=pl[i],pt=POS(p),shots=PTR(p,8);
 trace("f=%d %dP c%d x%.1f y%.1f state%d life%d bomb%d power%d score%d shots%d out%d side%d sub%d souls%d\n",steps,i+1,CHR(p),FLT(pt,0),FLT(pt,4),STATE(p),LIFE(p),BOMB(p),POWER(p),SCORE(p),(int)(PTR(shots,8)-PTR(shots,4))/4,out[i],FRONT(p),INT(BODY(p),0x7c+4*!FRONT(p)),SOULS(p));
}
#ifdef SUZQA
#include "../test/Suzumi.h"
#endif
EXPORT void THIS LeMove(Obj p){
 steps++;
 if(n>1){
    // Practice starts with both members powered. The stage-six encounter
    // and hidden route check refer to the same soul total, even after a KO.
    if(!initialized){
       initialized=1;sharedSouls=SOULS(p);
       for(int i=1;i<n;i++){
           SOULS(pl[i])=sharedSouls;
           if(LIFE(p)==9){ LIFE(pl[i])=9;INT(BODY(pl[i]),124)=INT(BODY(p),124);INT(BODY(pl[i]),128)=INT(BODY(p),128); }
       }
    }
    for(int i=0;i<n;i++){
       pl[i][0x3aa]=p[0x3aa];
       SOULS(pl[i])=sharedSouls;
    }
 }
#ifdef SUZQA
 suzSetup();
#endif
#ifdef CONTINUEQA
 setupTeam();
#elif defined(QA)
 #if !defined(CARDS) && !defined(SUZQA)
 if(n>1&&steps==600){LIFE(pl[0])=0;STATE(pl[0])=1;}
 if(n>1&&steps==770)LePickup(pl[1],4,0);
#endif
#endif
 if(n==1){N(0x4e6280,p);return;}
 for(int i=0;i<n;i++){
   Obj q=pl[i];INT(q,0x36c)=INT(p,0x36c);INT(q,0x370)=INT(p,0x370);
   q[0x384]=p[0x384];q[0x38c]=p[0x38c];
   if(out[i])continue;
   int prior=STATE(q);
   if(q!=p&&world){Obj saved=PTR(world,0);PTR(world,0)=q;N(0x4efa80,world);PTR(world,0)=saved;}
   currentSeat=i;setpad(i);N(0x4e6280,q);
   if(q[0x383]||(prior==6&&STATE(q)!=6))regroup(i);
   if(q[0x382]){
     out[i]=1;q[0x382]=0;clearShots(q);trace("out %d at %d\n",i+1,steps);
   }
 }
#ifdef SUZQA
 suzCheck();
#endif
#ifdef CONTINUEQA
 checkResume();
#endif
 if(n>1&&p[0x3aa]){
    for(int i=0;i<n;i++)if(pl[i]!=p&&pl[i][0x3a9]){
       p[0x3a9]=1;pl[i][0x3a9]=0;
    }
 }
 setpad(0);
 int first=0;while(first<n&&out[first])first++;
 if(first<n&&pl[first]!=p&&p[0x3a9]){pl[first][0x3a9]=1;p[0x3a9]=0;}
 if(first==n){leader=0;PTR(world,0)=pl[0];pl[0][0x382]=1;}
 else{leader=first;PTR(world,0)=pl[first];}
}
EXPORT void THIS LePickup(Obj p,int kind,int reserve){

 ((void(THIS *)(Obj,int,int))A(0x4e0810))(p,kind,reserve);
 if(n==1)return;
 for(int i=0;i<n;i++)if(pl[i]!=p){
   Obj q=pl[i];
   if(kind==0||kind==1||kind==5){
      // Run the native team-specific power rule, without duplicating points or soul bonuses.
      int score=SCORE(q),soul=INT(BODY(q),132),total=INT(BODY(q),136);
      ((void(THIS *)(Obj,int,int))A(0x4e0810))(q,kind,reserve);
      SCORE(q)=score;INT(BODY(q),132)=soul;INT(BODY(q),136)=total;
   }
   if(kind==8)((void(THIS *)(Obj,int))A(0x4df010))(q,1);
   if(kind==3)BOMB(q)++;
   if(kind==4)stock(i,1);
 }

}
EXPORT void THIS LeBoss(Obj manager){
 Obj b=BODY(manager);int old=INT(b,0x54),life=INT(b,0x58),phase=INT(b,0x44);
 N(0x42ea80,manager);b=BODY(manager);
 if(n>1&&units>2&&INT(b,8)>0&&INT(b,0x54)==1&&INT(b,0x58)==INT(b,0x5c)&&INT(b,0x58)>0&&
   (old!=1||phase!=INT(b,0x44)||life<=0||previousStage!=INT(b,0x44))){
   int hp=INT(b,0x58);if(hp<100000000)INT(b,0x58)=INT(b,0x5c)=(int)(((int64_t)hp*units+1)/2);
   trace("boss phase %d hp %d -> %d\n",INT(b,0x44),hp,INT(b,0x58));
 }
#if defined(REGRESS) && defined(LONGRUN)
 // Shorten the fight only. Leave phase transitions and slow motion to Le03.
 if(INT(b,8)==1&&INT(b,0x54)==1&&INT(b,0x58)>1&&steps>2150)INT(b,0x58)=1;
#endif
 previousStage=INT(b,0x44);
}
#ifdef FLASHQA
#include "../test/FlashCases.h"
#endif
EXPORT void THIS LeHit(Obj w){
 Obj start=PTR(w,0);
 if(n==1){
#ifdef BENCH
    int before=STATE(start);
    if(before==0)aliveFrames++;
    if(steps==10)trace("speed=%.2f radius=%.2f size=%.1f %.1f\n",FLT(start,160+4*FORM(start)),FLT(start,208+4*FORM(start)),FLT(start,32),FLT(start,36));
#endif
#ifdef CARDS
    cardFrame(w,start);
#endif
    N(0x4ec600,w);
#ifdef BENCH
    if(STATE(start)==1&&steps-sinceHit>40){hits++;sinceHit=steps;trace("HIT f=%d scene=%d from=%d x=%.1f y=%.1f dir=%d\n",steps,scene,before,FLT(POS(start),0),FLT(POS(start),4),input[0]);}
#endif
 }
 else{
#ifdef CONTINUEQA
    grazeCase(w);
#endif
#ifdef CARDS
    cardFrame(w,pl[me]);
#endif
    prepareGrazes(0,PTR(PTR(w,4),12),0);
    prepareGrazes(1,PTR(PTR(w,8),12),0);
    prepareGrazes(2,PTR(PTR(w,8),24),1);
    for(int i=0;i<n;i++)if(!out[i]){
       grazeSeat(i,0);
       PTR(w,0)=pl[i];setpad(i);N(0x4ec600,w);
       grazeSeat(i,1);
    }
#ifdef CONTINUEQA
    checkGraze();
#endif
    PTR(w,0)=start;setpad(0);
    for(int i=0;i<n;i++)if(pl[i]!=start&&!out[i]&&pl[i][0x3a8]){
       start[0x3a8]=1;pl[i][0x3a8]=0;
    }
#ifdef REGRESS
    regressSetup();
#endif
    // The game drains souls from the active world actor during the
    // last encounter. Apply that debit once, then award pickups to all.
    for(int i=0;i<n;i++)SOULS(pl[i])=SOULS(start);
    teamPickup(A(0xf0a7a0));
    sharedSouls=SOULS(start);
#ifdef REGRESS
    regressCheck();
#endif
    distribute();
 }
 unsigned h=steps;
 for(int j=0;j<n;j++){
   Obj p=pl[j];h=h*31+INT(POS(p),0);h=h*31+INT(POS(p),4);h=h*31+LIFE(p);h=h*31+BOMB(p);h=h*31+STATE(p);h=h*31+SCORE(p);
   h=h*31+INT(BODY(p),124);h=h*31+INT(BODY(p),128);h=h*31+FRONT(p);h=h*31+SOULS(p);h=h*31+INT(BODY(p),136);h=h*31+GAUGE(p);h=h*31+THRILL(p);h=h*31+CREDITS(p);h=h*31+out[j];
#ifdef QA
   if(steps<3||steps%60==0)report(j);
#ifdef CONTINUEQA
   if(steps>=495&&steps<=525)trace("diff step%d slot%d %x %x state%d score%d gauge%d thr%d b%d life%d side%d pow%d/%d souls%d hash%x\n",steps,j,INT(POS(p),0),INT(POS(p),4),STATE(p),SCORE(p),GAUGE(p),THRILL(p),BOMB(p),LIFE(p),FRONT(p),POWER(p),INT(BODY(p),124+4*!FRONT(p)),INT(BODY(p),136),h);
#endif
   if((steps%600)==0&&j==0)trace("stage check %d boss=%d hp=%d\n",INT(PTR(w,8),40),INT(BODY(PTR(w,8)),8),INT(BODY(PTR(w,8)),88));
   if(steps==265||steps==370||steps==460){
      Obj pool=PTR(p,8);int activeShots=0;
      for(Obj x=PTR(pool,4);x<PTR(pool,8);x+=4){Obj shot=PTR(x,0);if(shot&&BODY(shot)&&INT(BODY(shot),8)>0)activeShots++;}
      trace("FIRE %d seat=%d type=%d active=%d burst=%d key=%d\n",steps,j+1,CHR(p),activeShots,INT(BODY(p),0x90),input[j]);
   }
   if(steps<6)trace("apply %d steps=%d p=%d timer=%x h=%x\n",frame,steps,j,INT(BODY(p),0x6c),h);
#endif
 }
 Obj boss=BODY(PTR(w,8));
 if(INT(boss,8)==1)h=h*31+INT(boss,0x58);
 hash=(int)h;play=1;
#ifdef QA
 if(steps<6)trace("final %d %d %x boss=%d hp=%d\n",frame,steps,h,INT(boss,8),INT(boss,0x58));
#endif
 int queued=net?delay:0;
 if(steer&&!out[me]&&sendQueue&&net){
    int pending[8];
    // The network advances every input poll. Only commands landing on
    // movement ticks survive the native slowdown divider.
    static int lastMoveFrame;
    int div=INT(A(0xf04674),0);
    // The divider can stay set during normal play. Require the observed
    // interval to agree before counting a future poll as skipped.
    if(steps<=1||frame-lastMoveFrame!=div||skipTick())div=1;
    lastMoveFrame=frame;
    queued=0;
    for(int j=0;j<delay;j++){
      int f=frame-delay+1+j;
      if(div>1&&(j+1)%div!=0)continue;
      int slot=256+3*(me*128+(f&127));
      int word=f>0&&net[slot]==f?net[slot+1]:0;
      pending[queued++]=(word&CAST_CODE)==CAST_CODE?word&~CAST_CODE:word;
    }
    sendQueue(pending,queued);
 }
#ifdef FLASHQA
 flashTests();
#endif
 if(steer&&!out[me])autoDir=steer(w,pl[me],queued,(input[me]&128)!=0,steps);
 else autoDir=-1;
}
static void blend(int alpha){((int(*)(int,int))A(0x50df90))(alpha?1:0,alpha);}
EXPORT int LeBody(float x,float y,double scale,double angle,int graph,int transparent,int flip){
 if(guestDraw)blend(104);
 int result=((int(*)(float,float,double,double,int,int,int))A(0x500060))(x,y,scale,angle,graph,transparent,flip);
 if(guestDraw)blend(0);
 return result;
}
EXPORT void THIS LeDraw(Obj p){
 for(int i=n-1;i>=0;i--)if(!out[i]){
   guestDraw=i!=me;N(0x4e1db0,pl[i]);
 }
 guestDraw=0;
}
// Le03 draws a separate reserve sprite at the bottom, independently of the active member.
EXPORT void THIS LeReserve(Obj p){
 for(int i=n-1;i>=0;i--)if(!out[i]){
   guestDraw=i!=me;if(guestDraw)blend(100);N(0x4e5e70,pl[i]);if(guestDraw)blend(0);
 }
 guestDraw=0;
}
EXPORT void THIS LeReserveAim(Obj w){
 Obj saved=PTR(w,0);
 for(int i=n-1;i>=0;i--)if(!out[i]){
    PTR(w,0)=pl[i];N(0x4efc70,w);
 }
 PTR(w,0)=saved;
}
EXPORT void THIS LeShots(Obj s){
 for(int i=n-1;i>=0;i--)if(!out[i])N(0x4e6ca0,PTR(pl[i],8));
}
EXPORT void THIS LeEffects(Obj s){
 for(int i=n-1;i>=0;i--)if(!out[i])N(0x48a670,PTR(pl[i],4));
}
EXPORT void THIS LeBomb(Obj p){
 for(int i=n-1;i>=0;i--)if(!out[i])N(0x4e2210,pl[i]);
}
static void box(int x,int y,int width,int height,unsigned color){
 if(width>0&&height>0)((int(*)(int,int,int,int,unsigned,int))A(0x4fcb90))(x,y,x+width,y+height,color,1);
}
static const unsigned colors[4]={0xff9b9b,0x84deff,0xffd386,0xaceda1};
typedef int (*InkFn)(int,int,const wchar_t*,unsigned,unsigned);
static void ink(int x,int y,const wchar_t *s,unsigned color){
 static int font=-2;
 if(font==-2)font=((int(*)(const wchar_t*,int,int,int,int,int,int,int))A(0x51e5a0))(L"Microsoft YaHei",13,4,3,-1,1,0,-1);
 if(font<0){font=-1;((InkFn)A(0x51ec10))(x,y,s,color,0x130c12);return;}
 ((int(*)(int,int,const wchar_t*,unsigned,int,unsigned,int))A(0x51f0a0))(x,y+1,s,color,font,0x140910,0);
}
EXPORT int LeStar(int x,int y,const wchar_t *s,unsigned fill,unsigned edge){
 if(n>1&&pl[0])return 0;
 return ((InkFn)A(0x51ec10))(x,y,s,fill,edge);
}
static void cell(int i,int x,int y,int h){

 if(i==me)box(x+1,y+2,2,h-4,colors[i]);
 wchar_t tag[]={L'1'+i,L'P',0};
 ink(x+5,y+h/2-8,tag,colors[i]);
}
static void stockRow(int i,int x,int y,int h,int bomb){
 cell(i,x,y,h);
 int count=bomb?BOMB(pl[i]):LIFE(pl[i]);
 int ty=y+h/2-8;
 if(out[i]){
   ink(x+22,ty,bomb?L"待复活":L"  --",0xffca86);return;
 }
 int countDraw=count>4?1:count;
 int dx=countDraw==4?11:13;
 for(int j=0;j<countDraw;j++)ink(x+22+j*dx,ty,L"★",bomb?0x86ddff:0xff6363);
 if(count==0)ink(x+22,ty,L"☆",0xc7b6b3);
 if(count>4){
    wchar_t digits[12];swprintf(digits,12,L"×%d",count);
    ink(x+39,ty,digits,0xffebc8);
 }
}
EXPORT void THIS LeBoard(Obj board){
 if(n<2||!pl[0]){N(0x4257d0,board);return;}
 // Do not let local HUD values feed back into the world.
 Obj actor=pl[me];int fields[]={8,12,16,20,24,36,56,60,64,68,72,76};
 int old[12];for(int i=0;i<12;i++)old[i]=INT(board,fields[i]);
 INT(board,36)=out[me]?0:GAUGE(actor);
 INT(board,8)=INT(board,56)=POWER(actor);
 INT(board,12)=INT(board,60)=INT(BODY(actor),124+4*!FRONT(actor));
 INT(board,16)=INT(board,64)=INT(BODY(actor),132);
 INT(board,20)=INT(board,68)=INT(BODY(actor),136);
 INT(board,24)=INT(board,72)=THRILL(actor);
 INT(board,76)=INT(BODY(actor),148);
#ifdef CONTINUEQA
 if(steps==230){
    demand(INT(board,36)==GAUGE(pl[me]),"seat meter");
    trace("HUD seat=%d gauge=%d\n",me+1,INT(board,36));
 }
#endif
 N(0x4257d0,board);
 for(int i=0;i<12;i++)INT(board,fields[i])=old[i];
 // Use the original panel's life, bomb and power slots. Keep story text above it.
 int compact=n>2;
 int top=compact?95:101;
 blend(170);
 box(488,top,148,compact?30:21,0x230f19);
 box(488,top+31,148,compact?30:21,0x230f19);
 blend(0);
 box(498,compact?251:256,138,compact?30:20,0x1b0d15);
 for(int i=0;i<n;i++){
    int x=488+74*(i&1),dy=(i/2)*15,h=n>2?15:20;
    stockRow(i,x,(n>2?96:101)+dy,h,0);
    stockRow(i,x,(n>2?127:130)+dy,h,1);
    int y=(n>2?251:256)+dy;
    x=498+69*(i&1);
    cell(i,x,y,h);
    int pow=POWER(pl[i]);wchar_t amount[14];
    swprintf(amount,14,L"%d.%02d",pow/100,pow%100);
    ink(x+25,y+h/2-8,out[i]?L"--":amount,pow>=500?0xffd067:0xfff1d8);
 }
}
EXPORT void THIS LeHud(Obj w){
 N(0x4f60d0,w);
 if(n<2||!pl[0]||(INT(w,0x124)!=2&&INT(w,0x124)!=3))return;
 Obj rect=PTR(pl[0],0x1c);
 int x=(int)FLT(rect,0),y=(int)FLT(rect,4);
 for(int i=0;i<n;i++){
    Obj p=pl[i];
    if(!out[i]&&INT(BODY(p),8)){
      int a=x+(int)FLT(POS(p),0),b=y+(int)FLT(POS(p),4);
      box(a-4,b+15,9,2,colors[i]);
      if(i==me&&(input[me]&128)){box(a-2,b-2,5,5,0x350e28);box(a-1,b-1,3,3,0xffffff);}
    }
 }
}
