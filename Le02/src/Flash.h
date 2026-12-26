// The wire code for a flash is X plus all four directions (impossible
// movement). Never place that X into the game's regular input buffer.
#define CAST_CODE 47
static int request[4],channel[4],cool,enableFlash=1;
static int currentSeat,flashCount;
static int flashReady(Obj p){
 return p&&BODY(p)&&STATE(p)==0&&INT(BODY(p),0x6c)==6000&&
    !BODY(p)[0x68]&&!p[0x258]&&!INT(p,0x28);
}
static void clearFlash(void){
 memset(channel,0,sizeof(channel));memset(request,0,sizeof(request));cool=0;
}
static int wireInput(int v,int want,int skipped){
 if((v&CAST_CODE)==CAST_CODE)v&=~15;
 if(cool&&!skipped)cool--;
 if(!want||!enableFlash||!(autoDir&256)||cool||skipped||out[me]||
    (v&96)||(input[me]&32)||!flashReady(pl[me]))return v;
 cool=delay+4;
 return (v&(16|128))|CAST_CODE;
}
static int decodeInput(int i,int b){
 request[i]=(b&CAST_CODE)==CAST_CODE;
 return request[i]?b&~CAST_CODE:b;
}
// Only emulate a high-speed X edge during the original skill decision.
// The actual committed state is authoritative, including delayed network frames.
// In the deathbomb window even high-speed X would consume a normal bomb.
EXPORT void THIS LeAction(Obj p){
 int i=currentSeat,k=INT(pad,0x98);
 int cast=request[i];request[i]=0;
 if(!cast||!flashReady(p)||(unsigned)k>=16||INT(pad,4+4*k)!=0){
    N(0x4ba820,p);return;
 }
 int old=p[0x254],bombs=BOMB(p);
 p[0x254]=0;INT(pad,4+4*k)=1;
 N(0x4ba820,p);
 INT(pad,4+4*k)=0;p[0x254]=(unsigned char)old;
 if(BODY(p)[0x68]){
    channel[i]=CHR(p)==3;flashCount++;
    trace("FLASH step=%d seat=%d type=%d gauge=%d bombs=%d/%d focus=%d\n",steps,i+1,CHR(p),INT(BODY(p),0x6c),bombs,BOMB(p),old);
 }
}
// The fourth ship's original flash lasts only while X is held. Hold it
// solely in its effect callback, never in the normal bomb callback.
EXPORT void THIS LeFlashTick(Obj p){
 int i=currentSeat,k=INT(pad,0x98);
 if(!BODY(p)[0x68]||CHR(p)!=3)channel[i]=0;
 int keep=channel[i]&&(unsigned)k<16&&INT(pad,4+4*k)==0;
 if(keep)INT(pad,4+4*k)=2;
 N(0x4ba920,p);
 if(keep)INT(pad,4+4*k)=0;
 if(!BODY(p)[0x68])channel[i]=0;
}
