using System;
using Darkforge;
class CoreChecks {
 static void Check(bool ok){if(!ok)throw new Exception("Budget check failed");}
 static void Main(){
  const long M=Budget.MiB;
  var b=new Budget();
  Check(!b.TryPlan(1));
  b.Begin(new Snapshot("6 GiB",6144*M,6144*M),0);
  Check(b.Available==5120*M);
  Check(!b.TryPlan(long.MaxValue)&&!b.TryPlan(-1)&&!b.TryPlan(0));
  Check(b.TryPlan(4096*M)&&b.TryPlan(1024*M)&&!b.TryPlan(1));
  b.Begin(new Snapshot("6 GiB",6144*M,1400*M),4096*M);
  Check(b.Available==632*M);
  b.Begin(new Snapshot("6 GiB",6144*M,750*M),0);
  Check(b.Available==0);
  b.Begin(new Snapshot("8 GiB",8192*M,3000*M),5000*M);
  Check(b.Available==120*M);
  b.Begin(null,0);Check(!b.TryPlan(1));
  Console.WriteLine("Budget OK");
  var gpu=Nvidia.Sample();
  Console.WriteLine(gpu==null?"NVML indisponível":gpu.Name+" total MiB "+gpu.Total/M+" livre MiB "+gpu.Free/M);
  Nvidia.Close();
 }
}
