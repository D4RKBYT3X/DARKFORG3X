using System;
using System.IO;
internal static class HeaderCheck {
 internal static bool Read(string path,out string status,bool library=false){
  status="Arquivo ausente ou inacessível.";
  if(!File.Exists(path))return false;
  try{
   using(var r=new BinaryReader(File.OpenRead(path))){
    var stream=r.BaseStream;
    status="Cabeçalho de executável inválido ou incompleto.";
    if(stream.Length<64 || r.ReadUInt16()!=0x5a4d)return false;
    stream.Position=60;
    long start=r.ReadUInt32();
    if(start<64 || start+24>stream.Length)return false;
    stream.Position=start;
    if(r.ReadUInt32()!=0x4550)return false;
    int machine=r.ReadUInt16(), sections=r.ReadUInt16();
    stream.Position=start+20;
    int size=r.ReadUInt16(), flags=r.ReadUInt16();
    if(!library&&(flags&0x2000)!=0){status="Biblioteca DLL. Selecione um aplicativo.";return false;}
    if((flags&2)==0 || sections<1 || sections>96 || size<70 || start+24+size+40*sections>stream.Length)return false;
    int magic=r.ReadUInt16();
    if(machine!=0x8664 && machine!=0x14c){
     status=machine==0xaa64?"ARM64 fora do suporte deste launcher.":"Arquitetura não reconhecida pelo launcher.";
     return false;
    }
    if(magic!=(machine==0x8664?0x20b:0x10b))return false;
    stream.Position=start+24+68;
    int sub=r.ReadUInt16();
    if(sub!=2 && sub!=3){status="Subsistema fora do suporte para aplicativos Windows.";return false;}
    status=(machine==0x8664?"PE32+":"PE32")+(sub==2?"   /   Interface gráfica":"   /   Console");
    return true;
   }
  }catch(IOException){status="Não foi possível ler o arquivo.";return false;}
   catch(UnauthorizedAccessException){status="Acesso negado ao arquivo.";return false;}
 }
}
