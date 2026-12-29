/*
  BIP-01 - firmware do corpo (ESP32 DevKit) v3.3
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
#include <Preferences.h>
#include "rosto.h"
#include "tipos.h"
#include "rosto_leve.h"

// ======================= CONFIGURACAO =======================
// Varios Bips na mesma sala (formacao de professores): de um numero diferente para cada robo.
// O numero vira o nome da rede (Bip-01, Bip-02...) e espalha os robos pelos canais 1, 6 e 11.
const int NUMERO_DO_BIP = 1;
char AP_NOME[12];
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
// ---- Sala de aula ----
const bool MODO_SALA = true;      // true: nao reage a barulho; jogos e perguntas sao respondidos na tela do tablet (ou nos botoes)
const bool USAR_BOTOES = false;   // botoes coloridos: verde = sim, vermelho = nao, azul = contar / passar as opcoes
const int PIN_BOTAO_VERDE = 22, PIN_BOTAO_VERMELHO = 15;
const int PIN_BOTAO_AZUL = 39;    // o GPIO39 nao tem resistor interno: ligue um resistor de 10k entre o pino e o 3,3 V
const int CHANCE_ERRO_BIPZINHO = 30;          // % das vezes que o Bipzinho erra a conta de proposito (a turma descobre)
const unsigned long TEMPO_RESPOSTA = 15000;   // quanto tempo os botoes de resposta ficam na tela

// ======================= OBJETOS =======================
WebServer servidor(80);
DNSServer dns;   // responde os testes de "tem internet?" do Android para ele nao largar a rede
bool modoAP = false;
WebSocketsServer ws(81);
DHT dht(PIN_DHT, TIPO_DHT);
Preferences prefs;      // memoria que nao apaga ao desligar (nivel do binario)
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
// (o enum Contexto fica no tipos.h, para a IDE do Arduino conhecer o tipo antes de tudo)
Contexto ctx = CTX_NADA;          // qual pergunta esta esperando resposta na tela
unsigned long respAte = 0;
enum { ACAO_NENHUMA = 0, ACAO_CONVIDAR_PRIMEIRA, ACAO_PERGUNTAR_MAIS, ACAO_HISTORIA_PERGUNTA, ACAO_FIM_HISTORIA,
       ACAO_BZ_ENVIAR_CONTA, ACAO_BZ_ENVIAR_MORSE, ACAO_OUTRA_CONTA,
       ACAO_BIN_PROXIMA, ACAO_BIN_ENVIAR, ACAO_MAGICO_CARTAO, ACAO_MAGICO_EXPLICAR, ACAO_ADV_CHUTAR };
int acaoPendente = 0;
void pedirResposta(Contexto c, const String& tipoJson, unsigned long ms);
void fecharResposta();
void depois(int acao);
void interagiu();
void progParar();
bool progRodando = false;   // true enquanto o Bip executa um programa de cartoes (ver CARTOES DE PROGRAMACAO)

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

void curiosidade() { emocao("feliz", 4000); falar(SORTEIO(CURIOSIDADES)); depois(ACAO_PERGUNTAR_MAIS); }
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
  String abertura = (numeroDaPergunta == 1) ? String(MODO_SALA ? "Jogo das contas, nível " : "Jogo das palmas, nível ") + nivelJogo + "! "
                                            : String("Pergunta ") + numeroDaPergunta + ". ";
  emocao("pensando");
  falar(abertura + q.pergunta + (numeroDaPergunta == 1 && !bips ? (MODO_SALA ? " Responda tocando no número!" : " Responda com palmas!") : ""));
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
  if (MODO_SALA) {   // em sala: responde tocando no numero (ou apertando o botao azul)
    emocao("surpreso");
    mostrarTexto(tentativa == 1 ? "Toque no número!" : "Segunda chance!");
    pedirResposta(CTX_JOGO, "\"tipo\":\"num\",\"min\":0,\"max\":10", 20000);
    modoLed = 2;
    return;
  }
  somDetectado = false;
  emocao("surpreso");
  mostrarTexto(tentativa == 1 ? "Pode bater palmas!" : "Segunda chance: bata palmas!");
  modoLed = 2;
}
void conferirResposta() {
  const PerguntaPalmas& q = PERGUNTAS_PALMAS[perguntaAtual];
  modoLed = 1;
  String palmasTxt = MODO_SALA ? String(palmasContadas) : String(palmasContadas) + (palmasContadas == 1 ? " palma" : " palmas");
  const char* contei = MODO_SALA ? "A resposta é " : "Contei ";
  if (palmasContadas == respostaCerta) {
    acertos++;
    emocao("feliz", 4000); som("risada");
    falar(String(tentativa == 1 ? "Acertou! " : "Agora sim, na segunda chance! ") + contei + palmasTxt + ". " + q.explicacao);
  } else if (tentativa == 1) {   // segunda chance, com dica
    tentativa = 2;
    emocao("pensando");
    bool bips = (q.resposta == 0);
    if (palmasContadas == 0)
      falar(bips ? String(MODO_SALA ? "Ninguém respondeu. " : "Não ouvi nenhuma palma. ") + "Escute os bips de novo."
                 : String(MODO_SALA ? "Ninguém respondeu. " : "Não ouvi nenhuma palma. ") + "Vou perguntar de novo. " + q.pergunta);
    else
      falar(String(MODO_SALA ? "Hmm, você respondeu " : "Hmm, contei ") + palmasTxt + ". Dica: a resposta é " +
            (respostaCerta > palmasContadas ? "maior" : "menor") + " que " + palmasContadas + ". Tente de novo!");
    etapaJogo = bips ? JOGO_BIPANDO : JOGO_PERGUNTANDO;   // nos bips, toca os bips de novo; nas outras, volta a ouvir
    return;
  } else {
    emocao("pensando", 4000);
    falar(String(MODO_SALA ? "Você respondeu " : "Contei ") + palmasTxt + ". A resposta era " + respostaCerta + ". " + q.explicacao);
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
  } else if (etapaJogo == JOGO_OUVINDO && !MODO_SALA) {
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
  if (progRodando) return;
  bool estavaDormindo = (estado == DORMINDO);
  acordar(false);
  if (estavaDormindo) falar("Hã? Ah, oi! Eu estava cochilando.");
  else falar(SORTEIO(SAUDACOES));
  ANIM(ANIM_ACENAR);
  modoLed = 2;
  tocarGravacao();
  depois(ACAO_CONVIDAR_PRIMEIRA);   // logo depois da saudacao, pergunta o que a pessoa quer fazer
}
void quandoSaiu() {
  if (progRodando) return;
  pararJogo();
  falar(SORTEIO(TCHAUS));
  emocao("triste", 3000);
  modoLed = 1;
}

// ======================= CONVERSA: PERGUNTAS COM BOTOES NA TELA =======================
// O Bip pergunta e o tablet mostra botoes grandes (SIM/NAO, numeros ou opcoes). Os botoes fisicos tambem valem.
String opcoes[8];          // codigo de cada opcao mostrada (ex.: "historia")
String rotulos[8];         // texto de cada opcao na tela
int nOpcoes = 0, opcaoMarcada = 0;
int contaAzul = 0;         // apertos do botao azul (resposta em numero)
unsigned long ultimoAzul = 0;
bool palmaRecebida = false;

void pedirResposta(Contexto c, const String& tipoJson, unsigned long ms) {
  ctx = c;
  respAte = max(millis(), falandoAte) + ms;
  contaAzul = 0; opcaoMarcada = 0;
  String m = String("{\"t\":\"resp\",") + tipoJson + "}";
  ws.broadcastTXT(m);
}
void fecharResposta() {
  if (ctx == CTX_NADA) return;
  ctx = CTX_NADA;
  ws.broadcastTXT("{\"t\":\"resp\",\"tipo\":\"fim\"}");
}
void pedirSimNao(Contexto c) { pedirResposta(c, "\"tipo\":\"sn\"", TEMPO_RESPOSTA); }
void pedirOpcoes(Contexto c, unsigned long ms) {
  String lista;
  for (int i = 0; i < nOpcoes; i++) { if (i) lista += "|"; lista += rotulos[i]; }
  pedirResposta(c, String("\"tipo\":\"op\",\"op\":\"") + lista + "\"", ms);
}
void opcao(const char* codigo, const char* rotulo) {
  if (nOpcoes < 8) { opcoes[nOpcoes] = codigo; rotulos[nOpcoes] = rotulo; nOpcoes++; }
}
void depois(int acao) { acaoPendente = acao; }    // faz a acao quando o Bip terminar de falar

// ---- Bipzinho (K10) ----
String k10Modo = "";        // "rosto" (sentado na base), "leitor" ou "" (desconectado)
int k10Cliente = -1;
uint8_t ultimoCliente = 0;
bool bipzinhoNaBase() { return k10Modo == "rosto" && k10Cliente >= 0; }
void paraBipzinho(const String& msg) { if (k10Cliente >= 0) { String m = msg; ws.sendTXT((uint8_t)k10Cliente, m); } }

// ---- Historias (cada uma em partes; entre as partes o Bip pergunta se quer continuar) ----
struct Historia { const char* titulo; const char* partes[3]; };
const Historia HISTORIAS[] = {
  {"Como o Bip nasceu", {
    "Era uma vez uma caixa cheia de coisas velhas na escola: fontes de computador, fios e um tablet que ninguém usava mais. Todo mundo achava que aquilo era lixo.",
    "Mas uma turma teve uma ideia: e se essas peças virassem um robô? Eles testaram peça por peça e descobriram que muita coisa ainda funcionava!",
    "Com papelão, cola e muita programação, eu nasci! Moral da história: antes de jogar fora, pense se aquilo pode ganhar uma vida nova."}},
  {"O robô que fazia tudo ao pé da letra", {
    "Um menino pediu para um robô: faça um sanduíche! O robô ficou parado. Ninguém tinha dito quais eram os passos.",
    "Então o menino falou: passe a manteiga no pão. O robô colocou o pote de manteiga inteiro em cima do pão, fechado! Ele fez exatamente o que ouviu.",
    "O menino riu e explicou cada passo: abrir o pote, pegar a faca, passar no pão. Deu certo! Computadores são assim: precisam de instruções claras e na ordem certa."}},
  {"O inseto no computador", {
    "Há muito tempo, os computadores eram enormes, do tamanho de uma sala, e cheios de peças que faziam clique, clique.",
    "Em 1947, um desses computadores começou a errar. Os cientistas procuraram o problema peça por peça, com muita paciência.",
    "E acharam uma mariposa presa dentro de uma peça! Colaram o inseto no caderno, rindo. Até hoje, um erro de programa se chama bug, que quer dizer inseto em inglês."}},
  {"Mensagens que viajam em bipes", {
    "Antigamente não existia celular nem internet. Para mandar uma notícia para longe, era preciso escrever uma carta e esperar dias.",
    "Então inventaram o telégrafo: um fio bem comprido que levava sinais curtos e longos. Cada letra virava uma combinação de sinais: o código Morse.",
    "As mensagens passaram a chegar em minutos! O Bipzinho e eu conversamos de um jeito parecido, com bipes curtos e bipões. É o nosso Código Bip!"}}};
const int N_HISTORIAS = sizeof(HISTORIAS) / sizeof(HISTORIAS[0]);
int historiaAtual = 0, parteAtual = 0, proximaHistoria = 0;

void contarHistoria() {
  historiaAtual = proximaHistoria; proximaHistoria = (proximaHistoria + 1) % N_HISTORIAS;
  parteAtual = 0;
  emocao("feliz", 3000);
  falar(String("Vou contar a história: ") + HISTORIAS[historiaAtual].titulo + ". " + HISTORIAS[historiaAtual].partes[0]);
  depois(ACAO_HISTORIA_PERGUNTA);
}
void continuarHistoria() {
  parteAtual++;
  emocao(parteAtual == 2 ? "feliz" : "pensando", 4000);
  falar(HISTORIAS[historiaAtual].partes[parteAtual]);
  depois(parteAtual < 2 ? ACAO_HISTORIA_PERGUNTA : ACAO_FIM_HISTORIA);
}

// ---- Convite: o que vamos fazer? ----
void convidar(bool primeiraVez) {
  if (etapaJogo != JOGO_PARADO || progRodando) return;   // nao interrompe jogo nem programa
  nOpcoes = 0;
  opcao("historia", "História");
  opcao("curiosidade", "Curiosidade");
  opcao("jogo", MODO_SALA ? "Jogo das contas" : "Jogo das palmas");
  opcao("binario", "Números binários");
  if (bipzinhoNaBase()) { opcao("bz_conta", "Contas com o Bipzinho"); opcao("bz_morse", "Código Bip"); }
  else opcao("desafio", "Desafio");
  opcao("nao", "Agora não");
  emocao("feliz");
  falar(primeiraVez ? "Quer ouvir uma história, uma curiosidade ou jogar comigo? Escolha na minha tela!"
                    : "O que vamos fazer agora? Escolha na minha tela!");
  pedirOpcoes(CTX_CONVITE, TEMPO_RESPOSTA);
}
void perguntarMais() {
  if (!pessoaPresente && millis() - ultimaInteracao > 20000) return;   // ninguem por perto: nao insiste
  falar("Quer mais?");
  pedirSimNao(CTX_MAIS);
}

// ---- Contas com o Bipzinho: o Bip pergunta, o Bipzinho responde em bipes ----
int bzA = 0, bzB = 0, bzCerto = 0, bzDado = 0;
bool bzSoma = true;
int bzEsperando = 0;               // 1 = conta, 2 = Codigo Bip
unsigned long bzAte = 0;
const char* PALAVRAS_BIP[] = {"OI", "SOL", "LUA", "BIP", "PAZ", "MAR", "RIO", "UVA", "BOLA", "GATO", "AMOR", "FLOR", "DADO", "PIPA", "SAPO"};
const int N_PALAVRAS = sizeof(PALAVRAS_BIP) / sizeof(PALAVRAS_BIP[0]);
int morseCerta = 0, morseOpcaoCerta = 0;

String contaTexto() { return String(bzA) + (bzSoma ? " mais " : " menos ") + bzB; }

bool conferirBipzinho() {
  if (bipzinhoNaBase()) return true;
  emocao("triste", 2500);
  falar(k10Cliente >= 0 ? "O Bipzinho está ocupado lendo cartões. Coloque ele sentadinho na base!"
                        : "O Bipzinho não está conectado. Ligue ele e coloque na base!");
  return false;
}
void bzConta() {
  if (!conferirBipzinho()) return;
  bzSoma = random(3) != 0;
  if (bzSoma) { bzA = random(1, 6); bzB = random(1, 10 - bzA); bzCerto = bzA + bzB; }
  else { bzA = random(3, 10); bzB = random(1, bzA); bzCerto = bzA - bzB; }
  bzDado = bzCerto;
  if (random(100) < CHANCE_ERRO_BIPZINHO) {           // erro de proposito: 1 ou 2 a mais ou a menos
    int d = (random(2) ? 1 : -1) * (random(3) == 0 ? 2 : 1);
    bzDado = constrain(bzCerto + d, 1, 10);
    if (bzDado == bzCerto) bzDado = bzCerto + 1;
  }
  emocao("pensando");
  falar("Bipzinho, quanto é " + contaTexto() + "? Turma, contem os bips junto!");
  depois(ACAO_BZ_ENVIAR_CONTA);
}
void bzJulgar(bool turmaDisseCerto, bool semResposta) {
  bool certo = (bzDado == bzCerto);
  String conta = contaTexto() + " é " + bzCerto;
  if (semResposta) falar("Vamos conferir: " + conta + ". O Bipzinho deu " + bzDado + (certo ? " bips. Ele acertou!" : " bips. Ele errou!"));
  else if (turmaDisseCerto == certo) {
    emocao("feliz", 3500); som("risada");
    falar(String("Isso mesmo! ") + conta + (certo ? ". O Bipzinho acertou!" : String(", e ele deu ") + bzDado + " bips. Ele errou! Vocês são ótimos fiscais!"));
  } else {
    emocao("pensando", 3500);
    falar("Hmm, vamos conferir juntos: " + conta + ", e o Bipzinho deu " + bzDado + (certo ? " bips. Então ele acertou!" : " bips. Então ele errou!"));
  }
  paraBipzinho(String("{\"t\":\"bz\",\"acao\":\"emo\",\"v\":\"") + (certo ? "feliz" : "triste") + "\"}");
  depois(ACAO_OUTRA_CONTA);
}
void bzMorse() {
  if (!conferirBipzinho()) return;
  morseCerta = random(N_PALAVRAS);
  int outras[2];
  for (int k = 0; k < 2; k++) {
    do { outras[k] = random(N_PALAVRAS); } while (outras[k] == morseCerta || (k == 1 && outras[1] == outras[0]));
  }
  morseOpcaoCerta = random(3);
  nOpcoes = 0;
  for (int i = 0, k = 0; i < 3; i++) {
    const char* p = (i == morseOpcaoCerta) ? PALAVRAS_BIP[morseCerta] : PALAVRAS_BIP[outras[k++]];
    opcoes[nOpcoes] = p; rotulos[nOpcoes] = p; nOpcoes++;
  }
  emocao("feliz");
  falar("O Bipzinho vai dizer uma palavra em Código Bip. Peguem a tabela! Bip curto é ponto, bipão é traço.");
  depois(ACAO_BZ_ENVIAR_MORSE);
}
// ======================= MODULO DE BINARIO (3o ao 5o ano) =======================
// 1) Desafio binario: o Bipzinho bipa um numero (bipao = 1, bip curto = 0) e a turma converte; ou a turma monta o numero nos cartoes
// 2) Cartoes magicos: o Bip adivinha o numero pensado (de 1 a 31) com 5 cartoes
// 3) Eu adivinho seu numero: busca binaria de 1 a 100
// 4) Adivinhem o meu numero: a turma chuta, o Bip diz maior ou menor
void binFinal();
void escolher(const String& k);
int nivelBin = 1;              // 1 = 3 cartoes (0 a 7), 2 = 4 cartoes (0 a 15), 3 = 5 cartoes (0 a 31). Fica salvo
int binAlvo = 0, binPergunta = 0, binAcertos = 0;
bool binExplicado = false;
bool equipes = false;
int pontos[2] = {0, 0}, vez = 0;
const int BIN_PERGUNTAS = 4;
int magicoCartao = 0, magicoSoma = 0;
int advLo = 1, advHi = 100, advChute = 0, advTentativas = 0, advSegredo = 0;
const char* NOME_EQUIPE[2] = {"Equipe Azul", "Equipe Laranja"};

int binCartoes() { return nivelBin + 2; }
String binBits(int valor, int n) { String b; for (int i = n - 1; i >= 0; i--) b += ((valor >> i) & 1) ? '1' : '0'; return b; }
String binFalado(const String& b) { String f; for (unsigned i = 0; i < b.length(); i++) { if (i) f += ", "; f += (b[i] == '1') ? "um" : "zero"; } return f; }
String binSoma(int valor) {          // "16 mais 4 mais 2 dá 22"
  String s; int n = 0;
  for (int i = 4; i >= 0; i--) if ((valor >> i) & 1) { if (n++) s += " mais "; s += String(1 << i); }
  if (n == 0) return "Nenhum cartão virado: zero!";
  if (n == 1) return s + ", só um cartão.";
  return s + " dá " + String(valor) + ".";
}
void binMostrar(const String& bits) { String m = String("{\"t\":\"bin\",\"bits\":\"") + bits + "\"}"; ws.broadcastTXT(m); }
void binEsconder() { ws.broadcastTXT("{\"t\":\"bin\",\"fim\":1}"); }
void placar() {
  if (!equipes) return;
  String m = String("{\"t\":\"placar\",\"a\":") + pontos[0] + ",\"b\":" + pontos[1] + ",\"vez\":\"" + (vez == 0 ? "a" : "b") + "\"}";
  ws.broadcastTXT(m);
}
void salvarNivel() { prefs.putInt("nivelBin", nivelBin); }
void pedirTeclado(Contexto c, unsigned long ms) { pedirResposta(c, "\"tipo\":\"teclado\",\"max\":3", ms); }

void binMenu() {
  nOpcoes = 0;
  opcao("bin_desafio", "Desafio binário");
  opcao("bin_magico", "Cartões mágicos");
  opcao("bin_eu", "Eu adivinho seu número");
  opcao("bin_voces", "Adivinhem o meu número");
  opcao("nao", "Agora não");
  emocao("feliz");
  falar("Vamos brincar com números binários! Escolha na tela.");
  pedirOpcoes(CTX_BIN_MENU, TEMPO_RESPOSTA);
}

// ---- 1) Desafio binario ----
void binComecar(bool comEquipes) {
  equipes = comEquipes; pontos[0] = pontos[1] = 0; vez = 0;
  binPergunta = 0; binAcertos = 0;
  if (equipes) placar();
  if (!binExplicado) {
    binExplicado = true;
    binMostrar(binBits((1 << binCartoes()) - 1, binCartoes()));
    emocao("feliz");
    String casas = binCartoes() == 3 ? "4, 2 e 1" : binCartoes() == 4 ? "8, 4, 2 e 1" : "16, 8, 4, 2 e 1";
    falar("No binário, cada cartão vale o dobro do vizinho: " + casas + ". Cartão virado para cima é um, para baixo é zero. Para saber o número, é só somar os pontinhos dos cartões virados para cima!");
  } else falar(String("Desafio binário, nível ") + nivelBin + "!");
  depois(ACAO_BIN_PROXIMA);
}
void binProxima() {
  binEsconder();
  if (binPergunta >= BIN_PERGUNTAS) { binFinal(); return; }
  binPergunta++;
  int n = binCartoes();
  binAlvo = random(1, 1 << n);
  String quem = equipes ? String(NOME_EQUIPE[vez]) + ", é a sua vez! " : String("");
  bool bipar = (binPergunta % 2 == 1);              // perguntas impares: o Bipzinho manda; pares: a turma monta
  if (bipar) {
    if (bipzinhoNaBase()) {
      emocao("pensando");
      falar(String("Pergunta ") + binPergunta + ". " + quem + "Bipzinho, mande um número em binário! Bipão é um, bip curto é zero.");
      depois(ACAO_BIN_ENVIAR);
    } else {                                         // sem o Bipzinho: o Bip mostra e fala os uns e zeros
      String b = binBits(binAlvo, n);
      binMostrar(b);
      falar(String("Pergunta ") + binPergunta + ". " + quem + "Este número em binário é: " + binFalado(b) + ". Quanto ele vale?");
      pedirTeclado(CTX_BIN_RESP, 40000);
    }
  } else {
    emocao("pensando");
    falar(String("Pergunta ") + binPergunta + ". " + quem + "Montem o número " + binAlvo + " virando os cartões. Depois toquem em OK!");
    pedirResposta(CTX_BIN_MONTAR, String("\"tipo\":\"bin\",\"n\":") + n, 45000);
  }
}
void binConferir(int valor, bool semResposta) {
  bool certo = !semResposta && valor == binAlvo;
  binMostrar(binBits(binAlvo, binCartoes()));      // mostra a resposta certa nos cartoes
  if (certo) {
    binAcertos++; if (equipes) pontos[vez]++;
    emocao("feliz", 3000); som("risada");
    falar(String("Isso! ") + binSoma(binAlvo));
  } else {
    emocao("pensando", 3000);
    falar(String(semResposta ? "O tempo acabou. " : String("Hmm, vocês responderam ") + valor + ". ") + "Vejam os cartões: " + binSoma(binAlvo));
  }
  if (equipes) { vez = 1 - vez; placar(); }
  depois(ACAO_BIN_PROXIMA);
}
void binFinal() {
  String fala;
  if (equipes) {
    fala = String("Fim do desafio! Azul ") + pontos[0] + ", Laranja " + pontos[1] + ". ";
    fala += pontos[0] == pontos[1] ? "Empate! As duas equipes pensam em binário!" : String(NOME_EQUIPE[pontos[0] > pontos[1] ? 0 : 1]) + " venceu!";
    emocao("apaixonado", 5000); som("musica");
  } else {
    fala = String("Vocês acertaram ") + binAcertos + " de " + BIN_PERGUNTAS + "! ";
    emocao(binAcertos >= 3 ? "apaixonado" : "feliz", 4000);
    if (binAcertos == BIN_PERGUNTAS) som("musica");
  }
  if (binAcertos >= 3 && nivelBin < 3) { nivelBin++; salvarNivel(); fala += String(" Agora vamos usar ") + binCartoes() + " cartões!"; }
  else if (binAcertos <= 1 && nivelBin > 1) { nivelBin--; salvarNivel(); fala += " Vamos treinar com menos cartões."; }
  falar(fala);
  if (equipes) { ws.broadcastTXT("{\"t\":\"placar\",\"fim\":1}"); equipes = false; }
  depois(ACAO_PERGUNTAR_MAIS);
}

// ---- 2) Cartoes magicos ----
void magicoComecar() {
  magicoCartao = 0; magicoSoma = 0;
  emocao("pensando");
  falar("Pense num número de 1 a 31 e não conte para ninguém! Vou mostrar 5 cartões. Diga se o seu número está em cada um.");
  depois(ACAO_MAGICO_CARTAO);
}
void magicoMostrarCartao() {
  String nums;
  for (int v = 1; v <= 31; v++) if ((v >> magicoCartao) & 1) { if (nums.length()) nums += " "; nums += String(v); }
  String m = String("{\"t\":\"magico\",\"titulo\":\"Cartão ") + (magicoCartao + 1) + "\",\"nums\":\"" + nums + "\"}";
  ws.broadcastTXT(m);
  falar(magicoCartao == 0 ? "Seu número está neste cartão?" : "E neste?");
  pedirResposta(CTX_MAGICO, "\"tipo\":\"sn\"", 40000);
}
void magicoRevelar() {
  ws.broadcastTXT("{\"t\":\"magico\",\"fim\":1}");
  if (magicoSoma == 0) { emocao("pensando", 3000); falar("Hmm, ele não apareceu em nenhum cartão... O número precisa ser de 1 a 31. Vamos de novo outra hora!"); depois(ACAO_PERGUNTAR_MAIS); return; }
  emocao("surpreso", 2500); som("risada");
  falar(String("Já sei! Seu número é ") + magicoSoma + "!");
  depois(ACAO_MAGICO_EXPLICAR);
}

// ---- 3) Eu adivinho seu numero (busca binaria) ----
void euAdivinhoComecar() {
  advLo = 1; advHi = 100; advTentativas = 0;
  emocao("pensando");
  falar("Pense num número de 1 a 100. Eu vou adivinhar! Me diga se o seu número é maior ou menor.");
  depois(ACAO_ADV_CHUTAR);
}
void euAdivinhoChutar() {
  if (advLo > advHi) { emocao("pensando", 3000); falar("Hmm, acho que alguém se confundiu nas respostas. Vamos tentar outra hora!"); depois(ACAO_PERGUNTAR_MAIS); return; }
  advChute = (advLo + advHi) / 2; advTentativas++;
  falar(String("É ") + advChute + "?");
  nOpcoes = 0; opcao("maior", "É maior"); opcao("menor", "É menor"); opcao("acertou", "Acertou!");
  pedirOpcoes(CTX_ADIVINHA_BIP, 40000);
}

// ---- 4) Adivinhem o meu numero ----
void voceAdivinhaComecar() {
  advSegredo = random(1, 101); advTentativas = 0;
  emocao("feliz");
  falar("Pensei num número de 1 a 100. Adivinhem! Digitem um palpite e eu digo se é maior ou menor.");
  pedirTeclado(CTX_ADIVINHA_TURMA, 60000);
}

// ---- respostas do modulo ----
void binResponder(Contexto c, const String& v) {
  if (c == CTX_BIN_MENU) {
    int i = v.toInt(); String k = (i >= 0 && i < nOpcoes) ? opcoes[i] : String("nao");
    if (k == "bin_desafio") { falar("Vamos jogar em equipes? Azul contra Laranja!"); pedirSimNao(CTX_EQUIPES); }
    else if (k == "bin_magico") magicoComecar();
    else if (k == "bin_eu") euAdivinhoComecar();
    else if (k == "bin_voces") voceAdivinhaComecar();
    else escolher("nao");
  }
  else if (c == CTX_EQUIPES) binComecar(v == "sim");
  else if (c == CTX_BIN_RESP || c == CTX_BIN_MONTAR) binConferir(v.toInt(), false);
  else if (c == CTX_MAGICO) {
    if (v == "sim") magicoSoma += (1 << magicoCartao);
    magicoCartao++;
    if (magicoCartao < 5) magicoMostrarCartao(); else magicoRevelar();
  }
  else if (c == CTX_ADIVINHA_BIP) {
    int i = v.toInt(); String k = (i >= 0 && i < nOpcoes) ? opcoes[i] : String("");
    if (k == "acertou") {
      emocao("feliz", 4000); som("risada");
      falar(String("Acertei em ") + advTentativas + (advTentativas == 1 ? " tentativa! " : " tentativas! ") +
            "Meu truque: sempre chuto no meio do que sobrou, e a cada resposta corto as chances pela metade. Isso se chama busca binária! Com 7 perguntas eu acho qualquer número de 1 a 100.");
      depois(ACAO_PERGUNTAR_MAIS);
    } else {
      if (k == "maior") advLo = advChute + 1; else if (k == "menor") advHi = advChute - 1;
      euAdivinhoChutar();
    }
  }
  else if (c == CTX_ADIVINHA_TURMA) {
    int n = v.toInt(); advTentativas++;
    if (n == advSegredo) {
      emocao("apaixonado", 4000); som("musica");
      String f = String("Acertaram! Era ") + advSegredo + ", em " + advTentativas + (advTentativas == 1 ? " tentativa. " : " tentativas. ");
      f += advTentativas <= 7 ? "Vocês usaram uma ótima estratégia!" : "Dica: chutem sempre no meio do que sobrou. Assim dá para acertar em até 7 tentativas!";
      falar(f);
      depois(ACAO_PERGUNTAR_MAIS);
    } else if (advTentativas >= 12) {
      emocao("feliz", 3000);
      falar(String("Era ") + advSegredo + "! Dica para a próxima: chutem no meio. Primeiro 50, depois 25 ou 75, e assim por diante.");
      depois(ACAO_PERGUNTAR_MAIS);
    } else {
      emocao(n < advSegredo ? "surpreso" : "pensando", 1500);
      falar(String(n) + (n < advSegredo ? "? É maior!" : "? É menor!"));
      pedirTeclado(CTX_ADIVINHA_TURMA, 60000);
    }
  }
}
void binSemResposta(Contexto c) {
  if (c == CTX_BIN_RESP || c == CTX_BIN_MONTAR) binConferir(0, true);
  else if (c == CTX_MAGICO) { ws.broadcastTXT("{\"t\":\"magico\",\"fim\":1}"); emocao("neutro"); }
  else if (c == CTX_ADIVINHA_TURMA) { falar(String("Ninguém chutou... Meu número era ") + advSegredo + "!"); }
  else if (c == CTX_EQUIPES) binComecar(false);
}

void bzTerminou() {          // o Bipzinho avisou que terminou de bipar (ou demorou demais)
  int e = bzEsperando; bzEsperando = 0;
  if (e == 1) {
    falar(String("O Bipzinho deu ") + bzDado + (bzDado == 1 ? " bip" : " bips") + ". Turma, ele acertou?");
    pedirSimNao(CTX_JUIZ);
  } else if (e == 2) {
    falar("Que palavra ele disse? Escolha na minha tela!");
    pedirOpcoes(CTX_MORSE, 30000);
  } else if (e == 3) {
    binMostrar(binBits(binAlvo, binCartoes()));
    falar("Os cartões virados para cima são os uns. Quanto vale esse número?");
    pedirTeclado(CTX_BIN_RESP, 40000);
  }
}

// ---- O que fazer com cada escolha ----
void escolher(const String& k) {
  if (k == "historia") contarHistoria();
  else if (k == "curiosidade") curiosidade();
  else if (k == "desafio") desafio();
  else if (k == "jogo") jogoPalmas();
  else if (k == "bz_conta") bzConta();
  else if (k == "bz_morse") bzMorse();
  else if (k == "binario") binMenu();
  else { emocao("feliz", 2500); falar("Tudo bem! Se quiser, é só tocar na minha tela."); }
}

void aoResponder(const String& v) {
  Contexto c = ctx;
  fecharResposta();
  interagiu();
  if (c >= CTX_BIN_MENU) { binResponder(c, v); return; }
  if (c == CTX_CONVITE) { int i = v.toInt(); escolher((i >= 0 && i < nOpcoes) ? opcoes[i] : String("nao")); }
  else if (c == CTX_MAIS) { if (v == "sim") convidar(false); else escolher("nao"); }
  else if (c == CTX_HISTORIA) { if (v == "sim") continuarHistoria(); else { falar("Tudo bem, a gente termina outro dia!"); } }
  else if (c == CTX_JOGO) { palmasContadas = v.toInt(); conferirResposta(); }
  else if (c == CTX_JUIZ) bzJulgar(v == "sim", false);
  else if (c == CTX_OUTRA_CONTA) { if (v == "sim") bzConta(); else perguntarMais(); }
  else if (c == CTX_MORSE) {
    int i = v.toInt();
    const char* palavra = PALAVRAS_BIP[morseCerta];
    if (i == morseOpcaoCerta) { emocao("feliz", 3500); som("risada"); falar(String("Acertou! Ele disse ") + palavra + ". Vocês decifraram o Código Bip!"); }
    else { emocao("pensando", 3000); falar(String("Quase! Ele disse ") + palavra + ". Confiram na tabela!"); }
    paraBipzinho(String("{\"t\":\"bz\",\"acao\":\"emo\",\"v\":\"") + (i == morseOpcaoCerta ? "feliz" : "pensando") + "\"}");
    depois(ACAO_PERGUNTAR_MAIS);
  }
  else if (c == CTX_PALMA) palmaRecebida = true;
}

void semResposta() {        // o tempo dos botoes acabou
  Contexto c = ctx;
  fecharResposta();
  if (c >= CTX_BIN_MENU) { binSemResposta(c); return; }
  if (c == CTX_JOGO) { palmasContadas = 0; conferirResposta(); }
  else if (c == CTX_JUIZ) bzJulgar(false, true);
  else if (c == CTX_MORSE) { falar(String("O Bipzinho disse ") + PALAVRAS_BIP[morseCerta] + "!"); }
  else if (c == CTX_CONVITE || c == CTX_MAIS || c == CTX_HISTORIA) emocao("neutro");   // ninguem respondeu: fica quietinho
}

void fazerAcao(int a) {
  if (a == ACAO_CONVIDAR_PRIMEIRA) convidar(true);
  else if (a == ACAO_PERGUNTAR_MAIS) perguntarMais();
  else if (a == ACAO_HISTORIA_PERGUNTA) { falar("Quer saber o que aconteceu depois?"); pedirSimNao(CTX_HISTORIA); }
  else if (a == ACAO_FIM_HISTORIA) {
    if (historiaAtual == 3 && bipzinhoNaBase()) { falar("Quer tentar decifrar uma palavra em Código Bip?"); nOpcoes = 0; opcao("bz_morse", "Sim!"); opcao("nao", "Agora não"); pedirOpcoes(CTX_CONVITE, TEMPO_RESPOSTA); }
    else perguntarMais();
  }
  else if (a == ACAO_BZ_ENVIAR_CONTA) {
    paraBipzinho(String("{\"t\":\"bz\",\"acao\":\"conta\",\"n\":") + bzDado + "}");
    bzEsperando = 1; bzAte = millis() + 4000 + bzDado * 900;
  }
  else if (a == ACAO_BZ_ENVIAR_MORSE) {
    paraBipzinho(String("{\"t\":\"bz\",\"acao\":\"morse\",\"v\":\"") + PALAVRAS_BIP[morseCerta] + "\"}");
    bzEsperando = 2; bzAte = millis() + 30000;
  }
  else if (a == ACAO_OUTRA_CONTA) { falar("Outra conta?"); pedirSimNao(CTX_OUTRA_CONTA); }
  else if (a == ACAO_BIN_PROXIMA) binProxima();
  else if (a == ACAO_BIN_ENVIAR) {
    paraBipzinho(String("{\"t\":\"bz\",\"acao\":\"bin\",\"v\":\"") + binBits(binAlvo, binCartoes()) + "\"}");
    bzEsperando = 3; bzAte = millis() + 5000 + binCartoes() * 1500;
  }
  else if (a == ACAO_MAGICO_CARTAO) magicoMostrarCartao();
  else if (a == ACAO_MAGICO_EXPLICAR) {
    falar("Como eu sei? O primeiro número de cada cartão é 1, 2, 4, 8 e 16. Somei os primeiros dos cartões em que vocês disseram sim: " + binSoma(magicoSoma) + " Cada cartão é uma casa do binário!");
    depois(ACAO_PERGUNTAR_MAIS);
  }
  else if (a == ACAO_ADV_CHUTAR) euAdivinhoChutar();
}

void atualizarConversa() {
  unsigned long t = millis();
  if (acaoPendente && t > falandoAte + 500) { int a = acaoPendente; acaoPendente = 0; fazerAcao(a); }
  if (bzEsperando && t > bzAte) bzTerminou();
  if (ctx != CTX_NADA && ctx != CTX_PALMA && t > respAte) semResposta();
  // resposta em numero pelo botao azul: 2,5 s depois do ultimo aperto
  if (ctx == CTX_JOGO && contaAzul > 0 && t - ultimoAzul > 2500) { String n(contaAzul); contaAzul = 0; aoResponder(n); }
}

// ---- Botoes fisicos ----
void apertou(int qual) {    // 0 verde, 1 vermelho, 2 azul
  interagiu();
  if (estado == DORMINDO) { acordar(false); return; }
  if (ctx == CTX_PALMA) { aoResponder("palma"); return; }
  if (ctx == CTX_JOGO) {
    if (qual == 2) { contaAzul++; ultimoAzul = millis(); mostrarTexto(String("Resposta: ") + contaAzul); }
    else if (qual == 0 && contaAzul > 0) { String n(contaAzul); contaAzul = 0; aoResponder(n); }
    else if (qual == 1) { contaAzul = 0; mostrarTexto("Resposta: 0"); }
    return;
  }
  if (ctx == CTX_CONVITE || ctx == CTX_MORSE) {         // azul passa pelas opcoes, verde escolhe, vermelho = agora nao
    if (qual == 2) { opcaoMarcada = (opcaoMarcada + 1) % nOpcoes; mostrarTexto(String("> ") + rotulos[opcaoMarcada]); falar(rotulos[opcaoMarcada]); }
    else if (qual == 0) aoResponder(String(opcaoMarcada));
    else { fecharResposta(); escolher("nao"); }
    return;
  }
  if (ctx != CTX_NADA) { aoResponder(qual == 0 ? "sim" : "nao"); return; }
  if (progRodando) { if (qual == 1) progParar(); return; }
  if (etapaJogo != JOGO_PARADO) { if (qual == 1) { pararJogo(); falar("Tudo bem, paramos o jogo."); } return; }
  if (qual == 0) convidar(false);                       // sem pergunta: verde = vamos conversar
  else if (qual == 2) curiosidade();
}
void lerBotoes() {
  if (!USAR_BOTOES) return;
  static bool antes[3] = {true, true, true};
  static unsigned long quando[3] = {0, 0, 0};
  const int pinos[3] = {PIN_BOTAO_VERDE, PIN_BOTAO_VERMELHO, PIN_BOTAO_AZUL};
  for (int i = 0; i < 3; i++) {
    bool agora = digitalRead(pinos[i]);        // solto = HIGH, apertado = LOW
    if (agora != antes[i] && millis() - quando[i] > 60) {
      quando[i] = millis(); antes[i] = agora;
      if (!agora) apertou(i);
    }
  }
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
      if (contaMuitoPerto >= 3 && t > esperaPerto && !progRodando) {
        esperaPerto = t + 8000;
        emocao("surpreso", 2000);
        falar("Opa! Muito perto!");
        ANIM(ANIM_NAO);
      }
    }
  }

  if (somDetectado && (!USAR_SOM || MODO_SALA || etapaJogo != JOGO_PARADO || progRodando)) somDetectado = false;   // no jogo e nos cartoes, quem conta e o atualizarJogo / progAtualizar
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

  if (USAR_IR && digitalRead(PIN_IR) == LOW && t > esperaCarinho && !progRodando) {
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
  if (progRodando) return;   // executando cartoes: nada de puxar assunto ou cochilar

  if (respostaEm && t > respostaEm) { respostaEm = 0; emocao("feliz", 3500); falar(respostaPendente); depois(ACAO_PERGUNTAR_MAIS); }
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
  if (pessoaPresente && estado != DORMINDO && !respostaEm && etapaJogo == JOGO_PARADO && !animAtual && ctx == CTX_NADA && t > proximaConversa) {
    if (proximaConversa && ctx == CTX_NADA && !acaoPendente && !bzEsperando) convidar(false);   // a primeira vez so agenda
    proximaConversa = t + random(CONVERSA_MIN, CONVERSA_MAX);
  }
  if (!pessoaPresente) proximaConversa = 0;

  // tiques de quando esta sozinho
  if (etapaJogo == JOGO_PARADO && ctx == CTX_NADA && !acaoPendente && t > proximoTique) {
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

// ======================= CARTOES DE PROGRAMACAO (leitor K10) =======================
// A K10 le os cartoes e manda "prog:INICIO;E:FELIZ;F:2;...;FIM" (INICIO e FIM sao opcionais).
// O Bip confere o programa, executa passo a passo e avisa a K10: {"t":"prog","passo":3,"total":8}
const char* FALAS_CARTOES[9] = {
  "", "Oi!", "Bom dia, turma!", "Eu sou o Bip!", "Vamos brincar?", "Parabéns!", "Tchau!",
  "Eu adoro aprender com vocês!",   // fala livre 7: troque pela frase que a turma escreveu no cartao
  "Programar é muito divertido!"    // fala livre 8
};
const float LADO_ESQUERDA = 1.0;   // "esquerda" = esquerda do Bip (direita de quem olha). Troque para -1.0 se preferir
const int PROG_MAX = 40;
String progCod[PROG_MAX];
int progPulo[PROG_MAX];
int progN = 0, progPc = 0, progPassos = 0;
unsigned long progEsperaAte = 0;
int pilhaInicio[6], pilhaFalta[6], pilhaN = 0;
bool progOuvindo = false;
int progSeOuvindo = -1;
unsigned long ouvirDesde = 0, ouvirAte = 0;

void progAvisar(const String& extra) { String m = String("{\"t\":\"prog\",") + extra + "}"; ws.broadcastTXT(m); }

void progErro(const String& msg) {
  progRodando = false; progOuvindo = false;
  emocao("pensando", 4000);
  falar("Hmm... " + msg);
  progAvisar(String("\"erro\":\"") + msg + "\"");
}

void progParar() {
  if (!progRodando) return;
  progRodando = false; progOuvindo = false;
  emocao("neutro");
  progAvisar("\"parou\":1");
}

bool cartaoValido(const String& c) {
  static const char* VALIDOS[] = {"E:NEUTRO", "E:FELIZ", "E:TRISTE", "E:SURPRESO", "E:BRAVO", "E:SONO", "E:APAIXONADO", "E:PENSANDO",
    "F:1", "F:2", "F:3", "F:4", "F:5", "F:6", "F:7", "F:8", "S:RISADA", "S:TRISTE", "S:MUSICA", "S:BIPS",
    "O:ESQ", "O:DIR", "O:CIMA", "O:BAIXO", "O:CENTRO", "C:ESPERA1", "C:ESPERA2", "C:ESPERA3",
    "C:REPETE2", "C:REPETE3", "C:FIMREPETE", "SE:PERTO", "SE:PALMA", "SE:SENAO", "SE:FIM",
    "M:FRENTE", "M:TRAS", "M:ESQ", "M:DIR", "M:SIM", "M:NAO", "M:DANCA", "M:GIRA"};
  for (const char* v : VALIDOS) if (c == v) return true;
  return false;
}

// Confere o programa e calcula os "pulos" do repetir e do SE. Devolve "" se estiver certo.
String progMontar(const String& texto) {
  progN = 0;
  int ini = 0;
  while (ini <= (int)texto.length()) {
    int fim = texto.indexOf(';', ini);
    if (fim < 0) fim = texto.length();
    String c = texto.substring(ini, fim); c.trim();
    ini = fim + 1;
    if (c.length() == 0 || c == "INICIO" || c == "FIM") continue;
    if (!cartaoValido(c)) return "não conheço o cartão " + c + ".";
    if (progN >= PROG_MAX) return "o programa tem cartões demais.";
    progCod[progN] = c; progPulo[progN] = -1; progN++;
  }
  if (progN == 0) return "o programa está vazio.";
  int pilha[8], tipo[8], n = 0;   // tipo: 1 = repetir, 2 = SE, 3 = SENAO
  for (int i = 0; i < progN; i++) {
    const String& c = progCod[i];
    if (c.startsWith("C:REPETE")) { if (n >= 8) return "tem blocos demais um dentro do outro."; pilha[n] = i; tipo[n++] = 1; }
    else if (c == "C:FIMREPETE") {
      if (n == 0 || tipo[n - 1] != 1) return "tem um cartão FIM DO REPETIR sem o REPETIR.";
      n--; progPulo[pilha[n]] = i; progPulo[i] = pilha[n];
    }
    else if (c == "SE:PERTO" || c == "SE:PALMA") { if (n >= 8) return "tem blocos demais um dentro do outro."; pilha[n] = i; tipo[n++] = 2; }
    else if (c == "SE:SENAO") {
      if (n == 0 || tipo[n - 1] != 2) return "tem um cartão SENÃO sem o SE.";
      progPulo[pilha[n - 1]] = i; pilha[n - 1] = i; tipo[n - 1] = 3;
    }
    else if (c == "SE:FIM") {
      if (n == 0 || tipo[n - 1] == 1) return "tem um cartão FIM DO SE sem o SE.";
      n--; progPulo[pilha[n]] = i;
    }
  }
  if (n > 0) return tipo[n - 1] == 1 ? "falta o cartão FIM DO REPETIR." : "falta o cartão FIM DO SE.";
  return "";
}

void progComecar(const String& texto) {
  String erro = progMontar(texto);
  if (estado == DORMINDO) acordar(false);
  pararJogo();
  interagiu();
  if (erro.length()) { progErro(erro); return; }
  progRodando = true; progOuvindo = false;
  progPc = 0; progPassos = 0; pilhaN = 0;
  emocao("feliz", 1500);
  falar("Recebi um programa com " + String(progN) + (progN == 1 ? " cartão!" : " cartões!"));
  progEsperaAte = falandoAte;
  progAvisar(String("\"inicio\":1,\"total\":") + progN);
}

void progTerminar() {
  progRodando = false;
  emocao("feliz", 3000);
  falar("Pronto! Terminei o programa.");
  progAvisar("\"fim\":1");
}

void progPasso() {
  if (progPc >= progN) { progTerminar(); return; }
  if (++progPassos > 300) { progErro("o programa ficou longo demais."); return; }
  int pc = progPc++;
  const String& c = progCod[pc];
  progAvisar(String("\"passo\":") + (pc + 1) + ",\"total\":" + progN);
  unsigned long espera = 300;

  if (c.startsWith("E:")) { String e = c.substring(2); e.toLowerCase(); emocao(e.c_str()); espera = 1200; }
  else if (c.startsWith("F:")) { falar(FALAS_CARTOES[c.substring(2).toInt()]); espera = falandoAte - millis() + 300; }
  else if (c == "S:BIPS") { transmitir("{\"t\":\"som\",\"v\":\"bips\",\"n\":3}"); espera = 2200; }
  else if (c.startsWith("S:")) { String s = c.substring(2); s.toLowerCase(); som(s.c_str()); espera = (s == "musica") ? 3500 : 2000; }
  else if (c == "O:ESQ") { olhar(LADO_ESQUERDA, 0); espera = 1000; }
  else if (c == "O:DIR") { olhar(-LADO_ESQUERDA, 0); espera = 1000; }
  else if (c == "O:CIMA") { olhar(0, -1); espera = 1000; }
  else if (c == "O:BAIXO") { olhar(0, 1); espera = 1000; }
  else if (c == "O:CENTRO") { olhar(0, 0); espera = 800; }
  else if (c.startsWith("C:ESPERA")) { espera = c.substring(8).toInt() * 1000UL; }
  else if (c.startsWith("C:REPETE")) {
    if (pilhaN < 6) { pilhaInicio[pilhaN] = pc; pilhaFalta[pilhaN] = c.substring(8).toInt(); pilhaN++; }
    espera = 0;
  }
  else if (c == "C:FIMREPETE") {
    if (pilhaN > 0 && --pilhaFalta[pilhaN - 1] > 0) progPc = pilhaInicio[pilhaN - 1] + 1;
    else if (pilhaN > 0) pilhaN--;
    espera = 0;
  }
  else if (c == "SE:PERTO") {
    bool perto = pessoaPresente || distancia < DIST_CHEGOU;
    if (!perto) progPc = progPulo[pc] + 1;    // pula para depois do SENAO (ou do FIM DO SE)
    mostrarTexto(perto ? "Tem alguém perto!" : "Não tem ninguém perto.");
    espera = 900;
  }
  else if (c == "SE:PALMA") {
    progOuvindo = true; progSeOuvindo = pc;
    ouvirDesde = millis(); ouvirAte = ouvirDesde + (MODO_SALA ? 8000 : 5000);
    palmaRecebida = false;
    if (MODO_SALA) { emocao("pensando"); mostrarTexto("Toque em PALMA!"); pedirResposta(CTX_PALMA, "\"tipo\":\"palma\"", 8000); }
    else { emocao("pensando"); mostrarTexto("Bata uma palma!"); }
    return;
  }
  else if (c == "SE:SENAO") { progPc = progPulo[pc] + 1; espera = 0; }   // chegou aqui pelo caminho do SE: pula o SENAO
  else if (c == "SE:FIM") { espera = 0; }
  // Movimento: o Bip-01 nao tem rodas, entao ele "imagina" (os cartoes de movimento sao do Mini Bip)
  else if (c == "M:FRENTE") { mostrarTexto("Vrum! Para a frente!"); olhar(0, 0.5); espera = 1500; }
  else if (c == "M:TRAS") { mostrarTexto("Bip, bip... de ré!"); olhar(0, -0.5); espera = 1500; }
  else if (c == "M:ESQ") { mostrarTexto("Virando para a esquerda!"); olhar(LADO_ESQUERDA, 0); girar(LADO_ESQUERDA > 0 ? -45 : 45); espera = 1500; }
  else if (c == "M:DIR") { mostrarTexto("Virando para a direita!"); olhar(-LADO_ESQUERDA, 0); girar(LADO_ESQUERDA > 0 ? 45 : -45); espera = 1500; }
  else if (c == "M:SIM") { falar("Sim!"); olhar(0, -0.6); espera = 1200; }
  else if (c == "M:NAO") { falar("Não!"); ANIM(ANIM_NAO); espera = 1300; }
  else if (c == "M:DANCA") { emocao("feliz"); som("musica"); ANIM(ANIM_DANCA); espera = 3500; }
  else if (c == "M:GIRA") { mostrarTexto("Dando uma volta!"); girar(90); espera = 2000; }
  progEsperaAte = millis() + espera;
}

void progAtualizar() {
  if (!progRodando) return;
  unsigned long t = millis();
  if (progOuvindo) {
    if (MODO_SALA ? palmaRecebida : (ultimoSomMs > ouvirDesde + 300)) {   // ouviu (ou tocou em) a palma: segue pelo caminho do SE
      fecharResposta();
      progOuvindo = false; emocao("surpreso", 1000); mostrarTexto("Ouvi!");
      progEsperaAte = t + 700;
    } else if (t > ouvirAte) {                      // ninguem bateu: vai para o SENAO (ou para o FIM DO SE)
      fecharResposta();
      progOuvindo = false; mostrarTexto(MODO_SALA ? "Ninguém tocou." : "Não ouvi nada.");
      progPc = progPulo[progSeOuvindo] + 1;
      progEsperaAte = t + 700;
    }
    return;
  }
  if (t >= progEsperaAte) progPasso();
}

// Comandos que chegam do tablet (texto simples) e da K10
void executar(const String& cmd) {
  Serial.println("cmd: " + cmd);
  if (cmd.startsWith("resp:")) { if (ctx != CTX_NADA) aoResponder(cmd.substring(5)); return; }
  if (cmd.startsWith("k10:")) {               // o Bipzinho conta se esta na base (rosto) ou lendo cartoes
    k10Modo = cmd.substring(4); k10Cliente = ultimoCliente;
    return;
  }
  if (cmd == "bz:fim") { if (bzEsperando) bzTerminou(); return; }
  if (cmd.startsWith("prog:")) { fecharResposta(); acaoPendente = 0; bzEsperando = 0; progComecar(cmd.substring(5)); return; }
  if (cmd == "prog?") { String m = String("{\"t\":\"ola\",\"bip\":") + NUMERO_DO_BIP + "}"; ws.broadcastTXT(m); return; }
  if (progRodando) { if (cmd == "parar") { fecharResposta(); progParar(); } return; }   // durante um programa, so o "parar" vale
  if (cmd == "toque") {
    if (estado == DORMINDO) acordar(true);
    // cada toque faz uma coisa: cocegas, curiosidade, desafio...
    if (etapaJogo != JOGO_PARADO || ctx != CTX_NADA || bzEsperando) return;   // jogo ou pergunta na tela: o toque no rosto nao atrapalha
    if (contaToques++ % 3 == 0) { emocao("feliz", 2500); falar("Hihi, faz cócegas!"); depois(ACAO_PERGUNTAR_MAIS); }
    else convidar(false);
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
  else if (cmd == "parar") { fecharResposta(); acaoPendente = 0; bzEsperando = 0; binEsconder();
    ws.broadcastTXT("{\"t\":\"magico\",\"fim\":1}"); ws.broadcastTXT("{\"t\":\"placar\",\"fim\":1}"); equipes = false; if (etapaJogo != JOGO_PARADO) { pararJogo(); emocao("neutro"); falar("Tudo bem, paramos o jogo."); } }
  else if (cmd == "nivel" || cmd.startsWith("nivel:")) {
    nivelJogo = cmd.startsWith("nivel:") ? constrain(cmd.substring(6).toInt(), 1, 3) : (nivelJogo % 3) + 1;
    emocao("feliz", 2500);
    falar(String("Jogo das palmas no nível ") + nivelJogo + (nivelJogo == 1 ? ": fácil." : nivelJogo == 2 ? ": médio." : ": difícil."));
  }
  else if (cmd == "conversar") { if (estado == DORMINDO) acordar(false); pararJogo(); fecharResposta(); convidar(false); interagiu(); }
  else if (cmd == "binario") { if (estado == DORMINDO) acordar(false); pararJogo(); fecharResposta(); binMenu(); interagiu(); }
  else if (cmd == "historia") { if (estado == DORMINDO) acordar(false); contarHistoria(); interagiu(); }
  else if (cmd == "bz_conta") { if (estado == DORMINDO) acordar(false); bzConta(); interagiu(); }
  else if (cmd == "bz_morse") { if (estado == DORMINDO) acordar(false); bzMorse(); interagiu(); }
  else if (cmd == "curiosidade") { if (estado == DORMINDO) acordar(false); curiosidade(); interagiu(); }
  else if (cmd == "acordar" || cmd == "acordou") { acordar(false); falar("Estou acordado!"); }
  else if (cmd.startsWith("falar:")) { falar(cmd.substring(6)); interagiu(); }
  else if (cmd.startsWith("emo:")) { emocao(cmd.substring(4).c_str(), 4000); }
}

void eventoWs(uint8_t num, WStype_t tipo, uint8_t* dados, size_t tam) {
  ultimoCliente = num;
  if (tipo == WStype_DISCONNECTED) {
    Serial.printf("[rede] cliente %u desconectou\n", num);
    if ((int)num == k10Cliente) { k10Cliente = -1; k10Modo = ""; }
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
  snprintf(AP_NOME, sizeof(AP_NOME), "Bip-%02d", NUMERO_DO_BIP);
  Serial.begin(115200);
  Serial.printf("\n[inicio] motivo do reinicio: %d (1=ligou, 9=queda de energia, 4 a 7=travou)\n", (int)esp_reset_reason());
  Serial2.begin(115200, SERIAL_8N1, PIN_UART_RX, PIN_UART_TX);
  randomSeed(esp_random());

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_SOM, INPUT);
  pinMode(PIN_IR, INPUT);
  if (USAR_BOTOES) { pinMode(PIN_BOTAO_VERDE, INPUT_PULLUP); pinMode(PIN_BOTAO_VERMELHO, INPUT_PULLUP); pinMode(PIN_BOTAO_AZUL, INPUT); }
  pinMode(PIN_ISD_PLAY, OUTPUT);
  pinMode(PIN_LED_CORACAO, OUTPUT);
  pinMode(PIN_LED_ANTENA, OUTPUT);
  for (int i = 0; i < 4; i++) { pinMode(PIN_PASSO[i], OUTPUT); digitalWrite(PIN_PASSO[i], LOW); }
  attachInterrupt(digitalPinToInterrupt(PIN_SOM), aoSom, SOM_ATIVO == HIGH ? RISING : FALLING);
  dht.begin();
  prefs.begin("bip", false);
  nivelBin = constrain(prefs.getInt("nivelBin", 1), 1, 3);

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
    const int CANAIS[] = {1, 6, 11};
    WiFi.softAP(AP_NOME, AP_SENHA, CANAIS[NUMERO_DO_BIP % 3], 0, 4);  // rede visivel, ate 4 aparelhos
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

  servidor.on("/", []() { servidor.sendHeader("Cache-Control", "no-store"); servidor.send(200, "text/html; charset=utf-8", ROSTO_HTML); });   // no-store: o tablet sempre pega a versao nova
  // Testes de conectividade: Android (generate_204), Apple e Windows. Respondem "tem internet".
  servidor.on("/generate_204", []() { servidor.send(204, "text/plain", ""); });
  servidor.on("/gen_204", []() { servidor.send(204, "text/plain", ""); });
  servidor.on("/hotspot-detect.html", []() { servidor.send(200, "text/html", "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>"); });
  servidor.on("/connecttest.txt", []() { servidor.send(200, "text/plain", "Microsoft Connect Test"); });
  servidor.on("/ncsi.txt", []() { servidor.send(200, "text/plain", "Microsoft NCSI"); });
  servidor.on("/leve", []() { servidor.sendHeader("Cache-Control", "no-store"); servidor.send(200, "text/html; charset=utf-8", ROSTO_LEVE_HTML); });
  servidor.onNotFound([]() { servidor.sendHeader("Location", "/"); servidor.send(302, "text/plain", ""); });
  servidor.begin();
  ws.begin();
  ws.enableHeartbeat(20000, 5000, 3);  // derruba conexoes "fantasmas" (tablet que dormiu)
  ws.onEvent(eventoWs);

  ultimaInteracao = millis();
  proximoTique = millis() + 10000;
  Serial.printf("%s pronto!\n", AP_NOME);
}

void loop() {
  if (modoAP) dns.processNextRequest();
  servidor.handleClient();
  ws.loop();
  lerSensores();
  comportamento();
  atualizarJogo();
  progAtualizar();
  atualizarConversa();
  lerBotoes();
  atualizarAnim();
  atualizarServos();
  atualizarPasso();
  atualizarLeds();
}
