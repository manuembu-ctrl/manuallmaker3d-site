/*
  TESTE DO SENSOR DE SOM (so o sensor, sem Wi-Fi)
  Ligacao: VCC->3V3  GND->GND  DO->GPIO34
  Monitor Serial em 115200. Bata palmas e veja o que aparece.
*/
const int PIN_SOM = 34;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_SOM, INPUT);
  delay(300);
  Serial.println("\n=== Teste do sensor de som ===");
}

void loop() {
  // olha o pino por 1 segundo e conta quanto tempo ficou em HIGH e em LOW
  long altos = 0, baixos = 0, mudancas = 0;
  int antes = digitalRead(PIN_SOM);
  unsigned long inicio = millis();
  while (millis() - inicio < 1000) {
    int agora = digitalRead(PIN_SOM);
    if (agora) altos++; else baixos++;
    if (agora != antes) mudancas++;
    antes = agora;
  }
  int total = altos + baixos;
  int pctAlto = total ? (altos * 100 / total) : 0;
  Serial.printf("HIGH %3d%%  |  mudancas: %ld", pctAlto, mudancas);
  if (mudancas > 0) Serial.print("   <-- ouviu algo!");
  Serial.println();
}
