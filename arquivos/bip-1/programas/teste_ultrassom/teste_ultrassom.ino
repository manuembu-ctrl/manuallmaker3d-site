/*
  TESTE DO ULTRASSOM HC-SR04 (so o sensor, sem Wi-Fi)
  Monitor Serial em 115200. Mostra a cada meio segundo:
   - o tempo do eco em microssegundos e a distancia
   - quantas vezes o pino ECHO ficou em nivel ALTO (HIGH) durante a medida
  Ligacao: VCC->VIN(5V)  GND->GND  TRIG->GPIO5  ECHO->1k->GPIO18, GPIO18->2k->GND
*/
const int PIN_TRIG = 5;
const int PIN_ECHO = 18;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  delay(500);
  Serial.println("\n=== Teste do ultrassom ===");
  Serial.printf("ECHO parado agora esta em: %s (o certo e LOW)\n", digitalRead(PIN_ECHO) ? "HIGH" : "LOW");
}

void loop() {
  // dispara
  digitalWrite(PIN_TRIG, LOW); delayMicroseconds(3);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  // espia o pino ECHO por 30 ms contando amostras em HIGH
  unsigned long inicio = micros(), subiu = 0, desceu = 0;
  long altas = 0;
  bool antes = false;
  while (micros() - inicio < 30000) {
    bool agora = digitalRead(PIN_ECHO);
    if (agora) altas++;
    if (agora && !antes && !subiu) subiu = micros();
    if (!agora && antes && subiu && !desceu) desceu = micros();
    antes = agora;
  }

  if (!subiu) {
    Serial.println("ECHO nunca subiu  -> o pulso nao chega ao GPIO18 (veja a lista de verificacao)");
  } else if (!desceu) {
    Serial.printf("ECHO subiu e ficou alto (%ld amostras) -> sem objeto na frente ou sensor travado\n", altas);
  } else {
    unsigned long dur = desceu - subiu;
    Serial.printf("eco: %lu us  ->  %lu cm\n", dur, dur / 58);
  }
  delay(500);
}
