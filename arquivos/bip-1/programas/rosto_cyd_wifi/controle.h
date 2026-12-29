// Pagina de controle do Mini Bip (abre no celular/tablet em http://192.168.4.1)
// Feita para navegadores antigos: so HTML, CSS simples e XMLHttpRequest.
const char PAGINA_CONTROLE[] PROGMEM = R"PAGINA(<!DOCTYPE html>
<html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Mini Bip</title>
<style>
body{margin:0;background:#0d1b2a;color:#fff;font-family:Arial,sans-serif;text-align:center;-webkit-user-select:none;user-select:none}
h1{margin:10px 0 2px;font-size:26px;color:#4fd1ff}
#st{font-size:14px;color:#9fb3c8;height:18px;margin-bottom:6px}
.bloco{display:inline-block;vertical-align:top;margin:6px 10px;max-width:360px}
.tt{font-size:13px;color:#9fb3c8;margin:8px 0 4px;text-transform:uppercase;letter-spacing:1px}
button{font-size:18px;font-weight:bold;color:#fff;border:0;border-radius:14px;margin:4px;padding:16px 0;width:100px;background:#1b4965;box-shadow:0 4px 0 #0b2a3c}
button:active{box-shadow:none;position:relative;top:4px}
.seta{width:92px;height:80px;font-size:34px;background:#2a9d8f;box-shadow:0 4px 0 #17665c}
.parar{background:#e63946;box-shadow:0 4px 0 #8f1d26}
.emo{width:68px;font-size:28px;padding:10px 0;background:#3d348b;box-shadow:0 4px 0 #221c55}
.vazio{visibility:hidden}
</style></head><body>
<h1>Mini Bip</h1><div id="st">conectado</div>
<div class="bloco"><div class="tt">Rodas</div>
<button class="seta vazio">.</button><button class="seta" onclick="c('f')">&#9650;</button><button class="seta vazio">.</button><br>
<button class="seta" onclick="c('l')">&#9664;</button><button class="seta parar" onclick="c('x')">&#9632;</button><button class="seta" onclick="c('r')">&#9654;</button><br>
<button class="seta vazio">.</button><button class="seta" onclick="c('t')">&#9660;</button><button class="seta vazio">.</button>
</div>
<div class="bloco"><div class="tt">Brincar</div>
<button onclick="c('g')">Dançar</button><button onclick="c('p')">Passear</button><button onclick="c('a')">Mostrar</button><br>
<button onclick="c('s')">Sim</button><button onclick="c('n')">Não</button><button onclick="c('q')">Curioso</button><br>
<button onclick="c('e')">Olhar ◀</button><button onclick="c('c')">Centro</button><button onclick="c('d')">Olhar ▶</button><br>
<button onclick="c('z')">Dormir</button><button onclick="c('w')">Acordar</button><button onclick="c('v')">Vivo</button>
</div>
<div class="bloco"><div class="tt">Emoções</div>
<button class="emo" onclick="c('2')">&#128512;</button><button class="emo" onclick="c('3')">&#128546;</button><button class="emo" onclick="c('4')">&#128558;</button><button class="emo" onclick="c('5')">&#128544;</button><br>
<button class="emo" onclick="c('6')">&#128564;</button><button class="emo" onclick="c('7')">&#128525;</button><button class="emo" onclick="c('8')">&#129300;</button><button class="emo" onclick="c('1')">&#128528;</button>
</div>
<script>
var st=document.getElementById('st');
function c(v){var x=new XMLHttpRequest();x.open('GET','/c?v='+v+'&t='+(new Date().getTime()),true);
x.onload=function(){st.innerHTML='ok: '+v;};x.onerror=function(){st.innerHTML='sem conexão com o Mini Bip';};x.send();
st.innerHTML='enviando...';}
</script></body></html>)PAGINA";
