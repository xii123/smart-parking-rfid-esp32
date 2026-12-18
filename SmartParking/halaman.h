// Tampilan dashboard (HTML, CSS, JavaScript). Ubah tampilan di file ini saja;
// mekanisme parkir ada di file lain. Tanpa pustaka luar: ESP32 tidak punya internet.
// Data diambil dari /api/status (lihat web_dashboard.h).
#pragma once
#include <Arduino.h>

inline const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#cfd5d8">
<title>Smart Parking</title>
<style>
:root{
  --ink:#15171c;--mute:#6c727a;--line:#e6e7e9;--card:rgba(255,255,255,.58);
  --yellow:#e8b93e;--go:#1d8a4c;--stop:#c53b3b;
}
*{box-sizing:border-box}
html{background:#e4e3dd}
body{margin:0;min-height:100vh;color:var(--ink);letter-spacing:-.005em;
  font:15px/1.45 -apple-system,BlinkMacSystemFont,"SF Pro Text","Segoe UI Variable Text","Segoe UI",Roboto,sans-serif;
  background:linear-gradient(180deg,#cdd3d6,#efe9da) fixed}
main{max-width:1240px;margin:auto;padding:14px 12px 32px}
h1,h2{margin:0;font-weight:500;letter-spacing:-.015em}
h1{font-size:1.25rem}
h2{font-size:1.2rem;margin-bottom:14px}
header{display:flex;justify-content:space-between;align-items:center;gap:12px;background:var(--card);
  border:1px solid #fff;border-radius:99px;padding:9px 9px 9px 24px;margin-bottom:12px}
.link{display:flex;align-items:center;gap:8px;background:#fff;border-radius:99px;padding:9px 16px;font-size:.85rem}
.dot{width:8px;height:8px;border-radius:50%;background:var(--yellow);flex:none}
.link.on .dot{background:var(--go)}
.link.off .dot{background:var(--stop)}
.grid{display:grid;gap:12px;grid-template-columns:minmax(0,1fr)}
.card{background:var(--card);border-radius:22px;padding:18px;min-width:0}
.card.solid{background:#fff}
.head{display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:10px;margin-bottom:14px}
.head h2{margin:0}
.tools{display:flex;gap:6px;flex-wrap:wrap}
button{font:inherit;font-size:.9rem;color:var(--ink);background:#fff;border:0;border-radius:99px;min-width:40px;height:40px;padding:0 18px;cursor:pointer}
button:hover{background:#f3f3f1}
button[aria-pressed="true"]{background:var(--yellow)}
button:focus-visible,canvas:focus-visible{outline:2px solid var(--ink);outline-offset:2px}
.stage{position:relative;background:#fff;border-radius:18px;overflow:hidden;height:66vw;min-height:280px;max-height:520px}
canvas{display:block;width:100%;height:100%;touch-action:pan-y;cursor:grab}
canvas:active{cursor:grabbing}
.hint{margin:10px 2px 0;font-size:.8rem;color:var(--mute)}
.headline{margin:0 0 12px;font-size:2rem;line-height:1.15;font-weight:500;letter-spacing:-.025em}
.full .headline{color:var(--stop)}
.ticks{display:flex;gap:3px;height:58px;margin-bottom:12px}
.ticks i{flex:1;border-radius:4px;background:#fff}
.ticks i.on{background:var(--yellow)}
.tiles{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.tile{background:rgba(255,255,255,.82);border:1px solid #fff;border-radius:14px;padding:10px 14px;min-width:0}
.tile b{display:block;font-weight:500;font-size:1.15rem;font-variant-numeric:tabular-nums}
.tile span{font-size:.82rem;color:var(--mute)}
.go{color:var(--go)}.stop{color:var(--stop)}.warm{color:#8a6200}
.message{margin:12px 2px 0;color:var(--mute)}
.row{display:flex;justify-content:space-between;gap:10px;padding:9px 0;border-top:1px solid rgba(21,23,28,.08)}
.row:first-child{border-top:0}
.row>span:first-child{color:var(--mute)}
.row>span:last-child{text-align:right}
.uid{font-size:2.1rem;line-height:1.15;font-weight:500;letter-spacing:-.01em;font-variant-numeric:tabular-nums;margin:0}
.verdict{margin:2px 0 14px}
ul{list-style:none;margin:0;padding:0}
li{display:grid;grid-template-columns:1fr auto auto;gap:14px;padding:8px 0;border-top:1px solid var(--line);font-size:.88rem;font-variant-numeric:tabular-nums}
li small{color:var(--mute);font-size:inherit}
.chart{position:relative;height:130px}
.chart svg{width:100%;height:100%;overflow:visible;touch-action:pan-y}
.tip{position:absolute;top:0;transform:translateX(-50%);background:var(--ink);color:#fff;border-radius:8px;padding:4px 9px;font-size:.78rem;white-space:nowrap;pointer-events:none}
.note{margin:10px 0 0;font-size:.8rem;color:var(--mute)}
.warn{margin:0 0 12px;padding:12px 18px;border-radius:14px;background:#fff3cf;border:1px solid var(--yellow)}
[hidden]{display:none!important}
.side{display:flex;flex-direction:column;gap:12px;min-width:0}
@media(max-width:559px){.card{padding:14px}.tools{width:100%;flex-wrap:nowrap}.tools button{padding:0 9px;white-space:nowrap;font-size:.82rem}#tilt,#top{flex:1}}
@media(min-width:720px){.grid{grid-template-columns:repeat(2,minmax(0,1fr))}.area{grid-column:1/-1}.side{grid-column:1/-1}}
@media(min-width:1040px){
  .grid{grid-template-columns:minmax(0,.8fr) minmax(0,1.25fr) minmax(0,1fr);align-items:start}
  .area{grid-column:1/3;grid-row:1}
  .device{grid-column:1;grid-row:2;align-self:stretch}
  .last{grid-column:2;grid-row:2;align-self:stretch}
  .side{grid-column:3;grid-row:1/3}
  .stage{height:470px}
}
@media(prefers-reduced-motion:reduce){*{animation:none!important;transition:none!important}}
</style>
</head>
<body>
<main>
<header>
  <h1>Smart Parking</h1>
  <div class="link" id="link"><i class="dot"></i><span id="linkText">Menghubungkan</span></div>
</header>
<p class="warn" id="off" hidden>Koneksi ke ESP32 terputus. Angka di bawah mungkin sudah lama. Pastikan HP masih tersambung ke WiFi SmartParking.</p>
<p class="warn" id="rfid" hidden>Pembaca kartu RC522 tidak merespons. Cek kabelnya.</p>
<p class="warn" id="diff" hidden>Jumlah mobil dari gerbang berbeda dengan sensor slot.</p>

<div class="grid">
  <section class="card area">
    <div class="head">
      <h2>Area parkir</h2>
      <div class="tools">
        <button id="tilt" aria-pressed="true">Tampak miring</button>
        <button id="top" aria-pressed="false">Tampak atas</button>
        <button id="zin" aria-label="Perbesar">+</button>
        <button id="zout" aria-label="Perkecil">&minus;</button>
      </div>
    </div>
    <div class="stage"><canvas id="scene" tabindex="0" role="img" aria-label="Maket parkir 3D"></canvas></div>
    <p class="hint">Geser untuk memutar, cubit atau gulir untuk zoom</p>
  </section>

  <aside class="side">
    <section class="card" aria-live="polite">
      <h2>Ringkasan</h2>
      <p class="headline" id="headline">Memuat</p>
      <div class="ticks" id="ticks"></div>
      <div class="tiles">
        <div class="tile"><b id="used">-</b><span>Slot terisi</span></div>
        <div class="tile"><b id="cars">-</b><span>Mobil lewat gerbang</span></div>
      </div>
    </section>
    <section class="card">
      <h2>Palang</h2>
      <div class="tiles">
        <div class="tile"><b id="gin">-</b><span>Masuk</span></div>
        <div class="tile"><b id="gout">-</b><span>Keluar</span></div>
      </div>
      <p class="message" id="message">Menunggu ESP32</p>
    </section>
    <section class="card">
      <h2>Keterisian</h2>
      <div class="chart" id="chart"><svg id="svg" preserveAspectRatio="none"></svg><div class="tip" id="tip" hidden></div></div>
      <p class="note" id="chartNote">Menunggu data</p>
    </section>
  </aside>

  <section class="card device">
    <h2>Perangkat</h2>
    <div id="sensors"></div>
    <div>
      <div class="row"><span>Pembaca kartu</span><span id="srfid">-</span></div>
      <div class="row"><span>Sensor keluar</span><span id="sexit">-</span></div>
      <div class="row"><span>Lampu hijau</span><span id="lg">-</span></div>
      <div class="row"><span>Lampu merah</span><span id="lr">-</span></div>
    </div>
    <p class="note" id="meta"></p>
  </section>

  <section class="card solid last">
    <h2>Kartu terakhir</h2>
    <p class="uid" id="uid">-</p>
    <p class="verdict" id="verdict">Belum ada kartu ditempelkan</p>
    <ul id="log"></ul>
  </section>
</div>
</main>

<script>
"use strict";
const $=id=>document.getElementById(id);
const still=matchMedia("(prefers-reduced-motion:reduce)").matches;

/* ---------- Maket 3D (satuan cm, sama dengan folder maket/) ---------- */
const cv=$("scene"),cx=cv.getContext("2d");
const HOME=innerWidth<560?{yaw:-.12,pitch:1.05,zoom:1.06}:{yaw:-.18,pitch:.95,zoom:.94};
const cam={yaw:still?HOME.yaw:-.9,pitch:HOME.pitch,zoom:still?1:.85};
const goal=Object.assign({},HOME);
let W=0,H=0,scale=1,dirty=true,state=null;
/* Denah menurut foto maket (cm; x ke kanan, z ke belakang; sisi depan = RC522 dan servo).
   Dari kiri: rumah kayu, lorong jalan di sampingnya, lalu slot P1 (depan) sampai P4 (belakang) di
   samping lorong, kertas label di kanan slot, kotak kayu di kanan belakang. Mobil masuk lewat lajur
   depan kiri, naik di lajur UP_X (dekat rumah), lalu belok ke kanan ke slot. Mobil keluar mundur ke
   lajur DOWN_X (dekat slot), turun, lalu ke kanan melewati palang keluar. */
const SX=1.7,SLOT_ZS=[12,7,2,-3];   /* indeks sensor 0 di belakang. Label dibalik: indeks 0 = P4 ... indeks 3 = P1 (P1 paling depan) */
const plabel=i=>SLOT_ZS.length-i;
const UP_X=-11,DOWN_X=-6.5,ENTRY_Z=-12.5,EXIT_Z=-8.5,GATE_IN_X=-17,GATE_OUT_X=23;
const cars=SLOT_ZS.map(()=>({here:false,s:0,dir:0}));
const gate={in:0,out:0};
let firstData=true,latest=-1;
/* Mobil yang kartunya baru diterima: masuk lewat gerbang, menunggu di jalan
   sampai sensor slot mendeteksinya. Kartu ditolak tidak memunculkan mobil. */
let guest=null,seq=null;
const WAIT_MS=30000;
const FONT=getComputedStyle(document.body).fontFamily;

function resize(){
  const d=Math.min(devicePixelRatio||1,2),r=cv.getBoundingClientRect();
  W=r.width;H=r.height;cv.width=W*d;cv.height=H*d;cx.setTransform(d,0,0,d,0,0);dirty=true;
}
new ResizeObserver(resize).observe(cv);

function project(p){
  const cy=Math.cos(cam.yaw),sy=Math.sin(cam.yaw),cp=Math.cos(cam.pitch),sp=Math.sin(cam.pitch);
  const x=p[0]*cy-p[2]*sy,z=p[0]*sy+p[2]*cy,y=p[1];
  const depth=z*cp-y*sp,up=y*cp+z*sp,k=scale*140/(140+depth);
  return [W/2+x*k,H/2-up*k,depth];
}
function shade(hex,f){
  const n=parseInt(hex.slice(1),16);
  return "rgb("+[n>>16,n>>8&255,n&255].map(v=>Math.min(255,v*f)|0).join(",")+")";
}
function poly(pts,fill,stroke,lw){
  cx.beginPath();
  pts.forEach((p,i)=>i?cx.lineTo(p[0],p[1]):cx.moveTo(p[0],p[1]));
  cx.closePath();
  if(fill){cx.fillStyle=fill;cx.fill();}
  if(stroke){cx.strokeStyle=stroke;cx.lineWidth=lw||1;cx.stroke();}
}
const flat=(x,z,w,d,y)=>[[x-w/2,y,z-d/2],[x+w/2,y,z-d/2],[x+w/2,y,z+d/2],[x-w/2,y,z+d/2]].map(project);
function line(a,b,color,lw,dash){
  const p=project(a),q=project(b);
  cx.beginPath();cx.moveTo(p[0],p[1]);cx.lineTo(q[0],q[1]);
  cx.strokeStyle=color;cx.lineWidth=lw;cx.setLineDash(dash||[]);cx.stroke();cx.setLineDash([]);
}
/* Prisma tegak dari garis luar (x,z) antara ketinggian y0 dan y1.
   Sisi yang menghadap kamera saja yang dikumpulkan. */
function prism(out,outline,y0,y1,color,flatColor){
  const lo=outline.map(p=>project([p[0],y0,p[1]])),hi=outline.map(p=>project([p[0],y1,p[1]]));
  const found=[];
  const add=(q,light)=>{
    let area=0;
    for(let i=0;i<q.length;i++){const a=q[i],b=q[(i+1)%q.length];area+=a[0]*b[1]-b[0]*a[1];}
    if(area<0)found.push({q,fill:flatColor?color:shade(color,light),depth:q.reduce((s,p)=>s+p[2],0)/q.length});
  };
  const n=outline.length;
  for(let i=0;i<n;i++){
    const j=(i+1)%n,a=outline[i],b=outline[j],len=Math.hypot(b[0]-a[0],b[1]-a[1])||1;
    /* cahaya dari arah atas kiri depan */
    add([lo[i],lo[j],hi[j],hi[i]],.84+.1*((b[1]-a[1])*-.6+(b[0]-a[0])*.4)/len);
  }
  add(hi,1);
  found.sort((a,b)=>b.depth-a.depth).forEach(f=>out.push(f));
}
function box(out,x,y,z,w,h,d,color,rot){
  const c=Math.cos(rot||0),s=Math.sin(rot||0);
  prism(out,[[-w/2,-d/2],[w/2,-d/2],[w/2,d/2],[-w/2,d/2]].map(([a,b])=>[x+a*c-b*s,z+a*s+b*c]),y-h/2,y+h/2,color);
}
/* Satu benda = satu kelompok, supaya bagian-bagiannya tidak saling menembus. */
function object(groups,x,y,z,build,edge){
  const faces=[];build(faces);
  groups.push({faces,edge,depth:project([x,y,z])[2]});
}
/* Benda bersisi datar bebas bentuk. Sisi yang menghadap kamera saja yang digambar; arah luar
   dihitung dari titik tengah benda, jadi urutan titik pada sisi tidak perlu diatur. */
function solid(out,v,faces,color){
  const c=[0,1,2].map(k=>v.reduce((s,p)=>s+p[k],0)/v.length);
  const sy=Math.sin(cam.yaw),cy=Math.cos(cam.yaw),sp=Math.sin(cam.pitch),cp=Math.cos(cam.pitch);
  const found=[];
  for(const f of faces){
    const a=v[f[0]],b=v[f[1]],e=v[f[2]];
    let n=[(b[1]-a[1])*(e[2]-a[2])-(b[2]-a[2])*(e[1]-a[1]),(b[2]-a[2])*(e[0]-a[0])-(b[0]-a[0])*(e[2]-a[2]),(b[0]-a[0])*(e[1]-a[1])-(b[1]-a[1])*(e[0]-a[0])];
    const m=f.map(i=>v[i]),mid=[0,1,2].map(k=>m.reduce((s,p)=>s+p[k],0)/m.length);
    if(n[0]*(mid[0]-c[0])+n[1]*(mid[1]-c[1])+n[2]*(mid[2]-c[2])<0)n=n.map(x=>-x);
    const len=Math.hypot(n[0],n[1],n[2])||1;n=n.map(x=>x/len);
    if(n[0]*sy*cp-n[1]*sp+n[2]*cy*cp>=0)continue;
    const q=m.map(project);
    found.push({q,fill:shade(color,.8+.22*n[1]-.1*n[0]),depth:q.reduce((s,p)=>s+p[2],0)/q.length});
  }
  found.sort((a,b)=>b.depth-a.depth).forEach(f=>out.push(f));
}
/* Lingkaran datar di lantai atau di dinding depan (menghadap kamera di depan). */
const ring=(x,y,z,r,wall)=>Array.from({length:16},(_,k)=>{
  const a=k/16*Math.PI*2;return project(wall?[x+r*Math.cos(a),y+r*Math.sin(a),z]:[x+r*Math.cos(a),y,z+r*Math.sin(a)]);});
/* Posisi di sepanjang lintasan, t dari 0 sampai 1. */
function along(path,t){
  const len=path.slice(1).map((p,k)=>Math.hypot(p[0]-path[k][0],p[1]-path[k][1]));
  let s=t*len.reduce((x,y)=>x+y,0),k=0;
  while(k<len.length-1&&s>len[k])s-=len[k++];
  const a=path[k],b=path[k+1],f=len[k]?Math.min(1,s/len[k]):0;
  return [a[0]+(b[0]-a[0])*f,a[1]+(b[1]-a[1])*f,Math.atan2(b[1]-a[1],b[0]-a[0])];
}
/* Mobil parkir menghadap +x (hidung masuk slot).
   dir 1: masuk dari lajur depan, naik di UP_X, belok ke slot (s negatif = masih di lajur depan).
   dir -1: antre keluar. Mobil mundur dari slot ke DOWN_X, turun, lalu ke kanan; berbaris dengan
   jarak GAP di belakang mobil di depannya dan berhenti di depan palang keluar (STOP_X) sampai FC-51
   mendeteksi dan palang terbuka (go). Satu pembukaan palang melepas satu mobil. Mobil yang belum
   kebagian tempat menunggu lurus di dalam slotnya. Tanpa sensor keluar, mobil langsung jalan. */
const GAP=10,SPEED=17,STOP_X=17.5,END_X=34,TURN=3,BLEND=3;
const leave=[];   /* indeks mobil yang antre keluar, yang paling depan lebih dulu */
const GUEST=[[-29,ENTRY_Z],[UP_X,ENTRY_Z]],GLEN=UP_X+29;
const enterPath=i=>[[UP_X,ENTRY_Z],[UP_X,SLOT_ZS[i]],[SX,SLOT_ZS[i]]];
const exitPath=i=>[[SX,SLOT_ZS[i]],[DOWN_X,SLOT_ZS[i]],[DOWN_X,EXIT_Z],[END_X,EXIT_Z]];
const pathLen=p=>p.slice(1).reduce((s,q,k)=>s+Math.hypot(q[0]-p[k][0],q[1]-p[k][1]),0);
const turnTo=(a,b,f)=>a+Math.atan2(Math.sin(b-a),Math.cos(b-a))*f;
/* Posisi dan arah mobil sejauh s dari awal lintasan; arah berputar halus di tikungan.
   flip: mobil mundur di segmen pertama. r0: arah awal sebelum lintasan. */
function poseOn(path,s,flip,r0){
  const len=path.slice(1).map((q,k)=>Math.hypot(q[0]-path[k][0],q[1]-path[k][1]));
  let k=0,rem=Math.max(0,s);
  while(k<len.length-1&&rem>len[k])rem-=len[k++];
  rem=Math.min(rem,len[k]);
  const a=path[k],b=path[k+1],f=len[k]?rem/len[k]:0;
  const ang=i=>Math.atan2(path[i+1][1]-path[i][1],path[i+1][0]-path[i][0])+(flip&&i===0?Math.PI:0);
  let r=ang(k);
  if(rem<BLEND){
    if(k>0)r=turnTo(ang(k-1),r,rem/BLEND);
    else if(r0!==undefined)r=turnTo(r0,r,rem/BLEND);
  }
  return [a[0]+(b[0]-a[0])*f,a[1]+(b[1]-a[1])*f,r];
}
function carPose(i,c){
  if(!c.dir)return [SX,SLOT_ZS[i],0];
  if(c.dir>0)return c.s<0?poseOn(GUEST,GLEN+c.s,false):poseOn(enterPath(i),c.s,false,0);
  return poseOn(exitPath(i),c.s,true);
}
function moveLeaving(dt){
  let ahead=null;   /* jarak mobil di depan ke garis berhenti; negatif bila sudah lewat */
  for(let k=0;k<leave.length;k++){
    const i=leave[k],c=cars[i],a=DOWN_X-SX,b=SLOT_ZS[i]-EXIT_Z,stop=a+b+STOP_X-DOWN_X,end=a+b+END_X-DOWN_X;
    let lim=c.go?end:stop;
    if(ahead!==null)lim=Math.min(lim,stop-ahead-GAP);
    /* keluar slot hanya bila ada tempat sampai selesai belok; kalau tidak, tetap diam di dalam slot */
    const ready=c.s>0||lim>=a+TURN;
    const to=ready?Math.max(c.s,still?lim:Math.min(lim,c.s+SPEED*dt)):c.s;
    if(to>c.s){c.s=to;dirty=true;}
    ahead=stop-c.s;
    if(c.s>=end-.01){c.dir=0;c.go=false;c.s=0;leave.splice(k--,1);dirty=true;}
  }
}
const guestPose=()=>poseOn(GUEST,guest.t*GLEN,false);
/* Mobil putih: badan membulat, kaca gelap, lampu belakang merah. Depan = sumbu x positif. */
const BODY=[[-4.1,-1.3],[-3.5,-1.9],[2.4,-1.9],[3.6,-1.55],[4.1,-.8],[4.1,.8],[3.6,1.55],[2.4,1.9],[-3.5,1.9],[-4.1,1.3]];
const GLASS=[[-2.7,-1.5],[1.1,-1.65],[1.9,-1],[1.9,1],[1.1,1.65],[-2.7,1.5]];
const ROOF=[[-1.9,-1.3],[.3,-1.35],[.55,-.9],[.55,.9],[.3,1.35],[-1.9,1.3]];
function car(groups,pose){
  const [x,z,r]=pose,cs=Math.cos(r),sn=Math.sin(r);
  const at=(dx,dz)=>[x+dx*cs-dz*sn,z+dx*sn+dz*cs];
  const turned=o=>o.map(p=>at(p[0],p[1]));
  object(groups,x,1.5,z,f=>{
    prism(f,turned(BODY).map(p=>[p[0]+.35,p[1]+.45]),.08,.09,"rgba(21,23,28,.13)",true);
    for(const [dx,dz] of [[-2.5,-1.75],[2.5,-1.75],[-2.5,1.75],[2.5,1.75]]){const w=at(dx,dz);box(f,w[0],.6,w[1],1.5,1.2,.55,"#23262c",r);}
    prism(f,turned(BODY),.55,1.75,"#e9ebee");
    prism(f,turned(GLASS),1.75,2.6,"#2a2f37");
    prism(f,turned(ROOF),2.6,2.85,"#f7f8f9");
    for(const dz of [-1.15,1.15]){
      const t=at(-4,dz);box(f,t[0],1.45,t[1],.3,.45,.8,"#e0453e",r);
      const h=at(3.95,dz*.8);box(f,h[0],1.45,h[1],.3,.4,.6,"#ffe9a8",r);
    }
  },"rgba(40,44,52,.42)");
}
function text(label,x,z,size,color){
  const p=project([x,.15,z]);
  cx.fillStyle=color;cx.textAlign="center";cx.textBaseline="middle";
  cx.font=Math.max(10,scale*size)+"px "+FONT;cx.fillText(label,p[0],p[1]);
}
function draw(){
  if(!W)return;
  cx.clearRect(0,0,W,H);
  /* skala memperhitungkan putaran agar pelat selalu muat */
  const span=55*Math.abs(Math.cos(cam.yaw))+30*Math.abs(Math.sin(cam.yaw));
  scale=Math.min(W/(span+4),H/36)*cam.zoom;
  const d=state;

  const under=[];box(under,0,-.8,0,55,1.6,30,"#d9dbde");under.forEach(f=>poly(f.q,f.fill));
  poly(flat(0,0,55,30,0),"#fafafa","#e2e3e6");
  /* jalan: dua lajur di depan (masuk z=-12, keluar z=-7) dan lorong ke slot (naik x=9, turun x=13.5) */
  poly(flat(0,-10,55,9.4,.02),"#eceef0");
  poly(flat((UP_X+DOWN_X)/2,4.6,9.5,19.8,.02),"#eceef0");
  line([(UP_X+DOWN_X)/2,.05,-5],[(UP_X+DOWN_X)/2,.05,14],"#c3c7cc",1.5,[8,8]);
  line([-12,.05,-10.5],[26,.05,-10.5],"#c3c7cc",1.5,[8,8]);
  /* kertas P1-P4 di kanan slot */
  poly(flat(8.8,4.6,4,19.8,.03),"#ffffff","#e2e4e8");
  SLOT_ZS.forEach((z,i)=>{
    const has=d&&d.installed[i],busy=has&&d.slots[i];
    if(busy&&i===latest)poly(flat(SX+.1,z,9.2,4.6,.05),"#fcf1cf","#e8b93e",2);
    text("P"+plabel(i),8.8,z,1.5,has||!d?"#3c4047":"#9aa0a8");
    if(d&&!has&&!busy)text("belum dipasang",SX+1,z,.8,"#8b9097");
  });
  for(const z of [14.5,9.5,4.5,-.5,-5])line([-3.1,.08,z],[6.4,.08,z],"#d5d7db",1.5);
  /* lubang kepala sensor TCRT5000 di tengah slot */
  SLOT_ZS.forEach(z=>poly(ring(SX,.07,z,.55),"#2a2d33"));
  if(d){text("Masuk",-23,-14.3,1.2,"#6c727a");text("Keluar",23,-14.3,1.2,"#6c727a");}

  const groups=[];
  /* dua gerbang: servo SG90 di tiang, lengan yang berputar naik menutup lajur */
  for(const [x,key] of [[GATE_IN_X,"in"],[GATE_OUT_X,"out"]]){
    const a=gate[key]*1.35;
    object(groups,x,2,-4.5,f=>box(f,x,2,-4.5,1.6,4,1.6,"#2f6fd6"));
    for(let k=0;k<8;k++){
      const s=(k+.5)*9/8,y=4+Math.sin(a)*s,z=-4.5-Math.cos(a)*s;
      object(groups,x,y,z,f=>box(f,x,y,z,.6,.6,9/8+.05,k%2?"#f4f4f5":"#e8b93e"));
    }
  }
  /* RC522 sebelum gerbang masuk, FC-51 sebelum gerbang keluar */
  object(groups,-24,.4,-8,f=>{box(f,-24,.35,-8,4.4,.7,3.2,"#2b5fb8");box(f,-24,.8,-8,2.8,.2,2.2,"#e9eef6");});
  object(groups,16,.5,-11.9,f=>{box(f,16,.4,-11.9,3.2,.6,1.2,"#2b5fb8");box(f,16,1.0,-11.9,.9,.7,.9,"#23262c");});
  /* LED per slot (74HC595) di sisi kanan kertas: hijau bila kosong, merah bila terisi */
  SLOT_ZS.forEach((z,i)=>{
    const has=d&&d.installed[i],busy=has&&d.slots[i];
    for(const [dz,on,off,lit] of [[1,"#2fc46e","#cfdcd4",has&&!busy],[-1,"#e5484d","#e4d3d3",busy]])
      object(groups,11.7,.4,z+dz,f=>box(f,11.7,.4,z+dz,.8,.8,.8,lit?on:off));
  });
  /* rumah kayu di kiri belakang (tempat LED) */
  object(groups,-20.1,3,7.5,f=>{
    box(f,-20.1,2.75,7.5,11.8,5.5,13,"#c9c5b2");
    const L=-26.6,R=-13.6,Z0=.4,Z1=14.6,C=-20.1;
    solid(f,[[L,5.5,Z0],[R,5.5,Z0],[C,9.5,Z0],[L,5.5,Z1],[R,5.5,Z1],[C,9.5,Z1]],[[0,1,2],[3,4,5],[0,2,5,3],[1,2,5,4]],"#8f8672");
    if(Math.cos(cam.yaw)*Math.cos(cam.pitch)>.05){
      const w=[[-22.1,2.6],[-18.1,2.6],[-18.1,4.6],[-22.1,4.6]].map(([a,b])=>project([a,b,.97]));
      f.push({q:w,fill:"#f2ecc8",depth:0});
    }
  });
  /* kotak kayu berlubang bulat di kanan belakang */
  object(groups,22.25,3,6.5,f=>{
    box(f,22.25,3,6.5,9.5,6,9,"#d8b98d");
    if(Math.cos(cam.yaw)*Math.cos(cam.pitch)>.05){
      f.push({q:ring(22.25,3,1.97,2.4,true),fill:"#5a4330",depth:0});
      f.push({q:ring(22.25,3,1.96,1.7,true),fill:"#2e2218",depth:0});
    }
  });
  /* tiang lampu status hijau dan merah (GPIO 26 dan 27) di depan rumah */
  for(const [x,key,on,off] of [[-23,"ledGreen","#2fc46e","#cfdcd4"],[-20.5,"ledRed","#e5484d","#e4d3d3"]]){
    object(groups,x,3,-1.5,f=>{box(f,x,2.2,-1.5,.5,4.4,.5,"#b9bdc3");box(f,x,4.9,-1.5,1.5,1.5,1.5,d&&d[key]?on:off);});
  }
  cars.forEach((c,i)=>{if(c.here||c.dir)car(groups,carPose(i,c));});
  if(guest)car(groups,guestPose());
  groups.sort((a,b)=>b.depth-a.depth).forEach(g=>g.faces.forEach(f=>poly(f.q,f.fill,g.edge||f.fill,g.edge?.8:.6)));
}

let last=performance.now();
function frame(now){
  const dt=Math.min(.05,(now-last)/1000);last=now;
  for(const k of ["yaw","pitch","zoom"]){
    const diff=goal[k]-cam[k];
    if(Math.abs(diff)>.001){cam[k]+=diff*(still?1:Math.min(1,dt*(firstData?2.5:9)));dirty=true;}
  }
  if(state){
    for(const k of ["in","out"]){
      const want=(k==="in"?state.entry==="TERBUKA":state.exitOpen)?1:0,diff=want-gate[k];
      if(diff){gate[k]=still||Math.abs(diff)<.01?want:gate[k]+diff*Math.min(1,dt*6);dirty=true;}
    }
  }
  if(guest&&guest.t<1){guest.t=Math.min(1,guest.t+dt*SPEED/GLEN);dirty=true;}
  if(guest&&Date.now()-guest.since>WAIT_MS){guest=null;dirty=true;}
  cars.forEach((c,i)=>{
    if(c.dir>0){
      c.s+=SPEED*dt;dirty=true;
      if(c.s>=pathLen(enterPath(i))){c.s=0;c.dir=0;}
    }
  });
  moveLeaving(dt);
  if(dirty){dirty=false;draw();}
  requestAnimationFrame(frame);
}
requestAnimationFrame(frame);

/* geser, cubit, gulir, papan ketik */
const touches=new Map();let pinch=0;
const clamp=(v,a,b)=>Math.max(a,Math.min(b,v));
function turn(dx,dy){goal.yaw+=dx;goal.pitch=clamp(goal.pitch+dy,.25,1.5);firstData=false;dirty=true;}
function zoom(f){goal.zoom=clamp(goal.zoom*f,.6,2.6);firstData=false;}
cv.addEventListener("pointerdown",e=>{cv.setPointerCapture(e.pointerId);touches.set(e.pointerId,[e.clientX,e.clientY]);pinch=0;});
cv.addEventListener("pointermove",e=>{
  const p=touches.get(e.pointerId);if(!p)return;
  const n=[e.clientX,e.clientY];touches.set(e.pointerId,n);
  if(touches.size===1)turn((n[0]-p[0])*.008,(n[1]-p[1])*.006);
  else{const [a,b]=[...touches.values()],len=Math.hypot(a[0]-b[0],a[1]-b[1]);if(pinch)zoom(len/pinch);pinch=len;}
});
for(const t of ["pointerup","pointercancel"])cv.addEventListener(t,e=>{touches.delete(e.pointerId);pinch=0;});
cv.addEventListener("wheel",e=>{e.preventDefault();zoom(e.deltaY<0?1.1:1/1.1);},{passive:false});
cv.addEventListener("keydown",e=>{
  const k={ArrowLeft:[-.2,0],ArrowRight:[.2,0],ArrowUp:[0,.12],ArrowDown:[0,-.12]}[e.key];
  if(k){e.preventDefault();turn(k[0],k[1]);}
  else if(e.key==="+"||e.key==="=")zoom(1.15);
  else if(e.key==="-")zoom(1/1.15);
});
$("zin").onclick=()=>zoom(1.2);
$("zout").onclick=()=>zoom(1/1.2);
let top_=false;
function view(top){
  firstData=false;
  Object.assign(goal,top?{yaw:0,pitch:1.5,zoom:.86}:HOME);
  $("top").setAttribute("aria-pressed",top);$("tilt").setAttribute("aria-pressed",!top);
}
$("top").onclick=()=>view(true);
$("tilt").onclick=()=>view(false);

/* ---------- Grafik keterisian (hanya data yang benar-benar diterima) ---------- */
const hist=[];let hover=null;
function drawChart(){
  const svg=$("svg"),w=svg.clientWidth,h=svg.clientHeight;
  if(!hist.length||!w)return;
  const end=Date.now(),start=hist[0].t,span=Math.max(end-start,30000),cap=Math.max(1,state.capacity);
  const X=t=>(t-start)/span*w,Y=v=>h-6-v/cap*(h-14);
  let path="M0 "+Y(hist[0].v);
  for(let i=1;i<hist.length;i++)path+="H"+X(hist[i].t)+"V"+Y(hist[i].v);
  path+="H"+X(end);
  let mark="",tip=$("tip");
  if(hover===null)tip.hidden=true;
  else{
    const t=start+hover/w*span;
    if(t<=end){
      let p=hist[0];for(const q of hist)if(q.t<=t)p=q;
      mark='<line x1="'+hover+'" x2="'+hover+'" y1="0" y2="'+h+'" stroke="#8b9097" stroke-dasharray="3 4"/><circle cx="'+hover+'" cy="'+Y(p.v)+'" r="5" fill="#15171c"/>';
      tip.hidden=false;tip.style.left=clamp(hover,70,w-70)+"px";
      tip.textContent=p.v+" terisi, "+new Date(t).toLocaleTimeString("id-ID");
    }else tip.hidden=true;
  }
  svg.setAttribute("viewBox","0 0 "+w+" "+h);
  svg.innerHTML='<path d="'+path+"V"+Y(0)+'H0Z" fill="#e8b93e" opacity=".22"/><path d="'+path+'" fill="none" stroke="#d39f1f" stroke-width="2.5"/>'+
    '<line x1="0" x2="'+w+'" y1="'+Y(cap)+'" y2="'+Y(cap)+'" stroke="#d64545" stroke-dasharray="2 5"/>'+mark;
  $("chartNote").textContent="Garis merah = kapasitas ("+cap+" slot). Rentang "+Math.round((end-start)/1000)+" detik.";
}
$("chart").addEventListener("pointermove",e=>{hover=e.clientX-$("chart").getBoundingClientRect().left;if(state)drawChart();});
$("chart").addEventListener("pointerleave",()=>{hover=null;if(state)drawChart();});

/* ---------- Data dari ESP32 ---------- */
function put(el,text,kind){el.textContent=text;el.className=kind||"";}
const ago=s=>s<60?s+" dtk lalu":s<3600?Math.floor(s/60)+" mnt lalu":Math.floor(s/3600)+" jam lalu";
const RESULT={DITERIMA:["Diterima","go"],DITOLAK:["Ditolak","stop"],PENUH:["Parkir penuh","warm"],DAFTAR:["Mode daftar",""]};
const TICKS=36;
for(let i=0;i<TICKS;i++)$("ticks").appendChild(document.createElement("i"));

function apply(d){
  /* ringkasan mengikuti sensor slot (sama dengan gambar 3D), bukan hitungan gerbang */
  const used=d.slots.filter((b,i)=>d.installed[i]&&b).length,free=d.capacity-used,full=free<=0;
  d.slots.forEach((busy,i)=>{
    const c=cars[i],here=d.installed[i]&&busy;
    if(here!==c.here){
      c.here=here;c.dir=0;c.go=false;c.s=0;
      const q=leave.indexOf(i);if(q>=0)leave.splice(q,1);
      if(here&&!firstData)latest=i;
      if(here&&guest){
        /* mobil yang menunggu parkir ke slot ini */
        if(!still){c.dir=1;c.s=-(1-guest.t)*GLEN;}
        guest=null;
      }else if(!here&&!firstData){
        c.dir=-1;c.s=0;c.go=!d.exitSensor||d.exitOpen;leave.push(i);
      }
    }
  });
  /* palang keluar baru terbuka = FC-51 mendeteksi: lepaskan satu mobil yang menunggu */
  if(d.exitOpen&&!(state&&state.exitOpen)){
    const c=leave.map(i=>cars[i]).find(c=>!c.go);
    if(c)c.go=true;
  }
  if(seq!==null&&d.seq>seq&&d.log.length&&d.log[0].result==="DITERIMA"){
    const i=d.slots.findIndex((busy,k)=>d.installed[k]&&!busy&&!(cars[k].dir<0&&cars[k].s<14));
    if(i>=0)guest={slot:i,t:still?1:0,since:Date.now()};
  }
  seq=d.seq;
  state=d;dirty=true;
  if(firstData)setTimeout(()=>firstData=false,1400);
  document.body.classList.toggle("full",full);
  $("headline").textContent=full?"Parkir penuh":free+" dari "+d.capacity+" slot kosong";
  const lit=d.capacity?Math.round(used/d.capacity*TICKS):0;
  [...$("ticks").children].forEach((m,i)=>m.classList.toggle("on",i<lit));
  $("used").textContent=used;$("cars").textContent=d.cars;
  $("message").textContent=d.message;

  const e=d.entry;
  put($("gin"),e==="TERBUKA"?"Terbuka":e==="MENUNGGU"?"Tertutup":e.charAt(0)+e.slice(1).toLowerCase(),
    e==="TERBUKA"?"go":e==="DITOLAK"||e==="PENUH"?"stop":e==="MENUNGGU"?"":"warm");
  put($("gout"),d.exitOpen?"Terbuka":"Tertutup",d.exitOpen?"go":"");

  const rows=$("sensors");
  if(!rows.children.length)rows.innerHTML=d.slots.map((s,i)=>'<div class="row"><span>Sensor P'+plabel(i)+'</span><span></span></div>').join("");
  d.slots.forEach((s,i)=>{
    const el=rows.children[i].lastChild;
    if(!d.installed[i])put(el,"Belum dipasang");else put(el,s?"Terisi":"Kosong",s?"stop":"go");
  });
  put($("srfid"),d.rfidOk?"Normal":"Tidak merespons",d.rfidOk?"go":"stop");
  if(!d.exitSensor)put($("sexit"),"Belum dipasang");else put($("sexit"),d.exitOpen?"Mobil terdeteksi":"Siaga",d.exitOpen?"warm":"go");
  put($("lg"),d.ledGreen?"Menyala":"Mati",d.ledGreen?"go":"");
  put($("lr"),d.ledRed?"Menyala":"Mati",d.ledRed?"stop":"");
  $("meta").textContent=d.cards+" kartu terdaftar. ESP32 menyala "+ago(d.uptime).replace(" lalu","")+".";
  $("rfid").hidden=d.rfidOk;$("diff").hidden=!d.mismatch;

  if(d.log.length){
    const x=d.log[0],r=RESULT[x.result]||[x.result,""];
    $("uid").textContent=x.uid;
    put($("verdict"),r[0]+", "+ago(x.age),"verdict "+r[1]);
    $("log").innerHTML=d.log.slice(1,5).map(x=>{const r=RESULT[x.result]||[x.result,""];
      return "<li><span>"+x.uid+"</span><small>"+ago(x.age)+'</small><span class="'+r[1]+'">'+r[0]+"</span></li>";}).join("");
  }
  if(!hist.length||hist[hist.length-1].v!==used)hist.push({t:Date.now(),v:used});
  if(hist.length>200)hist.shift();
  drawChart();
}

function link(ok){
  $("link").className="link "+(ok?"on":"off");
  $("linkText").textContent=ok?"Terhubung ke ESP32":"Terputus";
  $("off").hidden=ok;
}
async function tick(){
  const a=new AbortController(),t=setTimeout(()=>a.abort(),3000);
  let data=null;
  try{
    const r=await fetch("/api/status",{signal:a.signal,cache:"no-store"});
    if(r.ok)data=await r.json();
  }catch(e){}
  clearTimeout(t);
  link(!!data);
  if(data)apply(data);
  setTimeout(tick,500);
}
tick();
</script>
</body>
</html>)HTML";
