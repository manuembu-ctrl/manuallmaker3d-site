/*
  MINI BIP - firmware do corpo (Raspberry Pi Pico)
  =================================================
  Placa na IDE: "Raspberry Pi Pico" (pacote "Raspberry Pi Pico/RP2040" de Earle Philhower).
  Biblioteca: "Adafruit NeoPixel" (so se USAR_FITA = 1).
  A CYD continua com o rosto_cyd: o Pico manda para ela as mesmas mensagens do Bip-01.

  O Pico cuida de: rodas (MX1508), pescoco (2 servos), sensores (obstaculo/presenca na frente,
  borda da mesa embaixo, toque na cabeca, PIR opcional, bateria) e a faixa de LED.
  Ele nunca "trava" esperando: tudo anda junto no loop, por isso o sensor de borda e
  verificado o tempo todo, mesmo no meio de uma danca.

  LIGACOES (veja tambem o esquema no pacote)
    GP0 -> CYD IO35 (rosto recebe)      GP1 <- CYD IO22 (rosto envia, opcional)
    GP2, GP3 -> MX1508 IN1, IN2 (motor esquerdo)    GP4, GP5 -> MX1508 IN3, IN4 (motor direito)
    GP6 -> servo PAN    GP7 -> servo TILT
    GP8  <- sensor IR da frente (obstaculo/presenca)    GP9 <- sensor IR para baixo (borda da mesa)
    GP10 -> fita de LED WS2812 (DIN)    GP11 <- sensor de toque TTP223 (SIG)
    GP12 <- sensor PIR (opcional)       GP26 <- bateria por divisor 100k/47k (opcional)

  MONITOR SERIAL (115200, "Nova linha"):
    a apresentacao   v modo vivo   p passear (liga/desliga)   x parar tudo
    f frente   t tras   l girar esquerda   r girar direita   g dancar
    e/d olhar esquerda/direita   s sim   n nao   q curioso   z dormir   w acordar   c centro
    1..8 emocoes   pan95 / tilt80 ajustar o pescoco   ? mostrar sensores
    AJUSTE DAS RODAS SEM REGRAVAR (v3): min40  max55  rampa600  freq1000  freio1   ajuste (mostra os valores)
*/
#include <Servo.h>
#include "tipos.h"

#define USAR_FITA 1          // 1 = tem fita WS2812 atras da faixa de luz; 0 = nao tem
#if USAR_FITA
#include <Adafruit_NeoPixel.h>
#endif

// ---------------- PINOS ----------------
const int MOTOR_E_A = 2, MOTOR_E_B = 3, MOTOR_D_A = 4, MOTOR_D_B = 5;
const int PINO_PAN = 6, PINO_TILT = 7;
const int PINO_OBSTACULO = 8, PINO_BORDA = 9, PINO_FITA = 10, PINO_TOQUE = 11, PINO_PIR = 12, PINO_BATERIA = 26;

// ---------------- CHAVES DOS SENSORES (ligue so o que estiver instalado) ----------------
const bool USAR_TOQUE = false;       // TTP223 na cabeca
const bool USAR_OBSTACULO = false;   // IR da frente (FC-51 ou parecido)
const bool USAR_BORDA = false;       // IR apontado para a mesa
const bool USAR_PIR = false;         // PIR mini (AM312)
const bool USAR_BATERIA = false;     // divisor de tensao no GP26
const int OBSTACULO_ATIVO = LOW;     // FC-51: LOW quando ve algo
const int BORDA_SEM_MESA = HIGH;     // IR para baixo: HIGH quando NAO ve a mesa (beira!)
const int TOQUE_ATIVO = HIGH;        // TTP223 de fabrica: HIGH enquanto toca

// ---------------- AJUSTES ----------------
int PAN_CENTRO = 90,  PAN_MIN = 45,  PAN_MAX = 135;
int TILT_CENTRO = 80, TILT_MIN = 65, TILT_MAX = 105;   // centro medido: cabeca reta em t80
const bool USAR_TILT = false;   // servo de inclinacao desligado (fraco, esquentava). Cabeca travada reta.
                                // Com o servo novo (MG90S): true e TILT_ESCALA = 1.0
float TILT_ESCALA = 0.0;   // servo de inclinacao fraco (SG90): movimentos de cabeca para cima/baixo a 40%.
                          // Com um MG90S ou a cabeca equilibrada, mude para 1.0
const bool PAN_INVERTIDO = false, TILT_INVERTIDO = false;
// --- RODAS (v3: partida suave e mais devagar). Ajuste ao vivo pelo Monitor Serial e copie os valores para ca ---
int PWM_MINIMO = 40;                 // min40    % em que a roda COMECA a girar com o robo na mesa. Nao anda, so chia? Suba de 3 em 3
int VEL_MAXIMA = 55;                 // max55    % maximo. Muito rapido? Desca (antes era 70)
int RAMPA_MS = 600;                  // rampa600 tempo de 0 ate 100 de velocidade. Maior = arranque e parada mais suaves (antes, 250)
int FREQ_PWM = 1000;                 // freq1000 frequencia do PWM em Hz. Menor (ex.: 300) da mais forca em baixa velocidade, com mais ronco
bool FREIO_SUAVE = false;            // freio1   outro jeito de acionar o MX1508 (liga/freia): costuma deixar a baixa velocidade mais regular
const int TETO_PWM = 70;             // limite de seguranca: N20 de 6 V ligados em 7,4 V. Nao aumente
const int VEL_ANDAR = 50;            // setas frente/tras (0 a 100, entre o minimo e o maximo). Antes, 60
const int VEL_GIRO = 35;             // setas esquerda/direita. Antes, 50
const int VEL_DANCA = 40;            // antes, 60
const bool MOTOR_E_INVERTIDO = false, MOTOR_D_INVERTIDO = false;   // roda girando ao contrario? troque aqui
const int VEL_PASSEIO = 35;          // velocidade do passeio (0 a 100)
const unsigned long TEMPO_PARA_DORMIR = 120000;   // 2 min sem ninguem
const int NUM_LEDS = 8;
const float DIVISOR_BATERIA = (100.0 + 47.0) / 47.0;
const float BATERIA_FRACA = 6.8;     // volts (2 x 18650)

// ======================================================================
Servo pan, tilt;
#if USAR_FITA
Adafruit_NeoPixel fita(NUM_LEDS, PINO_FITA, NEO_GRB + NEO_KHZ800);
#endif

// ---------- rosto (mensagens para a CYD) ----------
String emoAtual = "neutro";
void enviar(const String& json) { Serial1.print(json); Serial1.print('\n'); }
void emocao(const char* nome) { emoAtual = nome; enviar(String("{\"t\":\"emo\",\"v\":\"") + nome + "\"}"); }
void falar(const char* txt) { enviar(String("{\"t\":\"fala\",\"v\":\"") + txt + "\"}"); }
void som(const char* nome) { enviar(String("{\"t\":\"som\",\"v\":\"") + nome + "\"}"); }
void olhos(float x, float y) { enviar(String("{\"t\":\"olhar\",\"x\":") + String(x, 2) + ",\"y\":" + String(y, 2) + "}"); }

// ---------- pescoco: movimento suave sem travar o programa ----------
float panAtual = 90, tiltAtual = 90, panIni, tiltIni, panAlvo = 90, tiltAlvo = 90;
unsigned long movIni = 0, movDur = 1, ultimoServo = 0;
void moverPescoco(float p, float t, int ms) {
  panIni = panAtual; tiltIni = tiltAtual;
  t = TILT_CENTRO + (t - TILT_CENTRO) * TILT_ESCALA;
  panAlvo = constrain(p, PAN_MIN, PAN_MAX); tiltAlvo = constrain(t, TILT_MIN, TILT_MAX);
  movIni = millis(); movDur = max(ms, 1);
}
void atualizarPescoco() {
  if (millis() - ultimoServo < 15) return;
  ultimoServo = millis();
  float x = min(1.0f, (millis() - movIni) / (float)movDur);
  float k = x * x * (3 - 2 * x);                        // acelera e freia
  panAtual = panIni + (panAlvo - panIni) * k;
  tiltAtual = tiltIni + (tiltAlvo - tiltIni) * k;
  float p = PAN_INVERTIDO ? 180 - panAtual : panAtual;
  float t = TILT_INVERTIDO ? 180 - tiltAtual : tiltAtual;
  pan.writeMicroseconds(500 + (int)(p * 2000 / 180));
  if (USAR_TILT) tilt.writeMicroseconds(500 + (int)(t * 2000 / 180));
}

// ---------- rodas: rampa de aceleracao e limite de velocidade ----------
float velE = 0, velD = 0;      // velocidade atual (-100..100)
int alvoE = 0, alvoD = 0;      // velocidade pedida
unsigned long ultimaRampa = 0;
void acionarMotor(int a, int b, float v, bool invertido) {
  if (invertido) v = -v;
  // velocidade 1..100 vira PWM_MINIMO..VEL_MAXIMA: qualquer velocidade pedida ja tira a roda do lugar
  int pwm = (int)((PWM_MINIMO + fabs(v) * (VEL_MAXIMA - PWM_MINIMO) / 100.0) * 255.0 / 100.0);
  if (FREIO_SUAVE && fabs(v) > 0.5) {      // um lado sempre ligado, o outro com PWM invertido (liga / freia)
    if (v > 0) { analogWrite(a, 255); analogWrite(b, 255 - pwm); }
    else       { analogWrite(a, 255 - pwm); analogWrite(b, 255); }
  }
  else if (v > 0.5)  { analogWrite(a, pwm); analogWrite(b, 0); }
  else if (v < -0.5) { analogWrite(a, 0);   analogWrite(b, pwm); }
  else               { analogWrite(a, 0);   analogWrite(b, 0); }
}
void atualizarRodas() {
  if (millis() - ultimaRampa < 20) return;
  ultimaRampa = millis();
  const float passo = 100.0 * 20 / RAMPA_MS;              // quanto a velocidade muda a cada 20 ms
  velE += constrain(alvoE - velE, -passo, passo);
  velD += constrain(alvoD - velD, -passo, passo);
  acionarMotor(MOTOR_E_A, MOTOR_E_B, velE, MOTOR_E_INVERTIDO);
  acionarMotor(MOTOR_D_A, MOTOR_D_B, velD, MOTOR_D_INVERTIDO);
}
void pararJa() { alvoE = alvoD = 0; velE = velD = 0; acionarMotor(MOTOR_E_A, MOTOR_E_B, 0, false); acionarMotor(MOTOR_D_A, MOTOR_D_B, 0, false); }
bool indoParaFrente() { return alvoE > 0 || alvoD > 0 || velE > 1 || velD > 1; }

// ---------- roteiros: fila de passos (gestos, passeios, dancas) ----------
const int TAM_FILA = 32;
Passo fila[TAM_FILA];
int filaIni = 0, filaFim = 0;
bool executando = false;
unsigned long fimPasso = 0;

Passo P(int pan_, int tilt_, int vE, int vD, int ms, float ox, float oy, const char* emo, const char* fala, const char* som_) {
  Passo p; p.pan = pan_; p.tilt = tilt_; p.velE = vE; p.velD = vD; p.ms = ms;
  p.olhoX = ox; p.olhoY = oy; p.emo = emo; p.fala = fala; p.som = som_;
  return p;
}
// atalhos: so pescoco / so rodas / so rosto
void pescoco(int p, int t, int ms) { Passo x = P(p, t, MANTER, MANTER, ms, SEM_OLHAR, SEM_OLHAR, nullptr, nullptr, nullptr); adicionar(x); }
void rodas(int e, int d, int ms) { Passo x = P(MANTER, MANTER, e, d, ms, SEM_OLHAR, SEM_OLHAR, nullptr, nullptr, nullptr); adicionar(x); }
void rosto(const char* emo, const char* fala, const char* som_, int ms) { Passo x = P(MANTER, MANTER, MANTER, MANTER, ms, SEM_OLHAR, SEM_OLHAR, emo, fala, som_); adicionar(x); }
void olharPasso(float x, float y, int ms) { Passo p = P(MANTER, MANTER, MANTER, MANTER, ms, x, y, nullptr, nullptr, nullptr); adicionar(p); }

void adicionar(const Passo& p) {
  int prox = (filaFim + 1) % TAM_FILA;
  if (prox == filaIni) return;           // fila cheia: ignora
  fila[filaFim] = p; filaFim = prox;
}
void limparFila() { filaIni = filaFim; executando = false; }
bool ocupado() { return executando || filaIni != filaFim; }

void atualizarRoteiro() {
  if (executando && millis() < fimPasso) return;
  executando = false;
  if (filaIni == filaFim) return;
  Passo p = fila[filaIni];
  filaIni = (filaIni + 1) % TAM_FILA;
  if (p.olhoX != SEM_OLHAR) olhos(p.olhoX, p.olhoY);
  if (p.pan != MANTER || p.tilt != MANTER)
    moverPescoco(p.pan == MANTER ? panAlvo : p.pan, p.tilt == MANTER ? tiltAlvo : p.tilt, max(p.ms - 20, 50));
  if (p.velE != MANTER) alvoE = p.velE;
  if (p.velD != MANTER) alvoD = p.velD;
  if (p.emo) emocao(p.emo);
  if (p.fala) falar(p.fala);
  if (p.som) som(p.som);
  executando = true;
  fimPasso = millis() + p.ms;
}

// ---------- gestos ----------
void centro() { olharPasso(0, 0, 0); pescoco(PAN_CENTRO, TILT_CENTRO, 500); }
void olharPara(float lado, float alto) {            // olhos primeiro, a cabeca vem depois
  olharPasso(lado, -alto, 250);
  pescoco(PAN_CENTRO - lado * 40, TILT_CENTRO - alto * 20, 600);
  olharPasso(lado * 0.3, -alto * 0.3, 0);
}
void sim() { rosto("feliz", nullptr, nullptr, 0); for (int i = 0; i < 2; i++) { pescoco(PAN_CENTRO, TILT_CENTRO + 12, 220); pescoco(PAN_CENTRO, TILT_CENTRO - 8, 220); } centro(); }
void nao() { rosto("triste", nullptr, nullptr, 0); for (int i = 0; i < 2; i++) { pescoco(PAN_CENTRO - 20, TILT_CENTRO, 220); pescoco(PAN_CENTRO + 20, TILT_CENTRO, 220); } centro(); }
void curioso() {
  rosto("pensando", "Hmm... o que e isso?", nullptr, 0);
  olharPara(0.6, -0.8); pescoco(PAN_CENTRO - 20, TILT_CENTRO + 20, 600);
  rosto("surpreso", nullptr, nullptr, 600); rosto("feliz", nullptr, nullptr, 0); centro();
}
void acordar() {
  rosto("surpreso", nullptr, nullptr, 0); pescoco(PAN_CENTRO, TILT_CENTRO - 10, 400);
  rosto("feliz", "Oi! Eu sou o Mini Bip!", "risada", 0); centro();
}
void dormir() { rodas(0, 0, 0); rosto("sono", "Zzz...", nullptr, 0); olharPasso(0, 0.5, 0); pescoco(PAN_CENTRO, TILT_MAX, 1500); }
void dancar() {
  rosto("apaixonado", "Vamos dancar!", "musica", 0);
  for (int i = 0; i < 3; i++) {
    Passo a = P(PAN_CENTRO - 25, TILT_CENTRO - 8, VEL_DANCA, -VEL_DANCA, 600, -1, 0, nullptr, nullptr, nullptr); adicionar(a);
    Passo b = P(PAN_CENTRO + 25, TILT_CENTRO + 8, -VEL_DANCA, VEL_DANCA, 600, 1, 0, nullptr, nullptr, nullptr); adicionar(b);
  }
  rodas(0, 0, 100); rosto("feliz", nullptr, nullptr, 0); centro();
}
void girar(int lado, int ms) { olharPasso(lado, 0, 0); rodas(lado * VEL_GIRO, -lado * VEL_GIRO, ms); rodas(0, 0, 250); olharPasso(0, 0, 0); }
void andar(int vel, int ms) { rodas(vel, vel, ms); rodas(0, 0, 350); }

// ---------- reacoes aos sensores ----------
int toquesSeguidos = 0;
unsigned long ultimoToque = 0, ultimaInteracao = 0, ultimaPresenca = 0;
bool dormindo = false, passeando = false, modoVivo = true;

void interagiu() {
  ultimaInteracao = millis();
  if (dormindo) { dormindo = false; limparFila(); acordar(); }
}
void carinho() {
  bool estavaDormindo = dormindo;
  interagiu();
  if (estavaDormindo) return;
  toquesSeguidos = (millis() - ultimoToque < 3000) ? toquesSeguidos + 1 : 1;
  ultimoToque = millis();
  limparFila(); rodas(0, 0, 0);
  if (toquesSeguidos >= 4) { toquesSeguidos = 0; dancar(); }
  else if (toquesSeguidos >= 2) {
    rosto("apaixonado", "Que carinho bom!", "risada", 0);
    for (int i = 0; i < 2; i++) { pescoco(PAN_CENTRO, TILT_CENTRO + 10, 220); pescoco(PAN_CENTRO, TILT_CENTRO - 6, 220); }
    centro();
  }
  else { rosto("feliz", "Hihi!", "risada", 0); pescoco(PAN_CENTRO, TILT_CENTRO + 8, 300); centro(); }
}
void recuarDaBorda() {
  pararJa(); limparFila();
  rosto("surpreso", "Opa! Quase cai!", nullptr, 0);
  rodas(-50, -50, 600); rodas(0, 0, 200);
  int lado = random(2) ? 1 : -1;
  rodas(lado * 50, -lado * 50, 700); rodas(0, 0, 200);
  rosto("feliz", "Ufa!", nullptr, 0);
}
void desviar() {
  pararJa(); limparFila();
  rosto("surpreso", "Ops! Tem algo aqui.", nullptr, 0);
  rodas(-45, -45, 400); rodas(0, 0, 150);
  int lado = random(2) ? 1 : -1;
  rodas(lado * 50, -lado * 50, 600); rodas(0, 0, 150);
}
void viuAlguem() {
  if (millis() - ultimaPresenca < 10000) return;
  ultimaPresenca = millis();
  interagiu();
  if (ocupado()) return;
  rosto("surpreso", nullptr, nullptr, 300);
  olharPasso(0, -0.2, 0); pescoco(PAN_CENTRO, TILT_CENTRO - 8, 400);
  rosto("feliz", "Oi! Quer brincar comigo?", nullptr, 0); centro();
}

// leitura com confirmacao (2 leituras iguais seguidas)
bool lerConfirmado(int pino, int ativo) {
  if (digitalRead(pino) != ativo) return false;
  delayMicroseconds(300);
  return digitalRead(pino) == ativo;
}

unsigned long semMesaDesde = 0; bool avisouVoando = false;
int toqueAnterior = LOW;
void verificarSensores() {
  // 1) BORDA DA MESA: prioridade maxima
  if (USAR_BORDA) {
    bool semMesa = lerConfirmado(PINO_BORDA, BORDA_SEM_MESA);
    if (semMesa && indoParaFrente()) { recuarDaBorda(); }
    if (semMesa && !indoParaFrente()) {
      if (semMesaDesde == 0) semMesaDesde = millis();
      if (!avisouVoando && millis() - semMesaDesde > 1500) {     // alguem pegou o robo no colo
        avisouVoando = true; interagiu(); limparFila(); pararJa(); passeando = false;
        rosto("surpreso", "Uau! Estou voando!", "risada", 0);
      }
    } else if (!semMesa) { semMesaDesde = 0; avisouVoando = false; }
  }
  // 2) OBSTACULO / PRESENCA NA FRENTE
  if (USAR_OBSTACULO && lerConfirmado(PINO_OBSTACULO, OBSTACULO_ATIVO)) {
    if (indoParaFrente()) desviar();
    else if (!passeando) viuAlguem();
  }
  // 3) PIR: alguem chegou perto
  if (USAR_PIR && digitalRead(PINO_PIR) == HIGH && !passeando) viuAlguem();
  // 4) TOQUE NA CABECA (so a borda de subida)
  if (USAR_TOQUE) {
    int t = digitalRead(PINO_TOQUE);
    if (t == TOQUE_ATIVO && toqueAnterior != TOQUE_ATIVO) carinho();
    toqueAnterior = t;
  }
}

// ---------- bateria ----------
unsigned long proximaBateria = 0, ultimoAvisoBateria = 0;
float tensaoBateria = 0;
void verificarBateria() {
  if (!USAR_BATERIA || millis() < proximaBateria) return;
  proximaBateria = millis() + 5000;
  tensaoBateria = analogRead(PINO_BATERIA) * 3.3 / 4095.0 * DIVISOR_BATERIA;
  if (tensaoBateria < BATERIA_FRACA && millis() - ultimoAvisoBateria > 60000) {
    ultimoAvisoBateria = millis();
    passeando = false;
    if (!ocupado()) rosto("triste", "Estou cansado... me carregue!", "triste", 0);
  }
}

// ---------- comportamento: vivo, passeio, dormir ----------
unsigned long proximoVivo = 0;
void comportamento() {
  if (ocupado()) return;
  if (passeando) {                              // anda, olha em volta e muda de direcao
    int r = random(10);
    if (r < 6) { olharPasso(0, 0, 0); andar(VEL_PASSEIO, random(1200, 2800)); }
    else if (r < 9) girar(random(2) ? 1 : -1, random(350, 900));
    else { olharPara(random(-100, 101) / 100.0, 0.2); centro(); }
    return;
  }
  if (!dormindo && millis() - ultimaInteracao > TEMPO_PARA_DORMIR) { dormindo = true; dormir(); return; }
  if (modoVivo && !dormindo && millis() > proximoVivo) {
    proximoVivo = millis() + random(3000, 7000);
    int r = random(10);
    if (r < 6) olharPara(random(-100, 101) / 100.0, random(-40, 61) / 100.0);
    else if (r < 8) centro();
    else rosto(random(2) ? "feliz" : "neutro", nullptr, nullptr, 0);
  }
}

// ---------- faixa de LED: cor da emocao, "respirando" ----------
unsigned long ultimaFita = 0;
void atualizarFita() {
#if USAR_FITA
  if (millis() - ultimaFita < 30) return;
  ultimaFita = millis();
  uint8_t r = 40, g = 120, b = 255;                      // neutro: azul claro
  if (emoAtual == "feliz") { r = 255; g = 180; b = 0; }
  else if (emoAtual == "triste") { r = 0; g = 40; b = 160; }
  else if (emoAtual == "surpreso") { r = 255; g = 255; b = 255; }
  else if (emoAtual == "bravo") { r = 255; g = 0; b = 0; }
  else if (emoAtual == "sono") { r = 60; g = 0; b = 90; }
  else if (emoAtual == "apaixonado") { r = 255; g = 40; b = 120; }
  else if (emoAtual == "pensando") { r = 0; g = 200; b = 160; }
  float k = 0.35 + 0.25 * sin(millis() / (dormindo ? 1500.0 : 600.0));   // brilho respirando
  for (int i = 0; i < NUM_LEDS; i++) fita.setPixelColor(i, fita.Color(r * k, g * k, b * k));
  fita.show();
#endif
}

// ---------- mensagens vindas da CYD: comandos do controle Wi-Fi e toque ----------
String linhaRosto;
void lerRosto() {
  while (Serial1.available()) {
    char ch = Serial1.read();
    if (ch == '\n') {
      linhaRosto.trim();
      if (linhaRosto.startsWith("cmd:")) comando(linhaRosto.substring(4));   // botao da pagina de controle (Wi-Fi da CYD)
      else if (linhaRosto.indexOf("toque") >= 0) carinho();
      linhaRosto = "";
    }
    else if (linhaRosto.length() < 120) linhaRosto += ch;
  }
}

// ---------- ajuste das rodas sem regravar ----------
void mostrarAjuste() {
  Serial.printf("RODAS: min=%d%% max=%d%% rampa=%dms freq=%dHz freio=%d  (anote e copie para o comeco do programa)\n",
    PWM_MINIMO, VEL_MAXIMA, RAMPA_MS, FREQ_PWM, (int)FREIO_SUAVE);
}
bool ajustarRodas(const String& cmd) {                 // devolve true se era um comando de ajuste
  if (cmd.startsWith("min"))        PWM_MINIMO = constrain(cmd.substring(3).toInt(), 10, VEL_MAXIMA);
  else if (cmd.startsWith("max"))   VEL_MAXIMA = constrain(cmd.substring(3).toInt(), PWM_MINIMO, TETO_PWM);
  else if (cmd.startsWith("rampa")) RAMPA_MS = constrain(cmd.substring(5).toInt(), 100, 3000);
  else if (cmd.startsWith("freq"))  { FREQ_PWM = constrain(cmd.substring(4).toInt(), 100, 5000); pararJa(); analogWriteFreq(FREQ_PWM); }
  else if (cmd.startsWith("freio")) { pararJa(); FREIO_SUAVE = cmd.substring(5).toInt() == 1; }
  else if (cmd != "ajuste") return false;
  mostrarAjuste();
  return true;
}

// ---------- comandos pelo Monitor Serial ----------
void comando(String cmd) {
  cmd.trim();
  if (!cmd.length()) return;
  if (ajustarRodas(cmd)) return;
  interagiu();
  const char* emos[] = {"neutro", "feliz", "triste", "surpreso", "bravo", "sono", "apaixonado", "pensando"};
  if (cmd == "x") { passeando = false; pararJa(); limparFila(); centro(); Serial.println("parado"); }
  else if (cmd == "p") { passeando = !passeando; limparFila(); rodas(0, 0, 0);
    if (passeando && USAR_BORDA == false) Serial.println("ATENCAO: passeando sem sensor de borda. Use no chao ou longe da beirada!");
    Serial.println(passeando ? "passeio LIGADO" : "passeio desligado"); }
  else if (cmd == "v") { modoVivo = !modoVivo; Serial.println(modoVivo ? "modo vivo LIGADO" : "modo vivo desligado"); }
  else if (cmd == "a") { limparFila(); acordar(); olharPara(-1, 0.2); olharPara(1, 0.2); centro(); sim(); nao(); curioso(); dancar(); }
  else if (cmd == "f") andar(VEL_ANDAR, 1000);
  else if (cmd == "t") andar(-VEL_ANDAR, 1000);
  else if (cmd == "l") girar(-1, 600);
  else if (cmd == "r") girar(1, 600);
  else if (cmd == "g") dancar();
  else if (cmd == "e") olharPara(-1, 0);
  else if (cmd == "d") olharPara(1, 0);
  else if (cmd == "s") sim();
  else if (cmd == "n") nao();
  else if (cmd == "q") curioso();
  else if (cmd == "z") { dormindo = true; dormir(); }
  else if (cmd == "w") { dormindo = false; acordar(); }
  else if (cmd == "c") centro();
  else if (cmd.length() == 1 && cmd[0] >= '1' && cmd[0] <= '8') emocao(emos[cmd[0] - '1']);
  else if (cmd.startsWith("pan")) pescoco(cmd.substring(3).toInt(), (int)tiltAlvo, 500);
  else if (cmd.startsWith("tilt")) pescoco((int)panAlvo, cmd.substring(4).toInt(), 500);
  else if (cmd == "?") {
    Serial.printf("toque=%d frente=%d borda=%d pir=%d bateria=%.2fV pan=%d tilt=%d\n",
      digitalRead(PINO_TOQUE), digitalRead(PINO_OBSTACULO), digitalRead(PINO_BORDA), digitalRead(PINO_PIR),
      analogRead(PINO_BATERIA) * 3.3 / 4095.0 * DIVISOR_BATERIA, (int)panAtual, (int)tiltAtual);
  }
  else Serial.println("Comandos: a v p x f t l r g e d s n q z w c 1-8 pan95 tilt80 ? | rodas: min40 max55 rampa600 freq1000 freio1 ajuste");
}

void setup() {
  Serial.begin(115200);
  Serial1.setTX(0); Serial1.setRX(1);
  Serial1.begin(115200);
  analogWriteFreq(FREQ_PWM);         // 1 kHz: o MX1508 responde bem (em 20 kHz as rodas nao saiam do lugar)
  analogWriteRange(255);
  analogReadResolution(12);
  int saidas[] = {MOTOR_E_A, MOTOR_E_B, MOTOR_D_A, MOTOR_D_B};
  for (int p : saidas) { pinMode(p, OUTPUT); analogWrite(p, 0); }
  pinMode(PINO_OBSTACULO, INPUT_PULLUP);
  pinMode(PINO_BORDA, INPUT_PULLUP);
  pinMode(PINO_TOQUE, INPUT_PULLDOWN);
  pinMode(PINO_PIR, INPUT_PULLDOWN);
  pan.attach(PINO_PAN, 500, 2500);
  if (USAR_TILT) tilt.attach(PINO_TILT, 500, 2500);
  panAtual = panIni = panAlvo = PAN_CENTRO; tiltAtual = tiltIni = tiltAlvo = TILT_CENTRO;
#if USAR_FITA
  fita.begin(); fita.clear(); fita.show();
#endif
  randomSeed(analogRead(27) ^ micros());
  delay(1500);                        // tempo para a CYD ligar
  ultimaInteracao = millis();
  acordar();
  Serial.println("Mini Bip pronto! Digite ? para ver os sensores.");
}

String linhaUsb;
void loop() {
  verificarSensores();               // primeiro a seguranca (borda da mesa)
  atualizarRoteiro();
  atualizarRodas();
  atualizarPescoco();
  verificarBateria();
  comportamento();
  atualizarFita();
  lerRosto();
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n') { comando(linhaUsb); linhaUsb = ""; }
    else if (linhaUsb.length() < 40) linhaUsb += ch;
  }
}
