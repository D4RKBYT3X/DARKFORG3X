const char shader[]=R"(
cbuffer Params : register(b0){float time; float3 pad;};
float4 vs(uint i:SV_VertexID):SV_Position{
 return float4(i==2?3:-1,i==1?3:-1,0,1);
}
float3 rot(float3 p){
 float a=time*.65+.48;
 p.xz=mul(float2x2(cos(a),-sin(a),sin(a),cos(a)),p.xz);
 p.xy=mul(float2x2(.94,-.342,.342,.94),p.xy);
 return p;
}
float4 ps(float4 pos:SV_Position):SV_Target{
 float2 uv=(pos.xy-float2(960,540))/540;
 float3 eye=float3(0,0,-4),ray=normalize(float3(uv.x,-uv.y,2.35));
 float3 o=rot(eye),d=rot(ray);
 float3 nearT=(-.78-o)/d,farT=(.78-o)/d;
 float3 lo=min(nearT,farT),hi=max(nearT,farT);
 float t=max(lo.x,max(lo.y,lo.z));
 float3 red=float3(1,.045,.12);
 float3 color=float3(.035,.038,.06)+red*.23*exp(-2*dot(uv,uv));
 if(ray.y<-.001){
  float3 floorP=eye+ray*(-1.42/ray.y);
  float2 g=floorP.xz*1.4;
  float2 grid=abs(frac(g-.5)-.5)/max(fwidth(g),.001);
  color+=red*(.32*saturate(1-min(grid.x,grid.y))+.23*exp(-abs(floorP.x)))*exp(-.14*abs(floorP.z));
 }
 if(t<min(hi.x,min(hi.y,hi.z))){
  float3 p=o+d*t;
  float3 n=-sign(d)*step(t.xxx,lo);
  float3 q=abs(p);
  float edge=.78-(q.x+q.y+q.z-max(q.x,max(q.y,q.z))-min(q.x,min(q.y,q.z)));
  float light=saturate(dot(n,rot(normalize(float3(-.6,.9,-.5)))));
  float band=abs(frac((p.x+p.y+p.z)*4-time*.35)-.5);
  color=float3(.09,.095,.14)+light*float3(.35,.34,.4)+red*(.8*exp(-edge*24)+.26*exp(-band*24));
  color=lerp(color,float3(1,.64,.52),1-smoothstep(.003,.009,edge));
 }
 return float4(color,1);
}
)";
LRESULT CALLBACK windowProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_KEYDOWN&&w==VK_ESCAPE){DestroyWindow(h);return 0;}
 if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
 return DefWindowProcW(h,m,w,l);
}
