using System;
using System.IO;
using System.Text;
using System.Security.Cryptography;
using System.Collections.Generic;
public static class LeBuild {
 public const string Hash="E128EBEE63CC5CF5DDE1CCC3193228C5D46642A14A24DFF3088BBFDCEC4D0E65";
 // Only Le04 Chinese v1.20f. Original -> new linked executable in the mod's directory.
 static int[] site={0x616049,0x615cf2,0x612243,0x614dc9,0x6128ab,0x64aa50,0x614399,0x649332,0x651ffb,0x6526ab,0x650e2f,0x625361,0x6253ca,0x625559,0x6255eb,0x625670,0x6256c3,0x6258d2,0x6258e1,0x625bb2,0x625d85,0x625e6f,0x625f65,0x62a38e,0x6524e0,0x6520e5,0x650911,0x65282f,0x614db2,0x65388a,0x615ba4,0x614aff,0x5a0ae4,0x5a0bcf,0x612ee8,0x63fa01,0x64ae71,0x6402fc,0x63f4e0,0x652034,0x65208e,0x650e12,0x650e20,0x650e28};
 static int[] target={0x407220,0x6cfee0,0x6a2850,0x6542d0,0x61d710,0x61fff0,0x611760,0x621d50,0x62a2d0,0x643a00,0x6252c0,0x67ef60,0x67ef60,0x67ef60,0x67ef60,0x67ef60,0x67ef60,0x67ef60,0x67ef60,0x67ef60,0x67ef60,0x67ef60,0x67ef60,0x623070,0x5a0530,0x44bd70,0x625fb0,0x63ed40,0x612040,0x64f630,0x404300,0x612040,0x40d9f0,0x40d9f0,0x63fe20,0x63fe20,0x63fe20,0x641830,0x6a1e50,0x5d3f90,0x6390e0,0x629080,0x62b310,0x5a33a0};
 static string[] names={"LeInput","LeTitle","LeSeed","LeWorld","LeCreate","LeStage","LeEnd","LePickup","LeMove","LeHit","LeDraw","LeAlpha","LeAlpha","LeAlpha","LeAlpha","LeAlpha","LeAlpha","LeAlpha","LeAlpha","LeAlpha","LeAlpha","LeAlpha","LeAlpha","LeAction","LeItems","LeBoss","LeBomb","LeRoute","LeConstruct","LeScene","LeLoad","LeConstruct","LeAim","LeAim","LeCell","LeCell","LeCell","LeEvents","LeFork","LeEnemies","LeLock","LeFx","LeFire","LeAux"};
 static void Put(byte[] b,int i,int x){Buffer.BlockCopy(BitConverter.GetBytes(x),0,b,i,4);}
 static int Read(byte[] b,int i){return BitConverter.ToInt32(b,i);}
 static void Name(byte[] b,int i,string s){Encoding.ASCII.GetBytes(s,0,s.Length,b,i);}
 public static string Digest(byte[] data){
    using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(data)).Replace("-","");
 }
 public static string Source(string root){
    string path=Path.Combine(root,"Le04.exe");
    string actual=Digest(File.ReadAllBytes(path));
    if(actual==Hash)return path;
    string backup=Path.Combine(root,@"LenWindow\Le04.original.exe");
    if(File.Exists(backup)&&actual==Digest(Image(backup,false,false,true)))return backup;
    throw new IOException("需要天影战记汉化版 1.20f 原版 Le04.exe 或本项目的窗口版与原版备份。");
 }
 public static void Make(string root,string output,bool team=true,bool quiet=false){
    bool solo=File.Exists(Path.Combine(output,"solo.flag"));
    File.WriteAllBytes(Path.Combine(output,"Le04Coop.exe"),Image(Source(root),team&&!solo,!solo,false,quiet));
 }
 public static byte[] Image(string source,bool team,bool windowed,bool normal,bool quiet=false){
    var data=File.ReadAllBytes(source);
    if(Digest(data)!=Hash)throw new IOException("原版程序校验失败。");
    int pe=Read(data,60),opt=pe+24,header=0x300,rva=0x2c34000,file=data.Length;
    Array.Resize(ref data,file+0x800);
    data[pe+6]=8;
    Name(data,header,".lecoop");
    Put(data,header+8,0x400);Put(data,header+12,rva);
    Put(data,header+16,0x400);Put(data,header+20,file);
    Put(data,header+36,unchecked((int)0xc0000040));Put(data,opt+56,rva+0x2000);
    header+=40;Name(data,header,".leplay");Put(data,header+8,0x400);Put(data,header+12,rva+0x1000);
    Put(data,header+16,0x400);Put(data,header+20,file+0x400);Put(data,header+36,0x60000020);
    Put(data,opt+64,0);
    int table=opt+104;
    // Original four imports followed by the game-specific local runtime.
    Buffer.BlockCopy(data,0x5f7f38,data,file,80);
    Put(data,table,rva);Put(data,table+4,120);
    Put(data,file+80,rva+0xf8);Put(data,file+92,rva+128);Put(data,file+96,rva+0x17c);
    Name(data,file+128,normal?"LeWindow.dll":"LeCoop.dll");
    var symbols=new Dictionary<string,int>();
    for(int j=0;j<(normal?2:names.Length);j++){
      int k=normal&&j==1?Array.IndexOf(names,"LeTitle"):j;
      int id;if(!symbols.TryGetValue(names[k],out id)){id=symbols.Count;if(id>=32)throw new IOException(names[k]);symbols.Add(names[k],id);}
      int label=0x200+16*id,stub=0x500+16*id,slot=0x17c+id*4;
      Put(data,file+0xf8+id*4,rva+label);Put(data,file+slot,rva+label);
      Name(data,file+label+2,names[k]);
      // Position-independent x86 import call, with the game's this pointer in ECX.
      int o=file+stub;
      data[o]=0xe8;data[o+5]=0x5a;data[o+6]=0xff;data[o+7]=0xa2;Put(data,o+8,slot-stub-0xc00-5);
      int q=site[k]-0x401000+0x400;
      if(data[q]!=0xe8||site[k]+5+Read(data,q+1)!=target[k])throw new IOException(names[k]);
      Put(data,q+1,0x400000+rva+stub+0xc00-site[k]-5);
    }
#if TEST || QUIETQA
    quiet=true;
#endif
    if(quiet){
     int play=0x6a7970-0x400c00;data[play]=0x31;data[play+1]=0xc0;data[play+2]=0xc3;data[0x67e470-0x400c00]=0xc3;

    }
    if(windowed||quiet){int i=0x615c7b-0x400c00;data[i]=0xbe;Put(data,i+1,1);data[i+5]=0xeb;data[i+6]=0x2e;}
    if(team||quiet){int q=0x6a1510-0x400c00;data[q+3]=0x31;data[q+4]=0xc0;data[q+5]=0x90;}
    return data;
 }
#if TEST
 public static void Main(string[] args){Make(".",".",args.Length!=0&&args[0]=="coop");}
#endif
}
