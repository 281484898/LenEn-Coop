using System;
using System.IO.MemoryMappedFiles;
using System.Threading;
public sealed class Link:IDisposable {
    const int Slots=128, History=24, Header=96, Magic=0x35454c43;
    public const int MaxPacket=Header+8*History;
    readonly MemoryMappedFile map;
    readonly MemoryMappedViewAccessor v;
    public Link(string id,bool owner){
        string name=@"Local\LenCoop_"+id;
        map=owner?MemoryMappedFile.CreateNew(name,12288):MemoryMappedFile.OpenExisting(name);
        v=map.CreateViewAccessor();
    }
    public void Dispose(){v.Dispose();map.Dispose();}
    public int Role{get{return v.ReadInt32(0);}set{v.Write(0,value);}}
    public int Delay{get{return v.ReadInt32(4);}set{v.Write(4,value);}}
    public int Seed{get{return v.ReadInt32(8);}set{v.Write(8,value);}}
    public int Latest{get{return v.ReadInt32(12);}set{v.Write(12,value);}}
    public int Error{get{return v.ReadInt32(16);}set{v.Write(16,value);}}
    public int State{get{return v.ReadInt32(20);}set{v.Write(20,value);}}
    public int Stalls{get{return v.ReadInt32(24);}set{v.Write(24,value);}}
    public int Committed{get{return v.ReadInt32(28);}set{v.Write(28,value);}}
    public int Cmd{get{return v.ReadInt32(32);}set{v.Write(32,value);}}
    public int Select{get{return v.ReadInt32(36);}set{v.Write(36,value);}}
    public int Count{get{return v.ReadInt32(40);}set{v.Write(40,value);}}
    public int Running{get{return v.ReadInt32(44);}set{v.Write(44,value);}}
    public int BufferFrames{get{return v.ReadInt32(48);}set{v.Write(48,value);}}
    public int Lineup{get{return v.ReadInt32(52);}set{v.Write(52,value);}}
    public int Mask{get{return v.ReadInt32(56);}set{v.Write(56,value);}}
    public int Alive{get{return v.ReadInt32(60);}set{v.Write(60,value);}}
    public int Launch{get{return v.ReadInt32(64);}set{v.Write(64,value);}}
    public int Revision{get{return v.ReadInt32(68);}set{v.Write(68,value);}}
    public long Code{get{return v.ReadInt64(72);}set{v.Write(72,value);}}
    public long Room{get{return v.ReadInt64(80);}set{v.Write(80,value);}}
    public int Hp{get{return v.ReadInt32(92);}set{v.Write(92,value);}}
    // Five input rings occupy [1024,8704). Keep the loadout outside them.
    public byte[] Progress{
       get{byte[] data=new byte[280];v.ReadArray(9216,data,0,280);return data;}
       set{if(value.Length!=280)throw new ArgumentException();
         for(int i=0;i<128;i++)if(value[i]>1)throw new ArgumentException();
         for(int i=128;i<280;i+=2)if(BitConverter.ToUInt16(value,i)>9999)throw new ArgumentException();
         v.WriteArray(9216,value,0,280);v.Write(9212,280);}
    }
    // A triplet stores three one-based character indices. 0xfff delegates to
    // the original game for the host only. Each member owns a separate slot.
    public const int Native=4095,Ready=4096;
    public static bool Valid(int v,bool host){
        if(host&&v==Native)return true;
        if(v<1||v>4095)return false;
        int a=v&15,b=(v>>4)&15,c=v>>8;
        return a>=1&&a<=13&&b>=1&&b<=13&&c>=1&&c<=13&&a!=b&&a!=c&&b!=c;
    }
    public int Ship(int i){return v.ReadInt32(96+i*4);}
    public void Ship(int i,int code){if(i<0||i>=4||!Valid(code,i==0))throw new ArgumentException();v.Write(96+i*4,code);}
    // Retransmit the latest four cell decisions even when no new input
    // is committed. A late peer can be waiting inside native cell setup.
    void WriteEvents(byte[] b){
        Array.Clear(b,32,64);
        if(!Host)return;
        int last=v.ReadInt32(112);
        for(int i=0;i<4&&last>i;i++){
            int seq=last-i,k=9600+(seq&15)*16;
            if(v.ReadInt32(k)!=seq)continue;
            Thread.MemoryBarrier();
            for(int j=0;j<16;j+=4)Put(b,32+16*i+j,v.ReadInt32(k+j));
        }
    }
    void ReadEvents(byte[] b){
        if(Host)return;
        for(int i=3;i>=0;i--){
            int p=32+16*i,seq=BitConverter.ToInt32(b,p);
            if(seq<=0||seq>v.ReadInt32(116)+12)continue;
            int k=9600+(seq&15)*16;
            if(v.ReadInt32(k)>=seq)continue;
            for(int j=4;j<16;j+=4)v.Write(k+j,BitConverter.ToInt32(b,p+j));
            Thread.MemoryBarrier();v.Write(k,seq);
        }
    }
    public bool Host{get{return Role==1;}}
    public string Note{
        get{int n=v.ReadInt32(88);if(n<1||n>512)return "";var b=new byte[n];v.ReadArray(128,b,0,n);return System.Text.Encoding.UTF8.GetString(b);}
        set{var b=System.Text.Encoding.UTF8.GetBytes(value);int n=Math.Min(b.Length,512);v.WriteArray(128,b,0,n);v.Write(88,n);}
    }
    public void Init(int role,int count,int delay,int seed){
        if(role<1||role>count||count<2||count>4||delay<0||delay>8)throw new ArgumentException();
        Role=role;Count=count;Delay=delay;Seed=seed;
    }
    // Four single-writer input rings plus the host's ordered frame stream.
    static int Slot(int row,int n){return 1024+12*(row*Slots+(n&(Slots-1)));}
    void Store(int row,int n,int bits,int hash){
        int i=Slot(row,n);v.Write(i+4,bits);v.Write(i+8,hash);
        Thread.MemoryBarrier();v.Write(i,n);
    }
    public void Submit(int n,int bits,int hash){
        if(n!=Latest+1)throw new InvalidOperationException("Input gap");
        Store(Role-1,n,bits&255,hash);Latest=n;
    }
    public void Merge(){
        if(!Host)return;
        while(Committed<Latest&&Error==0){
            int n=Committed+1,hash=v.ReadInt32(Slot(0,n)+8),word=0;
            for(int j=0;j<Count;j++){
                int i=Slot(j,n);if(v.ReadInt32(i)!=n)return;
                Thread.MemoryBarrier();
                if(v.ReadInt32(i+8)!=hash){Error=n;return;}
                word|=(v.ReadInt32(i+4)&255)<<(j*8);
            }
            Store(4,n,word,hash);Committed=n;
        }
    }
    public bool Read(int n,out int bits){
        bits=0;
        if(n<1||n>Latest||Error!=0)return false;
        int i=Slot(4,n);if(v.ReadInt32(i)!=n)return false;
        Thread.MemoryBarrier();
        if(v.ReadInt32(i+8)!=v.ReadInt32(Slot(Role-1,n)+8)){Error=n;return false;}
        bits=v.ReadInt32(i+4);return true;
    }
    static void Put(byte[] b,int p,int x){
        b[p]=(byte)x;b[p+1]=(byte)(x>>8);b[p+2]=(byte)(x>>16);b[p+3]=(byte)(x>>24);
    }
    public int Outgoing{get{return Host?Committed:Latest;}}
    public int WritePacket(byte[] b,ulong room,long nonce){
        int end=Outgoing,row=Host?4:Role-1,count=Math.Min(end,History);
        Put(b,0,Magic);Put(b,4,(int)room);Put(b,8,(int)(room>>32));Put(b,12,(int)nonce);Put(b,16,(int)(nonce>>32));
        Put(b,20,end);Put(b,24,Error);Put(b,28,Role);WriteEvents(b);
        for(int k=0;k<count;k++){
            int i=Slot(row,end-k);if(v.ReadInt32(i)!=end-k)return 0;
            Thread.MemoryBarrier();Put(b,Header+8*k,v.ReadInt32(i+4));Put(b,Header+8*k+4,v.ReadInt32(i+8));
        }
        return Header+8*count;
    }
    public bool Receive(byte[] b,int size,ulong room,long nonce,int role){
        if(size<Header||size>b.Length||size>MaxPacket||BitConverter.ToInt32(b,0)!=Magic||
           BitConverter.ToUInt64(b,4)!=room||BitConverter.ToInt64(b,12)!=nonce||
           role<1||role>Count||role==Role||(!Host&&role!=1)||BitConverter.ToInt32(b,28)!=role)return false;
        int end=BitConverter.ToInt32(b,20),here=Latest;
        if(end<0||end>here+16||end<here-32||size!=Header+8*Math.Min(end,History))return false;
        ReadEvents(b);
        int err=BitConverter.ToInt32(b,24);
        if(err!=0&&Error==0)Error=err;
        int row=Host?role-1:4;
        for(int k=0;k<Math.Min(end,History);k++){
            int n=end-k;if(v.ReadInt32(Slot(row,n))==n)continue;
            int p=Header+8*k;
            Store(row,n,BitConverter.ToInt32(b,p),BitConverter.ToInt32(b,p+4));
        }
        if(!Host&&end>Committed)Committed=end;
        return true;
    }
    public static int Team(int lineup,int count){
        if(count<2||count>4)return 0;
        int team=0;
        for(int i=0;i<count;i++){
            int p=(lineup>>(4*i))&15;
            if(p<1||p>8||(i!=0&&p<=4))return 0;
            team|=((p-1)%4+1)<<(4*i);
        }
        return team;
    }
}
