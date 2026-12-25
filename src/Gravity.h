// The stage 6 script writes to the single position referenced by manager+16.
// Let it run once, then apply only the displacement to the other active ships.
static void stage6Gravity(Obj m,Obj xy,int phase,int tick){
 int level=INT(m,48);
 float push=level*0.3f+0.6f;
 switch(phase){
 case 3:
   if(FLT(xy,4)<FLT(m,32)-8.0f)FLT(xy,4)+=push;
   break;
 case 5:
   if(FLT(xy,4)>8.0f)FLT(xy,4)-=push;
   break;
 case 9:
   if(tick%550>=200){
     // The script moves the center before it pulls the target.
     float divisor=300.0f-40.0f*level;
     FLT(xy,0)+=(FLT(A(0xee9414),0)-FLT(xy,0))/divisor;
     FLT(xy,4)+=(FLT(A(0xee93fc),0)-FLT(xy,4))/divisor;
   }
   break;
 }
}
