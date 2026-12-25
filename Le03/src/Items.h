// Le03 1.20a. The game normally shares one destination among all drops.
// Keep locks by pool slot, checking age as slots can be reused on the same tick.
typedef struct {Obj item;int age,seat;} Lock;
static Lock locks[4096];
static void resetDrops(void){memset(locks,0,sizeof(locks));}
static int canCollect(int s){
 if((unsigned)s>=(unsigned)n||out[s]||!pl[s])return 0;
 Obj p=pl[s];
 return INT(BODY(p),8)&&STATE(p)!=1&&STATE(p)!=3;
}
enum {ANY,TOP,FOCUS,TOUCH};
static int closest(Obj it,int which){
 int win=-1;float best=0;
 for(int s=0;s<n;s++)if(canCollect(s)){
    Obj p=pl[s],pos=POS(p);
    if(which==TOP&&FLT(pos,4)>=120.f)continue;
    if(which==FOCUS&&!p[0x380])continue;
    float x=FLT(it,0)-FLT(pos,0),y=FLT(it,4)-FLT(pos,4),d=x*x+y*y;
    if(which==TOUCH||which==FOCUS){
       float r=10.f+FLT(p,(which==TOUCH?0xd0:0x110)+4*FORM(p));
       if(d>r*r)continue;
    }
    if(win<0||d<best){best=d;win=s;}
 }
 return win;
}
static int dropCount(Obj pool){
 Obj vec=PTR(pool,4);
 if(!vec||INT(pool,28)<0)return 0;
 int cap=(int)(PTR(pool,8)-vec)/4;
 return INT(pool,28)<cap?INT(pool,28)+1:cap;
}
static void removeDrop(Obj pool,int j){
 ((void(THIS *)(Obj,int))A(0x487440))(pool,j);
}
EXPORT void THIS LeItems(Obj pool){
 if(n==1){N(0x4880c0,pool);return;}
 int count=dropCount(pool);
 Obj vec=PTR(pool,4);
 // Pass one-element views of the real vector to native motion, including
 // the native launch delay, special item timing and off-screen removal.
 unsigned char view[32];
 memcpy(view,pool,sizeof(view));
 for(int j=0;j<count;j++){
    Obj it=PTR(vec,4*j);
    Lock *lock=(unsigned)j<sizeof(locks)/sizeof(*locks)?&locks[j]:NULL;
    if(!it||it[0x3c]!=1){if(lock)lock->item=NULL;continue;}
    int age=INT(it,0x30),special=INT(it,0x34)==6;
    int target=-1;
    if(INT(it,0x38)==2&&lock&&lock->item==it&&lock->age==age&&canCollect(lock->seat))
       target=lock->seat;
    if(target<0&&INT(it,0x34)!=8)target=closest(it,TOP);
    if(target>=0||INT(it,0x38)==2||(special&&age>=40)){
       if(target<0)target=closest(it,ANY);
       INT(it,0x38)=target>=0?2:0;
    }else{
       target=special||INT(it,0x34)==8?-1:closest(it,FOCUS);
       INT(it,0x38)=target>=0?1:0;
    }
    PTR(view,4)=vec+4*j;PTR(view,8)=PTR(view,12)=vec+4*j+4;
    INT(view,28)=0;PTR(view,20)=target<0?PTR(pool,20):POS(pl[target]);
    N(0x4880c0,view);
    if(lock)*lock=(Lock){it[0x3c]&&INT(it,0x38)==2?it:NULL,INT(it,0x30),target};
    if(!it[0x3c]&&j==INT(pool,28))removeDrop(pool,j);
 }
}
static void teamPickup(Obj pool){
 int count=dropCount(pool);
 for(int j=0;j<count;j++){
    Obj it=PTR(PTR(pool,4),4*j);
    if(!it||it[0x3c]!=1)continue;
    int winner=closest(it,TOUCH),kind=INT(it,0x34);
    if(winner<0&&kind==6&&INT(it,0x30)>=150)winner=closest(it,ANY);
    if(kind==8&&(winner<0||CHR(pl[winner])!=0||FRONT(pl[winner])))winner=-1;
    int reserve=0;
    if(winner<0&&(kind==0||kind==1||kind==8)){
      float best=1e9f;
      for(int s=0;s<n;s++)if(canCollect(s)){
         Obj p=pl[s],r=PTR(p,24);if(!r)continue;
         float dx=FLT(it,0)-FLT(r,96),dy=FLT(it,4)-FLT(r,100),d=dx*dx+dy*dy;
         float range=10+FLT(p,0x130+4*(FORM(p)^1));
         if(d<=range*range&&d<best){best=d;winner=s;reserve=1;}
      }
    }
    if(winner<0)continue;
#ifdef REGRESS
    if(pool==A(0xf0a7a0)&&winner>0)trace("real guest %dP kind=%d at %d\n",winner+1,kind,steps);
#endif
    LePickup(pl[winner],kind,reserve);
    removeDrop(pool,j);
    if((unsigned)j<sizeof(locks)/sizeof(*locks))locks[j].item=NULL;
 }
}
