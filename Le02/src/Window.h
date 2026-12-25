// DXLib renders in its native 640 x 480 coordinates. Change both presentation
// factors together, without changing the playfield or the simulation.
static const int widths[]={640,800,960,1024,1152,1280,1440,1600,1920,2048,2560};
#define SIZES ((int)(sizeof(widths)/sizeof(widths[0])))
static int chosen=-1,prevSizeKeys;
static wchar_t sizePath[MAX_PATH];
static int fits(HWND h,RECT work,int w){
 RECT r={0,0,w,w*3/4};
 AdjustWindowRectEx(&r,(DWORD)GetWindowLongW(h,GWL_STYLE),FALSE,(DWORD)GetWindowLongW(h,GWL_EXSTYLE));
 return r.right-r.left<=work.right-work.left&&r.bottom-r.top<=work.bottom-work.top;
}
static void resizeGame(HWND h,int change){
 if(!h||!IsWindow(h)||IsIconic(h)||INT(A(0xa62aec),0)!=1)return;
 MONITORINFO monitor={sizeof(monitor)};
 if(!GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&monitor))return;
 RECT work=monitor.rcWork,old;
 GetWindowRect(h,&old);
 int top=SIZES-1;
 while(top>0&&!fits(h,work,widths[top]))top--;
 int index=chosen;
 if(index<0){
    wchar_t base[MAX_PATH];if(GetModuleFileNameW(NULL,base,MAX_PATH)>=MAX_PATH)return;
    wchar_t* q=wcsrchr(base,L'\\');if(q)*q=0;
    wchar_t trial[MAX_PATH+48];
#ifdef NORMAL_WINDOW
    swprintf(trial,MAX_PATH+48,L"%ls\\LenWindow.ini",base);
#else
    swprintf(trial,MAX_PATH+48,L"%ls\\..\\..\\LenWindow.ini",base);
#endif
    DWORD len=GetFullPathNameW(trial,MAX_PATH,sizePath,NULL);
    if(!len||len>=MAX_PATH)sizePath[0]=0;
    unsigned saved=GetPrivateProfileIntW(L"Display",L"Width",960,sizePath);
    index=2;
    for(int i=0;i<SIZES;i++)if(saved==(unsigned)widths[i])index=i;
 }
 if(index>top)index=top;
 if(change==1)index=index>=top?0:index+1;
 if(change==-1)index=index<=0?top:index-1;
 if(change==2)index=0;
 if(change>=10&&change<=10+top)index=change-10;
 int w=widths[index];
 double rate=(double)w/640.0;
 ((int(*)(double,double))A(0x5306d0))(rate,rate);
 RECT actual,client;GetWindowRect(h,&actual);GetClientRect(h,&client);
 if(client.right!=w||client.bottom!=w*3/4)return;
 int outerW=actual.right-actual.left,outerH=actual.bottom-actual.top;
 int x=(old.left+old.right-outerW)/2,y=(old.top+old.bottom-outerH)/2;
 if(x+outerW>work.right)x=work.right-outerW;
 if(y+outerH>work.bottom)y=work.bottom-outerH;
 if(x<work.left)x=work.left;if(y<work.top)y=work.top;
 SetWindowPos(h,NULL,x,y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
 chosen=index;
 if(change&&sizePath[0]){
#ifndef QA
    wchar_t number[16];swprintf(number,16,L"%d",w);
    WritePrivateProfileStringW(L"Display",L"Width",number,sizePath);
#endif
 }
}
static int chooseWindow(HWND h){
 RECT rect;MONITORINFO mon={sizeof(mon)};
 if(!GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mon)||!GetWindowRect(h,&rect))return 0;
 HMENU menu=CreatePopupMenu();if(!menu)return 0;
 AppendMenuW(menu,MF_STRING|MF_GRAYED,1,L"窗口大小　4 ∶ 3");
 AppendMenuW(menu,MF_SEPARATOR,0,NULL);
 for(int j=0;j<SIZES&&fits(h,mon.rcWork,widths[j]);j++){
   wchar_t name[48];swprintf(name,48,L"%d × %d",widths[j],widths[j]*3/4);
   AppendMenuW(menu,MF_STRING|(j==chosen?MF_CHECKED:0),j+10,name);
 }
 int id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_CENTERALIGN|TPM_VCENTERALIGN,
    (rect.left+rect.right)/2,(rect.top+rect.bottom)/2,0,h,NULL);
 DestroyMenu(menu);
 return id;
}
static void windowInput(HWND hwnd,volatile LONG *view){
 if(!hwnd||!INT(A(0xa62aec),0))return;
 if(chosen<0)resizeGame(hwnd,0);
 int hot=active()?(key(VK_F7)|(key(VK_F8)<<1)|(key(VK_F9)<<2)):0;
 int down=hot&~prevSizeKeys;prevSizeKeys=hot;
 int change=view?(int)InterlockedExchange(view+17,0):0;
 if(!change)change=down==1?-1:down==2?1:0;
 if(n==1&&down==4&&chosen>=0)change=chooseWindow(hwnd);
#ifdef SIZEQA
 static int check=0;
 if(++check==90)change=-1;
 if(check==130)change=1;
#endif
 if(change)resizeGame(hwnd,change);
#ifdef SIZEQA
 if(check==70||check==100||check==150){
   RECT r;GetClientRect(hwnd,&r);FILE *file=fopen("sizes.log","a");
   if(file){fprintf(file,"%ld x %ld\n",r.right,r.bottom);fclose(file);}
   if(check==150)PostMessageW(hwnd,WM_CLOSE,0,0);
 }
#endif
 if(view&&chosen>=0)view[16]=widths[chosen];
}
