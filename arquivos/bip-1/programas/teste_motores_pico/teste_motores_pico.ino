/*
  MINI BIP - TESTE DOS MOTORES N20 (Raspberry Pi Pico + MX1508)
  -------------------------------------------------------------
  Placa na IDE: "Raspberry Pi Pico" (pacote de Earle Philhower). Nao precisa da CYD nem dos servos.

  LIGACOES
    Pico GP2 (pino 4) -> MX1508 IN1  \  motor ESQUERDO (saida MOTOR-A)
    Pico GP3 (pino 5) -> MX1508 IN2  /
    Pico GP4 (pino 6) -> MX1508 IN3  \  motor DIREITO  (saida MOTOR-B)
    Pico GP5 (pino 7) -> MX1508 IN4  /
    Pico GND (pino 3) -> MX1508 -   (GND comum: OBRIGATORIO)
    MX1508 + e -  <- bateria 2S, depois da BMS e da chave
    O Pico pode ficar so no cabo USB durante o teste.

  ** Deixe o robo LEVANTADO, com as rodas no ar, no primeiro teste. **

  MONITOR SERIAL (115200, "Nova linha") - digite e tecle Enter:
    f  frente        t  tras        l  girar esquerda    r  girar direita
    e  so a roda esquerda (frente)    d  so a roda direita (frente)
    x  parar         v50  velocidade em % (20 a 70)
    1 2 3 4  DIAGNOSTICO: liga o pino GP2 / GP3 / GP4 / GP5 em 3,3 V puro (sem PWM) por 1 s,
             igual ao teste do fio no 3V3. Se girar aqui e nao girar no f, o problema e o PWM.
    k1 / k20  frequencia do PWM em kHz (1 = 1 kHz, mais forca em driver lento; 20 = sem chiado)
    Cada movimento dura 2 segundos e para sozinho.
*/
const int MOTOR_E_A = 2, MOTOR_E_B = 3, MOTOR_D_A = 4, MOTOR_D_B = 5;
const int VEL_MAXIMA = 70;      // N20 de 6 V ligados em 7,4-8,4 V: nunca passe de 70%
bool MOTOR_E_INVERTIDO = false; // roda girando ao contrario? troque para true
bool MOTOR_D_INVERTIDO = false;
const unsigned long DURACAO = 2000;

int vel = 50;                   // velocidade atual em %
float atualE = 0, atualD = 0, alvoE = 0, alvoD = 0;   // -1 a +1
unsigned long pararEm = 0;

void motor(int pA, int pB, float v, bool inv) {
  if (inv) v = -v;
  int pwm = (int)(fabs(v) * vel * 255 / 100);
  if (v > 0.01)       { analogWrite(pA, pwm); analogWrite(pB, 0); }
  else if (v < -0.01) { analogWrite(pA, 0);   analogWrite(pB, pwm); }
  else                { analogWrite(pA, 0);   analogWrite(pB, 0); }
}
void mover(float e, float d, const char* nome) {
  alvoE = e; alvoD = d; pararEm = millis() + DURACAO;
  Serial.printf("%s  (velocidade %d%%)\n", nome, vel);
}

void setup() {
  Serial.begin(115200);
  analogWriteFreq(1000);        // 1 kHz para o teste (k20 muda para 20 kHz)
  analogWriteRange(255);
  int pinos[] = {MOTOR_E_A, MOTOR_E_B, MOTOR_D_A, MOTOR_D_B};
  for (int p : pinos) { pinMode(p, OUTPUT); analogWrite(p, 0); }
  delay(1500);
  Serial.println("Teste dos motores. Robo levantado! Comandos: f t l r e d x v50 | diagnostico: 1 2 3 4 k1 k20");
}

void loop() {
  if (pararEm && millis() > pararEm) { alvoE = alvoD = 0; pararEm = 0; Serial.println("parou"); }

  // rampa suave: evita tranco e pico de corrente na bateria
  static unsigned long ultimo = 0;
  if (millis() - ultimo >= 20) {
    ultimo = millis();
    const float passo = 0.08;
    atualE += constrain(alvoE - atualE, -passo, passo);
    atualD += constrain(alvoD - atualD, -passo, passo);
    motor(MOTOR_E_A, MOTOR_E_B, atualE, MOTOR_E_INVERTIDO);
    motor(MOTOR_D_A, MOTOR_D_B, atualD, MOTOR_D_INVERTIDO);
  }

  if (!Serial.available()) return;
  String c = Serial.readStringUntil('\n'); c.trim();
  if (c == "f") mover(1, 1, "frente");
  else if (c == "t") mover(-1, -1, "tras");
  else if (c == "l") mover(-1, 1, "girar para a esquerda");
  else if (c == "r") mover(1, -1, "girar para a direita");
  else if (c == "e") mover(1, 0, "so a roda ESQUERDA, para frente");
  else if (c == "d") mover(0, 1, "so a roda DIREITA, para frente");
  else if (c.length() == 1 && c[0] >= '1' && c[0] <= '4') {
    int pinos[] = {MOTOR_E_A, MOTOR_E_B, MOTOR_D_A, MOTOR_D_B};
    int p = pinos[c[0] - '1'];
    alvoE = alvoD = atualE = atualD = 0; pararEm = 0;
    for (int q : pinos) analogWrite(q, 0);
    Serial.printf("GP%d ligado em 3,3 V por 1 segundo (meca entre o INT e o GND agora)\n", p);
    pinMode(p, OUTPUT); digitalWrite(p, HIGH); delay(1000); digitalWrite(p, LOW);
    analogWrite(p, 0);
    Serial.println("desligado");
  }
  else if (c.startsWith("k")) { int k = constrain(c.substring(1).toInt(), 1, 20); analogWriteFreq(k * 1000); Serial.printf("PWM em %d kHz\n", k); }
  else if (c == "x") { alvoE = alvoD = 0; pararEm = 0; Serial.println("parado"); }
  else if (c.startsWith("v")) { vel = constrain(c.substring(1).toInt(), 20, VEL_MAXIMA); Serial.printf("velocidade %d%%\n", vel); }
  else Serial.println("Comandos: f t l r e d x v50 | diagnostico: 1 2 3 4 k1 k20");
}
