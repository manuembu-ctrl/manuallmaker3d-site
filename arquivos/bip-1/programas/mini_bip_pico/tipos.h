#pragma once
// Tipos do Mini Bip (ficam aqui porque a IDE do Arduino precisa deles antes das funcoes)

const int MANTER = -999;        // "nao mexer neste item" num passo do roteiro
const float SEM_OLHAR = 99.0;   // "nao mudar o olhar" num passo do roteiro

// Um passo de um roteiro (gesto). O que estiver como MANTER, SEM_OLHAR ou nullptr fica como esta.
struct Passo {
  int pan, tilt;          // angulo do pescoco (graus)
  int velE, velD;         // velocidade das rodas, -100 a 100
  int ms;                 // quanto tempo o passo dura
  float olhoX, olhoY;     // para onde os olhos olham (-1 a 1)
  const char* emo;        // emocao do rosto
  const char* fala;       // legenda/fala no rosto
  const char* som;        // efeito: risada, triste, musica
};
