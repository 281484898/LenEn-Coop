// New draws are indexed by cell, independent of rendering/loading activity.
// Game controls weights, practice exceptions and route. Host communicates
// the final four sub-events and their two masks before effects are applied.
static unsigned roundNo,cellNo;
static int eventNo;
static unsigned keyFor(Obj w,unsigned purpose){
 unsigned x=(unsigned)seed ^ (roundNo*0x91e10da5u) ^ (cellNo*0x9e3779b9u) ^ purpose;
 x=x*31+INT(w,0x30);x=x*31+INT(w,0xa8);x=x*31+INT(w,0xac);
 x^=x>>16;x*=0x7feb352du;x^=x>>15;return x;
}
static void reseed(unsigned key){((int(*)(unsigned))A(0x6a2850))(key);}
static unsigned eventsOf(Obj w){
 unsigned code=0;
 for(int j=0;j<4;j++)code|=(unsigned)(INT(w,0x7b20+4*j)+1)<<(8*j);
 return code;
}
static int masksOf(Obj w){
 int mask=0;
 for(int j=0;j<8;j++)if(w[0x7bd8+j])mask|=1<<j;
 return mask;
}
static void conflict(){
 if(net)InterlockedExchange(net+4,frame?frame:1);
 ExitProcess(26);
}
EXPORT void THIS LeEvents(Obj w){
 if(!net){N(0x641830,w);return;}
 int seq=++eventNo,k=2400+4*(seq&15);
 unsigned stamp=keyFor(w,0x45d9f3bu);
 reseed(stamp);
 N(0x641830,w);
#ifdef QA
 if(me&&getenv("LEN_QA_DRIFT")){INT(w,0x7b20)=INT(w,0x7b20)<0?0:-1;w[0x7bd8]^=1;}
#endif
 unsigned roll=eventsOf(w);int mask=masksOf(w);
 if(!me){
   net[k+1]=stamp;net[k+2]=roll;net[k+3]=mask;
   InterlockedExchange(net+k,seq);InterlockedExchange(net+28,seq);
 }else{
   DWORD start=GetTickCount();
   while(net[k]!=seq){
     if(net[4]||GetTickCount()-start>45000)ExitProcess(25);
     MSG msg;while(PeekMessageW(&msg,NULL,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)ExitProcess(0);TranslateMessage(&msg);DispatchMessageW(&msg);}Sleep(1);
   }
   MemoryBarrier();
   if((unsigned)net[k+1]!=stamp||(unsigned)net[k+3]>255)conflict();
   if(roll!=(unsigned)net[k+2]||mask!=net[k+3])trace("corrected %d from %x/%x\n",seq,roll,mask);
   roll=net[k+2];mask=net[k+3];
   for(int j=0;j<4;j++){
     int id=(roll>>(8*j))&255;if(id>42)conflict();
     INT(w,0x7b20+4*j)=id-1;
   }
   for(int j=0;j<8;j++)w[0x7bd8+j]=(mask>>j)&1;
   InterlockedExchange(net+29,seq);
 }
 trace("events %d stage%d cell%d x%d result %x/%x\n",seq,INT(w,0x30),INT(w,0xa8),INT(w,0xac),roll,mask);
 reseed(stamp^0x504f5354u);
}
EXPORT void THIS LeCell(Obj w,int a,int b){
 if(net){cellNo++;reseed(keyFor(w,0x43454c4cu));}
 ((void(THIS*)(Obj,int,int))A(0x63fe20))(w,a,b);
 if(leader&&pl[leader])refreshAim(w);
 if(net){
   trace("cell %u stage%d y%d x%d type%d event%x/%x\n",cellNo,INT(w,0x30),INT(w,0xa8),INT(w,0xac),INT(w,0x4c),eventsOf(w),masksOf(w));
   reseed(keyFor(w,0x47414d45u));
 }
}

// Event 31 rolls a direction late, outside the sub-event lottery. Give the
// native 0..100 thresholds a stable roll for this cell on every peer.
EXPORT int LeFork(int limit){
 if(!net||!world||limit!=100)return ((int(*)(int))A(0x6a1e50))(limit);
 unsigned value=keyFor(world,0x524f5554u)%101u;
 trace("horse cell %u roll %u\n",cellNo,value);
 return (int)value;
}
// The game shares its random generator with visual effects. Preserve the
// complete native stream (cursor, initialization flag and two 624-word
// tables) across display and input calls on the supported 1.20f build.
static unsigned battleRandom[2+624*2];
static int haveRandom;
static void nextBattle(Obj w){
 if(!net)return;
 if(haveRandom)memcpy(A(0x107e4d0),battleRandom,sizeof(battleRandom));
 else reseed(keyFor(w,0x4241544cu));
}
static void saveBattle(void){
 if(net){memcpy(battleRandom,A(0x107e4d0),sizeof(battleRandom));haveRandom=1;}
}
