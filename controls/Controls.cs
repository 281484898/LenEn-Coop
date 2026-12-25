using System;
using System.IO;
using System.Text;
using System.Drawing;
using System.Windows.Forms;
using System.Drawing.Imaging;
using System.IO.MemoryMappedFiles;

sealed partial class Room {
 const int ControlsPage=5;
 const string ControlsFile="Controls.ini";
 // Eight slots in wire order: down, left, right, up, fire, bomb, pause, focus.
 static readonly int[] Order={3,0,1,2,4,5,7,6};
 static readonly string[] ActionNames={"上移","下移","左移","右移","射擊 / 確認","雷 / 取消","低速移動","暫停"};
 static readonly string[] PadNames={"—","A","B","X","Y","LB","RB","Back","Start","LS","RS","LT","RT"};
 static readonly string[] Arrows={"↓","←","→","↑"};
 sealed class Layout {
   public byte[] data=new byte[40];
   public Layout(){Reset(0);Reset(1);}
   public Layout Copy(){var l=new Layout();l.data=(byte[])data.Clone();return l;}
   public void Reset(int seat){
     byte[] keys=seat==0?new byte[]{0,1,40,37,39,38,90,88,27,16}:new byte[]{1,0,83,65,68,87,74,76,0,75};
     Array.Copy(keys,0,data,20*seat,10);PadDefaults(seat);
   }
   public void PadDefaults(int seat){
     byte[] buttons={45,46,47,48,1,2,8,3};
     if(data[20*seat+1]>4)buttons[6]=4;
     if(seat==1)buttons[6]=0;
     Array.Copy(buttons,0,data,20*seat+10,8);
   }
   public void Assign(int seat,int col,int action,byte code){
     int start=20*seat+2+col*8,pos=start+action;
     if(code!=0)for(int i=start;i<start+8;i++){
       if(i==pos)continue;
       if(data[i]==code)data[i]=data[pos];
       else if(col==0&&data[i]==16&&(code==160||code==161))data[i]=(byte)(321-code);
       else if(col==1&&data[i]>=45&&data[i]<=48){
         // Preserve the other half of a default hat + left-stick pair.
         if(data[i]-12==code)data[i]=(byte)(code+4);
         else if(data[i]-8==code)data[i]=(byte)(code-4);
       }
     }
     data[pos]=code;
     data[seat*20]=1;
   }
   public string Encode(){
     var s=new StringBuilder();
     for(int seat=0;seat<2;seat++){
       int a=seat*20;
       s.AppendLine("[Player"+(seat+1)+"]");
       s.AppendLine("Custom="+data[a]);s.AppendLine("Device="+data[a+1]);
       for(int c=0;c<2;c++){
         s.Append(c==0?"Keyboard=":"Controller=");
         for(int i=0;i<8;i++){if(i!=0)s.Append(',');s.Append(data[a+2+c*8+i]);}
         s.AppendLine();
       }
     }
     return s.ToString();
   }
   public static Layout Parse(string text){
     var result=new Layout();int p=0;
     var lines=text.Split(new[]{'\r','\n'},StringSplitOptions.RemoveEmptyEntries);
     if(lines.Length!=10)throw new FormatException();
     for(int seat=0;seat<2;seat++){
       int a=seat*20;
       if(lines[p++]!="[Player"+(seat+1)+"]")throw new FormatException();
       foreach(string prefix in new[]{"Custom=","Device=","Keyboard=","Controller="}){
         string line=lines[p++];
         if(!line.StartsWith(prefix,StringComparison.Ordinal))throw new FormatException();
         var values=line.Substring(prefix.Length).Split(',');
         int at=prefix=="Custom="?0:prefix=="Device="?1:prefix=="Keyboard="?2:10;
         if(values.Length!=(at<2?1:8))throw new FormatException();
         for(int i=0;i<values.Length;i++){
           byte b=Byte.Parse(values[i]);
           if(b>(at==0?1:at==1?20:at==2?254:48))throw new FormatException();
           result.data[a+at+i]=b;
         }
       }
     }
     result.data[20]=1;result.data[28]=result.data[36]=0;
     return result;
   }
 }
 Layout savedLayout=new Layout(),draftKeys;
 int seatIndex,column,capture,captureTime;
 int BaseIndex{get{return seatIndex*20;}}
 int Device{get{return draftKeys.data[BaseIndex+1];}}
 bool Native{get{return draftKeys.data[BaseIndex]==0;}}
 bool PauseLocked{get{return row==9&&seatIndex==1;}}
 void PublishKeys(){v.WriteArray(18*4,savedLayout.data,0,40);}
 void LoadKeys(){
   try{if(File.Exists(ControlsFile))savedLayout=Layout.Parse(File.ReadAllText(ControlsFile));}
   catch(Exception){Say("鍵位檔案無法讀取，已暫用預設操作。");}
   PublishKeys();
 }
 void OpenKeys(){
   Go(ControlsPage);draftKeys=savedLayout.Copy();seatIndex=column=capture=0;
   Write(28,Device);Write(12,1);
 }
 void CloseKeys(){
   capture=0;Write(29,0);Write(28,0);Write(12,0);Go(Home,4);
 }
 void SaveKeys(){
   try{
     if(draftKeys.data[1]!=0&&draftKeys.data[1]==draftKeys.data[21]){
       Say("兩人選用了同一控制器，請將其中一台改為停用或其他裝置。");return;
     }
     string path=Path.GetFullPath(ControlsFile),tmp=path+".tmp";
     File.WriteAllText(tmp,draftKeys.Encode(),Encoding.ASCII);
     if(File.Exists(path))File.Replace(tmp,path,null);else File.Move(tmp,path);
     savedLayout=draftKeys.Copy();PublishKeys();CloseKeys();Say("鍵位已儲存，從本次出擊開始生效。");
   }catch(Exception){Say("無法儲存，請檢查資料夾寫入權限。");}
 }
 static string DeviceName(int d){
   return d==0?"停用":d<=4?"XInput "+d:"WinMM "+(d-4);
 }
 static string KeyName(int k){
   if(k==0)return "—";
   if(k>=48&&k<=57)return ((char)k).ToString();
   if(k>=96&&k<=105)return "Num "+(k-96);
   switch(k){
     case 37:return "←";case 38:return "↑";case 39:return "→";case 40:return "↓";
     case 16:return "Shift";case 27:return "Esc";case 13:return "Enter";
     case 160:return "左 Shift";case 161:return "右 Shift";
     case 162:return "左 Ctrl";case 163:return "右 Ctrl";case 164:return "左 Alt";case 165:return "右 Alt";
     case 186:return ";";case 187:return "=";case 188:return ",";case 189:return "-";
     case 190:return ".";case 191:return "/";case 192:return "~";case 219:return "[";
     case 220:return "\\";case 221:return "]";case 222:return "'";
     default:return ((Keys)k).ToString();
   }
 }
 static string ButtonName(int k,int d){
   if(k==0)return "—";
   if(k<33)return d<=4&&k<PadNames.Length?PadNames[k]:"按鈕 "+k;
   return (k<=36?"十字 ":k<=40?"左桿 ":k<=44?"右桿 ":"十字 / 左桿 ")+Arrows[(k-33)%4];
 }
 string SeatSummary(){
   return "1P  "+(savedLayout.data[0]==0?"原版操作":"自訂操作")+"     /     2P  "+(savedLayout.data[21]==0?"鍵盤":"鍵盤 + "+DeviceName(savedLayout.data[21]));
 }
 void NextDevice(int dir){
   int old=Device,next=(old+21+dir)%21;
   draftKeys.data[BaseIndex+1]=(byte)next;
   draftKeys.data[BaseIndex]=1;
   if(next!=0&&(old>4)!=(next>4))draftKeys.PadDefaults(seatIndex);
   if(seatIndex==1&&next!=0&&draftKeys.data[0]==0){
     draftKeys.data[0]=1;draftKeys.data[1]=0;
     Say("已將手柄交給同機 2P，1P 暫用鍵盤，可另選手柄。");
   }
   if(next!=0&&draftKeys.data[21-BaseIndex]==next)Say("兩人不可共用同一控制器，請調整另一席裝置。");
   Write(28,next);
 }
 static int ControlY(int r){return r==0?65:r==1?101:r==10?391:155+30*(r-2);}
 void BeginCapture(){
   if(PauseLocked){Say("暫停僅由房主或同機 1P 操作。");return;}
   if(column==1&&Device==0){Say("請先在控制器一欄選擇裝置。");return;}
   capture=column+1;captureTime=Environment.TickCount;note="";
   Write(30,0);Write(29,capture);
 }
 void CaptureResult(){
   int code=Read(30);
   if(code==0&&(uint)(Environment.TickCount-captureTime)<12000)return;
   Write(29,0);capture=0;repeat=Environment.TickCount+360;
   if(code<=0){Say(code==0?"等候逾時，未變更。":"已取消此次綁定。");return;}
   if(column==0&&(code==118||code==119)){Say("F7 和 F8 保留給窗口調整。");return;}
   int action=Order[row-2];
   draftKeys.Assign(seatIndex,column,action,(byte)code);
   if(column==0&&draftKeys.data[0]==1&&Array.IndexOf(draftKeys.data,(byte)code,22-BaseIndex,8)>=0){
     Say("此鍵也分配給另一名玩家，同機遊玩時會同時操作兩人。");return;
   }
   Say(ActionNames[row-2]+"  →  "+(column==0?KeyName(code):ButtonName(code,Device)));
 }
 void KeyInput(int press,int x,int y){
   if(capture!=0){CaptureResult();return;}
   bool click=(press&Mouse)!=0;
   if((press&Back)!=0){CloseKeys();return;}
   if(click){
     if(x<34||x>606)return;
     int hit=-1;
     for(int i=0;i<=10;i++)if(Math.Abs(y-ControlY(i))<=15)hit=i;
     if(hit<0)return;
     row=hit;
     if(row==10)column=x<226?0:x<414?1:2;
     else if(row>=2){if(x<218)return;column=x<405?0:1;}
     else column=0;
   }
   if((press&(Up|Down))!=0){row=(row+((press&Up)!=0?10:1))%11;column=Math.Min(column,1);note="";}
   bool ok=click||(press&OK)!=0;
   int dir=(press&Left)!=0?-1:(press&Right)!=0?1:0;
   if(row<2){
     if(dir==0&&!ok)return;
     if(dir==0)dir=click&&x<320?-1:1;
     if(row==0){seatIndex^=1;Write(28,Device);note="";}
     else NextDevice(dir);
     return;
   }
   if(dir!=0)column=(column+dir+(row==10?3:2))%(row==10?3:2);
   if(row==10){
     if(ok){
       if(column==0)SaveKeys();
       else if(column==1){
         draftKeys.Reset(seatIndex);
         if(draftKeys.data[21]!=0&&seatIndex==0){draftKeys.data[0]=1;draftKeys.data[1]=0;}
         Write(28,Device);Say("已還原預設，選擇儲存後套用。");
       }else CloseKeys();
     }
     return;
   }
   if((press&(1<<20))!=0&&!PauseLocked){draftKeys.Assign(seatIndex,column,Order[row-2],0);Say("已清除綁定。");}
   else if(ok)BeginCapture();
 }
 void PaintKeys(Graphics g){
   Fill(g,Color.FromArgb(210,8,10,22),0,0,640,480);
   Ink(g,"鍵 位 設 定",320,26,26,white,true);
   Line(g,Color.FromArgb(130,gold),52,46,588,46);Marker(g,52,46);Marker(g,588,46);
   for(int i=0;i<2;i++){
     int y=ControlY(i);
     if(row==i)Band(g,y,42,598,true);
     Ink(g,i==0?"玩家":"控制器",136,y,18,gold,true);
     string label=i==0?(seatIndex==0?"聯機本人 / 同機 1P":"同機 2P"):
        DeviceName(Device)+(Device==0?"":Read(31)!=0?"  ·  已連接":"  ·  未連接");
     Ink(g,"〈",242,y,18,gold,true);Ink(g,"〉",550,y,18,gold,true);
     Ink(g,label,396,y,18,white,true,278,"Microsoft YaHei");
   }
   string[] headers={"動作","鍵盤","控制器"};
   for(int j=0;j<3;j++)Ink(g,headers[j],133+180*j,129,15,gold,true);
   for(int i=0;i<8;i++){
     int y=ControlY(i+2),a=Order[i];
     bool disabled=i==7&&seatIndex==1;
     if(i%2==0)Fill(g,Color.FromArgb(23,gold),45,y-14,550,28);
     Ink(g,ActionNames[i],133,y,17,disabled?Color.Gray:white,true);
     for(int j=0;j<2;j++){
       int x=313+180*j;
       bool selected=row==i+2&&column==j;
       if(selected){
         Fill(g,Color.FromArgb(173,79,62,145),x-87,y-14,174,28);
         Line(g,gold,x-86,y+13,x+86,y+13);Marker(g,x-78,y);
       }
       int k=draftKeys.data[BaseIndex+2+j*8+a];
       string label=disabled?"—":selected&&capture!=0?"請按鍵…":j==0?KeyName(k):Device==0?"停用":ButtonName(k,Device);
       Ink(g,label,x,y,16,selected?gold:disabled||j==1&&Device==0?Color.Gray:white,selected,145,"Microsoft YaHei");
     }
   }
   for(int j=0;j<3;j++){
     bool sel=row==10&&column==j;int x=133+j*180;
     if(sel)Band(g,391,x-93,x+93,true);
     Ink(g,new[]{"儲存","還原預設","放棄"}[j],x,391,20,sel?gold:white,true);
   }
   Line(g,Color.FromArgb(130,gold),36,414,604,414);
   string tip=Native?"目前沿用原版操作，編輯後套用上方自訂配置。":"同一欄重複綁定會交換按鍵，兩名玩家共用一張鍵盤。";
   if(row==1)tip="左右選裝置，XInput 適用 Xbox 手柄，其他可試 WinMM。";
   if(row==10&&column==1)tip="還原目前玩家的鍵位，儲存後才會生效。";
   if(row>=2&&row<=9&&column==0&&draftKeys.data[0]==1){
     int k=draftKeys.data[BaseIndex+2+Order[row-2]];
     if(k!=0&&Array.IndexOf(draftKeys.data,(byte)k,22-BaseIndex,8)>=0)tip="此鍵也分配給另一名玩家，同機遊玩時會同時操作兩人。";
   }
   if(row>=2&&row<=9&&!PauseLocked&&draftKeys.data[BaseIndex+2+Order[row-2]]==0&&
      (Device==0||draftKeys.data[BaseIndex+10+Order[row-2]]==0))tip="這個動作尚未綁定按鍵。";
   if(PauseLocked)tip="暫停僅由房主或同機 1P 操作。";
   if(note!=""&&(uint)(Environment.TickCount-notice)<3500)tip=note;
   if(capture!=0)tip=capture==1?"請放開先前的按鍵，再按新的鍵盤鍵。":"請放開按鈕並回正搖桿，再按按鈕或推動搖桿。";
   Ink(g,tip,320,433,15,white,true);
   Ink(g,capture!=0?"Esc 或滑鼠右鍵取消　·　12 秒後自動返回":"方向鍵選擇　 Enter 綁定 / 確認　 Del 清除　 Esc 放棄",320,460,16,gold);
 }
}
