using Darkforge;
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using System.IO;
using System.Diagnostics;
class Forge:Form {
 string file="", cfg=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"Darkforg3x","app.txt");
 Button play,pick;
 string check="";
 void RefreshSelection(){
  play.Enabled=HeaderCheck.Read(file,out check);
  play.Text=Vodka.Accepts(file)?"Jogar":"Iniciar";
  if(play.Enabled&&Vodka.Accepts(file))check="VODKA 0.9.2    /    1080p    /    30 FPS    /    DLSS Equilibrado";
  if(String.Equals(file,Application.ExecutablePath,StringComparison.OrdinalIgnoreCase)){
    play.Enabled=false;check="Escolha outro aplicativo.";
  }
  Invalidate();
 }
 static Color C(int x){return Color.FromArgb(255,Color.FromArgb(x));}
 static void T(Graphics g,string s,int x,int y,int n,int color){
 using(var f=new Font("Segoe UI",n,FontStyle.Bold,GraphicsUnit.Pixel))
 using(var b=new SolidBrush(C(color)))g.DrawString(s,f,b,x,y);}
 static void Mark(Graphics g,float x,float y,float scale){
 var st=g.Save();g.TranslateTransform(x,y);g.ScaleTransform(scale,scale);g.SmoothingMode=SmoothingMode.AntiAlias;
 using(var p=new GraphicsPath())
 using(var b=new LinearGradientBrush(new Point(50,0),new Point(65,66),C(0xff534d),C(0xdd002b))){
 p.AddPolygon(new Point[]{new Point(17,0),new Point(60,0),new Point(70,14),new Point(61,49),new Point(42,64),new Point(0,64)});
 p.AddPolygon(new Point[]{new Point(30,15),new Point(49,15),new Point(52,19),new Point(46,42),new Point(38,49),new Point(21,49)});
 g.FillPath(Brushes.White,p);
 g.FillPolygon(b,new Point[]{new Point(73,0),new Point(128,0),new Point(115,15),new Point(94,15),new Point(91,25),new Point(111,25),new Point(99,40),new Point(87,40),new Point(81,64),new Point(63,64),new Point(76,12)});
 }g.Restore(st);}
 Button Btn(string s,int x,int w,int color,EventHandler click){
 var b=new Button{Text=s,Location=new Point(x,430),Size=new Size(w,48),BackColor=C(color),ForeColor=Color.White,FlatStyle=FlatStyle.Flat,Cursor=Cursors.Hand,Font=new Font("Segoe UI",11,FontStyle.Bold)};
 b.FlatAppearance.BorderSize=0;b.Click+=click;Controls.Add(b);return b;}
 Snapshot gpu;
 bool busy;
 readonly Timer monitor=new Timer{Interval=2500};
 async void SampleGpu(object sender,EventArgs e){
  if(busy)return;
  busy=true;
  try{gpu=await System.Threading.Tasks.Task.Run(()=>Nvidia.Sample());}
  catch(Exception){gpu=null;}
  finally{busy=false;}
  if(!IsDisposed)Invalidate(new Rectangle(28,495,844,100));
 }
 protected override void OnShown(EventArgs e){
  base.OnShown(e);
  monitor.Tick+=SampleGpu;monitor.Start();SampleGpu(null,e);
 }
 protected override void OnFormClosed(FormClosedEventArgs e){
  monitor.Dispose();Nvidia.Close();base.OnFormClosed(e);
 }
 void Panel(Graphics g){
  using(var brush=new SolidBrush(C(0x19191f)))g.FillRectangle(brush,28,496,844,94);
  T(g,"GPU  01",46,509,11,0xff5363);
  T(g,"VRAM LIVRE  /  TOTAL",378,509,11,0xff5363);
  T(g,Vodka.Accepts(file)?"ORÇAMENTO VODKA":"TETO DO NÚCLEO",661,509,11,0xff5363);
  T(g,gpu==null?"Sem leitura NVIDIA":gpu.Name,46,535,16,0xffffff);
  T(g,gpu==null?"—":String.Format(new System.Globalization.CultureInfo("pt-BR"),"{0:F2}  /  {1:F2} GiB",gpu.Free/1073741824d,gpu.Total/1073741824d),378,535,16,0xffffff);
  T(g,Vodka.Accepts(file)?"6,5 GiB":"5 GiB",661,535,16,0xffffff);
  T(g,Vodka.Accepts(file)?"Series S":"Perfil de 6 GiB",744,539,12,0xc4c4ce);
  if(gpu!=null){
   using(var track=new SolidBrush(C(0x38383e)))g.FillRectangle(track,48,570,802,4);
   using(var ink=new SolidBrush(C(0xf42c48)))g.FillRectangle(ink,48,570,(int)(802.0*gpu.Free/gpu.Total),4);
  }
 }
 Forge(){
 Text="DARKFORG3X  /  0.9.5";ClientSize=new Size(900,736);FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;StartPosition=FormStartPosition.CenterScreen;DoubleBuffered=true;BackColor=C(0x0d0e12);
 Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
 try{if(File.Exists(cfg))file=File.ReadAllText(cfg);}catch(IOException){}
 play=Btn("Iniciar",48,170,0xe91937,StartApp);
 Btn("Diagnóstico",469,136,0x26262f,Diagnose);Btn("D3D11",617,108,0x36212a,Render);Btn("D3D12",737,115,0x36212a,Render);pick=Btn("Selecionar executável",232,225,0x26262f,Pick);
 RefreshSelection();}
 async void Render(object o,EventArgs e){
  Button button=(Button)o;
  button.Enabled=false;
  try{
   var budget=new Budget();
   budget.Begin(await System.Threading.Tasks.Task.Run(()=>Nvidia.Sample()),0);
   if(!budget.TryPlan(32*Budget.MiB)){
    MessageBox.Show("Sem leitura NVIDIA ou memória livre insuficiente para o teste.");return;
   }
   var dir=Path.Combine(Application.StartupPath,"Lab");
   using(var proc=Process.Start(new ProcessStartInfo(Path.Combine(dir,button.Text=="D3D12"?"Renderer12.exe":"Renderer.exe")){WorkingDirectory=dir,UseShellExecute=false})){
    await System.Threading.Tasks.Task.Run(()=>proc.WaitForExit());
    if(proc.ExitCode!=0)MessageBox.Show("Falha no teste. Confira o arquivo de log do renderizador.");
   }
  }catch(Exception ex){MessageBox.Show(ex.Message);}
  finally{if(!button.IsDisposed)button.Enabled=true;}
 }
 void Pick(object o,EventArgs e){
 using(var d=new OpenFileDialog{Filter="Aplicativo Windows (*.exe)|*.exe",RestoreDirectory=true}){
 if(d.ShowDialog()!=DialogResult.OK)return;
 if(String.Equals(d.FileName,Application.ExecutablePath,StringComparison.OrdinalIgnoreCase)){MessageBox.Show("Escolha outro aplicativo.");return;}
 file=d.FileName;RefreshSelection();if(!play.Enabled)return;
 try{Directory.CreateDirectory(Path.GetDirectoryName(cfg));File.WriteAllText(cfg,file);}
 catch(Exception ex){MessageBox.Show("Falha ao salvar a seleção. "+ex.Message);}
 }}
 async void Diagnose(object o,EventArgs e){
  var selected=file;
  bool blocked;
  string report=Imports.Report(selected,out blocked);
  if(!Vodka.Accepts(selected)){ShowReport(report);return;}
  string summary="VODKA 0.9.2    /    ";
  var button=(Button)o;
  if(pick.Enabled){
   button.Enabled=pick.Enabled=play.Enabled=false;
   try{
    using(var proc=Vodka.Run(selected,false)){
     await System.Threading.Tasks.Task.Run(()=>proc.WaitForExit());
     summary+=proc.ExitCode==0?"Verificação concluída":"Falha na verificação. Veja verificacao.log.";
    }
   }catch(Exception ex){summary+=ex.Message;report=""; }
   finally{button.Enabled=pick.Enabled=true;RefreshSelection();}
  }else summary+="Sessão ativa";
  if(report.Length>0){
   string path=Path.Combine(Application.StartupPath,pick.Enabled?"verificacao.log":"sessao.log");
   try{
    using(var reader=new StreamReader(new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite))){
     string line;
     while((line=reader.ReadLine())!=null)if(line.StartsWith("bound "))summary+="\r\n"+line.Substring(6).Trim().Replace("missing","pendentes");
    }
   }catch(IOException){}
  }
  ShowReport(summary+"\r\n\r\nA análise abaixo considera apenas a abertura direta pelo Windows, sem o VODKA.\r\n\r\n"+report);
 }
 void ShowReport(string report){
  using(var dialog=new Form{Text="DARKFORG3X   /   Compatibilidade",StartPosition=FormStartPosition.CenterParent,ClientSize=new Size(780,520),MinimumSize=new Size(550,390),BackColor=C(0x101116)}){
   var box=new TextBox{Dock=DockStyle.Fill,Multiline=true,ReadOnly=true,ScrollBars=ScrollBars.Vertical,Text=report,BackColor=C(0x19191f),ForeColor=Color.White,BorderStyle=BorderStyle.None,Font=new Font("Segoe UI",11)};
   var save=new Button{Dock=DockStyle.Bottom,Height=44,Text="Salvar relatório",FlatStyle=FlatStyle.Flat,BackColor=C(0xe91937),ForeColor=Color.White};
   save.Click+=delegate{
    using(var d=new SaveFileDialog{Filter="Texto (*.txt)|*.txt",FileName="DARKFORG3X-diagnostico.txt"}){
     if(d.ShowDialog(dialog)==DialogResult.OK)try{File.WriteAllText(d.FileName,report,System.Text.Encoding.UTF8);}catch(Exception ex){MessageBox.Show(ex.Message);}
    }
   };
   dialog.Padding=new Padding(18);dialog.Controls.Add(box);dialog.Controls.Add(save);
   dialog.Shown+=delegate{box.Select(0,0);box.ScrollToCaret();};
   dialog.ShowDialog(this);
  }
 }
 readonly Stopwatch session=new Stopwatch();
 static string SessionTime(TimeSpan t){
  return string.Format("{0:00}:{1:00}:{2:00}",(long)t.TotalHours,t.Minutes,t.Seconds);
 }
 sealed class Performance {
  static readonly System.Text.RegularExpressions.Regex stats=new System.Text.RegularExpressions.Regex(
    @"(?:\b(?:VODKA|larp)\s+|larp_gpu::host:\s+)(\d{1,5}(?:[.,]\d+)?)\s+fps,?\s+(\d{1,6}(?:[.,]\d+)?)\s+ms/frame\b");
  readonly object gate=new object();
  long at;
  string rate,ms;
  public void Read(string line){
   if(line.IndexOf('\x1b')>=0)line=System.Text.RegularExpressions.Regex.Replace(line,@"\x1b\[[0-9;]*m","");
   var m=stats.Match(line);
   if(!m.Success)return;
   lock(gate){
    rate=m.Groups[1].Value.Replace('.',',');
    ms=m.Groups[2].Value.Replace('.',',');
    at=Stopwatch.GetTimestamp();
   }
  }
  public void Sample(Process game,out string fps,out string time){
   try{game.Refresh();Read(game.MainWindowTitle);}
   catch(InvalidOperationException){}
   catch(System.ComponentModel.Win32Exception){}
   lock(gate){
    bool valid=at!=0 && Stopwatch.GetTimestamp()-at<6L*Stopwatch.Frequency;
    fps=valid?rate:"—";time=valid?ms:"—";
   }
  }
 }
 string fps="—",frameMs="—";
 Process active;
 TimeSpan retryAfter;
 void ShowRunning(Process game){
  active=game;
  session.Restart();
  retryAfter=TimeSpan.Zero;
  pick.Enabled=false;
  play.Enabled=true;
  play.Text="Fechar jogo";
  Invalidate();
 }
 void AskClose(Process game){
  if(game.HasExited||!play.Enabled)return;
  if(MessageBox.Show(this,"Fechar o jogo agora? O progresso não salvo pode ser perdido.",
   "DARKFORG3X",MessageBoxButtons.YesNo,MessageBoxIcon.Warning,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
  if(active!=game||game.HasExited)return;
  game.Refresh();
  if(!game.CloseMainWindow()){
   MessageBox.Show(this,"A janela do jogo ainda não está disponível. Confira se o jogo terminou de carregar.","DARKFORG3X");
   return;
  }
  retryAfter=session.Elapsed+TimeSpan.FromSeconds(8);
  play.Enabled=false;
  play.Text="Fechando...";
 }
 void StartApp(object o,EventArgs e){
 try{
 if(active!=null){AskClose(active);return;} RefreshSelection();if(!play.Enabled)return;
 Process child;
 bool via=Vodka.Accepts(file);
 var perf=new Performance();
 if(via)child=Vodka.Run(file,true,perf.Read);
 else{
 bool blocked;
 string report=Imports.Report(file,out blocked);
 if(blocked){ShowReport("Inicialização indisponível nesta versão.\r\n\r\n"+report);return;}
 if(report.Contains("Não encontradas")&&MessageBox.Show(this,report+"\r\n\r\nTentar iniciar mesmo assim?","Verificar dependências",MessageBoxButtons.YesNo,MessageBoxIcon.Warning,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
 child=Process.Start(new ProcessStartInfo(file){WorkingDirectory=Path.GetDirectoryName(file),UseShellExecute=false});
 }
 ShowRunning(child);
 var timer=new Timer{Interval=1000};timer.Tick+=delegate{if(!child.HasExited){
 if(!play.Enabled&&session.Elapsed>=retryAfter){
  play.Enabled=true;
  play.Text="Fechar jogo";
  MessageBox.Show(this,"O jogo continua aberto. Confira se há uma confirmação na janela dele.","DARKFORG3X");
  return;
 }
 if(via)perf.Sample(child,out fps,out frameMs);
 if(WindowState!=FormWindowState.Minimized)Invalidate(new Rectangle(28,600,844,76));return;}else{active=null;fps=frameMs="—";session.Stop();Invalidate();timer.Stop();timer.Dispose();if(via)child.WaitForExit();int code=child.ExitCode;child.Dispose();if(via&&code!=0)MessageBox.Show("O VODKA encerrou com código "+code+". Consulte sessao.log.");play.Text="Iniciar";pick.Enabled=true;RefreshSelection();Invalidate();}};timer.Start();
 }catch(Exception ex){MessageBox.Show(ex.Message);}}
 protected override void OnPaint(PaintEventArgs e){
 base.OnPaint(e);var g=e.Graphics;Panel(g);g.SmoothingMode=SmoothingMode.AntiAlias;
 Mark(g,30,24,.39f);T(g,"DARKFORG3X",90,23,19,0xffffff);T(g,"L A U N C H E R     /     0.9.5",694,29,11,0xaaaab5);
 var r=new Rectangle(28,74,844,248);
 using(var bg=new LinearGradientBrush(r,C(0x191920),C(0x51091b),12f))g.FillRectangle(bg,r);
 g.SetClip(r);
 for(int i=0;i<36;i++){int x=348+i*17;
 using(var pen=new Pen(Color.FromArgb(28+i*2,255,39,61),i%6==0?3:1))g.DrawLine(pen,x,322,x+164,74);}
 for(int i=7;i>0;i--)using(var b=new SolidBrush(Color.FromArgb(130,18,12,19)))g.FillPolygon(b,new Point[]{new Point(505+i*18,74),new Point(600+i*18,74),new Point(435+i*18,322),new Point(340+i*18,322)});
 Mark(g,533,133,2.05f);g.ResetClip();
 T(g,"D F    /    0 1",51,131,13,0xff5363);
 T(g,"DARKFORG3X",45,151,52,0xffffff);
 T(g,"Compatibilidade com VODKA 0.9.2   /   PT-BR",51,232,15,0xc4c4ce);
 T(g,!pick.Enabled?"EM EXECUÇÃO":file==""?"CONFIGURAÇÃO INICIAL":play.Enabled?"FORMATO RECONHECIDO":"VERIFIQUE O ARQUIVO",46,347,12,0xff5363);
 if(file!="")T(g,check,249,347,13,0xc4c4ce); string info=file==""?"Selecione um arquivo .exe para começar.":File.Exists(file)?file:"Arquivo não encontrado. Selecione novamente.";
 using(var f=new Font("Segoe UI",12))TextRenderer.DrawText(g,info,f,new Rectangle(46,375,807,32),Color.White,TextFormatFlags.PathEllipsis|TextFormatFlags.SingleLine|TextFormatFlags.NoPrefix);
 using(var pen=new Pen(C(0x292931)))g.DrawLine(pen,28,689,872,689);
 using(var bg=new SolidBrush(C(0x19191f))){
  g.FillRectangle(bg,28,600,278,76);
  g.FillRectangle(bg,311,600,278,76);
  g.FillRectangle(bg,594,600,278,76);
 }
 using(var accent=new SolidBrush(C(0xe91937)))g.FillRectangle(accent,28,600,4,76);
 T(g,"TAXA DE QUADROS",46,610,11,0xff5363);
 T(g,fps+" FPS",45,629,25,0xffffff);
 T(g,"TEMPO POR QUADRO",329,610,11,0xff5363);
 T(g,frameMs+" ms",328,629,25,0xffffff);
 T(g,"SESSÃO",612,610,11,0xff5363);
 T(g,SessionTime(session.Elapsed),611,629,25,0xffffff);
 T(g,"dev  D4RKBYT3X",27,702,13,0xd5d5df);T(g,"VODKA   /   skuza e colaboradores",662,702,12,0xd5d5df);}
 [STAThread]static void Main(string[] args){
 Application.EnableVisualStyles();
 if(args.Length==1&&args[0]=="--preview"){
 using(var b=new Bitmap(512,512)){using(var g=Graphics.FromImage(b))Mark(g,0,128,4);b.Save("DF.png",System.Drawing.Imaging.ImageFormat.Png);}
 using(var b=new Bitmap(64,64)){using(var g=Graphics.FromImage(b)){g.Clear(C(0x101116));Mark(g,2,17,.47f);}using(var ico=Icon.FromHandle(b.GetHicon()))using(var fs=File.Create("DF.ico"))ico.Save(fs);}
 using(var form=new Forge())using(var b=new Bitmap(900,736)){form.CreateControl();form.gpu=Nvidia.Sample();Nvidia.Close();using(var g=Graphics.FromImage(b)){g.Clear(form.BackColor);form.OnPaint(new PaintEventArgs(g,form.ClientRectangle));}foreach(Control c in form.Controls)c.DrawToBitmap(b,c.Bounds);b.Save("Preview.png",System.Drawing.Imaging.ImageFormat.Png);}return;}
 using(var ui=new Forge()){
  if(args.Length==1&&args[0]=="--check-vodka"){
   using(var proc=Vodka.Run(ui.file,false)){proc.WaitForExit();Environment.ExitCode=proc.ExitCode;}return;
  }
  if(args.Length==1&&args[0]=="--play"&&Vodka.Accepts(ui.file))ui.Shown+=delegate{ui.play.PerformClick();};
  ui.FormClosing+=delegate(object sender,FormClosingEventArgs ev){
   if(!ui.pick.Enabled&&Vodka.Accepts(ui.file)&&ev.CloseReason==CloseReason.UserClosing){ev.Cancel=true;ui.WindowState=FormWindowState.Minimized;}
  };
  Application.Run(ui);
 }}
}
