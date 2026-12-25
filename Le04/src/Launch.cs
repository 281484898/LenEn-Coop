using System;
using System.IO;
using System.Diagnostics;
using System.Windows.Forms;
using System.Threading;

static class Launch {
 public static readonly string Root=Directory.GetParent(AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\')).FullName;
 const string Save=@"save_dat\save_Le04_1_20a.led";
 static void Mirror(string src,string dst){
   Directory.CreateDirectory(dst);
   foreach(string f in Directory.GetFiles(src)){
     var g=Path.Combine(dst,Path.GetFileName(f));
     if(!File.Exists(g)||File.GetLastWriteTimeUtc(f)!=File.GetLastWriteTimeUtc(g)||new FileInfo(g).Length!=new FileInfo(f).Length)File.Copy(f,g,true);
   }
   foreach(string d in Directory.GetDirectories(src))Mirror(d,Path.Combine(dst,Path.GetFileName(d)));
 }
 public static void Config(){
    Process.Start(new ProcessStartInfo(Path.Combine(Root,"le04_config.exe")){WorkingDirectory=Root,UseShellExecute=false});
 }
 public static string Profile="fresh";
 // Only the native equipment fields are shared when full profiles differ.
 public static byte[] Loadout(bool shared){
    var data=new byte[280];
    if(shared)return data;
    data[0]=1;
    if(Profile!="fresh"){
       byte[] save=File.ReadAllBytes(Path.Combine("Game",Save));
       if(save.Length!=0xa5a7f0)throw new IOException("天影战记存档长度不符。");
       Buffer.BlockCopy(save,0x88181c,data,2,278);
    }
    return data;
 }
 public static Process Start(string room,string local,bool solo,string menu=null,bool quiet=false){
    string dir=Path.GetFullPath("Game");
    Directory.CreateDirectory(dir);
    Directory.CreateDirectory(@"Game\save_dat");Directory.CreateDirectory(@"Game\replay_dat");
    if(!solo){
      string prior=Path.Combine(dir,Save);
      if(File.Exists(prior)){
        string backup=Path.Combine(dir,"LastSession.led");
        File.Copy(prior,backup,true);
      }
    }
    if(solo)File.WriteAllText(@"Game\solo.flag","");
    LeBuild.Make(Root,dir,true,quiet);
    // Le04 also checks for the original filename under its working directory.
    File.Copy(LeBuild.Source(Root),Path.Combine(dir,"Le04.exe"),true);
    File.Copy("LeCoop.dll",@"Game\LeCoop.dll",true);
    foreach(string name in new[]{"text_img","text_dat"})Mirror(Path.Combine(Root,name),Path.Combine(dir,name));
    string dat=Path.Combine(Root,"dat.led"),to=Path.Combine(dir,"dat.led");
    if(!File.Exists(to)||File.GetLastWriteTimeUtc(dat)!=File.GetLastWriteTimeUtc(to)||new FileInfo(dat).Length!=new FileInfo(to).Length)File.Copy(dat,to,true);
    foreach(string item in new[]{Save,@"save_dat\save_config_04_1_10.led"}){
       string from=Path.Combine(Root,item),dest=Path.Combine(dir,item);
       if(File.Exists(from)&&(!solo||item!=Save||!File.Exists(dest)))File.Copy(from,dest,true);
    }
    if(!solo && File.Exists(Path.Combine(Root,Save)))
       Profile=LeBuild.Digest(File.ReadAllBytes(Path.Combine(dir,Save)));
    var si=new ProcessStartInfo(Path.Combine(dir,"Le04Coop.exe")){WorkingDirectory=dir,UseShellExecute=false};
    foreach(string s in new[]{"LEN_LOCAL","LEN_ROOM","LEN_PILOT","LEN_MENU"})si.EnvironmentVariables.Remove(s);
    si.EnvironmentVariables.Remove("LEN_CHECK");
    if(quiet){
       si.EnvironmentVariables["LEN_CHECK"]="1";
       si.WindowStyle=ProcessWindowStyle.Hidden;
    }
    si.EnvironmentVariables.Remove("LEN_FRESH");
    if(!solo&&Profile=="fresh")si.EnvironmentVariables["LEN_FRESH"]="1";
    if(menu!=null)si.EnvironmentVariables["LEN_MENU"]=menu;
    if(local!=null)si.EnvironmentVariables["LEN_LOCAL"]=local;
    if(room!=null)si.EnvironmentVariables["LEN_ROOM"]=@"Local\LenCoop_"+room;
    string pilot=Path.Combine(Root,@"LenPilot04\LePilot.dll");
    if(File.Exists(pilot)){
       si.EnvironmentVariables["LEN_PILOT"]=pilot;
       string config=Path.Combine(Root,@"LenPilot04\Pilot.ini");
       if(File.Exists(config))File.Copy(config,Path.Combine(dir,"Pilot.ini"),true);
    }else if(solo)throw new IOException("缺少 LenPilot04\\LePilot.dll，请重新解压。");
    return Process.Start(si);
 }
 public static string Result(int code){
    switch(code){
      case 0:return "游戏已结束。";
      case 28:return "房间界面超时，请重新打开联机入口。";
      case 29:return "无法找到游戏窗口。";
      case 27:return "可选模块加载失败，请检查解压是否完整及安装路径长度。";
      case 25:return "队友退出或 45 秒内没有收到同步帧，请重新组队。";
      case 26:return "战斗数据不同步，请核对游戏和联机版本。";
      default:return "游戏退出，错误码 0x"+code.ToString("X8")+"。请核对游戏目录和版本。";
    }
 }
 // Process.MainWindowHandle excludes hidden windows. Inspect our test child only.
 delegate bool Visit(IntPtr h,IntPtr arg);
 [System.Runtime.InteropServices.DllImport("user32.dll")] static extern bool EnumWindows(Visit visit,IntPtr arg);
 [System.Runtime.InteropServices.DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h,out int pid);
 [System.Runtime.InteropServices.DllImport("user32.dll",CharSet=System.Runtime.InteropServices.CharSet.Unicode)] static extern int GetWindowText(IntPtr h,System.Text.StringBuilder text,int count);
 [System.Runtime.InteropServices.DllImport("user32.dll")] static extern bool PostMessage(IntPtr h,int message,IntPtr w,IntPtr l);
 public static string TestWindow(Process p,bool close=false){
    string title="";int id=p.Id;
    EnumWindows(delegate(IntPtr h,IntPtr unused){
       int owner;GetWindowThreadProcessId(h,out owner);if(owner!=id)return true;
       var buf=new System.Text.StringBuilder(256);GetWindowText(h,buf,256);
       if(!buf.ToString().Contains("Len"))return true;
       title=buf.ToString();if(close)PostMessage(h,16,IntPtr.Zero,IntPtr.Zero);
       return false;
    },IntPtr.Zero);
    return title;
 }
 public static int Smoke(bool solo){
   using(Process p=Start(null,solo?"1,1,2":"2,3281697,4",solo,null,true)){
     try{
     string marker=solo?"LenPilot04":"LenCoop";int time=Environment.TickCount;
     while(!p.HasExited&&(uint)(Environment.TickCount-time)<22000){Thread.Sleep(300);p.Refresh();if(p.HasExited)return 1;if(TestWindow(p).Contains(marker))break;}
     if(p.HasExited||!TestWindow(p).Contains(marker))return 1;
     Thread.Sleep(3500);p.Refresh();if(p.HasExited||!p.Responding)return 2;
     File.WriteAllText("check.txt",TestWindow(p));
     TestWindow(p,true);return p.WaitForExit(6000)?p.ExitCode:3;
     }finally{if(!p.HasExited){TestWindow(p,true);if(!p.WaitForExit(3000))p.Kill();}}
   }
 }
#if SOLO
 [STAThread] static int Main(string[] args){
   Environment.CurrentDirectory=AppDomain.CurrentDomain.BaseDirectory;
   try{
     using(new FileStream("play.lock",FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None)){
       if(args.Length==1&&args[0]=="--check")return Smoke(true);
       using(Process p=Start(null,"1,1,2",true)){p.WaitForExit();if(p.ExitCode!=0)MessageBox.Show(Result(p.ExitCode));return p.ExitCode;}
     }
   }catch(Exception e){MessageBox.Show(e.Message,"天影战记 · 走位测试");return 1;}
 }
#endif
}
