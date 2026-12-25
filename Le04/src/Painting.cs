using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Drawing.Text;
using System.Globalization;
sealed partial class Room {
 Bitmap bg;

 readonly Color white=Color.FromArgb(255,248,232),gold=Color.FromArgb(178,234,255),red=Color.FromArgb(234,72,56);
 static readonly string[] shortName={"","藪雨","玄鳥","死宛","文門","伊代真","噤美","天堺","宿禰","讓讓","黑巫鳥","頰赤","蒿雀","雀巳"};
 static readonly string[] fullName={"","鳳聯 藪雨","燕樂 玄鳥","死宛","平 文門","藤原 伊代真","馬立 噤美","瑞風 天堺","片野 宿禰","乞骸 讓讓","鵐 黑巫鳥","鵐 頰赤","鵐 蒿雀","國主 雀巳"};
 static string Trio(int pick){
   if(pick==Link.Native)return "原版選角";
   if(!Link.Valid(pick,false))return "選機中";
   return shortName[pick&15]+" · "+shortName[(pick>>4)&15]+" · "+shortName[pick>>8];
 }
 void Editor(Graphics g){
   Fill(g,Color.FromArgb(173,5,8,18),0,0,640,414);
   Ink(g,(screen==Local?editor+"P":"我的")+"　出 擊 編 隊",320,39,30,white,true);
   Line(g,gold,108,66,532,66);Marker(g,108,66);Marker(g,532,66);
   Ink(g,"選擇已上陣的角色可交換位置",320,86,16,gold);
   for(int i=0;i<3;i++){
      int id=(draft>>(4*i))&15,y=EditY(i);
      Band(g,y,60,580,i==which);
      Ink(g,new[]{"主自機","副自機","支援自機"}[i],163,y,20,gold,true);
      Ink(g,fullName[id],352,y,23,white,true);
      Ink(g,id.ToString("00")+" / 13",488,y,14,gold,false,85,"Consolas");
      if(i==which){Ink(g,"〈",245,y,19,white,true);Ink(g,"〉",455,y,19,white,true);}
   }
   Line(g,Color.FromArgb(125,gold),112,277,528,277);
   Band(g,310,90,550,which==3);Ink(g,"確 認 編 隊",320,310,24,gold,true);
   if(editor==1&&!Guest){Band(g,358,90,550,which==4);Ink(g,"使用原版選角",320,358,20,white,true);}
   else Ink(g,"其他玩家也可以使用相同角色",320,361,16,gold);
 }
 static void Quality(Graphics g){
    g.SmoothingMode=SmoothingMode.AntiAlias;g.PixelOffsetMode=PixelOffsetMode.HighQuality;
    g.InterpolationMode=InterpolationMode.HighQualityBicubic;g.TextRenderingHint=TextRenderingHint.AntiAliasGridFit;
 }
 static void Fill(Graphics g,Color c,float x,float y,float w,float h){using(var b=new SolidBrush(c))g.FillRectangle(b,x,y,w,h);}
 static void Line(Graphics g,Color c,float x,float y,float X,float Y,float w=1){using(var pen=new Pen(c,w))g.DrawLine(pen,x,y,X,Y);}
 static void Ink(Graphics g,string s,float x,float y,float size,Color color,bool strong=false, int width=612,string family="KaiTi"){
   if(String.IsNullOrEmpty(s))return;
   using(var face=new Font(family,size,strong?FontStyle.Bold:FontStyle.Regular,GraphicsUnit.Pixel))
   using(var format=new StringFormat{Alignment=StringAlignment.Center,LineAlignment=StringAlignment.Center,FormatFlags=StringFormatFlags.NoWrap,Trimming=StringTrimming.EllipsisCharacter})
   using(var b=new SolidBrush(color)){
     var rect=new RectangleF(x-width/2f,y-size-1,width,2*size+2);
     if(size>=17){
        rect.Offset(1,2);g.DrawString(s,face,Brushes.Black,rect,format);rect.Offset(-1,-2);
     }
     g.DrawString(s,face,b,rect,format);
   }
 }
 static void Glow(Graphics g,float x,float y,float w,float h,Color c){
   using(var path=new GraphicsPath()){
     path.AddEllipse(x-w/2,y-h/2,w,h);
     using(var b=new PathGradientBrush(path)){b.CenterColor=c;b.SurroundColors=new[]{Color.FromArgb(0,c)};g.FillPath(b,path);}
   }
 }
 static void Ridge(Graphics g,Random r,int y,int amp,Color c){
    var pts=new PointF[163];float a=(float)r.NextDouble()*9;
    float detail=0;
    for(int i=0;i<=160;i++){
       detail=detail*.87f+(float)(r.NextDouble()*7-3.5);
       float z=(float)(Math.Sin(i*.069+a)*.59+Math.Sin(i*.142+a)*.21+Math.Sin(i*.29)*.08);
       pts[i]=new PointF(i*4,y+amp*z+detail);
    }
    pts[161]=new PointF(642,481);pts[162]=new PointF(-2,481);
    using(var b=new SolidBrush(c))g.FillPolygon(b,pts);
 }
 static void Feather(Graphics g,float x,float y,float w,float angle,Color col){
   var save=g.Save();g.TranslateTransform(x,y);g.RotateTransform(angle);g.ScaleTransform(w/100,w/100);
   using(var p=new GraphicsPath())using(var b=new SolidBrush(col)){
      p.AddBezier(0,0,29,-12,28,-32,100,-14);
      p.AddBezier(100,-14,75,-14,73,3,55,2);
      p.AddLine(55,2,65,-6);p.AddLine(65,-6,48,3);
      p.AddBezier(48,3,26,6,21,-5,0,0);g.FillPath(b,p);
      using(var pen=new Pen(col,1.8f))g.DrawBezier(pen,-18,8,17,-14,52,-7,85,-17);
   }g.Restore(save);
 }
 static void Spray(Graphics g,Random r,float x,float y,float w,float h,Color color){
   using(var b=new SolidBrush(color)){
     for(int i=0;i<50;i++){
       float size=(float)Math.Pow(r.NextDouble(),4)*3+.6f;
       g.FillEllipse(b,x+(float)r.NextDouble()*w,y+(float)r.NextDouble()*h,size,size);
     }
   }
 }
 void PrepareArt(){
    bg=new Bitmap(640,480);
    using(var g=Graphics.FromImage(bg)){
      Quality(g);var rand=new Random(7);
      using(var b=new LinearGradientBrush(new Rectangle(0,0,640,480),Color.FromArgb(10,8,17),Color.FromArgb(28,88,91),90f))g.FillRectangle(b,0,0,640,480);
      Glow(g,172,201,650,590,Color.FromArgb(210,22,93,97));
      Glow(g,382,290,780,270,Color.FromArgb(151,220,118,98));
      using(var moon=new LinearGradientBrush(new Rectangle(58,62,224,224),Color.FromArgb(239,220,187),Color.FromArgb(179,56,46),106f))g.FillEllipse(moon,58,62,224,224);
      using(var p=new Pen(Color.FromArgb(162,129,204,255),1.2f)){
        g.DrawArc(p,49,53,242,242,156,147);g.DrawArc(p,53,57,234,234,231,105);
        g.DrawArc(p,39,43,262,262,170,115);
      }
      for(int i=0;i<260;i++){
         int x=rand.Next(640),y=rand.Next(285);float w=(float)rand.NextDouble()*2;
         Fill(g,Color.FromArgb(rand.Next(34,146),240,212,170),x,y,w,w);
      }
      for(int j=0;j<35;j++)Glow(g,rand.Next(640),rand.Next(72,310),rand.Next(86,430),rand.Next(2,21),Color.FromArgb(rand.Next(20,53),232,177,164));
      Ridge(g,rand,291,62,Color.FromArgb(33,61,75));
      var shade=Color.FromArgb(214,13,25,36);
      Line(g,shade,276,97,276,291,3);
      for(int level=0;level<7;level++){
         int y=145+25*level,r=21+3*level;
         Fill(g,shade,276-r/2,y,r,26);
         using(var b=new SolidBrush(shade))g.FillPolygon(b,new[]{new Point(276,y-16),new Point(276+r-6,y-1),new Point(276+r,y-4),new Point(276+r-5,y+4),new Point(276-r+5,y+4),new Point(276-r,y-4),new Point(276-r+6,y-1)});
         for(int j=-1;j<2;j++)Fill(g,Color.FromArgb(181,242,153,85),275+j*5,y+6,2,4);
      }Ridge(g,rand,318,68,Color.FromArgb(40,31,68));
      Glow(g,217,337,730,110,Color.FromArgb(134,200,159,152));
      Ridge(g,rand,351,57,Color.FromArgb(25,20,61));Ridge(g,rand,389,62,Color.FromArgb(13,11,20));
      for(int i=0;i<165;i++){
         int x=rand.Next(640),y=425+rand.Next(30),z=rand.Next(22,105),bend=rand.Next(-19,49);
         using(var p=new Pen(Color.FromArgb(216,12,9,17),1.1f))g.DrawBezier(p,x,y,x,y-33,x+bend/2,y-z,x+bend,y-z);
         if(i%4==0)Feather(g,x+bend,y-z,rand.Next(11,33),rand.Next(-45,15),Color.FromArgb(225,13,10,17));
      }
      Fill(g,Color.FromArgb(12,9,17),0,421,640,59);
      for(int i=0;i<20;i++){
         float x=rand.Next(0,360),y=rand.Next(18,346);
         if(x<95||x>249)Glow(g,x,y,12,26,Color.FromArgb(195,145,227,255));
      }
      for(int i=0;i<7000;i++)Fill(g,Color.FromArgb(rand.Next(4,25),255,220,199),rand.Next(640),rand.Next(433),1,1);
    }
 }
 void Band(Graphics g,int y,int lo,int hi,bool selected){
    using(var b=new LinearGradientBrush(new Rectangle(lo,y-19,hi-lo,38),Color.Black,Color.Black,0f)){
      var c=selected?Color.FromArgb(218,72,52,142):Color.FromArgb(150,11,7,13);
      b.InterpolationColors=new ColorBlend{Colors=new[]{Color.Transparent,c,c,Color.Transparent},Positions=new[]{0f,.18f,.82f,1f}};
      g.FillRectangle(b,lo,y-19,hi-lo,38);
    }
    if(selected){
      Line(g,Color.FromArgb(174,gold),lo+36,y+18,hi-34,y+18);
      Marker(g,lo+38,y);Marker(g,hi-38,y);
    }
 }
 void Marker(Graphics g,float x,float y){
   float z=5+(float)Math.Sin(Environment.TickCount*.006);
   using(var b=new SolidBrush(gold))g.FillPolygon(b,new[]{new PointF(x-z,y),new PointF(x,y-z),new PointF(x+z,y),new PointF(x,y+z)});
   Fill(g,Color.DarkRed,x-1,y-1,2,2);
 }
 void HomePage(Graphics g){
    Glow(g,468,232,456,474,Color.FromArgb(166,9,7,16));
    string title="天影戰記";
    for(int i=0;i<4;i++){
      int x=177-i*5,y=84+i*70;var state=g.Save();g.TranslateTransform(x,y);g.RotateTransform(-6);
      Ink(g,title[i].ToString(),0,0,75,white,true);g.Restore(state);
    }
    Ink(g,"連",91,126,34,white,true);Ink(g,"緣",86,165,34,white,true);
    Fill(g,Color.FromArgb(221,164,34,28),219,271,26,51);
    Ink(g,"共",232,284,21,white,true);Ink(g,"鬥",232,307,21,white,true);
    Ink(g,"Brilliant Pagoda or Haze Castle",167,364,16,white,true,310,"Georgia");
    Line(g,Color.FromArgb(124,gold),74,379,261,379);
    Ink(g,"多 人 聯 機",167,395,17,gold,true);
    Ink(g,"共 同 出 擊",463,67,32,white,true);
    Ink(g,"M U L T I P L A Y E R",463,99,13,gold,false,310,"Georgia");
    var menu=new[]{"建立房間","加入房間","同機雙人","窗口  "+windowWidth+"×"+(windowWidth*3/4),"鍵位設定","遊戲設定","結束遊戲"};
    for(int i=0;i<7;i++){
       int y=RowY(i);bool sel=i==row;
       Band(g,y,313,615,sel);
       if(i==3){Ink(g,"〈",374,y,18,gold,true);Ink(g,"〉",555,y,18,gold,true);}
       Ink(g,menu[i],464,y,i==3?19:sel?28:24,sel?white:Color.FromArgb(233,221,212),true);
    }
 }
 void Page(Graphics g){
    Fill(g,Color.FromArgb(145,8,6,14),0,0,640,420);
    Ink(g,screen==Team?"聯 機 出 擊":screen==Join?"加 入 房 間":screen==Local?"同 機 雙 人":"連 接 中",320,34,30,white,true);
    Line(g,gold,97,57,543,57);Marker(g,97,57);Marker(g,543,57);
    if(screen==Waiting){Ink(g,session.note,320,203,22,white);Band(g,305,130,510,true);Ink(g,"返 回",320,305,22,white,true);return;}
    if(screen==Join){
       Ink(g,"輸入好友的房間號",320,125,21,gold,true);
       for(int j=0;j<3;j++)Band(g,RowY(j),60,580,row==j);
       Ink(g,code.Length>0?code:"Ctrl + V   /   點擊粘貼",320,194,23,white,true,440,code.Length>0?"Consolas":"KaiTi");
       Ink(g,"加入房間",320,249,22,white,true);Ink(g,"返 回",320,304,21,white,true);return;
    }
    if(screen==Team)Ink(g,"房號   "+code+"    〔複製〕",320,74,17,gold,true);
    else Ink(g,SeatSummary(),320,74,16,gold,true);
    for(int i=0;i<3;i++){
       int y=RowY(i);bool change=Eligible(i);
       Band(g,y,50,590,row==i);
       Ink(g,i==0?screen==Team?"我的組合":"1P 組合":i==1?"首領血量":screen==Team?"輸入緩衝":"2P 組合",194,y,21,white,true);
       if(change&&!(i==0||i==2&&screen==Local)){Ink(g,"〈",292,y,21,gold,true);Ink(g,"〉",515,y,21,gold,true);}
       int sel=i==0?mine:second;
       if(i==0||i==2&&screen==Local){
          Ink(g,Trio(sel),403,y,17,white,true,208);
       }else Ink(g,i==1?hp==0?"自動 "+Session.ResolveHp(0,screen==Local?2:map.Count)/2+" 倍":(hp/2.0).ToString("0.0",CultureInfo.InvariantCulture)+"  倍":buffer+"  幀",403,y,22,white,true);
    }
    if(screen==Local){
       Ink(g,"主自機   ·   副自機   ·   支援自機",320,242,17,gold,true);
       Ink(g,"劇情與進路由 1P 決定",320,271,16,white,true);
    }else{
       for(int i=0;i<4;i++){
         int choice=(map.Lineup>>(4*i))&15;bool present=i<session.Names.Length&&i<map.Count;
         string unit=choice==0?"選機中":Trio(session.choices[i]);
         string text=present?session.Names[i]+"  "+unit+"  "+(i==0?"主":choice>=5?"準備":"…"):(i+1)+"P   —   空席";
         Ink(g,text,170+300*(i%2),241+31*(i/2),14,present?white:Color.Silver,true,296);
       }
    }
    Band(g,316,104,536,row==3);Band(g,358,104,536,row==4);
    Ink(g,Guest?locked?"取消準備":"準 備":screen==Team&&!CanStart?"等待隊友":"開始出擊",320,316,23,gold,true);
    Ink(g,screen==Local?"返 回":"離開房間",320,358,20,white,true);
 }
 void Paint(Graphics g){
   Quality(g);g.DrawImageUnscaled(bg,0,0);
   if(screen==ControlsPage){PaintKeys(g);return;}
   if(editor!=0)Editor(g);else if(screen==Home)HomePage(g);else Page(g);
   string tip=screen==Home?new[]{"建立僅限 Steam 好友加入的房間","使用房間號加入好友的隊伍","兩人使用同一台電腦遊玩","左右切換窗口大小　·　遊戲中按 F7 或 F8","分別調整鍵盤與控制器　·　支援同機雙人","開啟原版設定，下次啟動生效","離開遊戲"}[row]:(screen==Team||screen==Local)&&row==1?"自動依出擊人數調整　每人一倍":screen==Team?(row==2?(buffer==0?"同步等待全員輸入　適合低延遲連線":"緩衝越低操作越快　卡頓時請調高"):"點擊房號或按 Ctrl + C 複製"):screen==Join?"數字鍵輸入    Backspace 刪除":"左右切換設定，確認後進入原版標題";
   if(screen==Local||screen==Team){
     if(row==0||row==2&&screen==Local)tip="按 Z 編輯　·　主自機 / 副自機 / 支援自機";
     if(screen==Team&&row==3)tip=session.Shared?"存檔一致　·　房主領路，其他人可自由移動":"進度不同　·　使用房主的技能與強化";
   }
   if(editor!=0)tip=which<3?new[]{"主自機決定射擊、移速與判定","副自機決定 Bomb 和閃 B","支援自機影響技能發動"}[which]:which==3?"保存本次編隊　·　X 放棄修改":"使用稍後在原版選角畫面確定的三人";
   if(note!=""&&(uint)(Environment.TickCount-notice)<5200)tip=note;
   Fill(g,Color.FromArgb(182,11,8,16),0,414,640,66);
   Line(g,Color.FromArgb(105,gold),36,414,604,414);
   Ink(g,tip,320,431,16,white,true);
   Ink(g,savedLayout.data[0]!=0?"移動鍵選擇      Enter 決定      Esc 返回":"↑ ↓ 選擇     ← → 變更      Z 決定      X 返回",320,460,16,gold);
 }
 void Previews(){
   PrepareArt();foreach(int page in new[]{Home,Join,Local}){
     Go(page);using(var g=Graphics.FromImage(canvas))Paint(g);canvas.Save("Preview"+page+".png",ImageFormat.Png);
   }
 }
}
