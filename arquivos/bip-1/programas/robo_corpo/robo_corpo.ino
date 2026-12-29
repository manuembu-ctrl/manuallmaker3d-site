/*
  BIP-01 - firmware do corpo (ESP32 DevKit)
  ------------------------------------------------------------
  - Cria a rede Wi-Fi "Bip-01" e serve o rosto em http://192.168.4.1
  - Conversa com o rosto (tablet) por WebSocket na porta 81
  - Manda as mesmas mensagens pela Serial2 (para a tela CYD, plano B)
  - Le sensores (ultrassom, som, infravermelho, temperatura, luz)
  - Move servos (cabeca/orelhas e bracos) e o motor de passo (giro)
  - Dispara o modulo gravador de voz ISD1820

  Bibliotecas (Gerenciador de Bibliotecas da Arduino IDE):
    - "WebSockets" de Markus Sattler (Links2004)
    - "ESP32Servo" de Kevin Harrington / John K. Bennett
    - "DHT sensor library" da Adafruit (+ "Adafruit Unified Sensor")
  Placa: "ESP32 Dev Module" (pacote esp32 da Espressif, versao 2.x ou 3.x)
*/

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include <WebSocketsServer.h>
#include <ESP32Servo.h>
#include <DHT.h>
#include "rosto.h"
#include "tipos.h"
#include "rosto_leve.h"

// ======================= CONFIGURACAO =======================
const char* AP_NOME  = "Bip-01";
const char* AP_SENHA = "robo1234";        // minimo 8 caracteres
// Para usar a rede da sua casa, preencha abaixo (deixe "" para o robo criar a propria rede)
const char* CASA_NOME  = "";
const char* CASA_SENHA = "";

// Pinos
const int PIN_SERVO_CABECA = 13;
const int PIN_SERVO_BRACO_E = 14;
const int PIN_SERVO_BRACO_D = 27;
const int PIN_TRIG = 5;
const int PIN_ECHO = 18;      // ATENCAO: divisor de tensao 1k/2k (eco do HC-SR04 e 5 V)
const int PIN_SOM = 34;       // saida digital (DO) do sensor de som
const int PIN_IR = 35;        // sensor IR de obstaculo (carinho na cabeca), ativo em LOW
const int PIN_DHT = 4;
const int PIN_LDR = 36;       // divisor LDR + 10k (opcional)
const int PIN_PASSO[4] = {25, 26, 32, 33};  // IN1..IN4 do ULN2003
const int PIN_ISD_PLAY = 23;  // PLAYE do ISD1820
const int PIN_LED_CORACAO = 19;
const int PIN_LED_ANTENA = 21;
const int PIN_UART_RX = 16;   // Serial2 -> tela CYD (plano B)
const int PIN_UART_TX = 17;

#define TIPO_DHT DHT11        // troque para DHT22 se for o seu
const int SOM_ATIVO = LOW;    // seu modulo desce para LOW quando ouve (HIGH no outro tipo)

// Comportamento
const int DIST_CHEGOU = 70;        // cm: alguem chegou perto
const int DIST_SAIU = 100;         // cm: a pessoa foi embora
const int DIST_MUITO_PERTO = 15;   // cm
const unsigned long TEMPO_PARA_DORMIR = 90000;  // ms sem ninguem
const int LUZ_ESCURO = 300;        // leitura do LDR abaixo disso = escuro (ajuste)
const bool USAR_LDR = false;       // mude para true se ligar o LDR
const unsigned long ESPERA_SOM = 3000;      // ms entre uma reacao a barulho e a proxima
const bool MOSTRAR_DISTANCIA = false;       // true mostra a distancia no Monitor Serial
const unsigned long CONVERSA_MIN = 20000;   // com alguem na frente, o Bip puxa assunto
const unsigned long CONVERSA_MAX = 35000;   // a cada 20 a 35 segundos

// Ligue cada sensor aqui (true) SO DEPOIS de conecta-lo. Pino solto le valores aleatorios
// e o robo fica reagindo sozinho (carinho, barulho, alguem chegando).
const bool USAR_ULTRASSOM = true;    // ja ligado e testado
const bool USAR_SOM = true;          // ja ligado e testado
const bool USAR_IR = false;
const bool USAR_DHT = false;

// ======================= OBJETOS =======================
WebServer servidor(80);
DNSServer dns;   // responde os testes de "tem internet?" do Android para ele nao largar a rede
bool modoAP = false;
WebSocketsServer ws(81);
DHT dht(PIN_DHT, TIPO_DHT);
Servo servoCabeca, servoBracoE, servoBracoD;

// ======================= MENSAGENS =======================
void transmitir(String msg) {
  ws.broadcastTXT(msg);
  Serial2.println(msg);
  Serial.println(msg);
}
String emocaoAtual = "neutro";
unsigned long voltarNeutroEm = 0;

void emocao(const char* nome, unsigned long duracaoMs = 0) {
  emocaoAtual = nome;
  transmitir(String("{\"t\":\"emo\",\"v\":\"") + nome + "\"}");
  voltarNeutroEm = duracaoMs ? millis() + duracaoMs : 0;
}
unsigned long falandoAte = 0;   // enquanto o Bip fala, o microfone ignora (para nao ouvir a propria voz)
void falar(const String& texto) {
  falandoAte = millis() + 800 + texto.length() * 80;
  String limpo = texto;
  limpo.replace("\"", "'");
  transmitir(String("{\"t\":\"fala\",\"v\":\"") + limpo + "\"}");
}
void mostrarTexto(const String& texto) {   // so legenda na tela, sem voz
  transmitir(String("{\"t\":\"texto\",\"v\":\"") + texto + "\"}");
}
void olhar(float x, float y) {
  transmitir(String("{\"t\":\"olhar\",\"x\":") + String(x, 1) + ",\"y\":" + String(y, 1) + "}");
}
void som(const char* nome) {
  transmitir(String("{\"t\":\"som\",\"v\":\"") + nome + "\"}");
}

// ======================= SERVOS (movimento suave) =======================
struct Junta { Servo* s; float atual; int alvo; int minimo; int maximo; };
Junta juntas[3] = {
  {&servoCabeca, 90, 90, 30, 150},
  {&servoBracoE, 20, 20, 0, 170},
  {&servoBracoD, 160, 160, 10, 180},
};
enum { CABECA = 0, BRACO_E = 1, BRACO_D = 2 };

void mover(int j, int angulo) {
  juntas[j].alvo = constrain(angulo, juntas[j].minimo, juntas[j].maximo);
}
void atualizarServos() {
  static unsigned long ultimo = 0;
  if (millis() - ultimo < 15) return;
  ultimo = millis();
  for (int i = 0; i < 3; i++) {
    float d = juntas[i].alvo - juntas[i].atual;
    if (fabs(d) < 0.5) continue;
    juntas[i].atual += constrain(d, -3.0f, 3.0f);   // ate 3 graus a cada 15 ms
    juntas[i].s->write((int)juntas[i].atual);
  }
}

// Animacoes: sequencia de poses {cabeca, bracoE, bracoD, tempo ms}. -1 = nao mexe
// (a struct Pose fica em tipos.h para a Arduino IDE enxergar antes das funcoes)
const Pose ANIM_ACENAR[] = {
  {-1, -1, 60, 400}, {-1, -1, 20, 300}, {-1, -1, 60, 300}, {-1, -1, 20, 300}, {-1, -1, 60, 300}, {-1, -1, 160, 500}};
const Pose ANIM_DANCA[] = {
  {60, 90, 90, 400}, {120, 20, 160, 400}, {60, 90, 90, 400}, {120, 20, 160, 400},
  {90, 120, 60, 400}, {90, 20, 160, 400}, {60, 120, 60, 400}, {90, 20, 160, 500}};
const Pose ANIM_ABRACO[] = {{90, 110, 70, 1200}, {90, 20, 160, 600}};
const Pose ANIM_NAO[] = {{60, -1, -1, 250}, {120, -1, -1, 250}, {60, -1, -1, 250}, {90, -1, -1, 300}};

const Pose* animAtual = nullptr;
int animTam = 0, animPasso = 0;
unsigned long animProximo = 0;

void tocarAnim(const Pose* a, int n) { animAtual = a; animTam = n; animPasso = 0; animProximo = 0; }
void atualizarAnim() {
  if (!animAtual || millis() < animProximo) return;
  if (animPasso >= animTam) { animAtual = nullptr; return; }
  const Pose& p = animAtual[animPasso++];
  if (p.cab >= 0) mover(CABECA, p.cab);
  if (p.be >= 0) mover(BRACO_E, p.be);
  if (p.bd >= 0) mover(BRACO_D, p.bd);
  animProximo = millis() + p.ms;
}
#define ANIM(x) tocarAnim(x, sizeof(x) / sizeof(x[0]))

// ======================= MOTOR DE PASSO 28BYJ-48 =======================
const uint8_t MEIO_PASSO[8][4] = {
  {1,0,0,0},{1,1,0,0},{0,1,0,0},{0,1,1,0},{0,0,1,0},{0,0,1,1},{0,0,0,1},{1,0,0,1}};
// O robo liga OLHANDO PARA A FRENTE (posicao 0) e nunca passa de +-180 graus,
// para os fios que sobem da fonte pelo centro da base nao torcerem.
const long LIMITE_PASSOS = 2048;   // 180 graus (4096 meios-passos = 1 volta)
long passosFaltando = 0;
long posicaoPassos = 0;
int fasePasso = 0;
unsigned long ultimoPasso = 0;

void girar(int graus) {  // + horario, - anti-horario
  long delta = (long)graus * 4096 / 360;
  long destino = posicaoPassos + passosFaltando + delta;
  if (destino > LIMITE_PASSOS || destino < -LIMITE_PASSOS) destino = posicaoPassos + passosFaltando - delta;  // bateu no limite: gira para o outro lado
  destino = constrain(destino, -LIMITE_PASSOS, LIMITE_PASSOS);
  passosFaltando = destino - posicaoPassos;
}
void voltarAoCentro() { passosFaltando = -posicaoPassos; }
void atualizarPasso() {
  if (passosFaltando == 0) return;
  if (micros() - ultimoPasso < 1500) return;   // ~ 10 rpm
  ultimoPasso = micros();
  int sentido = (passosFaltando > 0) ? 1 : -1;
  fasePasso = (fasePasso + (sentido > 0 ? 1 : 7)) % 8;
  for (int i = 0; i < 4; i++) digitalWrite(PIN_PASSO[i], MEIO_PASSO[fasePasso][i]);
  passosFaltando -= sentido;
  posicaoPassos += sentido;
  if (passosFaltando == 0) for (int i = 0; i < 4; i++) digitalWrite(PIN_PASSO[i], LOW);  // desliga bobinas
}

// ======================= ISD1820 e LEDs =======================
unsigned long isdDesligaEm = 0;
void tocarGravacao() { digitalWrite(PIN_ISD_PLAY, HIGH); isdDesligaEm = millis() + 100; }

int modoLed = 1;  // 0 apagado, 1 batendo devagar, 2 batendo rapido (empolgado)
void atualizarLeds() {
  unsigned long t = millis();
  bool aceso = false;
  if (modoLed == 1) aceso = (t % 1200) < 120 || ((t % 1200) > 250 && (t % 1200) < 370);  // tum-tum
  else if (modoLed == 2) aceso = (t % 500) < 80 || ((t % 500) > 160 && (t % 500) < 240);
  digitalWrite(PIN_LED_CORACAO, aceso ? HIGH : LOW);
  digitalWrite(PIN_LED_ANTENA, (modoLed > 0 && (t / 500) % 2) ? HIGH : LOW);
  if (isdDesligaEm && t > isdDesligaEm) { digitalWrite(PIN_ISD_PLAY, LOW); isdDesligaEm = 0; }
}

// ======================= SENSORES =======================
volatile bool somDetectado = false;
volatile unsigned long ultimoSomMs = 0;
void IRAM_ATTR aoSom() { somDetectado = true; ultimoSomMs = millis(); }

int distancia = 999;
float temperatura = NAN;
int luz = 4095;

int medirDistancia() {
  digitalWrite(PIN_TRIG, LOW); delayMicroseconds(3);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  long dur = pulseIn(PIN_ECHO, HIGH, 25000);   // ate ~4 m
  if (dur == 0) return 999;
  int cm = dur / 58;
  if (cm < 3) return 999;   // eco curto demais = leitura falsa (sensor com pouca tensao ou ruido)
  return cm;
}

// ======================= COMPORTAMENTO =======================
enum Estado { DORMINDO, OCIOSO, CONVERSANDO };
Estado estado = OCIOSO;
const char* nomeEstado() { return estado == DORMINDO ? "dormindo" : estado == OCIOSO ? "ocioso" : "conversando"; }

bool pessoaPresente = false;
int contaPerto = 0, contaLonge = 0;
unsigned long ultimaInteracao = 0;
unsigned long esperaPerto = 0, esperaSom = 0, esperaCarinho = 0, esperaClima = 0, proximoTique = 0;

const char* SAUDACOES[] = {
  "Oi! Eu sou o Bip, modelo BIP-01!", "Olá! Que bom te ver!", "Ei, você voltou! Vamos pensar juntos?",
  "Oi oi! Quer um desafio?", "Bem-vindo! Bora aprender brincando?"};
const char* TCHAUS[] = {"Tchau! Volte logo!", "Até mais!", "Já vai? Tchau!"};
const char* SOZINHO[] = {
  "Alguém aí? Tenho um desafio!", "Estou contando em binário: zero, um, um zero, um um...",
  "Sabia que eu sou feito de coisas reaproveitadas?", "Pensando em algoritmos...", "Bip bip! Quer aprender algo novo?"};

// ---- Pensamento computacional ----
const char* CURIOSIDADES[] = {
  "Computadores pensam com bits: só zeros e uns. Eu também!",
  "Um algoritmo é como uma receita: passos em ordem para resolver um problema.",
  "Decompor é quebrar um problema grande em pedaços pequenos. Arrumar o quarto fica fácil assim!",
  "Reconhecer padrões é achar o que se repete. Vermelho, azul, vermelho, azul... qual vem depois?",
  "Abstração é prestar atenção só no que importa. Um mapa não mostra cada folha das árvores!",
  "Em binário, o número dois se escreve um, zero.",
  "Quando um programa tem um erro, chamamos de bug. Uma vez foi um inseto de verdade dentro do computador!"};
const char* DESAFIOS[] = {
  "Desafio: qual número vem depois? Dois, quatro, seis, oito...",
  "Desafio: me ensine a escovar os dentes em três passos!",
  "Desafio: o que vem depois? Bip, bop, bip, bop, bip...",
  "Desafio: para fazer um sanduíche, qual é o primeiro passo?",
  "Desafio: como se escreve o número três em binário?",
  "Desafio: para organizar uma festa, em que partes você dividiria o trabalho?",
  "Desafio: se eu girar um quarto de volta para a direita duas vezes, para onde fico olhando?"};
const char* RESPOSTAS[] = {
  "Dez! A regra é somar dois. Achar a regra é reconhecer um padrão.",
  "Por exemplo: pôr a pasta, escovar, enxaguar. Isso é um algoritmo!",
  "Bop! O padrão é bip, bop.",
  "Pegar o pão! Em um algoritmo, a ordem dos passos importa.",
  "Um, um! Dois mais um dá três.",
  "Convidados, comida, música e decoração. Isso se chama decomposição!",
  "Para trás! Dois quartos de volta dão meia volta."};
String respostaPendente = "";
unsigned long respostaEm = 0;
int contaToques = 0;

// ---- Jogo das palmas: perguntas com resposta de 1 a 5, em 3 niveis ----
// resposta 0 = "repita os bips": o Bip toca de 2 a 5 bipes e a crianca bate o mesmo numero de palmas
const PerguntaPalmas PERGUNTAS_PALMAS[] = {
  // nivel 1: contar, somar, sequencias simples
  {1, "Quanto é dois mais um?", 3, "Dois mais um dá três."},
  {1, "Qual número vem depois? Um, dois, três...", 4, "Depois do três vem o quatro. A sequência soma um de cada vez."},
  {1, "Quantos lados tem um triângulo?", 3, "Tri quer dizer três: três lados."},
  {1, "Quantas cores tem um semáforo?", 3, "Verde, amarelo e vermelho: três cores."},
  {1, "Quantas rodas tem uma bicicleta?", 2, "Duas rodas: bi quer dizer dois."},
  {1, "Quanto é cinco menos um?", 4, "Cinco menos um dá quatro."},
  {1, "Para fazer um sanduíche: pegar o pão, pôr o recheio, fechar o pão. Quantos passos tem esse algoritmo?", 3, "Três passos, sempre em ordem."},
  {1, "Repita os bips! Escute com atenção.", 0, "Você repetiu o que ouviu. Computadores também recebem sinais e respondem!"},
  // nivel 2: padroes, algoritmos e lacos
  {2, "Escute o padrão: bip bip pausa, bip bip pausa. Quantos bips vêm antes de cada pausa?", 2, "Dois bips e uma pausa. Isso é um padrão!"},
  {2, "Na sequência um, dois, um, dois, um... qual número vem agora?", 2, "Um, dois, um, dois: o padrão se repete, então vem o dois."},
  {2, "Um robô anda um passo, depois dois, depois três. Quantos passos ele anda na próxima vez?", 4, "A cada vez soma um: um, dois, três, quatro."},
  {2, "Para escovar os dentes: pegar a escova, pôr a pasta, escovar e enxaguar. Quantos passos?", 4, "Quatro passos. Dividir uma tarefa em passos é pensar como programador."},
  {2, "Um laço manda repetir três vezes: bater uma palma. Quantas palmas no total?", 3, "Repetir três vezes uma palma dá três palmas. Isso é um laço de repetição!"},
  {2, "Em binário, um zero vale quanto?", 2, "Um zero em binário é o número dois!"},
  {2, "Em binário, um um vale quanto?", 3, "Um um em binário é o três: dois mais um."},
  {2, "Repita os bips! Escute com atenção.", 0, "Ouvir, guardar na memória e repetir: igual a um computador."},
  // nivel 3: binario, condicoes, depuracao
  {3, "Em binário, um zero zero vale quanto?", 4, "Um zero zero é quatro: a casa do um vale quatro."},
  {3, "Em binário, um zero um vale quanto?", 5, "Um zero um é quatro mais um: cinco!"},
  {3, "Um laço manda repetir duas vezes: bater duas palmas. Quantas palmas no total?", 4, "Duas vezes duas palmas dá quatro. Laços multiplicam!"},
  {3, "Se estiver chovendo, bata uma palma. Senão, bata duas. Hoje está fazendo sol!", 2, "Não está chovendo, então vale o senão: duas palmas. Isso é uma condição!"},
  {3, "Achei um erro no algoritmo: primeiro pegar o pão, segundo fechar o pão, terceiro pôr o recheio. Em qual passo está o erro?", 2, "O passo dois fecha o pão antes do recheio. Encontrar erros se chama depurar!"},
  {3, "Vamos decompor o Bip: cabeça, braço esquerdo, braço direito e corpo. Quantas partes?", 4, "Quatro partes. Separar um problema em partes é decomposição."},
  {3, "Quantos algarismos tem o número binário um um um?", 3, "Um um um tem três algarismos, ou três bits. E vale sete!"},
  {3, "Repita os bips! Esses são mais difíceis.", 0, "Memória boa! Quanto mais bips, mais coisa para guardar."}};
const int PERGUNTAS_POR_RODADA = 4;
enum EtapaJogo { JOGO_PARADO, JOGO_PERGUNTANDO, JOGO_BIPANDO, JOGO_OUVINDO, JOGO_PROXIMA, JOGO_PLACAR };
EtapaJogo etapaJogo = JOGO_PARADO;
int nivelJogo = 1;             // 1 a 3; sobe ou desce sozinho conforme o placar
int perguntaAtual = 0, palmasContadas = 0, respostaCerta = 0;
int numeroDaPergunta = 0, acertos = 0, tentativa = 1;
bool jaFeita[sizeof(PERGUNTAS_PALMAS) / sizeof(PERGUNTAS_PALMAS[0])];
unsigned long inicioEscuta = 0, ultimaPalmaMs = 0;
const unsigned long PAUSA_ENTRE_PALMAS = 250;   // sons mais juntos que isso contam como a mesma palma
const unsigned long FIM_APOS_ULTIMA = 2500;     // depois da ultima palma, espera isso e confere
const unsigned long TEMPO_MAXIMO_ESCUTA = 9000; // se ninguem bater, desiste
const unsigned long INTERVALO_BIPS = 600;       // tempo entre um bip e outro no "repita os bips"
unsigned long proximaConversa = 0;
int contaConversa = 0;
const char* CONVITES[] = {
  "Ei, quer um desafio? Toque na minha tela!", "Você sabia que eu sei contar em binário? Toque em mim!",
  "Estou pronto para pensar junto com você!", "Que tal aprender uma coisa nova? Toque na minha cara!"};
#define SORTEIO(lista) lista[random(sizeof(lista) / sizeof(lista[0]))]

void curiosidade() { emocao("feliz", 4000); falar(SORTEIO(CURIOSIDADES)); }
void desafio() {
  int i = random(sizeof(DESAFIOS) / sizeof(DESAFIOS[0]));
  emocao("pensando");   // fica pensativo ate a resposta
  falar(DESAFIOS[i]);
  respostaPendente = RESPOSTAS[i];
  respostaEm = millis() + 9000;   // da um tempinho para pensarem antes da resposta
}
// ---- Jogo das palmas ----
int sortearPergunta() {
  const int n = sizeof(PERGUNTAS_PALMAS) / sizeof(PERGUNTAS_PALMAS[0]);
  int livres = 0;
  for (int i = 0; i < n; i++) if (PERGUNTAS_PALMAS[i].nivel == nivelJogo && !jaFeita[i]) livres++;
  if (livres == 0) {   // ja fez todas do nivel: libera de novo
    for (int i = 0; i < n; i++) if (PERGUNTAS_PALMAS[i].nivel == nivelJogo) jaFeita[i] = false;
    return sortearPergunta();
  }
  int alvo = random(livres);
  for (int i = 0; i < n; i++)
    if (PERGUNTAS_PALMAS[i].nivel == nivelJogo && !jaFeita[i] && alvo-- == 0) { jaFeita[i] = true; return i; }
  return 0;
}
void fazerPergunta() {
  const PerguntaPalmas& q = PERGUNTAS_PALMAS[perguntaAtual];
  bool bips = (q.resposta == 0);   // repita os bips: o numero muda a cada vez
  respostaCerta = !bips ? q.resposta : (nivelJogo == 1) ? random(2, 4) : (nivelJogo == 2) ? random(3, 5) : random(4, 6);
  String abertura = (numeroDaPergunta == 1) ? String("Jogo das palmas, nível ") + nivelJogo + "! "
                                            : String("Pergunta ") + numeroDaPergunta + ". ";
  emocao("pensando");
  falar(abertura + q.pergunta + (numeroDaPergunta == 1 && !bips ? " Responda com palmas!" : ""));
  etapaJogo = bips ? JOGO_BIPANDO : JOGO_PERGUNTANDO;
}
void jogoPalmas() {   // comeca uma rodada
  respostaEm = 0;     // cancela desafio pendente
  numeroDaPergunta = 1; acertos = 0; tentativa = 1;
  perguntaAtual = sortearPergunta();
  fazerPergunta();
}
void pararJogo() {
  if (etapaJogo == JOGO_PARADO) return;
  etapaJogo = JOGO_PARADO;
  modoLed = 1;
  esperaSom = millis() + ESPERA_SOM;
}
void comecarAOuvir() {
  unsigned long t = millis();
  etapaJogo = JOGO_OUVINDO;
  palmasContadas = 0; ultimaPalmaMs = t; inicioEscuta = t;
  somDetectado = false;
  emocao("surpreso");
  mostrarTexto(tentativa == 1 ? "Pode bater palmas!" : "Segunda chance: bata palmas!");
  modoLed = 2;
}
void conferirResposta() {
  const PerguntaPalmas& q = PERGUNTAS_PALMAS[perguntaAtual];
  modoLed = 1;
  String palmasTxt = String(palmasContadas) + (palmasContadas == 1 ? " palma" : " palmas");
  if (palmasContadas == respostaCerta) {
    acertos++;
    emocao("feliz", 4000); som("risada");
    falar(String(tentativa == 1 ? "Acertou! Contei " : "Agora sim, na segunda chance! Contei ") + palmasTxt + ". " + q.explicacao);
  } else if (tentativa == 1) {   // segunda chance, com dica
    tentativa = 2;
    emocao("pensando");
    bool bips = (q.resposta == 0);
    if (palmasContadas == 0)
      falar(bips ? String("Não ouvi nenhuma palma. Escute os bips de novo.")
                 : String("Não ouvi nenhuma palma. Vou perguntar de novo. ") + q.pergunta);
    else
      falar(String("Hmm, contei ") + palmasTxt + ". Dica: a resposta é " +
            (respostaCerta > palmasContadas ? "maior" : "menor") + " que " + palmasContadas + ". Tente de novo!");
    etapaJogo = bips ? JOGO_BIPANDO : JOGO_PERGUNTANDO;   // nos bips, toca os bips de novo; nas outras, volta a ouvir
    return;
  } else {
    emocao("pensando", 4000);
    falar(String("Contei ") + palmasTxt + ". A resposta era " + respostaCerta + ". " + q.explicacao);
  }
  etapaJogo = (numeroDaPergunta < PERGUNTAS_POR_RODADA) ? JOGO_PROXIMA : JOGO_PLACAR;
}
void mostrarPlacar() {
  String placar = String("Você acertou ") + acertos + " de " + PERGUNTAS_POR_RODADA + "!";
  mostrarTexto(String("Placar: ") + acertos + " de " + PERGUNTAS_POR_RODADA);
  if (acertos == PERGUNTAS_POR_RODADA) {
    emocao("apaixonado", 6000); som("musica"); ANIM(ANIM_DANCA);
    placar += " Todas certas! Você pensa como um computador!";
  } else if (acertos * 2 >= PERGUNTAS_POR_RODADA) {
    emocao("feliz", 5000); som("risada"); ANIM(ANIM_ACENAR);
    placar += " Muito bem!";
  } else {
    emocao("feliz", 4000);
    placar += " Errar faz parte de aprender. Vamos treinar mais!";
  }
  // nivel adaptativo: 3 ou 4 acertos sobe, 0 ou 1 desce
  if (acertos >= 3 && nivelJogo < 3) { nivelJogo++; placar += String(" Na próxima, nível ") + nivelJogo + "!"; }
  else if (acertos <= 1 && nivelJogo > 1) { nivelJogo--; placar += String(" Na próxima, vamos de nível ") + nivelJogo + "."; }
  falar(placar);
  pararJogo();
  interagiu();
}
void atualizarJogo() {
  unsigned long t = millis();
  if (etapaJogo == JOGO_PARADO) return;
  if (etapaJogo == JOGO_BIPANDO && t > falandoAte + 600) {
    transmitir(String("{\"t\":\"som\",\"v\":\"bips\",\"n\":") + respostaCerta + "}");
    falandoAte = t + respostaCerta * INTERVALO_BIPS + 300;   // o microfone ignora os proprios bips
    etapaJogo = JOGO_PERGUNTANDO;
  } else if (etapaJogo == JOGO_PERGUNTANDO && t > falandoAte + 1200) {   // margem para a voz do tablet terminar
    comecarAOuvir();
  } else if (etapaJogo == JOGO_OUVINDO) {
    // cada palma gera varios pulsos seguidos; so conta palma nova depois de um silencio
    unsigned long somAgora = ultimoSomMs;
    if (somAgora != ultimaPalmaMs && somAgora > inicioEscuta) {
      if (somAgora - ultimaPalmaMs > PAUSA_ENTRE_PALMAS) {
        palmasContadas++;
        mostrarTexto(String("Palmas: ") + palmasContadas);
      }
      ultimaPalmaMs = somAgora;   // aqui guarda o ultimo pulso ouvido
    }
    bool terminou = (palmasContadas > 0 && t - ultimaPalmaMs > FIM_APOS_ULTIMA) || (t - inicioEscuta > TEMPO_MAXIMO_ESCUTA);
    if (terminou) { somDetectado = false; conferirResposta(); interagiu(); }
  } else if (etapaJogo == JOGO_PROXIMA && t > falandoAte + 1500) {
    numeroDaPergunta++; tentativa = 1;
    perguntaAtual = sortearPergunta();
    fazerPergunta();
  } else if (etapaJogo == JOGO_PLACAR && t > falandoAte + 1500) {
    mostrarPlacar();
  }
}
void interagiu() { ultimaInteracao = millis(); if (proximaConversa) proximaConversa = millis() + CONVERSA_MIN; if (estado != CONVERSANDO) estado = CONVERSANDO; }

void acordar(bool assustado) {
  estado = CONVERSANDO;
  modoLed = 1;
  emocao(assustado ? "surpreso" : "feliz", 2500);
  mover(CABECA, 90);
  ultimaInteracao = millis();
}
void dormir() {
  pararJogo();
  estado = DORMINDO;
  emocao("sono");
  modoLed = 0;
  mover(CABECA, 90); mover(BRACO_E, 20); mover(BRACO_D, 160);
  voltarAoCentro();
  falar("Vou tirar um cochilo...");
}

void quandoChegou() {
  bool estavaDormindo = (estado == DORMINDO);
  acordar(false);
  if (estavaDormindo) falar("Hã? Ah, oi! Eu estava cochilando.");
  else falar(SORTEIO(SAUDACOES));
  ANIM(ANIM_ACENAR);
  modoLed = 2;
  tocarGravacao();
}
void quandoSaiu() {
  pararJogo();
  falar(SORTEIO(TCHAUS));
  emocao("triste", 3000);
  modoLed = 1;
}

void lerSensores() {
  unsigned long t = millis();
  static unsigned long tDist = 0, tDht = 0, tLuz = 0;

  if (USAR_ULTRASSOM && t - tDist > 120) {
    tDist = t;
    int d = medirDistancia();
    static unsigned long tMostra = 0;
    if (MOSTRAR_DISTANCIA && t - tMostra > 500) { tMostra = t; Serial.printf("[ultrassom] %d cm\n", d); }  // 999 = nada / sem leitura
    distancia = (distancia == 999 || d == 999) ? d : (distancia * 2 + d) / 3;  // suaviza
    if (!pessoaPresente) {
      contaPerto = (d < DIST_CHEGOU) ? contaPerto + 1 : 0;
      if (contaPerto >= 3) { pessoaPresente = true; contaLonge = 0; quandoChegou(); }
    } else {
      contaLonge = (d > DIST_SAIU) ? contaLonge + 1 : 0;
      if (contaLonge >= 15) { pessoaPresente = false; contaPerto = 0; quandoSaiu(); }
      else ultimaInteracao = t;
      static int contaMuitoPerto = 0;
      contaMuitoPerto = (d < DIST_MUITO_PERTO) ? contaMuitoPerto + 1 : 0;
      if (contaMuitoPerto >= 3 && t > esperaPerto) {
        esperaPerto = t + 8000;
        emocao("surpreso", 2000);
        falar("Opa! Muito perto!");
        ANIM(ANIM_NAO);
      }
    }
  }

  if (somDetectado && (!USAR_SOM || etapaJogo != JOGO_PARADO)) somDetectado = false;   // no jogo, quem conta e o atualizarJogo
  if (somDetectado) {
    somDetectado = false;
    if (t > esperaSom && t > falandoAte) {
      esperaSom = t + ESPERA_SOM;
      if (estado == DORMINDO) { acordar(true); falar("Hã? Quem está aí?"); }
      else {
        static int contaSom = 0;
        static const char* REACOES[] = {"Uau, que barulho!", "Ouvi uma palma!", "Opa! Quem fez esse som?", "Estou ouvindo!"};
        emocao("surpreso", 1500);
        olhar(random(2) ? -1.0 : 1.0, -0.3);              // olha para o lado, como quem procura o som
        if (contaSom++ % 2 == 0) falar(REACOES[random(4)]);  // fala em uma reacao sim, outra nao (fica menos repetitivo)
        if (random(3) == 0) girar(random(2) ? 30 : -30);
      }
      interagiu();
    }
  }

  if (USAR_IR && digitalRead(PIN_IR) == LOW && t > esperaCarinho) {
    esperaCarinho = t + 6000;
    if (estado == DORMINDO) acordar(false);
    emocao("apaixonado", 3500);
    falar("Hihi, que carinho bom!");
    som("risada");
    ANIM(ANIM_ABRACO);
    modoLed = 2;
    interagiu();
  }

  if (USAR_DHT && t - tDht > 5000) {
    tDht = t;
    float v = dht.readTemperature();
    if (!isnan(v)) temperatura = v;
  }
  if (USAR_LDR && t - tLuz > 1000) { tLuz = t; luz = analogRead(PIN_LDR); }
}

void comportamento() {
  unsigned long t = millis();

  if (respostaEm && t > respostaEm) { respostaEm = 0; emocao("feliz", 3500); falar(respostaPendente); }
  if (voltarNeutroEm && t > voltarNeutroEm) emocao(estado == DORMINDO ? "sono" : "neutro");

  // sono: ninguem por perto ha muito tempo, ou ficou escuro
  if (estado != DORMINDO && !pessoaPresente && t - ultimaInteracao > TEMPO_PARA_DORMIR) dormir();
  if (USAR_LDR && estado != DORMINDO && luz < LUZ_ESCURO) dormir();
  if (estado == CONVERSANDO && !pessoaPresente && t - ultimaInteracao > 20000) estado = OCIOSO;

  // comentarios sobre o clima (no maximo a cada 15 min)
  if (estado == CONVERSANDO && !isnan(temperatura) && t > esperaClima) {
    if (temperatura >= 30) { falar("Ufa, que calor! Está fazendo " + String((int)temperatura) + " graus."); esperaClima = t + 900000; }
    else if (temperatura <= 15) { falar("Brrr, que frio! Só " + String((int)temperatura) + " graus."); esperaClima = t + 900000; }
  }

  // com alguem na frente: puxa assunto (desafio, curiosidade ou convite), sem atropelar um desafio em andamento
  if (pessoaPresente && estado != DORMINDO && !respostaEm && etapaJogo == JOGO_PARADO && !animAtual && t > proximaConversa) {
    if (proximaConversa) {   // a primeira vez so agenda (logo depois da saudacao)
      int v = contaConversa++ % 4;
      if (v == 0) desafio(); else if (v == 1) curiosidade();
      else if (v == 2 && USAR_SOM) jogoPalmas();
      else { emocao("feliz", 2500); falar(SORTEIO(CONVITES)); }
    }
    proximaConversa = t + random(CONVERSA_MIN, CONVERSA_MAX);
  }
  if (!pessoaPresente) proximaConversa = 0;

  // tiques de quando esta sozinho
  if (etapaJogo == JOGO_PARADO && t > proximoTique) {
    proximoTique = t + random(12000, 30000);
    if (estado == OCIOSO) {
      int r = random(10);
      if (r < 4) { int a = random(50, 131); mover(CABECA, a); olhar((a - 90) / -40.0, 0); }
      else if (r < 6) { emocao("pensando", 3000); }
      else if (r < 7) { falar(SORTEIO(SOZINHO)); }
      else if (r < 8) { girar(random(2) ? 45 : -45); }
    } else if (estado == CONVERSANDO) {
      mover(CABECA, random(75, 106));
    }
  }

  // relatorio para o painel do tablet
  static unsigned long tInfo = 0;
  if (t - tInfo > 2000) {
    tInfo = t;
    String m = String("{\"t\":\"info\",\"estado\":\"") + nomeEstado() + "\",\"dist\":" + distancia +
               ",\"temp\":" + (isnan(temperatura) ? String("null") : String(temperatura, 1)) + ",\"luz\":" + luz + "}";
    ws.broadcastTXT(m);
  }
}

// Comandos que chegam do tablet (texto simples)
void executar(const String& cmd) {
  Serial.println("cmd: " + cmd);
  if (cmd == "toque") {
    if (estado == DORMINDO) acordar(true);
    // cada toque faz uma coisa: cocegas, curiosidade, desafio...
    if (etapaJogo != JOGO_PARADO) return;   // durante o jogo, toque nao atrapalha
    int v = contaToques++ % (USAR_SOM ? 4 : 3);
    if (v == 0) { emocao("feliz", 2500); falar("Hihi, faz cócegas!"); }
    else if (v == 1) curiosidade();
    else if (v == 2) desafio();
    else jogoPalmas();
    interagiu();
  } else if (cmd == "acenar") { ANIM(ANIM_ACENAR); interagiu(); }
  else if (cmd == "danca") {
    if (estado == DORMINDO) acordar(false);
    emocao("feliz", 7000); som("musica"); ANIM(ANIM_DANCA); girar(90); interagiu();
  }
  else if (cmd == "girar") { girar(180); interagiu(); }
  else if (cmd == "dormir") dormir();
  else if (cmd == "centro") voltarAoCentro();
  else if (cmd == "desafio") { if (estado == DORMINDO) acordar(false); desafio(); interagiu(); }
  else if (cmd == "palmas") { if (estado == DORMINDO) acordar(false); jogoPalmas(); interagiu(); }
  else if (cmd == "parar") { if (etapaJogo != JOGO_PARADO) { pararJogo(); emocao("neutro"); falar("Tudo bem, paramos o jogo."); } }
  else if (cmd == "nivel" || cmd.startsWith("nivel:")) {
    nivelJogo = cmd.startsWith("nivel:") ? constrain(cmd.substring(6).toInt(), 1, 3) : (nivelJogo % 3) + 1;
    emocao("feliz", 2500);
    falar(String("Jogo das palmas no nível ") + nivelJogo + (nivelJogo == 1 ? ": fácil." : nivelJogo == 2 ? ": médio." : ": difícil."));
  }
  else if (cmd == "curiosidade") { if (estado == DORMINDO) acordar(false); curiosidade(); interagiu(); }
  else if (cmd == "acordar" || cmd == "acordou") { acordar(false); falar("Estou acordado!"); }
  else if (cmd.startsWith("falar:")) { falar(cmd.substring(6)); interagiu(); }
  else if (cmd.startsWith("emo:")) { emocao(cmd.substring(4).c_str(), 4000); }
}

void eventoWs(uint8_t num, WStype_t tipo, uint8_t* dados, size_t tam) {
  if (tipo == WStype_DISCONNECTED) {
    Serial.printf("[rede] cliente %u desconectou\n", num);
  } else if (tipo == WStype_CONNECTED) {
    Serial.printf("[rede] cliente %u conectou (%s)\n", num, ws.remoteIP(num).toString().c_str());
    String m = String("{\"t\":\"emo\",\"v\":\"") + emocaoAtual + "\"}";
    ws.sendTXT(num, m);
  } else if (tipo == WStype_TEXT) {
    String cmd;
    for (size_t i = 0; i < tam; i++) cmd += (char)dados[i];
    executar(cmd);
  }
}

// ======================= SETUP / LOOP =======================
void setup() {
  Serial.begin(115200);
  Serial.printf("\n[inicio] motivo do reinicio: %d (1=ligou, 9=queda de energia, 4 a 7=travou)\n", (int)esp_reset_reason());
  Serial2.begin(115200, SERIAL_8N1, PIN_UART_RX, PIN_UART_TX);
  randomSeed(esp_random());

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_SOM, INPUT);
  pinMode(PIN_IR, INPUT);
  pinMode(PIN_ISD_PLAY, OUTPUT);
  pinMode(PIN_LED_CORACAO, OUTPUT);
  pinMode(PIN_LED_ANTENA, OUTPUT);
  for (int i = 0; i < 4; i++) { pinMode(PIN_PASSO[i], OUTPUT); digitalWrite(PIN_PASSO[i], LOW); }
  attachInterrupt(digitalPinToInterrupt(PIN_SOM), aoSom, SOM_ATIVO == HIGH ? RISING : FALLING);
  dht.begin();

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  servoCabeca.setPeriodHertz(50); servoCabeca.attach(PIN_SERVO_CABECA, 500, 2400);
  servoBracoE.setPeriodHertz(50); servoBracoE.attach(PIN_SERVO_BRACO_E, 500, 2400);
  servoBracoD.setPeriodHertz(50); servoBracoD.attach(PIN_SERVO_BRACO_D, 500, 2400);
  for (int i = 0; i < 3; i++) juntas[i].s->write((int)juntas[i].atual);

  // Wi-Fi: tenta a rede de casa; se nao der, cria a rede propria
  bool naCasa = false;
  if (strlen(CASA_NOME) > 0) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(CASA_NOME, CASA_SENHA);
    for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) delay(250);
    naCasa = (WiFi.status() == WL_CONNECTED);
  }
  if (!naCasa) {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_NOME, AP_SENHA, 6, 0, 4);  // canal 6, rede visivel, ate 4 aparelhos
    WiFi.setSleep(false);                     // Wi-Fi sempre acordado: conexao mais estavel
    dns.start(53, "*", WiFi.softAPIP());      // qualquer endereco aponta para o robo
    modoAP = true;
    Serial.print("Rede criada: "); Serial.print(AP_NOME);
    Serial.print("  abra http://"); Serial.println(WiFi.softAPIP());
  } else {
    Serial.print("Na rede de casa. Abra http://"); Serial.println(WiFi.localIP());
  }
  WiFi.onEvent([](WiFiEvent_t e, WiFiEventInfo_t) {
    if (e == ARDUINO_EVENT_WIFI_AP_STACONNECTED) Serial.println("[wifi] um aparelho entrou na rede");
    if (e == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) Serial.println("[wifi] um aparelho SAIU da rede");
  });
  MDNS.begin("bip");

  servidor.on("/", []() { servidor.send(200, "text/html; charset=utf-8", ROSTO_HTML); });
  // Testes de conectividade: Android (generate_204), Apple e Windows. Respondem "tem internet".
  servidor.on("/generate_204", []() { servidor.send(204, "text/plain", ""); });
  servidor.on("/gen_204", []() { servidor.send(204, "text/plain", ""); });
  servidor.on("/hotspot-detect.html", []() { servidor.send(200, "text/html", "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>"); });
  servidor.on("/connecttest.txt", []() { servidor.send(200, "text/plain", "Microsoft Connect Test"); });
  servidor.on("/ncsi.txt", []() { servidor.send(200, "text/plain", "Microsoft NCSI"); });
  servidor.on("/leve", []() { servidor.send(200, "text/html; charset=utf-8", ROSTO_LEVE_HTML); });
  servidor.onNotFound([]() { servidor.sendHeader("Location", "/"); servidor.send(302, "text/plain", ""); });
  servidor.begin();
  ws.begin();
  ws.enableHeartbeat(20000, 5000, 3);  // derruba conexoes "fantasmas" (tablet que dormiu)
  ws.onEvent(eventoWs);

  ultimaInteracao = millis();
  proximoTique = millis() + 10000;
  Serial.println("Bip-01 pronto!");
}

void loop() {
  if (modoAP) dns.processNextRequest();
  servidor.handleClient();
  ws.loop();
  lerSensores();
  comportamento();
  atualizarJogo();
  atualizarAnim();
  atualizarServos();
  atualizarPasso();
  atualizarLeds();
}
