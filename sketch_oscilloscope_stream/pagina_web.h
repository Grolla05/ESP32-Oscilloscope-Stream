#pragma once
// Página do osciloscópio (servida em "/"). O WebSocket fica na porta 81 e manda
// frames binários (layout em frame.h); comandos voltam como texto (comando.h).
// Embutida no firmware para não precisar de upload de LittleFS.

static const char PAGINA_HTML[] = R"HTML(<!DOCTYPE html>
<html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 Osciloscópio</title>
<style>
:root{--bg:#0d1117;--painel:#161b22;--borda:#30363d;--txt:#e6edf3;--sub:#8b949e;--traco:#3fb950;--trig:#f0883e;--grade:#21262d}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--txt);font:14px system-ui,sans-serif}
header{display:flex;justify-content:space-between;align-items:center;padding:10px 16px;border-bottom:1px solid var(--borda)}
h1{font-size:16px;margin:0}#st{font-size:12px;color:var(--sub)}
main{display:grid;grid-template-columns:1fr 260px;gap:12px;padding:12px}
@media(max-width:820px){main{grid-template-columns:1fr}}
canvas{width:100%;aspect-ratio:10/8;background:#000;border:1px solid var(--borda);border-radius:6px;cursor:crosshair}
.p{background:var(--painel);border:1px solid var(--borda);border-radius:6px;padding:10px;margin-bottom:10px}
.p h2{font-size:12px;text-transform:uppercase;color:var(--sub);margin:0 0 8px}
label{display:flex;justify-content:space-between;align-items:center;margin:6px 0;gap:8px}
select,input{background:var(--bg);color:var(--txt);border:1px solid var(--borda);border-radius:4px;padding:4px}
input[type=range]{width:100%}
button{background:#238636;color:#fff;border:0;border-radius:4px;padding:8px;width:100%;font-weight:600;cursor:pointer}
button.stop{background:#da3633}.seg{display:flex;gap:4px}.seg button{background:var(--bg);border:1px solid var(--borda)}
.seg button.on{background:#1f6feb}
table{width:100%;font-variant-numeric:tabular-nums}td:last-child{text-align:right}
</style></head><body>
<header><h1>📟 ESP32 Osciloscópio</h1><span id="st">conectando...</span></header>
<main>
<div><canvas id="cv" width="1000" height="800"></canvas>
<div style="font-size:12px;color:var(--sub);margin-top:4px">Clique no gráfico para posicionar o nível de trigger.</div></div>
<div>
<div class="p"><button id="run">STOP</button></div>
<div class="p"><h2>Horizontal / vertical</h2>
<label>Time/div <select id="tdiv"></select></label>
<label>V/div <select id="vdiv"></select></label>
<label>Posição <input id="pos" type="range" min="-4" max="4" step="0.1" value="0"></label></div>
<div class="p"><h2>Trigger</h2>
<label>Nível (V) <input id="nivel" type="number" step="0.1" value="0" style="width:80px"></label>
<div class="seg"><button id="bsub" class="on">↑ subida</button><button id="bdesc">↓ descida</button></div>
<label>Modo <select id="modo"><option value="auto">Auto</option><option value="normal">Normal</option><option value="unico">Único</option></select></label></div>
<div class="p"><h2>Medições</h2><table>
<tr><td>Frequência</td><td id="mf">—</td></tr><tr><td>Período</td><td id="mp">—</td></tr>
<tr><td>Vpp</td><td id="mvpp">—</td></tr><tr><td>Vmín / Vmáx</td><td id="mmm">—</td></tr>
<tr><td>Vmédio</td><td id="mavg">—</td></tr><tr><td>Vrms</td><td id="mrms">—</td></tr>
<tr><td>Quadros/s</td><td id="mfps">—</td></tr><tr><td>Amostragem</td><td id="mfs">—</td></tr></table></div>
<div class="p"><h2>Sinal de teste (GPIO26)</h2>
<label>Freq. (Hz) <input id="ger" type="number" min="0" max="40000" value="1000" style="width:90px"></label></div>
</div></main>
<script>
const TDIV=[50,100,200,500,1000,2000,5000,10000,20000,50000,100000];
const VDIV=[0.1,0.2,0.5,1,2,5];
const $=id=>document.getElementById(id);
const cv=$('cv'),g=cv.getContext('2d');
let ws,ultimo=null,rodando=true,borda=0,fps=0,nq=0,tq=performance.now();
let esc={uv:3200,off:-6000000};
const fmtT=us=>us>=1000?(us/1000)+' ms':us+' µs';
TDIV.forEach((t,i)=>$('tdiv').add(new Option(fmtT(t)+'/div',i)));
VDIV.forEach(v=>$('vdiv').add(new Option(v+' V/div',v)));
$('tdiv').value=4;$('vdiv').value=1;
const mv=raw=>(raw*esc.uv+esc.off)/1000;
const rawDeMv=m=>Math.max(0,Math.min(4095,Math.round((m*1000-esc.off)/esc.uv)));
function env(s){if(ws&&ws.readyState===1)ws.send(s)}
function fmtF(hz){return hz>=1000?(hz/1000).toFixed(3)+' kHz':hz.toFixed(1)+' Hz'}
function fmtV(m){return Math.abs(m)>=1000?(m/1000).toFixed(2)+' V':Math.round(m)+' mV'}
function fmtP(ns){return ns>=1e6?(ns/1e6).toFixed(3)+' ms':(ns/1e3).toFixed(1)+' µs'}

function conectar(){
  ws=new WebSocket('ws://'+location.hostname+':81/');
  ws.binaryType='arraybuffer';
  ws.onopen=()=>$('st').textContent='conectado';
  ws.onclose=()=>{$('st').textContent='desconectado — tentando de novo';setTimeout(conectar,1500)};
  ws.onmessage=e=>{
    if(typeof e.data==='string'){estado(JSON.parse(e.data));return}
    const q=decodifica(e.data);if(q){ultimo=q;nq++;desenha()}
  };
}
function estado(s){
  $('tdiv').value=s.tdiv;rodando=!!s.run;borda=s.borda;$('ger').value=s.ger;
  $('modo').value=['auto','normal','unico'][s.modo];
  $('nivel').value=(mv(s.nivel)/1000).toFixed(2);atualizaBotoes();
  $('mfs').textContent=(s.fs/1000).toFixed(1)+' kSPS';
}
function decodifica(b){
  const d=new DataView(b);
  if(b.byteLength<40||d.getUint8(0)!==79||d.getUint8(1)!==83||d.getUint8(2)!==1)return null;
  const n=d.getUint16(4,true);if(b.byteLength<40+2*n)return null;
  const q={flags:d.getUint8(3),n,itrig:d.getUint16(6,true),dt:d.getUint32(8,true),tdiv:d.getUint32(12,true),
    nivel:d.getUint16(16,true),vmin:d.getInt16(18,true),vmax:d.getInt16(20,true),tidx:d.getUint8(22),
    modo:d.getUint8(23),freq:d.getUint32(24,true)/1000,seq:d.getUint32(28,true),uv:d.getInt32(32,true),off:d.getInt32(36,true),a:new Uint16Array(n)};
  for(let i=0;i<n;i++)q.a[i]=d.getUint16(40+2*i,true);
  esc={uv:q.uv,off:q.off};
  if(document.activeElement!==$('tdiv'))$('tdiv').value=q.tidx;
  rodando=!!(q.flags&2);borda=(q.flags&8)?1:0;atualizaBotoes();
  return q;
}
function desenha(){
  const W=cv.width,H=cv.height,dx=W/10,dy=H/8,vdiv=+$('vdiv').value*1000,pos=+$('pos').value;
  g.fillStyle='#000';g.fillRect(0,0,W,H);
  g.strokeStyle='#222';g.lineWidth=1;g.beginPath();
  for(let i=1;i<10;i++){g.moveTo(i*dx,0);g.lineTo(i*dx,H)}
  for(let j=1;j<8;j++){g.moveTo(0,j*dy);g.lineTo(W,j*dy)}g.stroke();
  g.strokeStyle='#444';g.beginPath();g.moveTo(W/2,0);g.lineTo(W/2,H);g.moveTo(0,H/2);g.lineTo(W,H/2);g.stroke();
  const yDe=m=>H/2-(m/vdiv+pos)*dy;
  const q=ultimo;if(!q)return;
  const janela=q.tdiv*1000*10;// ns na tela
  // nível do trigger
  const yt=yDe(mv(q.nivel));g.strokeStyle='#f0883e';g.setLineDash([6,6]);g.beginPath();g.moveTo(0,yt);g.lineTo(W,yt);g.stroke();g.setLineDash([]);
  if(q.itrig!==65535){const xt=q.itrig*q.dt/janela*W;g.fillStyle='#f0883e';g.beginPath();g.moveTo(xt-7,0);g.lineTo(xt+7,0);g.lineTo(xt,10);g.fill()}
  g.strokeStyle='#3fb950';g.lineWidth=2;g.beginPath();
  let s=0,s2=0;
  for(let i=0;i<q.n;i++){const m=mv(q.a[i]);s+=m;s2+=m*m;const x=i*q.dt/janela*W,y=yDe(m);i?g.lineTo(x,y):g.moveTo(x,y)}
  g.stroke();
  g.fillStyle='#8b949e';g.font='20px monospace';
  g.fillText(fmtT(q.tdiv)+'/div  '+(+$('vdiv').value)+' V/div  '+((q.flags&1)?'TRIG':(q.flags&4)?'AUTO':'')+(rodando?'':'  STOP'),10,26);
  $('mf').textContent=(q.flags&16)?fmtF(q.freq):'—';
  $('mp').textContent=(q.flags&16)?fmtP(1e9/q.freq):'—';
  $('mvpp').textContent=fmtV(q.vmax-q.vmin);
  $('mmm').textContent=fmtV(q.vmin)+' / '+fmtV(q.vmax);
  $('mavg').textContent=fmtV(s/q.n);$('mrms').textContent=fmtV(Math.sqrt(s2/q.n));
}
function atualizaBotoes(){
  $('run').textContent=rodando?'STOP':'RUN';$('run').className=rodando?'stop':'';
  $('bsub').className=borda?'':'on';$('bdesc').className=borda?'on':'';
}
setInterval(()=>{const t=performance.now();fps=nq*1000/(t-tq);nq=0;tq=t;$('mfps').textContent=fps.toFixed(1)},1000);
$('run').onclick=()=>env('run='+(rodando?0:1));
$('tdiv').onchange=e=>env('tdiv='+e.target.value);
$('vdiv').onchange=$('pos').oninput=desenha;
$('modo').onchange=e=>env('modo='+e.target.value);
$('bsub').onclick=()=>env('borda=sub');$('bdesc').onclick=()=>env('borda=desc');
$('nivel').onchange=e=>env('nivel='+rawDeMv(+e.target.value*1000));
$('ger').onchange=e=>env('ger='+Math.max(0,Math.min(40000,Math.round(+e.target.value))));
cv.onclick=e=>{const r=cv.getBoundingClientRect(),y=(e.clientY-r.top)/r.height*cv.height,dy=cv.height/8;
  const m=((cv.height/2-y)/dy-(+$('pos').value))*(+$('vdiv').value)*1000;$('nivel').value=(m/1000).toFixed(2);env('nivel='+rawDeMv(m))};
desenha();conectar();
</script></body></html>)HTML";
