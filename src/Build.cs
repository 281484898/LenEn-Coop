using System;
using System.IO;
using System.Text;
using System.Security.Cryptography;
using System.Collections.Generic;
public static class LeBuild {
 public const string Hash="598752993ABDD13A25AC9D0E3A1A5F581F6A1E4D455E418EFC3CA0FF2944CF36";
 // Only Le01 Chinese v1.20a. Original -> new linked executable in the mod's directory.
 static int[] site={0x4c0e45,0x4bf1af,0x4d5e9f,0x4d61c5,0x4d5053,0x4d5128,0x4d5130,0x4d4f8b,0x4d0eca,0x4c09aa,0x4beec9,0x4c7122,0x4c7274,0x4c7a7f,0x4c0c07,0x4bff1b,0x4c08d2,0x4c6e14,0x4d05c5,0x4d5f7e,0x4c0918,0x4d148c,0x4d239d,0x4d699c,0x42bb5b,0x42bb71,0x42bbb2,0x42bbfe,0x4d60ca,0x4c8951,0x4c8990};
 static int[] target={0x401950,0x4c4e00,0x4c88b0,0x4cdf80,0x4c6c50,0x4c90d0,0x488390,0x4c6ee0,0x4c55b0,0x4d6ea0,0x4daf40,0x4ecdd0,0x4ecdd0,0x4ecdd0,0x53b0f0,0x4be640,0x4d6830,0x4deea0,0x4c5ab0,0x432820,0x536400,0x536400,0x536400,0x42b4e0,0x4fd780,0x4fd780,0x4fd780,0x4fd780,0x486560,0x4c6880,0x4c6980};
 static string[] names={"LeInput","LeCreate","LeMove","LeHit","LeDraw","LeShots","LeEffects","LeBomb","LeStage","LeWorld","LeSeed","LeAlpha","LeAlpha","LeAlpha","LeTitle","LeEnd","LeHud","LeBody","LePickup","LeBoss","LeLoaded","LeLoaded","LeLoaded","LeBoard","LeStar","LeStar","LeStar","LeStar","LeItems","LeAction","LeFlashTick"};
 static void Put(byte[] b,int i,int x){Buffer.BlockCopy(BitConverter.GetBytes(x),0,b,i,4);}
 static int Read(byte[] b,int i){return BitConverter.ToInt32(b,i);}
 static void Name(byte[] b,int i,string s){Encoding.ASCII.GetBytes(s,0,s.Length,b,i);}
 public static string Digest(byte[] data){
    using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(data)).Replace("-","");
 }
 public static string Source(string root){
    string path=Path.Combine(root,"Le01.exe");
    string actual=Digest(File.ReadAllBytes(path));
    if(actual==Hash)return path;
    string backup=Path.Combine(root,@"LenWindow\Le01.original.exe");
    if(File.Exists(backup)&&actual==Digest(Image(backup,false,false,true)))return backup;
    throw new IOException("需要无现里汉化版 1.20a 原版 Le01.exe 或本项目的窗口版与原版备份。");
 }
 public static void Make(string root,string output,bool team=true,bool quiet=false){
    bool solo=File.Exists(Path.Combine(output,"solo.flag"));
    File.WriteAllBytes(Path.Combine(output,"Le01Coop.exe"),Image(Source(root),team&&!solo,!solo,false,quiet));
 }
 public static byte[] Image(string source,bool team,bool windowed,bool normal,bool quiet=false){
    var data=File.ReadAllBytes(source);
    if(Digest(data)!=Hash)throw new IOException("原版程序校验失败。");
    int pe=Read(data,60),opt=pe+24,header=0x2f8,rva=0xba9000,file=data.Length;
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
    Buffer.BlockCopy(data,0x450950-0x3b7000+0x3b5600,data,file,80);
    Put(data,table,rva);Put(data,table+4,120);
    Put(data,file+80,rva+0x100);Put(data,file+92,rva+128);Put(data,file+96,rva+0x180);
    Name(data,file+128,normal?"LeWindow.dll":"LeCoop.dll");
    for(int j=0;j<(normal?2:names.Length);j++){
      int k=normal&&j==1?Array.IndexOf(names,"LeTitle"):j;
      int label=0x200+16*j,stub=0x500+16*j,slot=0x180+j*4;
      Put(data,file+0x100+j*4,rva+label);Put(data,file+slot,rva+label);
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
    int play=0x511730-0x400c00,wait=0x4c1336-0x400c00;
    if(data[play]!=0x55||data[play+1]!=0x8b||data[wait]!=0x7e||data[wait+1]!=3)throw new IOException("test timing");
    data[play]=0x31;data[play+1]=0xc0;data[play+2]=0xc3;
    data[wait]=0xeb;
    }
    if(normal)return data; // Only title/DPI and presentation hotkeys.
    // Block for assets during scene changes so no machine skips simulation ticks.
    foreach(int address in new[]{0x4bde25,0x4bee85,0x4d0d27}){
       int q=address-0x401000+0x400;
       if(data[q]!=0x6a||data[q+1]!=1)throw new IOException("load");
       data[q+1]=0;
    }
    // In multiplayer the runtime checks each drop once after all players.
    if(team){
       int guard=0x4d024d-0x400c00;
       if(data[guard]!=15||data[guard+1]!=0x8d||Read(data,guard+2)!=0x4d061a-0x4d0253)
          throw new IOException("drop loop");
       data[guard]=0x90;data[guard+1]=0xe9;
    }
    // The independent single-player test launcher respects the original display mode.
    if(windowed){
    int win=0x4c0b90-0x400c00;
    data[win]=0xbe;Put(data,win+1,1);data[win+5]=0xeb;data[win+6]=0x2e;}
    return data;
 }
#if TEST
 public static void Main(string[] args){Make(".",".",args.Length!=0&&args[0]=="coop");}
#endif
}
