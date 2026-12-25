using System;
using System.IO;
using System.Text;
using System.Security.Cryptography;
using System.Collections.Generic;
public static class LeBuild {
 public const string Hash="875639800EE6D8E8EC651F1D3E49148FB0AF0DC19CE7918F42E51966FA40C44A";
 // Only Le03 Chinese v1.20a. Original -> new linked executable in the mod's directory.
 static int[] site={0x4daef3,0x4d90c0,0x4f4dbf,0x4f53ef,0x4f46be,0x4f46af,0x4f46b7,0x4f45e4,0x4f0583,0x4da97a,0x4d8d9b,0x4f65f9,0x4f53f6,0x4e1f2b,0x4dabf7,0x4d9ee1,0x4da8a2,0x4e2141,0x4ef7b5,0x4f4e91,0x4da8e8,0x4f0c07,0x4f1bbe,0x4f623c,0x425e43,0x425e59,0x425e9d,0x425eee,0x4f5309,0x4e6328,0x4e6364,0x4e1fb6};
 static int[] target={0x4018a0,0x4df2c0,0x4e6280,0x4ec600,0x4e1db0,0x4e6ca0,0x48a670,0x4e2210,0x4dffa0,0x4f68b0,0x4fbfc0,0x4e5e70,0x4efc70,0x50df90,0x55d460,0x4d84f0,0x4f60d0,0x500060,0x4e0810,0x42ea80,0x558780,0x558780,0x558780,0x4257d0,0x51ec10,0x51ec10,0x51ec10,0x51ec10,0x4880c0,0x4e1780,0x4e18b0,0x50df90};
 static string[] names={"LeInput","LeCreate","LeMove","LeHit","LeDraw","LeShots","LeEffects","LeBomb","LeStage","LeWorld","LeSeed","LeReserve","LeReserveAim","LeAlpha","LeTitle","LeEnd","LeHud","LeBody","LePickup","LeBoss","LeLoaded","LeLoaded","LeLoaded","LeBoard","LeStar","LeStar","LeStar","LeStar","LeItems","LeAction","LeFlashTick","LeAlpha"};
 static void Put(byte[] b,int i,int x){Buffer.BlockCopy(BitConverter.GetBytes(x),0,b,i,4);}
 static int Read(byte[] b,int i){return BitConverter.ToInt32(b,i);}
 static void Name(byte[] b,int i,string s){Encoding.ASCII.GetBytes(s,0,s.Length,b,i);}
 public static string Digest(byte[] data){
    using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(data)).Replace("-","");
 }
 public static string Source(string root){
    string path=Path.Combine(root,"Le03.exe");
    string actual=Digest(File.ReadAllBytes(path));
    if(actual==Hash)return path;
    string backup=Path.Combine(root,@"LenWindow\Le03.original.exe");
    if(File.Exists(backup)&&actual==Digest(Image(backup,false,false,true)))return backup;
    throw new IOException("需要灵烈传汉化版 1.20a 原版 Le03.exe 或本项目的窗口版与原版备份。");
 }
 public static void Make(string root,string output,bool team=true,bool quiet=false){
    bool solo=File.Exists(Path.Combine(output,"solo.flag"));
    File.WriteAllBytes(Path.Combine(output,"Le03Coop.exe"),Image(Source(root),team&&!solo,!solo,false,quiet));
 }
 public static byte[] Image(string source,bool team,bool windowed,bool normal,bool quiet=false){
    var data=File.ReadAllBytes(source);
    if(Digest(data)!=Hash)throw new IOException("原版程序校验失败。");
    int pe=Read(data,60),opt=pe+24,header=0x2f8,rva=0xbe8000,file=data.Length;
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
    Buffer.BlockCopy(data,0x472954,data,file,80);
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
    int play=0x532be0-0x400c00,wait=0x4db389-0x400c00;
    if(data[play]!=0x55||data[play+1]!=0x8b||data[wait]!=0x7e||data[wait+1]!=3)throw new IOException("test timing");
    data[play]=0x31;data[play+1]=0xc0;data[play+2]=0xc3;
    data[wait]=0xeb;
    }
    if(normal)return data; // Only title/DPI and presentation hotkeys.
    // Block for assets during scene changes so no machine skips simulation ticks.
    foreach(int address in new[]{0x4d7cd5,0x4d8d57,0x4f0437}){
       int q=address-0x401000+0x400;
       if(data[q]!=0x6a||data[q+1]!=1)throw new IOException("load");
       data[q+1]=0;
    }
    // In multiplayer the runtime checks each drop once after all players.
    if(team){
       int guard=0x4ef364-0x400c00;
       if(data[guard]!=15||data[guard+1]!=0x8d||Read(data,guard+2)!=0x4efa5f-0x4ef36a)
          throw new IOException("drop loop");
       data[guard]=0x90;data[guard+1]=0xe9;
    }
    // The independent single-player test launcher respects the original display mode.
    if(windowed){
    int win=0x4dab80-0x400c00;
    data[win]=0xbe;Put(data,win+1,1);data[win+5]=0xeb;data[win+6]=0x2e;}
    return data;
 }
#if TEST
 public static void Main(string[] args){Make(".",".",args.Length!=0&&args[0]=="coop");}
#endif
}
