// Tipos usados no robo_corpo. Ficam num arquivo separado porque a Arduino IDE
// cria os prototipos das funcoes no topo do sketch, antes das structs.
#pragma once

// Pose de animacao: angulo da cabeca, braco esquerdo, braco direito e tempo (ms). -1 = nao mexe
struct Pose { int cab, be, bd; int ms; };

// Pergunta do jogo das palmas: nivel (1 a 3), texto, resposta (1 a 5; 0 = repita os bips) e explicacao
struct PerguntaPalmas { int nivel; const char* pergunta; int resposta; const char* explicacao; };

// Qual pergunta o Bip esta esperando responder na tela (fica aqui para a IDE do Arduino conhecer o tipo antes das funcoes)
enum Contexto { CTX_NADA, CTX_CONVITE, CTX_MAIS, CTX_HISTORIA, CTX_JOGO, CTX_JUIZ, CTX_OUTRA_CONTA, CTX_MORSE, CTX_PALMA,
               // modulo de binario (deixe sempre no fim da lista)
               CTX_BIN_MENU, CTX_EQUIPES, CTX_BIN_RESP, CTX_BIN_MONTAR, CTX_MAGICO, CTX_ADIVINHA_BIP, CTX_ADIVINHA_TURMA };
