// Gerado a partir de rosto.html. Se editar o rosto, cole o HTML novo aqui dentro.
#pragma once
const char ROSTO_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-capable" content="yes">
<title>Bip-01</title>
<style>
  html, body { margin: 0; padding: 0; background: #000; overflow: hidden; height: 100%;
    font-family: sans-serif; -webkit-user-select: none; user-select: none; -webkit-tap-highlight-color: transparent; }
  canvas { display: block; }
  #legenda { position: absolute; left: 5%; right: 5%; bottom: 3%; color: #cfefff; text-align: center;
    font-size: 4vh; opacity: 0; transition: opacity .3s; text-shadow: 0 0 8px #000; }
  #status { position: absolute; top: 8px; right: 10px; width: 12px; height: 12px; border-radius: 6px; background: #a33; }
  #inicio { position: absolute; top: 0; left: 0; right: 0; bottom: 0; background: rgba(0,0,0,.85); color: #8fdcff;
    display: table; width: 100%; height: 100%; text-align: center; font-size: 5vh; }
  #inicio div { display: table-cell; vertical-align: middle; }
  #painel { position: absolute; left: 0; right: 0; bottom: 0; background: rgba(20,30,40,.95); padding: 12px;
    display: none; text-align: center; }
  #painel button { font-size: 2.6vh; margin: 6px; padding: 12px 18px; border-radius: 10px; border: 0;
    background: #2b5876; color: #fff; }
  #info { color: #9ab; font-size: 2.2vh; margin-top: 6px; }
  #resp { position: absolute; left: 0; right: 0; bottom: 11%; text-align: center; display: none; z-index: 5; }
  #resp button { font-size: 5vh; min-width: 14vw; margin: 1vh 0.8vw; padding: 2vh 2.2vw; border-radius: 2vh; border: 0;
    color: #fff; background: #2b6cb0; box-shadow: 0 0.6vh 0 rgba(0,0,0,.4); }
  #resp button.sim { background: #1f9d55; } #resp button.nao { background: #c0392b; }
  #resp button.num { min-width: 7vw; padding: 2vh 1.4vw; }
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
</style>
</head>
<body>
<canvas id="tela"></canvas>
<div id="legenda"></div>
<div id="status"></div>
<div id="resp"></div>
<div id="bin"></div>
<div id="magico"></div>
<div id="placar"><div class="a"></div><div class="b"></div></div>

<div id="painel">
  <button data-c="acenar">Acenar</button>
  <button data-c="danca">Dançar</button>
  <button data-c="girar">Girar</button>
  <button data-c="falar:Olá! Eu sou o Bip, modelo BIP-01, um robô feito de papelão e peças reaproveitadas. Sabia que computadores pensam com bits, zeros e uns? Vamos aprender juntos!">Apresentar</button>
  <button data-c="conversar">Conversar</button>
  <button data-c="historia">História</button>
  <button data-c="bz_conta">Contas com o Bipzinho</button>
  <button data-c="bz_morse">Código Bip</button>
  <button data-c="binario">Números binários</button>
  <button data-c="desafio">Desafio</button>
  <button data-c="curiosidade">Curiosidade</button>
  <button data-c="palmas">Jogo das contas</button>
  <button data-c="nivel">Nível do jogo</button>
  <button data-c="parar">Parar jogo</button>
  <button data-c="dormir">Dormir</button>
  <button data-c="acordar">Acordar</button>
  <button id="btnTela">Tela cheia</button>
  <button id="btnFechar">Fechar</button>
  <div id="info">sem dados</div>
</div>
<div id="inicio"><div>Toque para acordar o Bip</div></div>

<script>
/* Rosto do robô Bip-01. JavaScript simples (ES5) para funcionar em tablets antigos. */
var tela = document.getElementById('tela');
var ctx = tela.getContext('2d');
var W = 0, H = 0;
/* modo leve: metade da resolucao e sem brilho. Liga sozinho se o tablet for lento, ou com ?leve na URL */
var leve = location.search.indexOf('leve') >= 0;
function redimensionar() {
  var e = leve ? 0.5 : 1;
  W = tela.width = Math.round(window.innerWidth * e); H = tela.height = Math.round(window.innerHeight * e);
  tela.style.width = window.innerWidth + 'px'; tela.style.height = window.innerHeight + 'px';
}
window.addEventListener('resize', redimensionar);
redimensionar();

var COR_OLHO = '#4fd1ff', COR_BOCA = '#4fd1ff', COR_BOCHECHA = 'rgba(255,110,160,0.45)', COR_CORACAO = '#ff4f7b';

/* Parâmetros de cada emoção. lidIn/lidOut = quanto a pálpebra cobre o canto interno/externo (0 a 1).
   feliz = corte de baixo (olho "^"). */
var EMOCOES = {
  neutro:     { ew: 1.0, eh: 1.0, lidIn: 0.0,  lidOut: 0.0,  feliz: 0.0, boca: 'sorriso', bochecha: 0 },
  feliz:      { ew: 1.05, eh: 1.0, lidIn: 0.0, lidOut: 0.0,  feliz: 0.9, boca: 'aberta',  bochecha: 1 },
  triste:     { ew: 0.95, eh: 0.9, lidIn: 0.05, lidOut: 0.45, feliz: 0.0, boca: 'triste', bochecha: 0 },
  surpreso:   { ew: 1.15, eh: 1.2, lidIn: 0.0, lidOut: 0.0,  feliz: 0.0, boca: 'o',       bochecha: 0 },
  bravo:      { ew: 1.0, eh: 0.9, lidIn: 0.5,  lidOut: 0.05, feliz: 0.0, boca: 'reta',    bochecha: 0 },
  sono:       { ew: 1.05, eh: 1.0, lidIn: 0.6, lidOut: 0.6,  feliz: 0.0, boca: 'reta',    bochecha: 0 },
  apaixonado: { ew: 1.0, eh: 1.0, lidIn: 0.0,  lidOut: 0.0,  feliz: 0.0, boca: 'aberta',  bochecha: 1 },
  pensando:   { ew: 0.9, eh: 0.85, lidIn: 0.25, lidOut: 0.1, feliz: 0.0, boca: 'torta',   bochecha: 0 }
};
var emocao = 'neutro';
var atual = { ew: 1, eh: 1, lidIn: 0, lidOut: 0, feliz: 0, bochecha: 0 };
var olhar = { x: 0, y: 0 }, olharAlvo = { x: 0, y: 0 };
var piscando = -1, proximaPiscada = 0, proximoOlhar = 0;
var falando = false, fimFala = 0;
var conectado = false, modoDemo = false;

function definirEmocao(nome) {
  if (!EMOCOES[nome]) return;
  emocao = nome;
  if (nome === 'pensando') { olharAlvo.x = -0.8; olharAlvo.y = -0.8; proximoOlhar = agora() + 3000; }
  if (nome === 'surpreso') { piscando = -1; bip(900, 0.08); bip(1400, 0.1, 0.09); }
}
function agora() { return new Date().getTime(); }
function lerp(a, b, t) { return a + (b - a) * t; }

/* ---------- desenho ---------- */
function retanguloArredondado(x, y, w, h, r) {
  r = Math.min(r, w / 2, h / 2);
  ctx.beginPath();
  ctx.moveTo(x + r, y);
  ctx.lineTo(x + w - r, y); ctx.quadraticCurveTo(x + w, y, x + w, y + r);
  ctx.lineTo(x + w, y + h - r); ctx.quadraticCurveTo(x + w, y + h, x + w - r, y + h);
  ctx.lineTo(x + r, y + h); ctx.quadraticCurveTo(x, y + h, x, y + h - r);
  ctx.lineTo(x, y + r); ctx.quadraticCurveTo(x, y, x + r, y);
  ctx.closePath();
}
function coracao(cx, cy, s) {
  ctx.beginPath();
  ctx.moveTo(cx, cy + s * 0.35);
  ctx.bezierCurveTo(cx - s * 1.1, cy - s * 0.35, cx - s * 0.5, cy - s * 1.0, cx, cy - s * 0.45);
  ctx.bezierCurveTo(cx + s * 0.5, cy - s * 1.0, cx + s * 1.1, cy - s * 0.35, cx, cy + s * 0.35);
  ctx.fillStyle = COR_CORACAO; ctx.fill();
}
function desenharOlho(lado, abertura, t) {
  var base = Math.min(W, H);
  var w = base * 0.26 * atual.ew, h = base * 0.36 * atual.eh;
  var cx = W / 2 + lado * W * 0.2 + olhar.x * W * 0.05;
  var cy = H * 0.40 + olhar.y * H * 0.06;
  if (emocao === 'apaixonado') { coracao(cx, cy, base * (0.2 + 0.02 * Math.sin(t / 150))); return; }
  var hh = Math.max(h * abertura, 4);
  var topo = cy - hh / 2;
  ctx.fillStyle = COR_OLHO;
  ctx.shadowColor = COR_OLHO; ctx.shadowBlur = leve ? 0 : base * 0.04;
  retanguloArredondado(cx - w / 2, topo, w, hh, base * 0.07);
  ctx.fill();
  ctx.shadowBlur = 0;
  ctx.fillStyle = '#000';
  /* pálpebra de cima (inclinada para expressar raiva/tristeza/sono) */
  var yIn = topo + atual.lidIn * hh, yOut = topo + atual.lidOut * hh;
  var xEsq = cx - w / 2 - 6, xDir = cx + w / 2 + 6;
  var yEsq = lado < 0 ? yOut : yIn, yDir = lado < 0 ? yIn : yOut;
  ctx.beginPath();
  ctx.moveTo(xEsq, topo - 10); ctx.lineTo(xDir, topo - 10); ctx.lineTo(xDir, yDir); ctx.lineTo(xEsq, yEsq);
  ctx.closePath(); ctx.fill();
  /* corte de baixo = olho feliz "^" */
  if (atual.feliz > 0.02) {
    ctx.beginPath();
    var ey = cy + hh * (1.3 - atual.feliz * 0.75);
    if (ctx.ellipse) ctx.ellipse(cx, ey, w * 0.62, hh * 0.8, 0, 0, Math.PI * 2);
    else ctx.arc(cx, ey, w * 0.62, 0, Math.PI * 2);
    ctx.fill();
  }
}
function desenharBoca(t) {
  var base = Math.min(W, H);
  var cx = W / 2 + olhar.x * W * 0.02, cy = H * 0.76, r = base * 0.1;
  ctx.strokeStyle = COR_BOCA; ctx.fillStyle = COR_BOCA;
  ctx.lineWidth = base * 0.022; ctx.lineCap = 'round';
  ctx.shadowColor = COR_BOCA; ctx.shadowBlur = leve ? 0 : base * 0.03;
  var tipo = EMOCOES[emocao].boca;
  if (falando) {
    var abre = 0.25 + 0.75 * Math.abs(Math.sin(t / 70) * Math.sin(t / 190));
    ctx.beginPath();
    if (ctx.ellipse) ctx.ellipse(cx, cy, r * 0.8, r * 0.55 * abre + 3, 0, 0, Math.PI * 2);
    else ctx.arc(cx, cy, r * 0.5 * abre + 3, 0, Math.PI * 2);
    ctx.fill();
  } else if (tipo === 'sorriso') {
    ctx.beginPath(); ctx.arc(cx, cy - r * 0.7, r, 0.2 * Math.PI, 0.8 * Math.PI); ctx.stroke();
  } else if (tipo === 'aberta') {
    ctx.beginPath(); ctx.arc(cx, cy - r * 0.35, r, 0, Math.PI); ctx.closePath(); ctx.fill();
  } else if (tipo === 'triste') {
    ctx.beginPath(); ctx.arc(cx, cy + r * 0.9, r, 1.2 * Math.PI, 1.8 * Math.PI); ctx.stroke();
  } else if (tipo === 'o') {
    ctx.beginPath(); ctx.arc(cx, cy, r * 0.4, 0, Math.PI * 2); ctx.stroke();
  } else if (tipo === 'torta') {
    ctx.beginPath(); ctx.moveTo(cx - r * 0.6, cy + r * 0.1); ctx.lineTo(cx + r * 0.6, cy - r * 0.15); ctx.stroke();
  } else {
    ctx.beginPath(); ctx.moveTo(cx - r * 0.6, cy); ctx.lineTo(cx + r * 0.6, cy); ctx.stroke();
  }
  ctx.shadowBlur = 0;
}
function desenharExtras(t) {
  var base = Math.min(W, H);
  if (atual.bochecha > 0.05) {
    ctx.globalAlpha = atual.bochecha;
    ctx.fillStyle = COR_BOCHECHA;
    ctx.beginPath(); ctx.arc(W * 0.2, H * 0.66, base * 0.06, 0, Math.PI * 2); ctx.fill();
    ctx.beginPath(); ctx.arc(W * 0.8, H * 0.66, base * 0.06, 0, Math.PI * 2); ctx.fill();
    ctx.globalAlpha = 1;
  }
  if (emocao === 'sono') {
    ctx.fillStyle = '#8fdcff';
    for (var i = 0; i < 3; i++) {
      var f = ((t / 1800) + i / 3) % 1;
      ctx.globalAlpha = 1 - f;
      ctx.font = Math.round(base * (0.05 + i * 0.02)) + 'px sans-serif';
      ctx.fillText('z', W * 0.78 + f * base * 0.12, H * 0.22 - f * base * 0.15);
    }
    ctx.globalAlpha = 1;
  }
  if (emocao === 'pensando') {
    ctx.fillStyle = '#8fdcff';
    for (var j = 0; j < 3; j++) {
      ctx.globalAlpha = 0.3 + 0.7 * ((Math.floor(t / 400) % 3) >= j ? 1 : 0);
      ctx.beginPath(); ctx.arc(W * 0.78 + j * base * 0.05, H * 0.15, base * 0.015, 0, Math.PI * 2); ctx.fill();
    }
    ctx.globalAlpha = 1;
  }
}

/* ---------- animação ---------- */
var quadros = 0, inicioMedida = 0;
function quadro() {
  var t = agora();
  /* mede a velocidade nos primeiros quadros; abaixo de ~20 quadros/s liga o modo leve */
  if (!leve) {
    if (quadros === 0) inicioMedida = t;
    quadros++;
    if (quadros === 60) { if ((t - inicioMedida) / 60 > 50) { leve = true; redimensionar(); } }
  }
  var alvo = EMOCOES[emocao];
  var k = 0.15;
  atual.ew = lerp(atual.ew, alvo.ew, k); atual.eh = lerp(atual.eh, alvo.eh, k);
  atual.lidIn = lerp(atual.lidIn, alvo.lidIn, k); atual.lidOut = lerp(atual.lidOut, alvo.lidOut, k);
  atual.feliz = lerp(atual.feliz, alvo.feliz, k); atual.bochecha = lerp(atual.bochecha, alvo.bochecha, k);

  /* olhar distraído */
  if (t > proximoOlhar) {
    if (Math.random() < 0.4) { olharAlvo.x = 0; olharAlvo.y = 0; }
    else { olharAlvo.x = Math.random() * 2 - 1; olharAlvo.y = Math.random() * 1.4 - 0.7; }
    proximoOlhar = t + 1500 + Math.random() * 3000;
  }
  olhar.x = lerp(olhar.x, olharAlvo.x, 0.12); olhar.y = lerp(olhar.y, olharAlvo.y, 0.12);

  /* piscar */
  var abertura = 1;
  if (piscando < 0 && t > proximaPiscada && emocao !== 'sono') { piscando = t; }
  if (piscando >= 0) {
    var p = (t - piscando) / 160;
    if (p >= 1) { piscando = -1; proximaPiscada = t + 2000 + Math.random() * 4000; }
    else abertura = 1 - 0.95 * Math.sin(p * Math.PI);
  }
  if (emocao === 'sono') abertura = 0.55 + 0.1 * Math.sin(t / 700);

  if (falando && t > fimFala && !(window.speechSynthesis && speechSynthesis.speaking)) pararFala();

  ctx.fillStyle = '#000'; ctx.fillRect(0, 0, W, H);
  desenharOlho(-1, abertura, t);
  desenharOlho(1, abertura, t);
  desenharBoca(t);
  desenharExtras(t);
  requestAnimationFrame(quadro);
}
window.requestAnimationFrame = window.requestAnimationFrame || window.webkitRequestAnimationFrame ||
  function (f) { setTimeout(f, 33); };

/* ---------- voz e sons ---------- */
var vozPt = null;
function escolherVoz() {
  if (!window.speechSynthesis) return;
  var vozes = speechSynthesis.getVoices();
  for (var i = 0; i < vozes.length; i++) {
    if (vozes[i].lang && vozes[i].lang.replace('_', '-').toLowerCase().indexOf('pt-br') === 0) { vozPt = vozes[i]; return; }
  }
  for (var j = 0; j < vozes.length; j++) {
    if (vozes[j].lang && vozes[j].lang.toLowerCase().indexOf('pt') === 0) { vozPt = vozes[j]; return; }
  }
}
if (window.speechSynthesis) { escolherVoz(); speechSynthesis.onvoiceschanged = escolherVoz; }

var legenda = document.getElementById('legenda');
function falar(texto) {
  legenda.innerHTML = '';
  legenda.appendChild(document.createTextNode(texto));
  legenda.style.opacity = 1;
  falando = true;
  fimFala = agora() + 600 + texto.length * 75;
  if (window.speechSynthesis && window.SpeechSynthesisUtterance) {
    try {
      speechSynthesis.cancel();
      var u = new SpeechSynthesisUtterance(texto);
      u.lang = 'pt-BR'; u.rate = 1.05; u.pitch = 1.6;
      if (vozPt) u.voice = vozPt;
      u.onend = function () { fimFala = 0; };
      speechSynthesis.speak(u);
    } catch (e) {}
  } else {
    tagarelar(texto.length);
  }
}
var timerTexto = null;
function mostrarTexto(texto) {
  legenda.innerHTML = '';
  legenda.appendChild(document.createTextNode(texto));
  legenda.style.opacity = 1;
  clearTimeout(timerTexto);
  timerTexto = setTimeout(function () { if (!falando) legenda.style.opacity = 0; }, 4000);
}
function pararFala() {
  falando = false;
  setTimeout(function () { if (!falando) legenda.style.opacity = 0; }, 1500);
}
var audio = null;
function iniciarAudio() {
  var AC = window.AudioContext || window.webkitAudioContext;
  if (AC && !audio) { try { audio = new AC(); } catch (e) {} }
  if (audio && audio.resume) audio.resume();
}
function bip(freq, dur, atraso) {
  if (!audio) return;
  var t0 = audio.currentTime + (atraso || 0);
  var o = audio.createOscillator(), g = audio.createGain();
  o.type = 'square'; o.frequency.value = freq;
  g.gain.setValueAtTime(0.08, t0);
  g.gain.exponentialRampToValueAtTime(0.001, t0 + dur);
  o.connect(g); g.connect(audio.destination);
  o.start(t0); o.stop(t0 + dur + 0.02);
}
/* "fala de robô" com bipes, usada quando o tablet não tem voz */
function tagarelar(n) {
  for (var i = 0; i < Math.min(n / 2, 30); i++) bip(500 + Math.random() * 1300, 0.06, i * 0.08);
}
function sons(nome, n) {
  if (nome === 'bips') { for (var k = 0; k < (n || 1); k++) bip(880, 0.15, k * 0.6); }
  else if (nome === 'risada') { for (var i = 0; i < 5; i++) bip(1200 + i * 150, 0.07, i * 0.09); }
  else if (nome === 'triste') { bip(700, 0.25); bip(500, 0.35, 0.25); }
  else if (nome === 'musica') {
    var notas = [523, 659, 784, 659, 523, 659, 784, 1046];
    for (var j = 0; j < 16; j++) bip(notas[j % 8], 0.18, j * 0.22);
  } else bip(1000, 0.1);
}

/* ---------- comunicação com o ESP32 ---------- */
var ws = null;
var statusEl = document.getElementById('status');
var infoEl = document.getElementById('info');
function conectar() {
  var host = location.hostname || '192.168.4.1';
  try { ws = new WebSocket('ws://' + host + ':81/'); } catch (e) { iniciarDemo(); return; }
  ws.onopen = function () { conectado = true; ultimaMsg = agora(); modoDemo = false; statusEl.style.background = '#2c6'; };
  ws.onclose = function () { conectado = false; statusEl.style.background = '#a33'; setTimeout(conectar, 3000); };
  ws.onerror = function () { try { ws.close(); } catch (e) {} };
  ws.onmessage = function (ev) {
    ultimaMsg = agora();
    var m; try { m = JSON.parse(ev.data); } catch (e) { return; }
    if (m.t === 'emo') definirEmocao(m.v);
    else if (m.t === 'fala') falar(m.v);
    else if (m.t === 'olhar') { olharAlvo.x = m.x; olharAlvo.y = m.y; proximoOlhar = agora() + 2500; }
    else if (m.t === 'som') sons(m.v, m.n);
    else if (m.t === 'texto') mostrarTexto(m.v);
    else if (m.t === 'resp') mostrarResp(m);
    else if (m.t === 'bin' || m.t === 'magico' || m.t === 'placar') binMsg(m);
    else if (m.t === 'info') {
      infoEl.innerHTML = 'estado: ' + m.estado + ' | distância: ' + m.dist + ' cm | temperatura: ' +
        m.temp + ' °C | luz: ' + m.luz;
    }
  };
}
/* Vigia: o robo manda noticias a cada 2 s. Se passar 7 s sem nada, a conexao morreu
   (comum quando o Wi-Fi do tablet economiza energia): reconecta sozinho. */
var ultimaMsg = 0;
function reconectar() {
  if (ws) { ws.onclose = null; try { ws.close(); } catch (e) {} }
  conectado = false; statusEl.style.background = '#a33';
  setTimeout(conectar, 300);
}
setInterval(function () { if (conectado && agora() - ultimaMsg > 15000) reconectar(); }, 2000);
document.addEventListener('visibilitychange', function () { if (!document.hidden && !modoDemo) reconectar(); });
function enviar(cmd) {
  if (ws && conectado) ws.send(cmd);
  else if (modoDemo) simular(cmd);
}

/* Modo demonstração: roda sem o robô (abrindo o arquivo no PC ou numa página https) */
function iniciarDemo() {
  modoDemo = true;
  statusEl.style.background = '#d93';
  var roteiro = [
    ['emo', 'neutro'], ['fala', 'Olá! Eu sou o Bip.'], ['emo', 'feliz'], ['emo', 'pensando'],
    ['emo', 'surpreso'], ['emo', 'apaixonado'], ['emo', 'triste'], ['emo', 'bravo'], ['emo', 'sono'], ['emo', 'neutro']
  ];
  var i = 0;
  setInterval(function () {
    var p = roteiro[i % roteiro.length]; i++;
    if (p[0] === 'emo') definirEmocao(p[1]); else falar(p[1]);
  }, 3500);
}
function simular(cmd) {
  if (cmd === 'toque') { definirEmocao('feliz'); sons('risada'); }
  else if (cmd.indexOf('falar:') === 0) falar(cmd.substring(6));
  else if (cmd === 'dormir') definirEmocao('sono');
  else if (cmd === 'danca') { definirEmocao('feliz'); sons('musica'); }
  else definirEmocao('surpreso');
}

/* ---------- botoes de resposta (o Bip pergunta, a crianca toca) ---------- */
var respEl = document.getElementById('resp');
function mostrarResp(m) {
  respEl.innerHTML = '';
  if (m.tipo === 'fim') { respEl.style.display = 'none'; if(typeof binMontando!=='undefined'&&binMontando){binMontando=false;binAtualizar();}return; }
  if (m.tipo === 'teclado' || m.tipo === 'bin') { binResp(m); return; }
  var lista = [], i;
  if (m.tipo === 'sn') lista = [['SIM', 'sim', 'sim'], ['NÃO', 'nao', 'nao']];
  else if (m.tipo === 'num') { for (i = (m.min || 0); i <= (m.max || 10); i++) lista.push([String(i), String(i), 'num']); }
  else if (m.tipo === 'op') { var o = String(m.op).split('|'); for (i = 0; i < o.length; i++) lista.push([(i + 1) + ' · ' + o[i], String(i), '']);   /* numero = cartao de resposta do Bipzinho */ }
  else if (m.tipo === 'palma') lista = [['PALMA!', 'palma', 'sim']];
  for (i = 0; i < lista.length; i++) {
    var b = document.createElement('button');
    b.appendChild(document.createTextNode(lista[i][0]));
    b.className = lista[i][2];
    (function (valor) {
      b.addEventListener('click', function (e) { e.stopPropagation(); respEl.style.display = 'none'; bip(1200, 0.08); enviar('resp:' + valor); });
    })(lista[i][1]);
    respEl.appendChild(b);
  }
  respEl.style.display = 'block';
}

/* ---------- toques ---------- */
var painel = document.getElementById('painel');
var inicio = document.getElementById('inicio');
var toqueInicio = 0, timerLongo = null;
function telaCheia() {
  var el = document.documentElement;
  var f = el.requestFullscreen || el.webkitRequestFullscreen || el.mozRequestFullScreen;
  if (f) { try { f.call(el); } catch (e) {} }
}
inicio.addEventListener('click', function () {
  inicio.style.display = 'none';
  iniciarAudio(); telaCheia();
  if (window.speechSynthesis && window.SpeechSynthesisUtterance) {
    /* destrava a voz no Android (precisa de um toque do usuário) */
    var u = new SpeechSynthesisUtterance(' '); u.volume = 0; speechSynthesis.speak(u);
  }
  enviar('acordou');
});
function comecouToque(e) {
  toqueInicio = agora();
  timerLongo = setTimeout(function () { painel.style.display = 'block'; }, 1500);
}
function terminouToque(e) {
  clearTimeout(timerLongo);
  if (agora() - toqueInicio < 600 && painel.style.display !== 'block') {
    enviar('toque');
    if (!modoDemo) { definirEmocao('feliz'); sons('risada'); }
  }
}
tela.addEventListener('touchstart', comecouToque);
tela.addEventListener('touchend', terminouToque);
tela.addEventListener('mousedown', comecouToque);
tela.addEventListener('mouseup', terminouToque);
var botoes = painel.getElementsByTagName('button');
for (var b = 0; b < botoes.length; b++) {
  (function (btn) {
    btn.addEventListener('click', function () {
      var c = btn.getAttribute('data-c');
      if (c) enviar(c);
    });
  })(botoes[b]);
}
document.getElementById('btnTela').addEventListener('click', telaCheia);
document.getElementById('btnFechar').addEventListener('click', function () { painel.style.display = 'none'; });
/* teclado para testar no PC: 1 a 8 trocam a emoção */
document.addEventListener('keydown', function (e) {
  var nomes = ['neutro', 'feliz', 'triste', 'surpreso', 'bravo', 'sono', 'apaixonado', 'pensando'];
  var n = parseInt(String.fromCharCode(e.keyCode), 10);
  if (n >= 1 && n <= 8) definirEmocao(nomes[n - 1]);
});

if (location.protocol === 'file:' || location.protocol === 'https:') iniciarDemo(); else conectar();
proximaPiscada = agora() + 1500;
quadro();
var BIN_ENVIA = function (v) { enviar(v); };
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
</script>
</body>
</html>

)rawliteral";
