using System;
using System.Diagnostics;
using System.IO;
using System.Windows.Forms;
static class Vodka {
 public static readonly string Root=Application.StartupPath;
 public static readonly string Motor=Path.Combine(Root,"Motor");
 public static readonly string Cache=Path.Combine(Root,"Cache");
 public static bool Accepts(string path){
  return string.Equals(Path.GetFileName(path),"game_scarlett_master.exe",StringComparison.OrdinalIgnoreCase);
 }
 public static ProcessStartInfo Plan(string file,bool execute){
  if(!Accepts(file)||!File.Exists(file)||!Path.IsPathRooted(file)||file.Contains("\""))throw new IOException("Selecione o executável do jogo.");
  foreach(string f in new[]{"vodka.exe","bindings.ini",@"D3D12\D3D12Core.dll",@"DLSS-Teste\nvngx_dlss.dll"})
   if(!File.Exists(Path.Combine(Motor,f)))throw new IOException("Arquivo ausente em Motor: "+f);
  if(!Directory.Exists(Path.Combine(Motor,"shader-replace")))throw new IOException("Pasta de shaders ausente.");
  Directory.CreateDirectory(Cache);
  string data=Path.Combine(Root,"Dados");Directory.CreateDirectory(data);
  var s=new ProcessStartInfo(Path.Combine(Motor,"vodka.exe"),"run \""+file+"\" --console series-s --card-budget 6656"+(execute?" --execute":"")){
   WorkingDirectory=Motor,UseShellExecute=false,CreateNoWindow=true,RedirectStandardError=true,RedirectStandardOutput=true};
  var e=s.EnvironmentVariables;
  e["LARP_DATA_DIR"]=data;e["LARP_CACHE_DIR"]=Cache;e["LARP_MNK_BINDINGS"]=Path.Combine(Motor,"bindings.ini");
  e["LARP_FRAME_RATE"]="30";e["LARP_RESOLUTION"]="1920x1080";e["LARP_FRAME_GENERATION"]="off";
  e["LARP_THIN_LARGEST_FIRST"]="1";e["LARP_DLSS_PATH"]=Path.Combine(Motor,"DLSS-Teste");
  e["LARP_UPSCALER"]="dlss";e["LARP_UPSCALER_SCALE"]="0.58";e["LARP_SHARPENING"]="0.3";
  e.Remove("LARP_WEATHER_FIX");e.Remove("LARP_RAIN_FIX");
  return s;
 }
 public static Process Run(string file,bool execute,Action<string> report=null){
  var plan=Plan(file,execute);
  foreach(var running in Process.GetProcessesByName("vodka")){
   using(running){if(!running.HasExited&&String.Equals(running.MainModule.FileName,plan.FileName,StringComparison.OrdinalIgnoreCase))throw new IOException("O motor desta versão já está aberto.");}
  }
  string path=Path.Combine(Root,execute?"sessao.log":"verificacao.log");
  var proc=new Process{StartInfo=plan};
  var log=new StreamWriter(new FileStream(path,FileMode.Create,FileAccess.Write,FileShare.Read)){AutoFlush=true};
  int streams=2;
  DataReceivedEventHandler record=delegate(object sender,DataReceivedEventArgs a){
   if(report!=null && a.Data!=null && a.Data.Contains("ms/frame"))report(a.Data);
   lock(log){
    try{
     if(a.Data==null){if(--streams==0)log.Dispose();}
     else if(log.BaseStream.Position<8388608)log.WriteLine(a.Data);
    }catch(IOException){}
   }
  };
  proc.OutputDataReceived+=record;proc.ErrorDataReceived+=record;
  try{proc.Start();}catch{log.Dispose();proc.Dispose();throw;}
  proc.BeginOutputReadLine();proc.BeginErrorReadLine();return proc;
 }
}
