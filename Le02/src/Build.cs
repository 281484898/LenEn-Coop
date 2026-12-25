using System;
using System.IO;
using System.Text;
using System.Security.Cryptography;
using System.Collections.Generic;
public static class LeBuild {
 public const string Hash="22BBA60F6250F95437C08CDCF1E1114EA16AA1537F26C4334F1A699DC37CB8C9";
 // Only Le02 Chinese v1.20a. Original -> new linked executable in the mod's directory.
 static int[] site={0x4b4b35,0x4b2ebf,0x4cb00b,0x4cb338,0x4ca99f,0x4caa74,0x4caa7c,0x4ca8d7,0x4c5ee2,0x4b469a,0x4b2bd9,0x4bc445,0x4bbc1c,0x4bb5bb,0x4b48f7,0x4b3c0b,0x4b45c2,0x4bae24,0x4c55e8,0x4cb0ee,0x4b4608,0x4c64a1,0x4c73dd,0x4cbb0c,0x42498b,0x4249a1,0x4249e2,0x424a2e,0x4cb255,0x4bd7f1,0x4bd830,0x4bc807};
 static int[] target={0x401940,0x4b8d00,0x4bd750,0x4c2d50,0x4bac60,0x4bdf70,0x479730,0x4baef0,0x4b9650,0x4cc090,0x4d04d0,0x4e2420,0x4e2420,0x4e2420,0x530400,0x4b2340,0x4cb9a0,0x4d44e0,0x4b9b70,0x42bbe0,0x52b700,0x52b700,0x52b700,0x424310,0x4f2db0,0x4f2db0,0x4f2db0,0x4f2db0,0x477900,0x4ba820,0x4ba920,0x4e2420};
 static string[] names={"LeInput","LeCreate","LeMove","LeHit","LeDraw","LeShots","LeEffects","LeBomb","LeStage","LeWorld","LeSeed","LeAlpha","LeAlpha","LeAlpha","LeTitle","LeEnd","LeHud","LeBody","LePickup","LeBoss","LeLoaded","LeLoaded","LeLoaded","LeBoard","LeStar","LeStar","LeStar","LeStar","LeItems","LeAction","LeFlashTick","LeAlpha"};
 static void Put(byte[] b,int i,int x){Buffer.BlockCopy(BitConverter.GetBytes(x),0,b,i,4);}
 static int Read(byte[] b,int i){return BitConverter.ToInt32(b,i);}
 static void Name(byte[] b,int i,string s){Encoding.ASCII.GetBytes(s,0,s.Length,b,i);}
 public static string Digest(byte[] data){
    using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(data)).Replace("-","");
 }
 public static string Source(string root){
    string path=Path.Combine(root,"Le02.exe");
    string actual=Digest(File.ReadAllBytes(path));
    if(actual==Hash)return path;
    string backup=Path.Combine(root,@"LenWindow\Le02.original.exe");
    if(File.Exists(backup)&&actual==Digest(Image(backup,false,false,true)))return backup;
    throw new IOException("需要蛇丛剑汉化版 1.20a 原版 Le02.exe 或本项目的窗口版与原版备份。");
 }
 public static void Make(string root,string output,bool team=true,bool quiet=false){
    bool solo=File.Exists(Path.Combine(output,"solo.flag"));
    File.WriteAllBytes(Path.Combine(output,"Le02Coop.exe"),Image(Source(root),team&&!solo,!solo,false,quiet));
 }
 public static byte[] Image(string source,bool team,bool windowed,bool normal,bool quiet=false){
    var data=File.ReadAllBytes(source);
    if(Digest(data)!=Hash)throw new IOException("原版程序校验失败。");
    int pe=Read(data,60),opt=pe+24,header=0x2f8,rva=0xb92000,file=data.Length;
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
    Buffer.BlockCopy(data,0x443eac,data,file,80);
    Put(data,table,rva);Put(data,table+4,120);
    Put(data,file+80,rva+0xf8);Put(data,file+92,rva+128);Put(data,file+96,rva+0x17c);
    Name(data,file+128,normal?"LeWindow.dll":"LeCoop.dll");
    for(int j=0;j<(normal?2:names.Length);j++){
      int k=normal&&j==1?Array.IndexOf(names,"LeTitle"):j;
      int label=0x200+16*j,stub=0x500+16*j,slot=0x17c+j*4;
      Put(data,file+0xf8+j*4,rva+label);Put(data,file+slot,rva+label);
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
    // No sound playback in the hash-checked test copy. Keep native resource
    // loading / handles and input timing. Only omit the frame limiter sleep.
    int play=0x506d60-0x400c00,wait=0x4b5026-0x400c00;
    if(data[play]!=0x55||data[play+1]!=0x8b||data[wait]!=0x7e||data[wait+1]!=3)throw new IOException("test timing");
    data[play]=0x31;data[play+1]=0xc0;data[play+2]=0xc3;
    data[wait]=0xeb;
    }
    if(normal)return data; // Only title/DPI and presentation hotkeys.
    // Block for assets during scene changes so no machine skips simulation ticks.
    foreach(int address in new[]{0x4b1b25,0x4b2b95,0x4c5d47}){
       int q=address-0x401000+0x400;
       if(data[q]!=0x6a||data[q+1]!=1)throw new IOException("load");
       data[q+1]=0;
    }
    // In multiplayer the runtime checks each drop once after all players.
    if(team){
       int guard=0x4c5270-0x400c00;
       if(data[guard]!=15||data[guard+1]!=0x8d||Read(data,guard+2)!=0x4c563d-0x4c5276)
          throw new IOException("drop loop");
       data[guard]=0x90;data[guard+1]=0xe9;
    }
    // The independent single-player test launcher respects the original display mode.
    if(windowed){
    int win=0x4b4880-0x400c00;
    data[win]=0xbe;Put(data,win+1,1);data[win+5]=0xeb;data[win+6]=0x2e;}
    return data;
 }
#if TEST
 public static void Main(string[] args){Make(".",".",args.Length!=0&&args[0]=="coop");}
#endif
}
