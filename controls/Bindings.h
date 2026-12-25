// Per-machine bindings. Bit order must match the original eight-bit input word.
// The menu's private mapping holds two 20-byte records at words 18..27.
// No device information or physical key codes enter the network protocol.
#include <xinput.h>
#include <mmsystem.h>
typedef struct { unsigned char custom,device,keys[8],buttons[8],reserved[2]; } Bindings;
_Static_assert(sizeof(Bindings)==20,"binding layout");
static Bindings controls[2];
typedef uint64_t PadBits;
#define BIND_BIT(code) (UINT64_C(1)<<((code)-1))
static PadBits axes(int x,int y){
 return (x < -16000 ? BIND_BIT(38):x > 16000 ? BIND_BIT(39):0) |
        (y < -16000 ? BIND_BIT(37):y > 16000 ? BIND_BIT(40):0);
}
static PadBits xboxBits(const XINPUT_GAMEPAD *p){
 static const WORD bits[]={XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_B,XINPUT_GAMEPAD_X,XINPUT_GAMEPAD_Y,
    XINPUT_GAMEPAD_LEFT_SHOULDER,XINPUT_GAMEPAD_RIGHT_SHOULDER,XINPUT_GAMEPAD_BACK,
    XINPUT_GAMEPAD_START,XINPUT_GAMEPAD_LEFT_THUMB,XINPUT_GAMEPAD_RIGHT_THUMB};
 PadBits b=axes(p->sThumbLX,p->sThumbLY)|(axes(p->sThumbRX,p->sThumbRY)<<4);
 for(int i=0;i<10;i++)if(p->wButtons&bits[i])b|=BIND_BIT(i+1);
 if(p->bLeftTrigger>64)b|=BIND_BIT(11);
 if(p->bRightTrigger>64)b|=BIND_BIT(12);
 if(p->wButtons&XINPUT_GAMEPAD_DPAD_DOWN)b|=BIND_BIT(33);
 if(p->wButtons&XINPUT_GAMEPAD_DPAD_LEFT)b|=BIND_BIT(34);
 if(p->wButtons&XINPUT_GAMEPAD_DPAD_RIGHT)b|=BIND_BIT(35);
 if(p->wButtons&XINPUT_GAMEPAD_DPAD_UP)b|=BIND_BIT(36);
 return b;
}
static PadBits joyBits(const JOYINFOEX *p){
 PadBits b=(PadBits)p->dwButtons|axes((int)p->dwXpos-32768,32768-(int)p->dwYpos);
 if(p->dwPOV<36000){
   static const unsigned hat[]={8,12,4,5,1,3,2,10};
   b|=(PadBits)hat[((p->dwPOV+2250)/4500)%8]<<32;
 }
 return b;
}
static int readDevice(int id,PadBits *out){
 typedef DWORD (WINAPI *ReadXbox)(DWORD,XINPUT_STATE*);
 typedef MMRESULT (WINAPI *ReadJoy)(UINT,LPJOYINFOEX);
 static ReadXbox xbox;
 static ReadJoy joy;
 static int loaded,missing[21];
 static DWORD retry[21];
 *out=0;
 if(id<1||id>20)return 0;
 DWORD now=GetTickCount();
 if(missing[id]&&(LONG)(now-retry[id])<0)return 0;
 if(!loaded){
   loaded=1;
   const wchar_t *libs[]={L"xinput1_4.dll",L"xinput9_1_0.dll",L"xinput1_3.dll",L"winmm.dll"};
   for(int i=0;i<4;i++){
     if(i<3&&xbox)continue;
     HMODULE lib=LoadLibraryExW(libs[i],NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
     if(lib){
       if(i==3)joy=(ReadJoy)GetProcAddress(lib,"joyGetPosEx");
       else xbox=(ReadXbox)GetProcAddress(lib,"XInputGetState");
     }
   }
 }
 if(id<=4){
   XINPUT_STATE s={0};
   if(xbox&&xbox(id-1,&s)==ERROR_SUCCESS){*out=xboxBits(&s.Gamepad);missing[id]=0;return 1;}
 }else{
   JOYINFOEX s={0};s.dwSize=sizeof(s);s.dwFlags=JOY_RETURNX|JOY_RETURNY|JOY_RETURNPOV|JOY_RETURNBUTTONS;
   if(joy&&joy(id-5,&s)==JOYERR_NOERROR){*out=joyBits(&s);missing[id]=0;return 1;}
 }
 missing[id]=1;retry[id]=now+750;return 0;
}
static int mapped(const Bindings *c,PadBits bits,int (*down)(int)){
 int result=0;
 for(int i=0;i<8;i++){
   int vk=c->keys[i],code=c->buttons[i];
   PadBits mask=code>=1&&code<=44?BIND_BIT(code):0;
   // Codes 45..48 combine hat and left stick for the default directions.
   if(code>=45&&code<=48)mask=BIND_BIT(code-12)|BIND_BIT(code-8);
   if((vk&&down(vk))||(mask&bits))result|=1<<i;
 }
 return result;
}
static int bindingKey(int k){return (GetAsyncKeyState(k)&0x8000)!=0;}
static int boundInput(int seat){
 PadBits bits;readDevice(controls[seat].device,&bits);
 return mapped(&controls[seat],bits,bindingKey);
}
static int physical(Obj o){
 if(!active())return 0;
 return controls[0].custom?boundInput(0):readPad(o);
}
static int secondInput(void){
 return controls[1].custom?(boundInput(1)&191):local2();
}
static void loadBindings(volatile LONG *view){
 memcpy(controls,(const void*)(view+18),sizeof(controls));
}
// The game window owns foreground input. Capture only while the editor
// explicitly requests a binding, after releasing the key that opened it.
static int captureBinding(volatile LONG *view){
 static int armed,last,waitRelease,lastKey;
 int request=view[29],selected=view[28];
 PadBits bits=0;
 int connected=selected>0&&readDevice(selected,&bits);
 view[31]=connected;
 if(request!=last){armed=0;last=request;}
 if(!request&&!waitRelease)return 0;
 if(!active()){armed=0;return 1;}
 int code=0;
 if(request==1){
   for(int k=8;k<=254;k++){
     if(k==16||k==17||k==18||k==91||k==92||k==93||k==231||(k>=195&&k<=218))continue;
     if(bindingKey(k)){code=k;break;}
   }
 }else if(request==2){
   for(int k=1;k<=44;k++)if(bits&BIND_BIT(k)){code=k;break;}
 }
 int cancel=bindingKey(VK_ESCAPE)||bindingKey(VK_RBUTTON);
 int busy=code||bits||bindingKey(VK_LBUTTON)||bindingKey(VK_RETURN)||bindingKey('Z')||cancel;
 if(request==1&&armed&&bits&&!code)armed=0;
 if(!request){
   // Suppress the completed binding until it no longer acts as navigation.
   if(!busy&&(!lastKey||!bindingKey(lastKey)))waitRelease=0;
   return 1;
 }
 if(!armed){if(!busy)armed=1;return 1;}
 if(!view[30]&&(cancel||code)){
   view[30]=cancel?-1:code;
   lastKey=request==1?code:0;waitRelease=1;armed=0;
 }
 return 1;
}
