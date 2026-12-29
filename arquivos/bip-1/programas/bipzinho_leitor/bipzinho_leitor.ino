/*
  BIPZINHO K10 - LEITOR DE CARTOES v3.3
  -------------------------------------
  Placa: "unihiker k10" (pacote UNIHIKER 0.0.5)
  Biblioteca extra: "WebSockets" de Markus Sattler (a mesma do Bip-01)

  EM PE (na base): mostra o rosto do Bip, pisca, olha em volta e da uns bipes.
  DEITADO (tela para cima): vira leitor de cartoes, com a camera.
  No cartao FIM, o programa vai pelo Wi-Fi para o Bip-01, que executa.
  NA BASE, conversa com o Bip-01 em bipes: responde contas (1 bip = 1) e fala palavras
  em Codigo Bip (bip curto = ponto, bipao = traco, igual ao codigo Morse).
  BINARIO: manda numeros em binario. Bipao agudo = 1, bip curto e grave = 0 (da casa maior para a menor).

  No rosto:  A = abre o leitor (tambem SENTADO na base: a camera fica atras da cabeca)
             B = manda o programa (ou um programa de teste, se nao leu nenhum)
  No leitor: A = luz branca (na base: A fecha o leitor)   B = mostra a lista (ou manda de novo, depois do FIM)
  Cartoes de RESPOSTA (SIM, NAO, 0 a 10): quando o Bip-01 faz uma pergunta, o cartao responde por voce.
  A + B   : apaga o programa
*/
#include "unihiker_k10.h"
#include "AIRecognition.h"
#include <WiFi.h>
#include <WebSocketsClient.h>

// ---------------- AJUSTES ----------------
const int  NUMERO_DO_BIP = 1;             // o mesmo numero do Bip-01 (rede "Bip-01")
const char* SENHA_DO_BIP = "robo1234";     // a mesma senha do robo_corpo.ino
const char* IP_DO_BIP    = "192.168.4.1";
const bool BIPES_NA_BASE = true;
const unsigned long LEITOR_NA_BASE_MS = 20000;   // na base, o leitor fecha sozinho depois de 20 s sem ler nada
const bool CAMERA_NAS_PERGUNTAS = false;         // true = na base, abre a camera sozinho quando o Bip-01 pergunta           // false = rosto quietinho na base
const unsigned long BIPE_MIN = 25000, BIPE_MAX = 50000;   // de quanto em quanto tempo ele chama alguem

UNIHIKER_K10  k10;
AIRecognition ai;
Music         music;
WebSocketsClient ws;

// ---------------- cores ----------------
const uint32_t PRETO = 0x000000, OLHO = 0x7FE7FF, BRANCO = 0xFFFFFF, VERDE = 0x00FF66,
               AMARELO = 0xFFD000, VERMELHO = 0xFF3030, CINZA = 0x808080, LARANJA = 0xFF8000;

// ---------------- cartoes ----------------
struct Cartao { const char* codigo; const char* nome; };
const Cartao CARTOES[] = {
  {"INICIO", "INICIO"}, {"FIM", "FIM"},
  {"E:NEUTRO", "neutro"}, {"E:FELIZ", "feliz"}, {"E:TRISTE", "triste"}, {"E:SURPRESO", "surpreso"},
  {"E:BRAVO", "bravo"}, {"E:SONO", "com sono"}, {"E:APAIXONADO", "apaixonado"}, {"E:PENSANDO", "pensando"},
  {"F:1", "fala: Oi!"}, {"F:2", "fala: Bom dia"}, {"F:3", "fala: Sou o Bip"},
  {"F:4", "fala: Brincar?"}, {"F:5", "fala: Parabens"}, {"F:6", "fala: Tchau!"},
  {"F:7", "fala livre 7"}, {"F:8", "fala livre 8"},
  {"S:RISADA", "risada"}, {"S:TRISTE", "som triste"}, {"S:MUSICA", "musica"}, {"S:BIPS", "3 bips"},
  {"O:ESQ", "olhar esquerda"}, {"O:DIR", "olhar direita"}, {"O:CIMA", "olhar cima"},
  {"O:BAIXO", "olhar baixo"}, {"O:CENTRO", "olhar frente"},
  {"C:ESPERA1", "esperar 1 s"}, {"C:ESPERA2", "esperar 2 s"}, {"C:ESPERA3", "esperar 3 s"},
  {"C:REPETE2", "repetir 2x"}, {"C:REPETE3", "repetir 3x"}, {"C:FIMREPETE", "fim repetir"},
  {"SE:PERTO", "SE perto"}, {"SE:PALMA", "SE palma"}, {"SE:SENAO", "SENAO"}, {"SE:FIM", "fim do SE"},
  {"M:FRENTE", "andar frente"}, {"M:TRAS", "andar tras"}, {"M:ESQ", "virar esq."}, {"M:DIR", "virar dir."},
  {"M:SIM", "cabeca: sim"}, {"M:NAO", "cabeca: nao"}, {"M:DANCA", "dancar"}, {"M:GIRA", "dar uma volta"},
  // cartoes de resposta (nao entram no programa: respondem a pergunta que esta na tela do Bip-01)
  {"R:SIM", "SIM"}, {"R:NAO", "NAO"}, {"R:0", "0"}, {"R:1", "1"}, {"R:2", "2"}, {"R:3", "3"}, {"R:4", "4"},
  {"R:5", "5"}, {"R:6", "6"}, {"R:7", "7"}, {"R:8", "8"}, {"R:9", "9"}, {"R:10", "10"},
};
const int N_CARTOES = sizeof(CARTOES) / sizeof(CARTOES[0]);
const int MAX_PROG = 40;
int  programa[MAX_PROG];
int  tamanho = 0;
bool comecou = false;     // ja leu o INICIO
bool pronto = false;      // ja leu o FIM
String ultimoCodigo = "";
unsigned long ultimoVisto = 0, ultimaLeitura = 0;
const unsigned long TEMPO_CARTAO_SAIU = 1500;

// ---------------- estado ----------------
enum Modo { ROSTO, LEITOR };
Modo modo = ROSTO;
bool luz = false;
volatile bool apertouA = false, apertouB = false, apertouAB = false;
bool conectado = false;
int  bipPasso = 0, bipTotal = 0;          // progresso do Bip executando
String avisoBip = "";                     // ultima noticia do Bip
unsigned long avisoBipAte = 0;
String emoBip = "neutro";
String perguntaTipo = "";
bool abrirLeitorPergunta = false;   // pergunta aberta na tela do Bip-01: "sn", "num", "op", "palma" ou ""
bool leitorNaBase = false;  // leitor aberto pelo botao A com o Bipzinho sentado
int bzAcao = 0;            // 1 = responder conta em bipes, 2 = palavra em Codigo Bip, 3 = numero em binario
int bzN = 0;
String bzPalavra = "";
String rostoDesenhado = "";   // o que esta desenhado no rosto (para so redesenhar quando mudar)
unsigned long emoAte = 0;  // emocao que o Bip-01 mandou para o Bipzinho (vale por alguns segundos)

// ================= utilidades =================
int acharCartao(const String& c) {
  for (int i = 0; i < N_CARTOES; i++) if (c == CARTOES[i].codigo) return i;
  return -1;
}
void linha(uint8_t n, const String& txt, uint32_t cor) {   // linhas 1 a 12, ~18 letras cada
  k10.canvas->canvasClear(n);
  if (txt.length()) k10.canvas->canvasText(txt, n, cor);
}
void leds(uint32_t cor) { k10.rgb->brightness(cor == PRETO ? 0 : 9); k10.rgb->write(-1, cor); }
void ledsNormal() { leds(luz ? BRANCO : PRETO); }
void piscarLeds(uint32_t cor) { leds(cor); delay(120); ledsNormal(); }
void bipe(int f1, int f2) { music.playTone(f1, 1000); if (f2) music.playTone(f2, 1000); }   // 1000 = 1/8 de tempo: bipe curto

void aoA()  { apertouA = true; }
void aoB()  { apertouB = true; }
void aoAB() { apertouAB = true; }

// ================= conversa com o Bip =================
String valorDe(const String& msg, const char* chave) {   // le "chave":valor de um JSON simples
  String k = String("\"") + chave + "\":";
  int i = msg.indexOf(k);
  if (i < 0) return "";
  i += k.length();
  if (msg[i] == '"') { int f = msg.indexOf('"', i + 1); return msg.substring(i + 1, f); }
  int f = i; while (f < (int)msg.length() && msg[f] != ',' && msg[f] != '}') f++;
  return msg.substring(i, f);
}
void noticia(const String& txt, unsigned long ms = 4000) { avisoBip = txt; avisoBipAte = millis() + ms; }

void avisarModo() {   // conta ao Bip-01 se o Bipzinho esta na base (rosto) ou lendo cartoes
  if (!conectado) return;
  String m = (modo == ROSTO) ? "k10:rosto" : "k10:leitor";
  ws.sendTXT(m);
}

void aoMensagem(WStype_t tipo, uint8_t* dados, size_t tam) {
  if (tipo == WStype_CONNECTED) { conectado = true; noticia("Bip conectado!"); bipe(1568, 2093); avisarModo(); }
  else if (tipo == WStype_DISCONNECTED) { conectado = false; }
  else if (tipo == WStype_TEXT) {
    String m; m.reserve(tam);
    for (size_t i = 0; i < tam; i++) m += (char)dados[i];
    String t = valorDe(m, "t");
    if (t == "emo") { if (millis() > emoAte) emoBip = valorDe(m, "v"); }
    else if (t == "resp") {
      String tp = valorDe(m, "tipo");
      perguntaTipo = (tp == "fim") ? "" : tp;
      if (CAMERA_NAS_PERGUNTAS && perguntaTipo.length() && modo == ROSTO) abrirLeitorPergunta = true;
    }
    else if (t == "bz") {
      String a = valorDe(m, "acao");
      if (a == "conta") { bzN = constrain((int)valorDe(m, "n").toInt(), 0, 12); bzAcao = 1; }
      else if (a == "morse") { bzPalavra = valorDe(m, "v"); bzAcao = 2; }
      else if (a == "bin") { bzPalavra = valorDe(m, "v"); bzAcao = 3; }
      else if (a == "emo") { emoBip = valorDe(m, "v"); emoAte = millis() + 4000; rostoDesenhado = ""; }
    }
    else if (t == "prog") {
      if (valorDe(m, "erro").length()) { noticia("Bip: erro!", 6000); music.playMusic(WAWAWAWAA); bipTotal = 0; }
      else if (valorDe(m, "fim").length()) { noticia("Bip terminou!", 5000); music.playMusic(JUMP_UP); bipTotal = 0; }
      else if (valorDe(m, "inicio").length()) { bipTotal = valorDe(m, "total").toInt(); bipPasso = 0; noticia("Bip recebeu!"); }
      else if (valorDe(m, "passo").length()) { bipPasso = valorDe(m, "passo").toInt(); bipTotal = valorDe(m, "total").toInt(); }
    }
  }
}

bool enviarPrograma() {
  if (tamanho == 0) { noticia("Sem programa"); return false; }
  if (!conectado) { noticia("Bip longe..."); music.playMusic(WAWAWAWAA); return false; }
  String p = "prog:";
  for (int i = 0; i < tamanho; i++) { if (i) p += ";"; p += CARTOES[programa[i]].codigo; }
  ws.sendTXT(p);
  noticia("Enviado ao Bip!");
  return true;
}

// ================= ROSTO (em pe na base) =================
int olharX = 0;
unsigned long proximoPiscar = 0, proximoOlhar = 0, proximoBipe = 0, fimPiscar = 0;
bool piscando = false;

void olhoPilula(int cx, int cy, int w, int h, uint32_t cor) {
  int r = w / 2;
  if (h <= w) { k10.canvas->canvasRectangle(cx - r, cy - h / 2, w, h, cor, cor, true); return; }
  k10.canvas->canvasRectangle(cx - r, cy - h / 2 + r, w, h - 2 * r, cor, cor, true);
  k10.canvas->canvasCircle(cx, cy - h / 2 + r, r, cor, cor, true);
  k10.canvas->canvasCircle(cx, cy + h / 2 - r, r, cor, cor, true);
}

void desenharRosto() {
  k10.canvas->canvasRectangle(0, 0, 240, 320, PRETO, PRETO, true);
  int y = 135;
  for (int lado = -1; lado <= 1; lado += 2) {
    int cx = 120 + lado * 48 + olharX * 18;
    if (piscando || emoBip == "sono") olhoPilula(cx, y + 20, 56, 10, OLHO);
    else if (emoBip == "surpreso") k10.canvas->canvasCircle(cx, y, 34, OLHO, OLHO, true);
    else if (emoBip == "feliz" || emoBip == "apaixonado") {                       // olhinho sorrindo: meia lua
      k10.canvas->canvasCircle(cx, y + 18, 30, OLHO, OLHO, true);
      k10.canvas->canvasCircle(cx, y + 34, 30, PRETO, PRETO, true);
    }
    else if (emoBip == "pensando") olhoPilula(cx + 12, y - 30, 44, 56, OLHO);          // olhando para cima, pensando
    else if (emoBip == "triste") { olhoPilula(cx, y + 15, 50, 60, OLHO); k10.canvas->canvasRectangle(cx - 30, y - 25, 60, 20, PRETO, PRETO, true); }
    else olhoPilula(cx, y, 50, 90, OLHO);
  }
  // rodape: o que esta acontecendo
  String rodape; uint32_t cor = CINZA;
  if (bipTotal > 0) { rodape = String("Bip: ") + bipPasso + " de " + bipTotal; cor = AMARELO; }
  else if (millis() < avisoBipAte) { rodape = avisoBip; cor = VERDE; }
  else if (!conectado) rodape = String("procurando Bip-") + (NUMERO_DO_BIP < 10 ? "0" : "") + NUMERO_DO_BIP;
  else rodape = "Me pegue!";
  k10.canvas->canvasText(rodape, 12, cor);
  k10.canvas->updateCanvas();
}

void atualizarRosto() {
  unsigned long t = millis();
  bool mudou = false;
  if (!piscando && t > proximoPiscar) { piscando = true; fimPiscar = t + 140; mudou = true; }
  if (piscando && t > fimPiscar) { piscando = false; proximoPiscar = t + random(2500, 6000); mudou = true; }
  if (t > proximoOlhar) { olharX = random(3) - 1; proximoOlhar = t + random(1500, 4000); mudou = true; }
  if (BIPES_NA_BASE && t > proximoBipe) {
    proximoBipe = t + random(BIPE_MIN, BIPE_MAX);
    bipe(2093, 1568); delay(80); bipe(2093, 0);
    noticia("Bip! Bip!", 2500); mudou = true;
  }
  String estadoTela = emoBip + "|" + bipPasso + "/" + bipTotal + (conectado ? "C" : "-") + (t < avisoBipAte ? avisoBip : String(""));
  if (estadoTela != rostoDesenhado) { rostoDesenhado = estadoTela; mudou = true; }
  if (mudou) desenharRosto();
}

// ================= LEITOR (deitado) =================
void telaLeitor() {
  k10.canvas->canvasClear();
  String topo;
  if (pronto) topo = String("Pronto: ") + tamanho;
  else if (comecou) topo = String("Cartoes: ") + tamanho;
  else topo = "Mostre INICIO";
  linha(1, topo, BRANCO);
  if (bipTotal > 0) linha(11, String("Bip: ") + bipPasso + " de " + bipTotal, AMARELO);
  else if (millis() < avisoBipAte) linha(11, avisoBip, VERDE);
  linha(2, conectado ? "Wi-Fi: Bip OK" : "Wi-Fi: sem Bip", conectado ? VERDE : CINZA);
  k10.canvas->updateCanvas();
}

void ultimaLinha(const String& txt, uint32_t cor) { linha(12, txt, cor); k10.canvas->updateCanvas(); }

void responderComCartao(const String& codigo) {
  String v = codigo.substring(2);                    // "SIM", "NAO" ou o numero
  if (!conectado || perguntaTipo.length() == 0) { music.playMusic(WAWAWAWAA); ultimaLinha("Sem pergunta agora", LARANJA); return; }
  String r;
  if (perguntaTipo == "sn") r = (v == "SIM") ? "sim" : (v == "NAO") ? "nao" : "";
  else if (perguntaTipo == "palma") r = "palma";                             // qualquer cartao vale como palma
  else if (perguntaTipo == "num") r = (v == "SIM" || v == "NAO") ? "" : v;
  else if (perguntaTipo == "op") { int n = v.toInt(); r = (v == "SIM" || v == "NAO" || n < 1) ? "" : String(n - 1); }  // cartao 1 = opcao 1
  if (r.length() == 0) { music.playMusic(WAWAWAWAA); ultimaLinha("Cartao errado aqui", LARANJA); return; }
  String m = "resp:" + r; ws.sendTXT(m);
  perguntaTipo = "";
  music.playMusic(BA_DING); piscarLeds(VERDE);
  ultimaLinha(String("Respondi: ") + v, VERDE);
}

void aceitar(int idx) {
  String codigo = CARTOES[idx].codigo;
  ultimaLeitura = millis();
  if (codigo.startsWith("R:")) { responderComCartao(codigo); return; }
  if (codigo == "INICIO") {
    tamanho = 0; comecou = true; pronto = false;
    music.playMusic(POWER_UP); piscarLeds(VERDE);
    telaLeitor(); ultimaLinha("INICIO!", VERDE);
  } else if (!comecou) {
    music.playMusic(WAWAWAWAA); piscarLeds(VERMELHO);
    ultimaLinha("Falta o INICIO", LARANJA);
  } else if (codigo == "FIM") {
    comecou = false; pronto = true;
    music.playMusic(BA_DING); piscarLeds(VERDE);
    telaLeitor(); ultimaLinha(String("FIM! ") + tamanho + " cartoes", VERDE);
    enviarPrograma();
    telaLeitor();
  } else if (tamanho >= MAX_PROG) {
    ultimaLinha("Programa cheio!", VERMELHO);
  } else {
    programa[tamanho++] = idx;
    bipe(1760, 0); piscarLeds(0x0060FF);
    telaLeitor(); ultimaLinha(String(tamanho) + ". " + CARTOES[idx].nome, 0x00FFFF);
  }
}

void mostrarPrograma() {
  k10.canvas->canvasClear();
  linha(1, String("Programa: ") + tamanho, BRANCO);
  int ini = tamanho > 11 ? tamanho - 11 : 0;
  for (int i = ini; i < tamanho; i++) linha(2 + (i - ini), String(i + 1) + ". " + CARTOES[programa[i]].nome, 0x00FFFF);
  k10.canvas->updateCanvas();
  delay(3500);
  telaLeitor();
}

void lerCartoes() {
  if (!ai.isDetectContent(AIRecognition::Code)) return;
  String c = ai.getQrCodeContent(); c.trim();
  unsigned long agora = millis();
  bool mesmo = (c == ultimoCodigo) && (agora - ultimoVisto < TEMPO_CARTAO_SAIU);
  ultimoVisto = agora;
  if (mesmo) return;
  ultimoCodigo = c;
  int idx = acharCartao(c);
  if (idx >= 0) aceitar(idx);
  else ultimaLinha("QR desconhecido", VERMELHO);
}

// ================= troca de modo =================
void entrarLeitor() {
  modo = LEITOR;
  k10.canvas->canvasClear();
  k10.setBgCamerImage(true);
  ai.switchAiMode(ai.Code);
  ultimaLeitura = millis();
  ledsNormal();
  telaLeitor();
  ultimaLinha(leitorNaBase ? "Cartao atras de mim!" : "Leitor pronto", VERDE);
  avisarModo();
}
void entrarRosto() {
  modo = ROSTO;
  leitorNaBase = false;
  ai.switchAiMode(ai.NoMode);
  k10.setBgCamerImage(false);
  luz = false; ledsNormal();
  rostoDesenhado = "";
  proximoBipe = millis() + random(BIPE_MIN, BIPE_MAX);
  desenharRosto();
  avisarModo();
}

unsigned long deitadoDesde = 0, empeDesde = 0;
int acelX = 0, acelY = 0, acelZ = 0;
// Le o acelerometro: deitado = a gravidade cai quase toda no eixo Z (tela para cima ou para baixo).
// Funciona com qualquer unidade, porque so compara os tres eixos entre si.
void lerPosicao(bool& deitado, bool& empe) {
  acelX = k10.getAccelerometerX(); acelY = k10.getAccelerometerY(); acelZ = k10.getAccelerometerZ();
  int ax = abs(acelX), ay = abs(acelY), az = abs(acelZ), lado = max(ax, ay);
  deitado = az * 10 > lado * 15;     // Z pelo menos 1,5x maior que os outros
  empe    = lado * 10 > az * 15;     // X ou Y pelo menos 1,5x maior que Z
}
void conferirPosicao() {
  static unsigned long proxLeitura = 0;
  unsigned long t = millis();
  if (t < proxLeitura) return;
  proxLeitura = t + 100;
  bool deitado, empe;
  lerPosicao(deitado, empe);
  if (deitado) { empeDesde = 0; if (!deitadoDesde) deitadoDesde = t; }
  else deitadoDesde = 0;
  if (empe) { if (!empeDesde) empeDesde = t; }
  else empeDesde = 0;
  if (modo == ROSTO && deitadoDesde && t - deitadoDesde > 600) { leitorNaBase = false; entrarLeitor(); }
  if (modo == LEITOR && leitorNaBase) {            // aberto pelo botao A na base: fica aberto enquanto estiver lendo
    if (deitadoDesde) leitorNaBase = false;         // pegaram o Bipzinho e deitaram: vira o leitor de mao
    else { if (t - ultimaLeitura > LEITOR_NA_BASE_MS) entrarRosto(); return; }
  }
  // so volta ao rosto depois de 3 s em pe e sem ler nada (para nao trocar no meio da leitura)
  if (modo == LEITOR && empeDesde && t - empeDesde > 3000 && t - ultimaLeitura > 4000) entrarRosto();
}

// Programa de teste: no rosto, o botao B manda isto se nenhum cartao foi lido (serve para testar o Wi-Fi)
const char* PROGRAMA_TESTE = "prog:E:FELIZ;F:1;C:REPETE2;S:BIPS;C:FIMREPETE;O:ESQ;O:DIR;O:CENTRO;F:6";

// ================= CONVERSA EM BIPES COM O BIP-01 =================
const int BIP_FREQ = 1760;             // nota dos bipes
const int UNIDADE = 2400;              // duracao do bip curto (8000 = 1 tempo). O bipao dura 3 vezes isso
const int PAUSA_MS = 160;              // silencio entre bipes de uma letra
const char* MORSE[26] = {".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--",
                         "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--.."};

void fundoPensando() {          // rosto pensando, sem rodape
  String antes = emoBip; emoBip = "pensando"; piscando = false; olharX = 0;
  desenharRosto(); emoBip = antes;
}
void responderConta(int n) {
  fundoPensando();
  delay(1200);                                    // "pensando..."
  k10.canvas->canvasRectangle(0, 225, 240, 70, PRETO, PRETO, true);
  int porLinha = 5, r = 12;
  for (int i = 0; i < n; i++) {
    int lin = i / porLinha, col = i % porLinha;
    int x = 120 - (min(n - lin * porLinha, porLinha) - 1) * 18 + col * 36, y = 240 + lin * 30;
    k10.canvas->canvasCircle(x, y, r, AMARELO, AMARELO, true);
    k10.canvas->updateCanvas();
    leds(AMARELO);
    music.playTone(BIP_FREQ, UNIDADE);
    ledsNormal();
    delay(450);
  }
  delay(600);
}
void falarMorse(const String& palavra) {
  fundoPensando();
  delay(800);
  k10.canvas->canvasRectangle(0, 215, 240, 100, PRETO, PRETO, true);
  int y = 225;
  for (unsigned int i = 0; i < palavra.length() && i < 6; i++) {
    char c = palavra[i];
    if (c < 'A' || c > 'Z') continue;
    const char* cod = MORSE[c - 'A'];
    int x = 30;
    for (int k = 0; cod[k]; k++) {
      bool traco = (cod[k] == '-');
      if (traco) k10.canvas->canvasRectangle(x, y - 4, 30, 9, OLHO, OLHO, true);
      else k10.canvas->canvasCircle(x + 5, y, 5, OLHO, OLHO, true);
      k10.canvas->updateCanvas();
      leds(traco ? LARANJA : AMARELO);
      music.playTone(BIP_FREQ, traco ? UNIDADE * 3 : UNIDADE);
      ledsNormal();
      delay(PAUSA_MS);
      x += traco ? 42 : 22;
    }
    y += 22;                                      // cada letra numa linha (a letra nao aparece: a turma decifra!)
    delay(700);                                   // pausa maior entre as letras
  }
  delay(600);
}
const int BIN_FREQ_UM = 1760, BIN_FREQ_ZERO = 880;   // 1 = bipao agudo, 0 = bip curto e grave
void falarBinario(const String& bits) {
  fundoPensando();
  delay(800);
  int n = min((int)bits.length(), 5);
  k10.canvas->canvasRectangle(0, 215, 240, 100, PRETO, PRETO, true);
  int larg = 40, passo = 46, x0 = 120 - ((n - 1) * passo) / 2 - larg / 2, y = 232;
  for (int i = 0; i < n; i++)                     // as casas vazias, uma para cada cartao
    k10.canvas->canvasRectangle(x0 + i * passo, y, larg, 52, OLHO, PRETO, false);
  k10.canvas->updateCanvas();
  delay(500);
  for (int i = 0; i < n; i++) {
    bool um = (bits[i] == '1');
    int cx = x0 + i * passo + larg / 2, cy = y + 26;
    if (um) k10.canvas->canvasCircle(cx, cy, 14, AMARELO, AMARELO, true);   // 1 = bolinha cheia (cartao virado para cima)
    else    k10.canvas->canvasCircle(cx, cy, 6, OLHO, PRETO, false);        // 0 = bolinha vazia
    k10.canvas->updateCanvas();
    leds(um ? AMARELO : LARANJA);
    music.playTone(um ? BIN_FREQ_UM : BIN_FREQ_ZERO, um ? UNIDADE * 3 : UNIDADE);
    ledsNormal();
    delay(450);
  }
  delay(800);
}
void fazerConversaBip() {
  int a = bzAcao; bzAcao = 0;
  if (a == 1) responderConta(bzN);
  else if (a == 2) falarMorse(bzPalavra);
  else if (a == 3) falarBinario(bzPalavra);
  if (conectado) { String m = "bz:fim"; ws.sendTXT(m); }
  rostoDesenhado = "";
}

// ================= SETUP / LOOP =================
void setup() {
  k10.begin();
  k10.initScreen(2);
  ai.initAi();
  k10.initBgCamerImage();
  k10.setBgCamerImage(false);
  k10.creatCanvas();
  ai.switchAiMode(ai.NoMode);
  k10.buttonA->setPressedCallback(aoA);
  k10.buttonB->setPressedCallback(aoB);
  k10.buttonAB->setPressedCallback(aoAB);
  leds(PRETO);
  randomSeed(esp_random());

  char rede[12];
  snprintf(rede, sizeof(rede), "Bip-%02d", NUMERO_DO_BIP);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(rede, SENHA_DO_BIP);
  ws.begin(IP_DO_BIP, 81, "/");
  ws.onEvent(aoMensagem);
  ws.setReconnectInterval(3000);

  bipe(1568, 2093);
  entrarRosto();
}

void loop() {
  ws.loop();
  conferirPosicao();

  if (apertouA || apertouB || apertouAB) {
    delay(150);                                         // da tempo de ver se foram os dois juntos
    bool ab = apertouAB || k10.buttonAB->isPressed();
    if (ab) {
      tamanho = 0; comecou = false; pronto = false;
      music.playMusic(POWER_DOWN);
      if (modo == LEITOR) { telaLeitor(); ultimaLinha("Programa apagado", LARANJA); } else noticia("Programa apagado");
    } else if (apertouA) {
      if (modo == ROSTO) { leitorNaBase = true; entrarLeitor(); }   // A abre o leitor sem tirar o Bipzinho da base
      else if (leitorNaBase) entrarRosto();                          // na base, A de novo fecha o leitor
      else { luz = !luz; ledsNormal(); ultimaLinha(luz ? "Luz ligada" : "Luz desligada", BRANCO); }
    } else if (apertouB) {
      if (modo == LEITOR && !pronto) mostrarPrograma();
      else if (modo == ROSTO && tamanho == 0) {         // sem cartoes lidos: manda o programa de teste
        if (conectado) { String p = PROGRAMA_TESTE; ws.sendTXT(p); noticia("Teste enviado!"); }
        else noticia("Bip longe...");
      }
      else { enviarPrograma(); if (modo == LEITOR) telaLeitor(); }
    }
    apertouA = apertouB = apertouAB = false;
    delay(250);
  }

  if (modo == LEITOR) {
    lerCartoes();
    static int ultimoPasso = -1;
    static bool ultimoConectado = false;
    if (bipPasso != ultimoPasso || conectado != ultimoConectado) { ultimoPasso = bipPasso; ultimoConectado = conectado; telaLeitor(); }
  } else {
    if (abrirLeitorPergunta) { abrirLeitorPergunta = false; leitorNaBase = true; entrarLeitor(); return; }
    if (bzAcao) fazerConversaBip();
    atualizarRosto();
  }
}
