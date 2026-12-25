// Le04 1.20f marks each ordinary bullet and boss laser as grazed globally.
// Project only one seat's bit into the native flag during its collision pass.
// Between frames expose the normal boolean to the engine, so its own reset on
// reuse, or the native laser cooldown, starts a new graze period for all seats.
typedef struct {Obj flag;unsigned char bits;} Graze;
typedef struct {Graze *rows;int capacity,count;} GrazeTable;
static GrazeTable tables[4];
static void resetGrazes(void){
 for(int k=0;k<4;k++)tables[k].count=0;
}
static void prepareGrazes(int index,Obj pool,int laser){
 GrazeTable *t=&tables[index];
 int last=laser?24:28,start=laser?12:0x1b0;
 if(!pool||!PTR(pool,start)||INT(pool,last)<0){t->count=0;return;}
 int len=(int)((uintptr_t)PTR(pool,start+4)-(uintptr_t)PTR(pool,start))/4;
 if(INT(pool,last)<len)len=INT(pool,last)+1;
 if(len<0||len>65536){t->count=0;return;}
 if(len>t->capacity){
   int cap=(len+255)&~255;
   Graze *mem=realloc(t->rows,sizeof(Graze)*cap);
   if(!mem){t->count=0;return;}
   t->rows=mem;t->capacity=cap;
 }
 for(int j=0;j<len;j++){
    Obj b=PTR(PTR(pool,start),4*j);
    if(!laser&&b)b=BODY(b);
    Obj flag=b&&INT(b,8)>0?b+(laser?0x98:0x88):NULL;
    Graze *r=t->rows+j;
    if(!flag||!*flag||j>=t->count||r->flag!=flag)r->bits=0;
    r->flag=flag;
 }
 t->count=len;
}
static void grazeSeat(int seat,int save){
 unsigned char mask=(unsigned char)(1<<seat);
 for(int k=0;k<4;k++){
   GrazeTable *t=&tables[k];
   for(int j=0;j<t->count;j++){
     Graze *r=t->rows+j;
     if(!r->flag)continue;
     if(save){
        if(*r->flag)r->bits|=mask;
        *r->flag=(r->bits!=0);
     }else *r->flag=(r->bits&mask)!=0;
   }
 }
}
