using System;
using System.Diagnostics;
using System.Windows.Forms;
using System.IO;
class Entry {
 [STAThread] static int Main(string[] args){
   try{
#if SOLO
     string name="LenPilot";
#else
     string name="LenCoop01";
#endif
     string dir=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,name);
     bool check=args.Length==1&&args[0]=="--check";
     using(var p=Process.Start(new ProcessStartInfo(Path.Combine(dir,"Start.exe"),check?"--check":""){WorkingDirectory=dir,UseShellExecute=false})){
       if(check){p.WaitForExit();return p.ExitCode;}return 0;
     }
   }catch(Exception e){MessageBox.Show(e.Message+"\n请完整解压到 Le01.exe 所在目录。","连缘无现里");return 1;}
 }
}
