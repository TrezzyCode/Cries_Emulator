using System;using System.Collections.Generic;using System.IO;
namespace Cries.FovTraining {
 internal static class DrawCensusWire {
  static string Hex(byte[] b){return BitConverter.ToString(b).Replace("-","").ToLowerInvariant();}
  internal static object Parse(byte[] bytes){
   if(bytes==null||bytes.Length<80||bytes.Length>80+128*144)throw new InvalidDataException("Census payload size");
   using(var reader=new BinaryReader(new MemoryStream(bytes,false))){
    uint schema=reader.ReadUInt32(),status=reader.ReadUInt32(),capacity=reader.ReadUInt32(),count=reader.ReadUInt32();
    if(schema!=1||status<1||status>4||capacity!=128||count>128||bytes.Length!=80+count*144)throw new InvalidDataException("Census payload header");
    ulong deadline=reader.ReadUInt64(),started=reader.ReadUInt64(),last=reader.ReadUInt64(),ended=reader.ReadUInt64(),total=reader.ReadUInt64(),unattributed=reader.ReadUInt64(),overflow=reader.ReadUInt64(),saturated=reader.ReadUInt64();
    if(started==0||deadline<=started||deadline-started>15000||last<started||status==1&&ended!=0||status==2&&ended!=deadline||status==3&&(ended<started||ended>deadline)||status==4&&ended<started)throw new InvalidDataException("Census payload time");
    var rows=new List<object>();var keys=new HashSet<string>();ulong attributed=0;
    for(uint i=0;i<count;i++){
     ulong group=reader.ReadUInt64(),context=reader.ReadUInt64(),programGeneration=reader.ReadUInt64(),link=reader.ReadUInt64();uint program=reader.ReadUInt32(),mode=reader.ReadUInt32(),indexed=reader.ReadUInt32(),role=reader.ReadUInt32();
     byte[] vertex=reader.ReadBytes(32),fragment=reader.ReadBytes(32);ulong draws=reader.ReadUInt64(),submitted=reader.ReadUInt64(),nonpositive=reader.ReadUInt64();uint used=reader.ReadUInt32(),reserved=reader.ReadUInt32();
     if(group==0||context==0||programGeneration==0||link==0||program==0||indexed>1||used!=1||reserved!=0||nonpositive>draws)throw new InvalidDataException("Census entry identity");
     string key=group+":"+context+":"+programGeneration+":"+link+":"+program+":"+mode+":"+indexed+":"+role;if(!keys.Add(key))throw new InvalidDataException("Duplicate census key");
     if(saturated==0){if(ulong.MaxValue-attributed<draws)throw new InvalidDataException("Census totals overflow");attributed+=draws;}
     rows.Add(new{shareGroup=group,contextGeneration=context,programGeneration=programGeneration,linkGeneration=link,program=program,mode=mode,indexed=indexed!=0,role=role,vertex=Hex(vertex),fragment=Hex(fragment),draws=draws,submitted=submitted,nonpositive=nonpositive});
    }
    if(saturated==0&&(unattributed>total||overflow>total-unattributed||attributed!=total-unattributed-overflow))throw new InvalidDataException("Census totals mismatch");
    return new{schema=schema,status=status,capacity=capacity,deadline=deadline,started=started,last=last,ended=ended,total=total,unattributed=unattributed,overflow=overflow,saturated=saturated,entries=rows,scope="Observed regular DrawArrays/DrawElements calls; submitted is vertices/indices, not triangles, pixels, textures or GPU time"};
   }
  }
 }
}
