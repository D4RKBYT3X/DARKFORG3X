using System;
using System.IO;
using System.Collections.Generic;
class Imports {
 static readonly HashSet<string> modules=new HashSet<string>(StringComparer.OrdinalIgnoreCase){
  "xmem.dll","d3d12_xs.dll","chad.dll","xg_xs.dll","XCRDAPI.dll","xapu.dll","AcpHal.dll"};
 public static string Report(string file,out bool blocked){
  var queue=new Queue<string>();
  var seen=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
  var unique=new HashSet<string>(StringComparer.Ordinal);
  var output=new System.Text.StringBuilder();
  queue.Enqueue(file);seen.Add(file);
  blocked=false;
  int checkedCount=0;
  while(queue.Count!=0){
   if(checkedCount>=64){output.AppendLine("Limite de 64 arquivos atingido.");break;}
   string current=queue.Dequeue();
   bool failed;
   string section=Scan(current,checkedCount!=0,queue,seen,unique,out failed);
   if(checkedCount==0||failed||section.Contains("Módulos específicos:")){
    output.AppendLine(Path.GetFileName(current)).AppendLine(section).AppendLine();
   }
   if(failed)blocked=true;
   checkedCount++;
  }
  return unique.Count+" funções distintas nos módulos específicos. Arquivos analisados: "+checkedCount+
   "\r\nAnálise estática das importações normais na pasta do aplicativo.\r\n\r\n"+output;
 }
 static string Scan(string file,bool library,Queue<string> queue,HashSet<string> seen,HashSet<string> unique,out bool blocked){
  blocked=false;
  string format;
  if(!HeaderCheck.Read(file,out format,library)){blocked=true;return format;}
  try{
   using(var r=new BinaryReader(File.OpenRead(file))){
    Stream s=r.BaseStream;
    s.Position=60;long pe=r.ReadUInt32();
    s.Position=pe+6;int count=r.ReadUInt16();
    s.Position=pe+20;int length=r.ReadUInt16();
    s.Position=pe+24;bool wide=r.ReadUInt16()==0x20b;
    long sections=pe+24+length;
    s.Position=pe+24+(wide?108:92);
    if(s.Position+20>sections)throw new InvalidDataException();
    if(r.ReadUInt32()<2)return "Sem tabela de importações diretas.";
    s.Position+=8;long table=r.ReadUInt32(),size=r.ReadUInt32();
    if(table==0)return "Sem importações diretas.";
    Func<long,int,long> offset=(address,bytes)=>{
     for(int n=0;n<count;n++){
      s.Position=sections+40*n+12;
      long delta=address-r.ReadUInt32(),raw=r.ReadUInt32(),start=r.ReadUInt32();
      if(delta>=0 && delta+bytes<=raw && start+delta+bytes<=s.Length)return start+delta;
     }
     throw new InvalidDataException();
    };
    var missing=new SortedSet<string>(StringComparer.OrdinalIgnoreCase);
    string sys=wide?Environment.SystemDirectory:Environment.GetFolderPath(Environment.SpecialFolder.SystemX86);
    int total=0, symbols=0,targets=0;
    var details=new System.Text.StringBuilder();
    for(int i=0;i<2048;i++){
     if(20L*(i+1)>size)throw new InvalidDataException();
     s.Position=offset(table+i*20,20);
     long thunk=r.ReadUInt32();s.Position+=8;
     long addr=r.ReadUInt32();long fallback=r.ReadUInt32();if(thunk==0)thunk=fallback;
     if(addr==0){
      return (targets==0?"":"Módulos específicos: "+targets+"   /   Funções importadas: "+symbols+"\r\n"+
       "Compatibilidade com o jogo ainda não implementada.\r\n\r\n")+
       total+" bibliotecas diretas verificadas.\r\n"+
       (missing.Count==0?"Nenhuma ausência detectada nas pastas consultadas.":"Não encontradas no aplicativo ou na pasta de sistema:\r\n"+String.Join(", ",missing))+
       "\r\n\r\nNão inclui carregamento dinâmico, importações atrasadas ou outras pastas.\r\n"+details.ToString();
     }
     s.Position=offset(addr,1);
     var name=new System.Text.StringBuilder();
     for(;;){
      byte b=r.ReadByte();if(b==0)break;
      if(b<32||b>126||name.Length>=255)throw new InvalidDataException();
      name.Append((char)b);
     }
     string dll=name.ToString();
     if(dll.Length==0||dll.IndexOfAny(Path.GetInvalidFileNameChars())>=0||dll==".."||dll==".")throw new InvalidDataException();
     if(dll.StartsWith("api-ms-",StringComparison.OrdinalIgnoreCase)||dll.StartsWith("ext-ms-",StringComparison.OrdinalIgnoreCase))continue;
     total++;
     string local=Path.Combine(Path.GetDirectoryName(file),dll);
     if(dll.EndsWith(".dll",StringComparison.OrdinalIgnoreCase)&&File.Exists(local)&&
        (File.GetAttributes(local)&FileAttributes.ReparsePoint)==0&&seen.Add(local))queue.Enqueue(local);
     bool absent=!File.Exists(Path.Combine(Path.GetDirectoryName(file),dll))&&!File.Exists(Path.Combine(sys,dll));
     if(modules.Contains(dll)){
      targets++;
      var entries=new List<string>();
      if(thunk==0)throw new InvalidDataException();
      int stride=wide?8:4;
      for(int k=0;;k++){
       if(k>=4096||symbols>=16384)throw new InvalidDataException();
       s.Position=offset(thunk+(long)k*stride,stride);
       ulong value=wide?r.ReadUInt64():r.ReadUInt32();
       if(value==0)break;
       string entry;
       if((value&(wide?1UL<<63:1UL<<31))!=0)entry="#"+(value&65535);
       else{
        if(value>uint.MaxValue)throw new InvalidDataException();
        s.Position=offset((long)value,3)+2;
        var n=new System.Text.StringBuilder();
        for(;;){
         byte ch=r.ReadByte();if(ch==0)break;
         if(ch<32||ch>126||n.Length>=512)throw new InvalidDataException();
         n.Append((char)ch);
        }
        if(n.Length==0)throw new InvalidDataException();
        entry=n.ToString();
       }
       unique.Add(dll.ToLowerInvariant()+"!"+entry);entries.Add(entry);symbols++;
      }
      details.AppendLine().AppendLine(dll+"   /   "+entries.Count+(absent?"   •   Ausente":"   •   Arquivo presente, compatibilidade desconhecida"));
      foreach(string entry in entries){
       details.Append("    ").Append(entry);
       if(dll.Equals("chad.dll",StringComparison.OrdinalIgnoreCase))details.Append("  [DSP PCM interno, interface Xbox pendente]");
       if(dll.Equals("AcpHal.dll",StringComparison.OrdinalIgnoreCase))details.Append("  [memória e contextos internos, interface Xbox pendente]");
       if(dll.Equals("xapu.dll",StringComparison.OrdinalIgnoreCase))details.Append("  [fila PCM interna testada, sem ligação Xbox]");
       if(entry=="XGCreateTextureComputer")details.Append("  [transferência Windows validada, layout Xbox pendente]");
       if(entry=="DStorageGetFactory")details.Append("  [XCRDAPI local testada no Windows. Interface Xbox não confirmada]");
       if(entry=="D3D12XboxCreateDevice")details.Append("  [perfil Windows sem parâmetros Xbox]");
       if(entry=="D3D12ConfigureVirtualMemoryX")details.Append("  [pendente]");
       if(entry=="D3D12SerializeVersionedRootSignature")details.Append("  [exportação Windows testada no DARKFORG3X]");
       if(dll.Equals("xmem.dll",StringComparison.OrdinalIgnoreCase)){
        switch(entry){
         case "XMemAllocatePhysicalPages":case "XMemFreePhysicalPages":
         case "XMemMapPhysicalPages":case "XMemMapPhysicalPagesScatter":
          details.Append("  [teste local de páginas de 64 KiB, sem mapeamento físico Xbox]");break;
         case "XMemAlloc":case "XMemAllocDefault":case "XMemFree":case "XMemFreeDefault":
         case "XMemVirtualAlloc":case "XMemIsToolsMemAvailable":
          details.Append("  [exportação local parcial, perfil Windows]");break;
         default:details.Append("  [interface Xbox pendente]");break;}
       }
       details.AppendLine();
      }
     }
     if(absent){
      missing.Add(dll);
      if(modules.Contains(dll))blocked=true;
     }
    }
    throw new InvalidDataException();
   }
  }catch(Exception e){blocked=true;return "Diagnóstico incompleto. "+e.Message;}
 }
}
