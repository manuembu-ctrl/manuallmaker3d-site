// Rosto leve (so CSS) para tablets antigos. Abrir em http://192.168.4.1/leve
#pragma once
const char ROSTO_LEVE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Bip-01</title>
<style>
html,body{margin:0;height:100%;background:#000;overflow:hidden;font-family:sans-serif}
#rosto{position:absolute;left:0;top:0;width:100%;height:100%}
.olho{position:absolute;top:22%;width:20%;height:34%;background:#4fd1ff;border-radius:18%;overflow:hidden;
 -webkit-transition:all .25s;transition:all .25s}
#oe{left:22%}#od{right:22%}
.olho.pisca{height:3%;top:38%}
.tampa{position:absolute;left:-10%;width:120%;height:0;background:#000;top:0;-webkit-transition:all .3s;transition:all .3s}
.corte{position:absolute;left:-10%;width:120%;height:120%;background:#000;border-radius:50%;top:130%;-webkit-transition:all .3s;transition:all .3s}
#boca{position:absolute;left:42%;width:16%;top:70%;height:8%;border:0.9vw solid #4fd1ff;border-color:transparent transparent #4fd1ff transparent;
 border-radius:0 0 50% 50%;-webkit-transition:all .25s;transition:all .25s}
.boch{position:absolute;top:63%;width:8%;height:11%;border-radius:50%;background:#7a3350;display:none}
#b1{left:12%}#b2{right:12%}
#leg{position:absolute;left:5%;right:5%;bottom:3%;color:#cfefff;text-align:center;font-size:4vh}
#ini{position:absolute;left:0;top:0;width:100%;height:100%;background:rgba(0,0,0,.85);color:#cfefff;text-align:center;font-size:5vh;padding-top:35vh;box-sizing:border-box}
#diag{position:absolute;left:0;right:0;top:2%;color:#6a8a99;text-align:center;font-size:2.5vh}
#st{position:absolute;top:8px;right:10px;width:12px;height:12px;border-radius:6px;background:#a33}
/* emocoes */
.feliz .corte{top:55%}.feliz .boch,.apaixonado .boch{display:block}
.feliz #boca,.apaixonado #boca{background:#4fd1ff;height:7%}
.triste #oe .tampa{height:45%;-webkit-transform:rotate(-20deg);transform:rotate(-20deg)}
.triste #od .tampa{height:45%;-webkit-transform:rotate(20deg);transform:rotate(20deg)}
.triste #boca{border-color:#4fd1ff transparent transparent transparent;border-radius:50% 50% 0 0;top:74%}
.bravo #oe .tampa{height:45%;-webkit-transform:rotate(20deg);transform:rotate(20deg)}
.bravo #od .tampa{height:45%;-webkit-transform:rotate(-20deg);transform:rotate(-20deg)}
.bravo #boca,.sono #boca{border-radius:0;height:0;top:74%}
.surpreso .olho{height:40%;top:19%}
.surpreso #boca{left:46%;width:8%;height:10%;border-color:#4fd1ff;border-radius:50%}
.sono .tampa{height:60%}
.pensando .olho{top:17%;height:28%}
.pensando #boca{border-radius:0;height:0;-webkit-transform:rotate(-8deg);transform:rotate(-8deg)}
.apaixonado .olho{background:#ff4f7b;border-radius:50% 50% 10% 10%}
.fala #boca{height:6%;border-color:#4fd1ff;border-radius:50%;background:#4fd1ff}
#resp{position:absolute;left:0;right:0;bottom:11%;text-align:center;display:none;z-index:5}
#resp button{font-size:5vh;min-width:14vw;margin:1vh .8vw;padding:2vh 2.2vw;border-radius:2vh;border:0;color:#fff;background:#2b6cb0}
#resp .sim{background:#1f9d55}#resp .nao{background:#c0392b}#resp .num{min-width:7vw;padding:2vh 1.4vw}
#bin{position:absolute;left:0;right:0;top:0;padding:2.5vh 0 1.5vh;background:rgba(0,0,0,.6);text-align:center;display:none;z-index:4}
#bin .c{display:inline-block;vertical-align:top;width:15vw;max-width:22vh;height:27vh;margin:0 .8vw;border-radius:2vh;background:#fff;color:#123;position:relative;box-shadow:0 .7vh 0 rgba(0,0,0,.45)}
#bin .c .pts{position:absolute;left:6%;right:6%;top:8%;height:62%;line-height:0}
#bin .c .p{display:inline-block;width:2.6vh;height:2.6vh;margin:.35vh;border-radius:50%;background:#e8590c}
#bin .c .v{position:absolute;left:0;right:0;bottom:5%;font-size:4.5vh;font-weight:bold}
#bin .c.zero{background:#1d3557;color:#6d8fb5}
#bin .c.zero .pts{display:none}
#bin .c.zero .v:before{content:'0';display:block;font-size:11vh;margin-bottom:3vh;color:#fff}
#bin .c.toca{outline:.6vh dashed #ffd43b}
#bin .bits{color:#ffd43b;font-size:6vh;font-weight:bold;letter-spacing:2.5vw;margin-top:1.2vh;text-shadow:0 .4vh 0 #000}
#magico{position:absolute;left:8%;right:8%;top:4vh;display:none;z-index:4;background:#fff8e1;border-radius:3vh;padding:1.5vh 1vw 2vh;text-align:center;box-shadow:0 1vh 0 rgba(0,0,0,.45)}
#magico .tt{font-size:4.5vh;font-weight:bold;color:#7a4a00;margin-bottom:1vh}
#magico .n{display:inline-block;width:10%;margin:.6vh 1%;padding:1.3vh 0;font-size:5.2vh;font-weight:bold;color:#123;background:#ffe08a;border-radius:1.5vh}
#placar{position:absolute;left:0;right:0;top:0;display:none;z-index:6;pointer-events:none}
#placar div{position:absolute;top:1vh;padding:1vh 2vw;border-radius:0 0 2vh 2vh;font-size:4.5vh;font-weight:bold;color:#fff;opacity:.55}
#placar .a{left:1vw;background:#1971c2}#placar .b{right:1vw;background:#e8590c}
#placar .vez{opacity:1;box-shadow:0 0 0 .5vh #ffd43b}
#resp .vis{display:inline-block;min-width:22vw;font-size:6vh;font-weight:bold;color:#123;background:#fff;border-radius:2vh;padding:1.2vh 2vw;margin:1vh .8vw;vertical-align:middle}
#resp button.tec{min-width:7.5vw;padding:1.8vh 1vw;margin:.6vh .4vw}
#resp button.ok{background:#1f9d55}#resp button.apaga{background:#868e96}
</style></head>
<body>
<div id="rosto" class="neutro">
 <div class="olho" id="oe"><div class="tampa"></div><div class="corte"></div></div>
 <div class="olho" id="od"><div class="tampa"></div><div class="corte"></div></div>
 <div class="boch" id="b1"></div><div class="boch" id="b2"></div>
 <div id="boca"></div>
</div>
<div id="leg"></div><div id="st"></div><div id="diag"></div><div id="resp"></div>
<div id="bin"></div>
<div id="magico"></div>
<div id="placar"><div class="a"></div><div class="b"></div></div>

<div id="ini">Toque para ligar o Bip<br><small>(libera a voz e os sons)</small></div>
<script>
/* Rosto LEVE para tablets antigos: so caixas e CSS, sem canvas. */
var rosto=document.getElementById('rosto'),oe=document.getElementById('oe'),od=document.getElementById('od');
var leg=document.getElementById('leg'),st=document.getElementById('st');
var emo='neutro',falando=0,fimFala=0,fimTexto=0,ws=null;
function aplicar(){rosto.className=emo+(falando?' fala':'');}
function definir(e){emo=e;aplicar();}
function piscar(){
 if(emo!=='sono'&&emo!=='apaixonado'){oe.className='olho pisca';od.className='olho pisca';
  setTimeout(function(){oe.className='olho';od.className='olho';},150);}
 setTimeout(piscar,2500+Math.random()*3500);
}
setTimeout(piscar,2000);
var temVoz=!!(window.speechSynthesis&&window.SpeechSynthesisUtterance),vozPt=null,diag=document.getElementById('diag');
function acharVoz(){if(!temVoz)return;var v=speechSynthesis.getVoices(),i;
 for(i=0;i<v.length;i++)if(/^pt.BR/i.test(v[i].lang)){vozPt=v[i];break;}
 if(!vozPt)for(i=0;i<v.length;i++)if(/^pt/i.test(v[i].lang)){vozPt=v[i];break;}
 diag.innerHTML=v.length+' vozes'+(vozPt?' | portugues: '+vozPt.name:' | SEM VOZ EM PORTUGUES');}
if(temVoz){acharVoz();speechSynthesis.onvoiceschanged=acharVoz;}else diag.innerHTML='Este navegador nao tem voz: o Bip fala com bipes';
function falar(t){
 leg.innerHTML='';leg.appendChild(document.createTextNode(t));
 fimFala=new Date().getTime()+600+t.length*75;
 if(!temVoz){for(var i=0;i<Math.min(t.length/2,30);i++)bip(500+Math.random()*1300,0.06,i*0.08);return;}
 try{speechSynthesis.cancel();var u=new SpeechSynthesisUtterance(t);u.lang='pt-BR';if(vozPt)u.voice=vozPt;u.pitch=1.6;u.volume=1;
  speechSynthesis.speak(u);}catch(e){}
}
/* boca mexendo enquanto fala: so 5 vezes por segundo */
setInterval(function(){
 var agora=new Date().getTime();
 if(agora<fimFala){falando=!falando;aplicar();}
 else if(falando||leg.innerHTML){falando=0;aplicar();if(agora>fimFala+1500&&agora>fimTexto)leg.innerHTML='';}
},200);
/* som: so bipes simples (o tablet libera o audio no primeiro toque na tela) */
var au=null;
function ligarAudio(){var A=window.AudioContext||window.webkitAudioContext;if(A&&!au){try{au=new A();}catch(e){}}if(au&&au.resume)au.resume();}
function bip(f,d,at){if(!au)return;var t0=au.currentTime+(at||0),o=au.createOscillator(),g=au.createGain();
 o.type='square';o.frequency.value=f;g.gain.setValueAtTime(0.08,t0);g.gain.exponentialRampToValueAtTime(0.001,t0+d);
 o.connect(g);g.connect(au.destination);o.start(t0);o.stop(t0+d+0.02);}
function sons(v,n){var i;
 if(v==='bips'){for(i=0;i<(n||1);i++)bip(880,0.15,i*0.6);}
 else if(v==='risada'){for(i=0;i<5;i++)bip(1200+i*150,0.07,i*0.09);}
 else if(v==='triste'){bip(700,0.25);bip(500,0.35,0.25);}
 else if(v==='musica'){var nt=[523,659,784,659,523,659,784,1046];for(i=0;i<16;i++)bip(nt[i%8],0.18,i*0.22);}
 else bip(1000,0.1);}
function conectar(){
 try{ws=new WebSocket('ws://'+(location.hostname||'192.168.4.1')+':81/');}catch(e){return;}
 ws.onopen=function(){st.style.background='#2c6';ultima=new Date().getTime();};
 ws.onclose=function(){st.style.background='#a33';setTimeout(conectar,3000);};
 ws.onmessage=function(ev){ultima=new Date().getTime();var m;try{m=JSON.parse(ev.data);}catch(e){return;}
  if(m.t==='resp')mostrarResp(m);else if(m.t==='bin'||m.t==='magico'||m.t==='placar')binMsg(m);else if(m.t==='emo')definir(m.v);else if(m.t==='fala')falar(m.v);else if(m.t==='som')sons(m.v,m.n);else if(m.t==='texto'){leg.innerHTML='';leg.appendChild(document.createTextNode(m.v));fimTexto=new Date().getTime()+4000;}};
}
/* vigia: sem noticias do robo por 7 s = conexao morta, reconecta */
var ultima=0;
setInterval(function(){
 if(ws&&ws.readyState===1&&new Date().getTime()-ultima>15000){ws.onclose=null;try{ws.close();}catch(e){}
  st.style.background='#a33';setTimeout(conectar,300);}
},2000);
var respEl=document.getElementById('resp');
function mostrarResp(m){respEl.innerHTML='';if(m.tipo==='fim'){respEl.style.display='none';if(typeof binMontando!=='undefined'&&binMontando){binMontando=false;binAtualizar();}return;}if(m.tipo==='teclado'||m.tipo==='bin'){binResp(m);return;}
 var l=[],i;
 if(m.tipo==='sn')l=[['SIM','sim','sim'],['NÃO','nao','nao']];
 else if(m.tipo==='num'){for(i=(m.min||0);i<=(m.max||10);i++)l.push([String(i),String(i),'num']);}
 else if(m.tipo==='op'){var o=String(m.op).split('|');for(i=0;i<o.length;i++)l.push([(i+1)+' · '+o[i],String(i),'']);}
 else if(m.tipo==='palma')l=[['PALMA!','palma','sim']];
 for(i=0;i<l.length;i++){var b=document.createElement('button');b.appendChild(document.createTextNode(l[i][0]));b.className=l[i][2];
  (function(v){b.addEventListener('click',function(e){e.stopPropagation();respEl.style.display='none';bip(1200,0.08);if(ws&&ws.readyState===1)ws.send('resp:'+v);});})(l[i][1]);
  respEl.appendChild(b);}
 respEl.style.display='block';}
var ini=0;
rosto.addEventListener('touchstart',function(){ini=new Date().getTime();});
rosto.addEventListener('click',function(){
 ligarAudio();
 if(ws&&ws.readyState===1)ws.send('toque');
 var el=document.documentElement,f=el.requestFullscreen||el.webkitRequestFullscreen;if(f){try{f.call(el);}catch(e){}}
});
var telaIni=document.getElementById('ini');
telaIni.addEventListener('click',function(){
 ligarAudio();bip(880,0.1);
 if(temVoz){acharVoz();falar('Som ligado!');}
 telaIni.style.display='none';setTimeout(function(){diag.innerHTML='';},8000);
 var el=document.documentElement,f=el.requestFullscreen||el.webkitRequestFullscreen;if(f){try{f.call(el);}catch(e){}}
});
conectar();
var BIN_ENVIA=function(v){if(ws&&ws.readyState===1)ws.send(v);};
/* ---------- modulo de binario: cartoes 16-8-4-2-1, cartoes magicos, placar e teclado ---------- */
var binEl = document.getElementById('bin'), magEl = document.getElementById('magico'), plaEl = document.getElementById('placar');
var binCartas = [], binMontando = false;
function binDesenhar(bits, tocavel) {
  binEl.innerHTML = ''; binCartas = [];
  var n = bits.length, i, k, linha = document.createElement('div');
  for (i = 0; i < n; i++) {
    var valor = 1 << (n - 1 - i), c = document.createElement('div'), pts = document.createElement('div'), v = document.createElement('div');
    pts.className = 'pts'; v.className = 'v'; v.appendChild(document.createTextNode(String(valor)));
    for (k = 0; k < valor; k++) { var p = document.createElement('span'); p.className = 'p'; pts.appendChild(p); }
    c.appendChild(pts); c.appendChild(v);
    c.valor = valor; c.cima = bits.charAt(i) === '1';
    c.className = 'c' + (c.cima ? '' : ' zero') + (tocavel ? ' toca' : '');
    if (tocavel) (function (carta) {
      carta.addEventListener('click', function (e) { e.stopPropagation(); carta.cima = !carta.cima; bip(carta.cima ? 1400 : 700, 0.06); binAtualizar(); });
    })(c);
    binCartas.push(c); linha.appendChild(c);
  }
  binEl.appendChild(linha);
  var b = document.createElement('div'); b.className = 'bits'; binEl.appendChild(b);
  binAtualizar(); binEl.style.display = 'block';
}
function binAtualizar() {
  var s = '', i;
  for (i = 0; i < binCartas.length; i++) {
    var c = binCartas[i];
    c.className = 'c' + (c.cima ? '' : ' zero') + (binMontando ? ' toca' : '');
    s += c.cima ? '1' : '0';
  }
  var b = binEl.querySelector('.bits'); if (b) b.innerHTML = s;
}
function binSoma() { var t = 0, i; for (i = 0; i < binCartas.length; i++) if (binCartas[i].cima) t += binCartas[i].valor; return t; }
function binMsg(m) {
  if (m.t === 'bin') {
    if (m.fim) { binEl.style.display = 'none'; binMontando = false; return; }
    binMontando = false; binDesenhar(String(m.bits), false);
  } else if (m.t === 'magico') {
    if (m.fim) { magEl.style.display = 'none'; return; }
    var h = '<div class="tt">' + m.titulo + '</div>', ns = String(m.nums).split(' '), i;
    for (i = 0; i < ns.length; i++) h += '<span class="n">' + ns[i] + '</span>';
    magEl.innerHTML = h; magEl.style.display = 'block';
  } else if (m.t === 'placar') {
    if (m.fim) { plaEl.style.display = 'none'; return; }
    var a = plaEl.querySelector('.a'), b = plaEl.querySelector('.b');
    a.innerHTML = 'Azul ' + m.a; b.innerHTML = 'Laranja ' + m.b;
    a.className = 'a' + (m.vez === 'a' ? ' vez' : ''); b.className = 'b' + (m.vez === 'b' ? ' vez' : '');
    plaEl.style.display = 'block';
  }
}
function binBotao(txt, cls, fn) {
  var b = document.createElement('button'); b.appendChild(document.createTextNode(txt)); b.className = cls;
  b.addEventListener('click', function (e) { e.stopPropagation(); fn(); }); respEl.appendChild(b); return b;
}
function binResp(m) {            /* tipos 'teclado' e 'bin' */
  respEl.innerHTML = '';
  if (m.tipo === 'bin') {          /* a turma vira os cartoes e toca OK */
    var z = '', i; for (i = 0; i < (m.n || 5); i++) z += '0';
    binMontando = true; binDesenhar(z, true);
    binBotao('OK', 'ok', function () { binMontando = false; binAtualizar(); respEl.style.display = 'none'; bip(1200, 0.08); BIN_ENVIA('resp:' + binSoma()); });
  } else {                         /* teclado numerico */
    var vis = document.createElement('span'), txt = '', max = m.max || 3;
    vis.className = 'vis'; vis.innerHTML = '?'; respEl.appendChild(vis);
    var por = function () { vis.innerHTML = txt === '' ? '?' : txt; };
    for (i = 1; i <= 10; i++) (function (d) {
      if (i === 6) respEl.appendChild(document.createElement('br'));
      binBotao(String(d), 'tec', function () { if (txt.length < max) { txt = (txt === '0' ? '' : txt) + d; por(); bip(900 + d * 60, 0.05); } });
    })(i % 10);
    binBotao('⌫', 'tec apaga', function () { txt = txt.substring(0, txt.length - 1); por(); });
    binBotao('OK', 'tec ok', function () { if (txt === '') return; respEl.style.display = 'none'; bip(1200, 0.08); BIN_ENVIA('resp:' + txt); });
  }
  respEl.style.display = 'block';
}
</script></body></html>

)rawliteral";
