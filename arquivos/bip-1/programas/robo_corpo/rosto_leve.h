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
</style></head>
<body>
<div id="rosto" class="neutro">
 <div class="olho" id="oe"><div class="tampa"></div><div class="corte"></div></div>
 <div class="olho" id="od"><div class="tampa"></div><div class="corte"></div></div>
 <div class="boch" id="b1"></div><div class="boch" id="b2"></div>
 <div id="boca"></div>
</div>
<div id="leg"></div><div id="st"></div><div id="diag"></div>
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
  if(m.t==='emo')definir(m.v);else if(m.t==='fala')falar(m.v);else if(m.t==='som')sons(m.v,m.n);else if(m.t==='texto'){leg.innerHTML='';leg.appendChild(document.createTextNode(m.v));fimTexto=new Date().getTime()+4000;}};
}
/* vigia: sem noticias do robo por 7 s = conexao morta, reconecta */
var ultima=0;
setInterval(function(){
 if(ws&&ws.readyState===1&&new Date().getTime()-ultima>15000){ws.onclose=null;try{ws.close();}catch(e){}
  st.style.background='#a33';setTimeout(conectar,300);}
},2000);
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
</script></body></html>

)rawliteral";
