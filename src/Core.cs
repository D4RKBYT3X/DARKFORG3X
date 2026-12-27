using System;
using System.Text;
using System.Runtime.InteropServices;
using System.Diagnostics;
[assembly: System.Runtime.InteropServices.DefaultDllImportSearchPaths(System.Runtime.InteropServices.DllImportSearchPath.System32)]
namespace Darkforge {
 public sealed class Snapshot {
  public readonly string Name;
  public readonly long Total,Free;
  public Snapshot(string name,long total,long free){
   if(total<=0 || free<0 || free>total)throw new ArgumentOutOfRangeException();
   Name=name;Total=total;Free=free;
  }
 }
 // Single-owner planning pass. All sizes in bytes. Requests expire at the next sample.
 public sealed class Budget {
  public const long MiB=1048576L, Ceiling=5120*MiB, Reserve=768*MiB;
  readonly Stopwatch age=new Stopwatch();
  long remaining;
  public long Available {get{return age.IsRunning && age.ElapsedMilliseconds<5000 ? remaining : 0;}}
  public void Begin(Snapshot gpu,long resident){
   age.Reset();remaining=0;
   if(gpu==null || resident<0 || resident>=Ceiling)return;
   // Free already excludes resident graphics memory.
   remaining=Math.Max(0,Math.Min(Ceiling-resident,gpu.Free-Reserve));
   age.Start();
  }
  public bool TryPlan(long bytes){
   if(bytes<=0 || bytes>Available)return false;
   remaining-=bytes;return true;
  }
 }
 public static class Nvidia {
  [StructLayout(LayoutKind.Sequential)] struct Memory {public ulong total,free,used;}
  const string Lib="nvml.dll";
  [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] static extern int nvmlInit_v2();
  [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] static extern int nvmlShutdown();
  [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] static extern int nvmlDeviceGetHandleByIndex_v2(uint index,out IntPtr gpu);
  [DllImport(Lib,CallingConvention=CallingConvention.Cdecl,ExactSpelling=true)] static extern int nvmlDeviceGetName(IntPtr gpu,StringBuilder name,uint size);
  [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] static extern int nvmlDeviceGetMemoryInfo(IntPtr gpu,out Memory mem);
  static bool ready;
  static readonly object gate=new object();
  public static Snapshot Sample(){
   lock(gate){
    try{
     if(!ready && nvmlInit_v2()!=0)return null;
     ready=true;
     IntPtr gpu;Memory m;var name=new StringBuilder(128);
     if(nvmlDeviceGetHandleByIndex_v2(0,out gpu)!=0 || nvmlDeviceGetName(gpu,name,128)!=0 ||
        nvmlDeviceGetMemoryInfo(gpu,out m)!=0 || m.total==0 || m.total>long.MaxValue || m.free>m.total)return null;
     return new Snapshot(name.ToString(),(long)m.total,(long)m.free);
    }catch(DllNotFoundException){return null;}catch(EntryPointNotFoundException){return null;}catch(BadImageFormatException){return null;}
   }
  }
  public static void Close(){lock(gate){if(ready){ready=false;nvmlShutdown();}}}
 }
}

