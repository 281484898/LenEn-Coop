using System;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Drawing;
using System.Drawing.Imaging;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows.Forms;
using Steamworks;

sealed partial class Room:IDisposable {
 const int Pixels=640*480*4;
 const int Home=0,Join=1,Team=2,Local=3,Waiting=4;
 const int Down=1,Left=2,Right=4,Up=8,OK=16,Back=32,Mouse=64;
 string id=Guid.NewGuid().ToString("N"),code="",note="";
 int screen,row,mine=Link.Native,second=0x654,hp,buffer=4,notice,seq,repeat,prior,x0=-1,y0=-1,launch;
 bool steam,locked,check;
 int editor,which,draft;
 void OpenEdit(int seat){
   editor=seat;which=0;draft=seat==1?mine:second;
   if(draft==Link.Native)draft=0x321;
   note="";
 }
 void Edit(int press,int x,int y){
   bool click=(press&Mouse)!=0;
   if((press&Back)!=0){editor=0;return;}
   bool native=editor==1&&!Guest;
   int count=native?5:4;
   if(click||x!=x0||y!=y0){
     x0=x;y0=y;int hit=-1;
     for(int i=0;i<count;i++)if(Math.Abs(y-EditY(i))<21&&x>=90&&x<=550)hit=i;
     if(hit>=0)which=hit;else if(click)return;
   }
   if((press&(Down|Up))!=0)which=(which+((press&Down)!=0?1:count-1))%count;
   bool ok=(press&OK)!=0||click;
   if(which>=3){
     if(!ok)return;
     int pick=which==4?Link.Native:draft;
     if(editor==1)mine=pick;else second=pick;
     editor=0;return;
   }
   int delta=(press&Left)!=0?-1:(press&Right)!=0?1:0;
   if(click)delta=x<330?-1:1;
   if(delta==0){if(ok)which++;return;}
   int shift=4*which,old=(draft>>shift)&15,next=(old-1+delta+13)%13+1;
   for(int i=0;i<12;i+=4)if(((draft>>i)&15)==next)draft=(draft&~(15<<i))|(old<<i);
   draft=(draft&~(15<<shift))|(next<<shift);
 }
 static int EditY(int i){return i<3?128+55*i:310+(i-3)*48;}
 int windowWidth=960;
 Session session;
 Link map;
 MemoryMappedFile surface;
 MemoryMappedViewAccessor v;
 byte[] bytes=new byte[Pixels];
 Bitmap canvas=new Bitmap(640,480,PixelFormat.Format32bppRgb);
 int Read(int i){return v.ReadInt32(4*i);}
 void Write(int i,int val){v.Write(4*i,val);}
 void Go(int page,int selection=0){editor=0;screen=page;row=selection;note="";repeat=0;if(v!=null)Write(12,page==Join||page==ControlsPage?1:0);}
 void Say(string s){notice=Environment.TickCount;note=s;}
 void Leave(){
   if(session!=null)session.Dispose();session=null;
   if(map!=null)map.Dispose();map=null;locked=false;code="";
 }
 public void Dispose(){
   Leave();if(steam)SteamAPI.Shutdown();
   if(v!=null)v.Dispose();if(surface!=null)surface.Dispose();
   canvas.Dispose();if(bg!=null)bg.Dispose();
 }
 void Reset(string msg){Leave();Go(Home);Say(msg);}
 void Connect(bool host){
   if(!steam){
     if(!SteamAPI.Init()){Say("请登录 Steam 并确认已安装 Spacewar。");return;}
     steam=true;
   }
   if(!SteamUser.BLoggedOn()||SteamUtils.GetAppID().m_AppId!=480){Say("需要登录 Steam 并使用 Spacewar (480)。");return;}
   hp=0;buffer=4;if(!host&&mine==Link.Native)mine=0x654;
   map=new Link(id,true);session=new Session();
   if(host)session.Create(false);else session.Join(code);
   Go(Waiting);
 }
 void Pump(){
   if(session==null)return;
   if(launch==0){
     map.Select=mine|(locked?Link.Ready:0);
     if(session.host){map.Hp=hp;map.BufferFrames=buffer;}
   }
   session.Pump(map);
   if(launch!=0){
     if(session.room==CSteamID.Nil&&map.Error==0)map.Error=-1;
     return;
   }
   if(!session.busy&&session.room==CSteamID.Nil){Reset(session.note);return;}
   if(session.approved){launch=2;Write(1,launch);return;}
   if(session.room!=CSteamID.Nil){
     if(screen==Waiting){code=session.room.m_SteamID.ToString();Go(Team);}
     if(!session.host){
       if(map.Hp==0||map.Hp>=2)hp=map.Hp;
       if(map.BufferFrames>=0)buffer=map.BufferFrames;
     }
   }
 }
 bool Guest{get{return screen==Team&&!session.host;}}
 bool CanStart{get{return screen==Local||(screen==Team&&session.host&&map.Role==1&&Link.Team(map.Lineup,map.Count)!=0&&!map.Note.StartsWith("仅限"));}}
 int Count{get{return screen==Home?7:screen==Join?3:screen==Waiting?1:5;}}
 bool Eligible(int r){return !Guest||(r!=1&&r!=2&&(r!=0||!locked));}
 int RowY(int r){return screen==Home?132+r*41:screen==Join?194+r*55:screen==Waiting?305:r<3?110+r*44:316+42*(r-3);}
 int Over(int x,int y){
   for(int i=0;i<Count;i++)if(Math.Abs(y-RowY(i))<20&&Eligible(i)&&
     (screen==Home?x>=325&&x<=607:x>=77&&x<=563))return i;
   return -1;
 }
 void Paste(){
   string s=Clipboard.ContainsText()?Clipboard.GetText().Trim():"";ulong n;
   if(s.Length<1||s.Length>20||!UInt64.TryParse(s,out n)){Say("剪贴板中没有有效的数字房号。");return;}
   code=s;row=1;note="";
 }
 void Copy(){Clipboard.SetText(code);Say("房间号已复制。");}
 void Input(int press,int x,int y){
    if(screen==ControlsPage){KeyInput(press,x,y);return;}
    if(editor!=0){Edit(press,x,y);return;}
    int hover=Over(x,y);
    bool click=(press&Mouse)!=0;
    if(click||x!=x0||y!=y0){x0=x;y0=y;if(hover>=0)row=hover;}
    if(screen==Team&&((press&512)!=0||click&&y>52&&y<87&&x>135&&x<555)){Copy();return;}
    if((press&Back)!=0){
       if(screen==Home){if(row!=6)row=6;else {launch=-1;Write(1,-1);}}else Reset("");
       return;
    }
    if(click&&hover<0)return;
    if((press&(Down|Up))!=0){
       int d=(press&Down)!=0?1:-1;
       do{row=(row+Count+d)%Count;}while(!Eligible(row));
    }
    bool ok=click||(press&OK)!=0;
    int delta=(press&Left)!=0?-1:(press&Right)!=0?1:0;
    if(click)delta=x<320?-1:1;
    if(screen==Home){
       if(row==3){
          if(click)delta=x<464?-1:1;
          if(delta!=0||ok)Write(17,delta==0?1:delta);
          return;
       }
       if(!ok)return;
       switch(row){
         case 0:Connect(true);break;
         case 1:Go(Join);break;
         case 2:hp=0;buffer=4;Go(Local);break;
         case 4:OpenKeys();break;
         case 5:Launch.Config();Say("显示设置在下次启动时生效。");break;
         case 6:launch=-1;Write(1,-1);break;
       }
    }else if(screen==Join){
       if((press&256)!=0){Paste();return;}
       if((press&128)!=0&&code.Length>0){code=code.Substring(0,code.Length-1);row=0;}
       for(int j=0;j<=9;j++)if((press&(1<<(10+j)))!=0&&code.Length<20){code+=j.ToString();row=0;note="";}
       if(!ok)return;
       if(row==2){Go(Home,1);return;}
       if(row==0&&click){Paste();return;}
       if(code.Length==0){Say("请键入房号，或按 Ctrl + V 粘贴。");return;}
       Connect(false);
    }else if(screen==Waiting){if(ok)Reset("");}
    else if(row<3){
       if(row==0||row==2&&screen==Local){
         if(!locked&&(ok||delta!=0))OpenEdit(row==0?1:2);
         return;
       }
       if(delta==0){if(ok)row=Guest?3:row+1;return;}

       if(row==1&&!Guest){
          int slot=((hp==0?0:hp-1)+delta+8)%8;
          hp=slot==0?0:slot+1;
       }

       if(row==2&&screen==Team&&!Guest)buffer=(buffer+delta+9)%9;
    }else if(ok){
       if(row==4){Reset("");return;}
       if(screen==Local){
          Write(4,mine|(second<<12));Write(5,Session.ResolveHp(hp,2));
          launch=1;Write(1,1);
       }else if(Guest){
          locked=!locked;Say(locked?"已准备，等待房主开始。":"已取消准备。");
       }else if(CanStart){map.Launch=map.Revision;}
       else Say(map.Count<2?"请先邀请 Steam 好友加入房间。":"请等待所有好友准备。");
    }
 }
 void Draw(){
    if(seq>0&&Read(10)!=seq)return;
    using(var g=Graphics.FromImage(canvas))Paint(g);
    var data=canvas.LockBits(new Rectangle(0,0,640,480),ImageLockMode.ReadOnly,PixelFormat.Format32bppRgb);
    try{Marshal.Copy(data.Scan0,bytes,0,Pixels);}finally{canvas.UnlockBits(data);}
    seq++;v.WriteArray(128+(seq&1)*Pixels,bytes,0,Pixels);Thread.MemoryBarrier();Write(0,seq);
 }
 public int Run(bool test){
   check=test;
   surface=MemoryMappedFile.CreateNew(@"Local\LenMenu_"+id,128+2*Pixels);
   v=surface.CreateViewAccessor();Write(14,test?1:0);Write(2,Environment.TickCount);
   LoadKeys();PrepareArt();Draw();
   using(var game=Launch.Start(null,null,false,id,test)){
     int started=Environment.TickCount,painted=started,counter=started,phase=0,initialWidth=0;
     try{
       while(!game.HasExited){
          int now=Environment.TickCount;Write(2,now);
          if(test&&(uint)(now-started)>18000)throw new IOException("测试超时，菜单确认帧 "+Read(10));
          if(launch==0){
             try{
                Pump();
                if(launch==0){
                  if(Read(16)>0)windowWidth=Read(16);
                  int held=Read(8),press=Read(9);if(press!=0)Write(9,0);
                  if((held&15)!=(prior&15))repeat=now+360;
                  else if((held&15)!=0&&now-repeat>=0){press|=held&15;repeat=now+105;}
                  prior=held;
                  if(test&&Read(10)>0&&(uint)(now-counter)>=200){
                     counter=now;
                     if(phase==0){if(Link.Team(0x8764,4)!=0x4324||Link.Team(0x44,2)!=0||Link.Team(0x84,2)!=0x44)throw new IOException("ship encoding");canvas.Save("Home.png",ImageFormat.Png);File.WriteAllText("check.txt","drawn="+Read(10)+" rgb="+Read(15)+"\r\n");}
                     int[] keys={Down,Down,Down,Left,Right,Up,OK,OK,Right,Down,Left,Down,Right,Down,OK,Down,Right,Left,Down,OK,Left,Down,Right,Down,Right,Down,OK,Down,OK};
                     if(phase==3){initialWidth=windowWidth;canvas.Save("Size.png",ImageFormat.Png);}
                     if(phase==4)File.AppendAllText("check.txt","resize "+initialWidth+" -> "+windowWidth);
                     if(phase==5){File.AppendAllText("check.txt"," -> "+windowWidth+"\r\n");if(windowWidth!=initialWidth)throw new IOException("restore failed");}
                     if(phase==16&&(hp!=0||buffer!=4||Session.ResolveHp(hp,2)!=4||Session.ResolveHp(hp,3)!=6||Session.ResolveHp(hp,4)!=8||Session.ResolveHp(3,4)!=3))throw new IOException("defaults failed");
                     if(phase==17&&hp!=2)throw new IOException("manual HP failed");
                     if(phase==13)canvas.Save("Edit.png",ImageFormat.Png);
                     if(phase==28)canvas.Save("Team.png",ImageFormat.Png);
                     press=keys[phase++];
                  }
                  Input(press,test?-1:Read(6),test?-1:Read(7));
                  if(launch==0&&((uint)(now-painted)>55||press!=0)){Draw();painted=now;}
                }
             }catch(Exception ex){if(check)throw;Reset(ex.Message);}
          }else if(launch==2)Pump();
          if(test&&Read(11)>0){
            Thread.Sleep(2600);game.Refresh();
            File.AppendAllText("check.txt","codes="+Read(4).ToString("X")+" hp="+Read(5)+" "+Environment.NewLine);
            if(game.HasExited||!game.Responding||!Launch.TestWindow(game).Contains("1P - 2")||Read(4)!=(0x4d2|(0x653<<12))||Read(5)!=4)return 5;
            File.AppendAllText("check.txt",Launch.TestWindow(game)+"  team="+Read(4)+" hp="+Read(5));
            Launch.TestWindow(game,true);return game.WaitForExit(5500)?game.ExitCode:6;
          }
          Thread.Sleep(launch==2?1:launch==0?7:30);
       }
       if(test)return 7;
       if(launch==0&&game.ExitCode==0&&Read(13)==0)MessageBox.Show("游戏未能显示菜单。请确认已关闭其他天影战记联机窗口。");
       if(map!=null&&map.Error>0)MessageBox.Show("第 "+map.Error+" 帧失步，请核对游戏和联机版本。");
       else if(game.ExitCode!=0)MessageBox.Show(Launch.Result(game.ExitCode));
       return game.ExitCode;
     }finally{
       if(!game.HasExited){if(map!=null)map.Error=-1;Write(1,-1);if(test){Launch.TestWindow(game,true);if(!game.WaitForExit(3000))game.Kill();}else game.CloseMainWindow();}
     }
   }
 }
 [STAThread] public static int Main(string[] args){
   Environment.CurrentDirectory=AppDomain.CurrentDomain.BaseDirectory;
   bool check=args.Length==1&&args[0]=="--check";
   try{
     using(new FileStream("play.lock",FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None))
     using(var app=new Room()){
       if(args.Length==1&&args[0]=="--preview"){app.Previews();return 0;}
       return app.Run(check);
     }
   }catch(Exception e){
      if(check||args.Length>0)File.WriteAllText("check.txt",e.ToString());
      else MessageBox.Show(e.Message,"连缘天影战记");
      return 1;
   }
 }
}
