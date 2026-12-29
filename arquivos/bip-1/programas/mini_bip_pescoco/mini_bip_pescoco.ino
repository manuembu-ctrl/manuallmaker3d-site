/*
  MINI BIP - teste do pescoco + rosto (Raspberry Pi Pico conversando com a CYD)
  -----------------------------------------------------------------------------
  Placa na IDE: "Raspberry Pi Pico" (pacote de Earle Philhower). A CYD continua com o rosto_cyd.

  LIGACOES
    Pico GP0 (TX)  -> CYD IO35   (conector P3 da CYD)
    Pico GP1 (RX)  <- CYD IO22   (P3; opcional por enquanto)
    Pico GND       -> CYD GND    (P3)  ** obrigatorio: sem GND junto nao ha conversa **
    Pico GP6 -> sinal do servo PAN  |  Pico GP7 -> sinal do servo TILT
    Servos: vermelho em 5 V EXTERNO, marrom no GND (o mesmo GND do Pico e da CYD)
    Para o teste, Pico e CYD podem ficar cada um no seu cabo USB.

  MONITOR SERIAL (115200) - digite e tecle Enter:
    v  modo vivo (liga/desliga): olha em volta sozinho, pisca, muda de humor
    e / d  olhar esquerda / direita      s  sim      n  nao      q  curioso
    z  dormir      w  acordar      c  centro      a  apresentacao
    1..8  emocoes: 1 neutro 2 feliz 3 triste 4 surpreso 5 bravo 6 sono 7 apaixonado 8 pensando
    p95 / t80  ajustar pan / tilt em graus (para achar o centro)
*/
#include <Servo.h>

const int PINO_PAN = 6, PINO_TILT = 7;
int PAN_CENTRO = 90,  PAN_MIN = 40,  PAN_MAX = 140;
int TILT_CENTRO = 90, TILT_MIN = 65, TILT_MAX = 115;
const bool PAN_INVERTIDO = false;    // se a cabeca virar para o lado oposto ao dos olhos, mude para true
const bool TILT_INVERTIDO = false;   // se "olhar para cima" abaixar a cabeca, mude para true

Servo pan, tilt;
float panAtual = 90, tiltAtual = 90;
bool modoVivo = false;
unsigned long proximoVivo = 0;
const char* EMOS[] = {"neutro", "feliz", "triste", "surpreso", "bravo", "sono", "apaixonado", "pensando"};

// ---------- conversa com o rosto (mesmas mensagens do Bip-01) ----------
void rosto(const String& json) { Serial1.print(json); Serial1.print('\n'); }
void emocao(const char* nome) { rosto(String("{\"t\":\"emo\",\"v\":\"") + nome + "\"}"); }
void olhos(float x, float y) { rosto(String("{\"t\":\"olhar\",\"x\":") + String(x, 2) + ",\"y\":" + String(y, 2) + "}"); }
void legenda(const char* txt) { rosto(String("{\"t\":\"fala\",\"v\":\"") + txt + "\"}"); }
void som(const char* nome) { rosto(String("{\"t\":\"som\",\"v\":\"") + nome + "\"}"); }

// ---------- pescoco com movimento suave ----------
void escreverServos() {
  float p = PAN_INVERTIDO ? 180 - panAtual : panAtual;
  float t = TILT_INVERTIDO ? 180 - tiltAtual : tiltAtual;
  pan.writeMicroseconds(500 + (int)(p * 2000 / 180));
  tilt.writeMicroseconds(500 + (int)(t * 2000 / 180));
}
void mover(float panAlvo, float tiltAlvo, int ms) {
  panAlvo = constrain(panAlvo, PAN_MIN, PAN_MAX);
  tiltAlvo = constrain(tiltAlvo, TILT_MIN, TILT_MAX);
  float p0 = panAtual, t0 = tiltAtual;
  int passos = max(1, ms / 15);
  for (int i = 1; i <= passos; i++) {
    float x = (float)i / passos, k = x * x * (3 - 2 * x);   // acelera e freia
    panAtual = p0 + (panAlvo - p0) * k;
    tiltAtual = t0 + (tiltAlvo - t0) * k;
    escreverServos();
    delay(15);
  }
}

// Olhar para um ponto: os olhos vao primeiro, a cabeca segue, e os olhos voltam ao meio
// lado: -1 esquerda .. +1 direita    alto: -1 baixo .. +1 cima
void olharPara(float lado, float alto) {
  olhos(lado, -alto);
  delay(250);
  mover(PAN_CENTRO - lado * 40, TILT_CENTRO - alto * 20, 600);
  olhos(lado * 0.3, -alto * 0.3);
}
void centro() { olhos(0, 0); mover(PAN_CENTRO, TILT_CENTRO, 600); }

void sim()  { emocao("feliz"); for (int i = 0; i < 2; i++) { mover(PAN_CENTRO, TILT_CENTRO + 12, 220); mover(PAN_CENTRO, TILT_CENTRO - 8, 220); } centro(); }
void nao()  { emocao("triste"); for (int i = 0; i < 2; i++) { mover(PAN_CENTRO - 20, TILT_CENTRO, 220); mover(PAN_CENTRO + 20, TILT_CENTRO, 220); } centro(); }
void curioso() {
  emocao("pensando"); legenda("Hmm... o que e isso?");
  olharPara(0.6, -0.8); delay(600);
  mover(panAtual - 5, tiltAtual + 4, 300); delay(500);
  emocao("surpreso"); delay(700); emocao("feliz"); centro();
}
void dormir()  { emocao("sono"); legenda("Zzz..."); olhos(0, 0.5); mover(PAN_CENTRO, TILT_MAX, 1500); }
void acordar() { emocao("surpreso"); mover(PAN_CENTRO, TILT_CENTRO - 10, 400); delay(300); emocao("feliz"); legenda("Oi! Eu sou o Mini Bip!"); som("risada"); centro(); }

void apresentacao() {
  acordar(); delay(800);
  olharPara(-1, 0.2); delay(600); olharPara(1, 0.2); delay(600); centro();
  sim(); delay(400); nao(); delay(400); curioso(); delay(600);
  emocao("apaixonado"); legenda("Gosto de aprender com voces!"); delay(1500); emocao("neutro");
}

// Modo vivo: de vez em quando olha para algum lugar ou muda de humor
void passoVivo() {
  int r = random(10);
  if (r < 6) olharPara(random(-100, 101) / 100.0, random(-50, 61) / 100.0);
  else if (r < 8) centro();
  else { emocao(random(2) ? "feliz" : "neutro"); }
  proximoVivo = millis() + random(2500, 6000);
}

void setup() {
  Serial.begin(115200);
  Serial1.setTX(0); Serial1.setRX(1);
  Serial1.begin(115200);
  pan.attach(PINO_PAN, 500, 2500);
  tilt.attach(PINO_TILT, 500, 2500);
  panAtual = PAN_CENTRO; tiltAtual = TILT_CENTRO; escreverServos();
  delay(1500);                         // tempo para a CYD ligar
  emocao("feliz"); legenda("Mini Bip pronto!");
  Serial.println("Mini Bip pronto. Comandos: v e d s n q z w c a 1-8 p95 t80");
}

void loop() {
  if (modoVivo && millis() > proximoVivo) passoVivo();
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n'); cmd.trim();
  if (cmd == "v") { modoVivo = !modoVivo; Serial.println(modoVivo ? "modo vivo LIGADO" : "modo vivo desligado"); if (!modoVivo) centro(); }
  else if (cmd == "e") olharPara(-1, 0);
  else if (cmd == "d") olharPara(1, 0);
  else if (cmd == "s") sim();
  else if (cmd == "n") nao();
  else if (cmd == "q") curioso();
  else if (cmd == "z") dormir();
  else if (cmd == "w") acordar();
  else if (cmd == "c") centro();
  else if (cmd == "a") apresentacao();
  else if (cmd.length() == 1 && cmd[0] >= '1' && cmd[0] <= '8') emocao(EMOS[cmd[0] - '1']);
  else if (cmd.startsWith("p")) mover(cmd.substring(1).toInt(), tiltAtual, 500);
  else if (cmd.startsWith("t")) mover(panAtual, cmd.substring(1).toInt(), 500);
  Serial.printf("pan %d  tilt %d\n", (int)panAtual, (int)tiltAtual);
}
