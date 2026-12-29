// Tipos usados no robo_corpo. Ficam num arquivo separado porque a Arduino IDE
// cria os prototipos das funcoes no topo do sketch, antes das structs.
#pragma once

// Pose de animacao: angulo da cabeca, braco esquerdo, braco direito e tempo (ms). -1 = nao mexe
struct Pose { int cab, be, bd; int ms; };

// Pergunta do jogo das palmas: nivel (1 a 3), texto, resposta (1 a 5; 0 = repita os bips) e explicacao
struct PerguntaPalmas { int nivel; const char* pergunta; int resposta; const char* explicacao; };
