/*
  BIP-01 - rosto na tela CYD (ESP32-2432S024, 2,4", ILI9341 240x320)  -- PLANO B
  ------------------------------------------------------------
  Recebe do ESP32 do corpo, pela serial, as mesmas mensagens que iriam para o tablet:
    {"t":"emo","v":"feliz"}  {"t":"fala","v":"Ola"}  {"t":"olhar","x":-1,"y":0}  {"t":"som","v":"risada"}
  Desenha os olhos e a boca, e "fala" com bipes no alto-falante da placa (conector SPEAK).

  Ligacao (conector P3 da CYD: GND / IO35 / IO22 / IO21):
    CYD IO35 (RX)  <-- GPIO17 (TX2) do ESP32 do corpo
    CYD IO22 (TX)  --> GPIO16 (RX2) do ESP32 do corpo (opcional)
    CYD GND        --- GND do ESP32 do corpo   (OBRIGATORIO)

  Biblioteca: "LovyanGFX" (Gerenciador de Bibliotecas). Placa: "ESP32 Dev Module".
  Se a imagem ficar listrada, embaralhada ou com cores trocadas: veja "AJUSTE DA TELA" logo abaixo.
  Se ficar escura: o pino da luz de fundo pode ser 21 em vez de 27 (veja PIN_LUZ).
*/
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

const int PIN_LUZ = 27;      // luz de fundo (backlight) da 2432S024
const int PIN_FALANTE = 26;  // amplificador do conector SPEAK
const int PIN_RX = 35, PIN_TX = 22;

// ---- AJUSTE DA TELA (cada lote de CYD vem com um controlador) ----
// Imagem listrada ou embaralhada: troque TIPO_PAINEL. Fundo branco em vez de preto: troque INVERTER_CORES.
#define TIPO_PAINEL 2             // 1 = ILI9341   2 = ST7789
const bool INVERTER_CORES = false; // ST7789 normalmente true; ILI9341 normalmente false
const bool TROCAR_VERMELHO_AZUL = false;   // olhos laranja em vez de azul: mude para true
const uint32_t VELOCIDADE_SPI = 40000000;  // se aparecerem chuviscos, tente 27000000

class LGFX : public lgfx::LGFX_Device {
#if TIPO_PAINEL == 2
  lgfx::Panel_ST7789 _painel;
#else
  lgfx::Panel_ILI9341 _painel;
#endif
  lgfx::Bus_SPI _bus;
  lgfx::Light_PWM _luz;
public:
  LGFX() {
    { auto c = _bus.config();
      c.spi_host = SPI2_HOST; c.spi_mode = 0; c.freq_write = VELOCIDADE_SPI; c.freq_read = 16000000;
      c.spi_3wire = false; c.use_lock = true; c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = 14; c.pin_mosi = 13; c.pin_miso = 12; c.pin_dc = 2;
      _bus.config(c); _painel.setBus(&_bus); }
    { auto c = _painel.config();
      c.pin_cs = 15; c.pin_rst = -1; c.pin_busy = -1;
      c.panel_width = 240; c.panel_height = 320; c.offset_rotation = 0;
      c.readable = true; c.invert = INVERTER_CORES; c.rgb_order = TROCAR_VERMELHO_AZUL; c.dlen_16bit = false; c.bus_shared = true;
      _painel.config(c); }
    { auto c = _luz.config();
      c.pin_bl = PIN_LUZ; c.invert = false; c.freq = 44100; c.pwm_channel = 7;
      _luz.config(c); _painel.setLight(&_luz); }
    setPanel(&_painel);
  }
};

LGFX tela;
LGFX_Sprite quadro(&tela);   // desenha fora da tela e copia de uma vez (sem piscar)

const int W = 320, H = 240;
uint16_t COR_OLHO, COR_ROSA, COR_CORACAO;

// --------- estado do rosto ---------
struct Params { float ew, eh, lidIn, lidOut, feliz, bochecha; int boca; };
enum { B_SORRISO, B_ABERTA, B_TRISTE, B_O, B_RETA, B_TORTA };
struct Emo { const char* nome; Params p; };
const Emo EMOS[] = {
  {"neutro",     {1.0, 1.0, 0.0, 0.0, 0.0, 0, B_SORRISO}},
  {"feliz",      {1.05, 1.0, 0.0, 0.0, 0.9, 1, B_ABERTA}},
  {"triste",     {0.95, 0.9, 0.05, 0.45, 0.0, 0, B_TRISTE}},
  {"surpreso",   {1.15, 1.2, 0.0, 0.0, 0.0, 0, B_O}},
  {"bravo",      {1.0, 0.9, 0.5, 0.05, 0.0, 0, B_RETA}},
  {"sono",       {1.05, 1.0, 0.6, 0.6, 0.0, 0, B_RETA}},
  {"apaixonado", {1.0, 1.0, 0.0, 0.0, 0.0, 1, B_ABERTA}},
  {"pensando",   {0.9, 0.85, 0.25, 0.1, 0.0, 0, B_TORTA}},
};
const int N_EMOS = sizeof(EMOS) / sizeof(EMOS[0]);
int emo = 0;
Params atual = EMOS[0].p;
float olharX = 0, olharY = 0, alvoX = 0, alvoY = 0;
unsigned long proximaPiscada = 2000, inicioPiscada = 0, proximoOlhar = 0, fimFala = 0;
unsigned long fimTexto = 0;   // legenda sem fala (palmas, placar)
bool piscando = false;
String legenda = "";

float suavizar(float a, float b, float t) { return a + (b - a) * t; }

void definirEmocao(const String& nome) {
  for (int i = 0; i < N_EMOS; i++) if (nome == EMOS[i].nome) { emo = i; break; }
  if (nome == "pensando") { alvoX = -0.8; alvoY = -0.8; proximoOlhar = millis() + 3000; }
  if (nome == "surpreso") { tone(PIN_FALANTE, 900, 60); }
}

// --------- desenho ---------
void coracao(int cx, int cy, int s) {
  quadro.fillCircle(cx - s / 2, cy - s / 4, s / 2 + 1, COR_CORACAO);
  quadro.fillCircle(cx + s / 2, cy - s / 4, s / 2 + 1, COR_CORACAO);
  quadro.fillTriangle(cx - s - 1, cy - s / 8, cx + s + 1, cy - s / 8, cx, cy + s, COR_CORACAO);
}

void olho(int lado, float abertura) {
  int base = H;
  int w = base * 0.26 * atual.ew, h = base * 0.36 * atual.eh;
  int cx = W / 2 + lado * W * 0.2 + olharX * W * 0.05;
  int cy = H * 0.40 + olharY * H * 0.06;
  if (EMOS[emo].nome[0] == 'a') {  // apaixonado
    coracao(cx, cy, base * (0.11 + 0.01 * sin(millis() / 150.0)));
    return;
  }
  int hh = max((int)(h * abertura), 3);
  int topo = cy - hh / 2;
  quadro.fillRoundRect(cx - w / 2, topo, w, hh, min(16, hh / 2), COR_OLHO);
  // palpebra de cima
  int yIn = topo + atual.lidIn * hh, yOut = topo + atual.lidOut * hh;
  int xE = cx - w / 2 - 3, xD = cx + w / 2 + 3;
  int yE = lado < 0 ? yOut : yIn, yD = lado < 0 ? yIn : yOut;
  quadro.fillTriangle(xE, topo - 4, xD, topo - 4, xD, yD, TFT_BLACK);
  quadro.fillTriangle(xE, topo - 4, xD, yD, xE, yE, TFT_BLACK);
  // corte de baixo (olho feliz)
  if (atual.feliz > 0.02) {
    int ey = cy + hh * (1.3 - atual.feliz * 0.75);
    quadro.fillEllipse(cx, ey, w * 0.62, hh * 0.8, TFT_BLACK);
  }
}

void boca() {
  int cx = W / 2 + olharX * W * 0.02, cy = H * 0.76, r = H * 0.1;
  int esp = 5;
  if (millis() < fimFala) {
    float abre = 0.25 + 0.75 * fabs(sin(millis() / 70.0) * sin(millis() / 190.0));
    quadro.fillEllipse(cx, cy, r * 0.8, r * 0.55 * abre + 2, COR_OLHO);
    return;
  }
  switch (EMOS[emo].p.boca) {
    case B_SORRISO: quadro.fillArc(cx, cy - r * 0.7, r, r - esp, 36, 144, COR_OLHO); break;
    case B_ABERTA:  quadro.fillArc(cx, cy - r * 0.35, r, 0, 0, 180, COR_OLHO); break;
    case B_TRISTE:  quadro.fillArc(cx, cy + r * 0.9, r, r - esp, 216, 324, COR_OLHO); break;
    case B_O:       quadro.fillArc(cx, cy, r * 0.4, r * 0.4 - esp, 0, 360, COR_OLHO); break;
    case B_TORTA:   quadro.drawWideLine(cx - r * 0.6, cy + r * 0.1, cx + r * 0.6, cy - r * 0.15, esp / 2.0, COR_OLHO); break;
    default:        quadro.fillRoundRect(cx - r * 0.6, cy - esp / 2, r * 1.2, esp, 2, COR_OLHO);
  }
}

void extras() {
  unsigned long t = millis();
  if (atual.bochecha > 0.5) {
    quadro.fillCircle(W * 0.2, H * 0.66, 12, COR_ROSA);
    quadro.fillCircle(W * 0.8, H * 0.66, 12, COR_ROSA);
  }
  if (EMOS[emo].nome[0] == 's' && EMOS[emo].nome[1] == 'o') {  // sono
    quadro.setTextColor(COR_OLHO);
    for (int i = 0; i < 3; i++) {
      float f = fmod(t / 1800.0 + i / 3.0, 1.0);
      quadro.setTextSize(1 + i);
      quadro.setCursor(W * 0.78 + f * 30, H * 0.22 - f * 35);
      quadro.print("z");
    }
  }
  if (legenda.length() && (t < fimFala + 1500 || t < fimTexto)) {
    quadro.setTextSize(1);
    quadro.setTextColor(TFT_WHITE);
    quadro.setTextDatum(textdatum_t::bottom_center);
    quadro.drawString(legenda.substring(0, 50), W / 2, H - 4);
    quadro.setTextDatum(textdatum_t::top_left);
  }
}

// --------- mensagens da serial ---------
String campoTexto(const String& s, const char* chave) {
  String k = String("\"") + chave + "\":\"";
  int i = s.indexOf(k);
  if (i < 0) return "";
  i += k.length();
  int f = s.indexOf('"', i);
  return f < 0 ? "" : s.substring(i, f);
}
float campoNumero(const String& s, const char* chave) {
  String k = String("\"") + chave + "\":";
  int i = s.indexOf(k);
  return i < 0 ? 0 : s.substring(i + k.length()).toFloat();
}

// bipes de "fala de robo"
int bipesFaltando = 0;
unsigned long proximoBipe = 0;
bool bipesContados = false;   // jogo "repita os bips": bipes iguais e bem separados

void tratar(const String& m) {
  String t = campoTexto(m, "t");
  if (t == "emo") definirEmocao(campoTexto(m, "v"));
  else if (t == "fala") {
    legenda = campoTexto(m, "v");
    fimFala = millis() + 600 + legenda.length() * 75;
    bipesFaltando = min((int)legenda.length() / 2, 25); bipesContados = false;
  } else if (t == "texto") {   // so legenda, sem bipes (contagem de palmas, placar)
    legenda = campoTexto(m, "v");
    fimTexto = millis() + 3000;
  } else if (t == "olhar") {
    alvoX = campoNumero(m, "x"); alvoY = campoNumero(m, "y"); proximoOlhar = millis() + 2500;
  } else if (t == "som") {
    String v = campoTexto(m, "v");
    if (v == "bips") { bipesFaltando = (int)campoNumero(m, "n"); bipesContados = true; proximoBipe = millis(); }
    else if (v == "risada") { bipesFaltando = 6; bipesContados = false; }
    else tone(PIN_FALANTE, 1000, 100);
  }
}

String linha;
void lerSerial() {
  while (Serial2.available()) {
    char c = Serial2.read();
    if (c == '\n') { linha.trim(); if (linha.length()) tratar(linha); linha = ""; }
    else if (linha.length() < 200) linha += c;
  }
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, PIN_RX, PIN_TX);
  tela.init();
  tela.setRotation(1);   // deitada (320x240). Use 3 se ficar de cabeca para baixo
  tela.setBrightness(200);
  quadro.setColorDepth(8);
  quadro.createSprite(W, H);
  COR_OLHO = tela.color565(79, 209, 255);
  COR_ROSA = tela.color565(140, 50, 80);
  COR_CORACAO = tela.color565(255, 79, 123);
  randomSeed(esp_random());
}

void loop() {
  lerSerial();
  unsigned long t = millis();
  const Params& alvo = EMOS[emo].p;
  float k = 0.2;
  atual.ew = suavizar(atual.ew, alvo.ew, k); atual.eh = suavizar(atual.eh, alvo.eh, k);
  atual.lidIn = suavizar(atual.lidIn, alvo.lidIn, k); atual.lidOut = suavizar(atual.lidOut, alvo.lidOut, k);
  atual.feliz = suavizar(atual.feliz, alvo.feliz, k); atual.bochecha = alvo.bochecha;

  if (t > proximoOlhar) {
    if (random(10) < 4) { alvoX = 0; alvoY = 0; }
    else { alvoX = random(-100, 101) / 100.0; alvoY = random(-70, 71) / 100.0; }
    proximoOlhar = t + random(1500, 4500);
  }
  olharX = suavizar(olharX, alvoX, 0.15); olharY = suavizar(olharY, alvoY, 0.15);

  float abertura = 1;
  if (!piscando && t > proximaPiscada) { piscando = true; inicioPiscada = t; }
  if (piscando) {
    float p = (t - inicioPiscada) / 160.0;
    if (p >= 1) { piscando = false; proximaPiscada = t + random(2000, 6000); }
    else abertura = 1 - 0.95 * sin(p * PI);
  }
  if (EMOS[emo].nome[0] == 's' && EMOS[emo].nome[1] == 'o') abertura = 0.55 + 0.1 * sin(t / 700.0);

  if (bipesFaltando > 0 && t > proximoBipe) {
    if (bipesContados) { tone(PIN_FALANTE, 880, 150); proximoBipe = t + 600; }
    else { tone(PIN_FALANTE, random(500, 1800), 50); proximoBipe = t + 80; }
    bipesFaltando--;
  }

  quadro.fillScreen(TFT_BLACK);
  olho(-1, abertura);
  olho(1, abertura);
  boca();
  extras();
  quadro.pushSprite(0, 0);
}
