"""
BASE "BIP SENTADO" PARA A K10 (18650 + carregador TP4056 + chave)
==================================================================
X = largura (esquerda/direita de quem olha a tela), Y = profundidade (0 = frente, onde ficam as perninhas),
Z = altura (0 = embaixo). A base imprime DE CABECA PARA BAIXO (topo na mesa), sem suporte.
A tampa de baixo fecha tudo com 4 parafusos M2 x 8.
"""
import os
from csg import Caixa, Cilindro, uniao, malha, salvar_stl, malha_fechada
import capa_k10 as C

# capa da K10 (de baixo, ela e um retangulo)
CAPA_L = C.ext_l                 # 57,1
CAPA_E = C.PROF + C.TAMPA        # 15,1 (frente + tampa)
ENC_FOLGA = 0.4
ENC_FUNDO = 12.0                 # quanto a capa entra na base

# componentes
BAT_D, BAT_C = 19.2, 70.0        # 18650 com folga e espaco para os fios soldados
MOD_C, MOD_L = 29.6, 17.5        # TP4056
CH_L, CH_A, CH_PROF = 13.0, 8.5, 15.0   # chave (mesmo recorte do Mini Bip)

# base
L, P, H = 88.0, 46.0, 28.0
PAREDE = 2.0
Y_ENC = 12.0                     # centro do encaixe (de frente para tras)
Y_BAT = 34.0                     # centro da bateria
PERNA_L, PERNA_P, PERNA_H, PERNA_X = 18.0, 16.0, 11.0, 19.0
FUNDO = 2.0                      # espessura da tampa de baixo


def contorno(h, z0, encolher=0.0):
    corpo = Caixa(L - 2 * encolher, P - 2 * encolher, h, 6).mover(y=P / 2, z=z0 + h / 2)
    pernas = [Caixa(PERNA_L - 2 * encolher, PERNA_P + 6, h, 5).mover(x=s * PERNA_X, y=-PERNA_P / 2 + 3, z=z0 + h / 2)
              for s in (-1, 1)]
    return uniao(corpo, *pernas)


PARAF = [(-PERNA_X, -PERNA_P / 2 + 1), (PERNA_X, -PERNA_P / 2 + 1), (-L / 2 + 5, P - 5), (L / 2 - 5, P - 5)]


def base():
    # corpo: as perninhas sao mais baixas que o corpo
    corpo = Caixa(L, P, H, 6).mover(y=P / 2, z=H / 2)
    pernas = uniao(*[Caixa(PERNA_L, PERNA_P + 6, PERNA_H, 5).mover(x=s * PERNA_X, y=-PERNA_P / 2 + 3, z=PERNA_H / 2)
                     for s in (-1, 1)])
    # dedinhos na ponta das pernas (gravados)
    solido = corpo | pernas
    # vazios internos (abertos embaixo)
    vao_frente = Caixa(L - 2 * PAREDE, 22, H - ENC_FUNDO - 2).mover(y=PAREDE + 11, z=(H - ENC_FUNDO - 2) / 2 - 0.01)
    vao_bat = Caixa(BAT_C + 2, BAT_D + 1.5, BAT_D + 1).mover(y=Y_BAT, z=(BAT_D + 1) / 2 - 0.01)
    vao_pernas = uniao(*[Caixa(PERNA_L - 2 * PAREDE, PERNA_P, PERNA_H - PAREDE).mover(x=s * PERNA_X, y=-PERNA_P / 2 + 2, z=(PERNA_H - PAREDE) / 2 - 0.01)
                         for s in (-1, 1)])
    # encaixe da capa (em cima)
    enc = Caixa(CAPA_L + 2 * ENC_FOLGA, CAPA_E + 2 * ENC_FOLGA, ENC_FUNDO + 1, 1.5).mover(y=Y_ENC, z=H - ENC_FUNDO / 2 + 0.5)
    # USB-C do carregador na lateral esquerda (x negativo), rente ao fundo
    usb = Caixa(PAREDE * 4, 11, 5.5, 1).mover(x=-L / 2, y=PAREDE + 11, z=2.7)
    # chave na lateral direita
    chave = Caixa(PAREDE * 4, CH_L, CH_A).mover(x=L / 2, y=PAREDE + 11, z=9.0)
    # passagem do cabo: do vao de baixo ate atras da K10
    cabo = Cilindro(5.5, H).mover(x=15, y=Y_ENC + CAPA_E / 2 + 4.2, z=H / 2 + 2)
    # furos dos parafusos (de baixo)
    furos = uniao(*[Cilindro(1.8, 9).mover(x=x, y=y, z=4) for x, y in PARAF])
    # nome gravado em cima, atras do encaixe? (deixado liso para nao precisar de suporte)
    peca = solido - vao_frente - vao_bat - vao_pernas - enc - usb - chave - cabo - furos
    # pilares para os parafusos (dentro dos vaos)
    pilares = uniao(*[Cilindro(5.5, 10).mover(x=x, y=y, z=5) - Cilindro(1.8, 11).mover(x=x, y=y, z=5) for x, y in PARAF])
    return peca | pilares


def base_impressao():
    return base().girar("y", 180).mover(z=H)


def fundo():
    """Tampa de baixo: o carregador e a bateria ficam apoiados nela."""
    placa = contorno(FUNDO, 0)
    # trilhos do carregador (encostado na lateral esquerda, USB-C para fora)
    x0 = -L / 2 + PAREDE
    trilho_lado = Caixa(MOD_C + 1, 1.2, 1.5).mover(x=x0 + (MOD_C + 1) / 2, y=PAREDE + 11 + (MOD_L + 0.6) / 2 + 0.6, z=FUNDO + 0.75)
    trilho_lado2 = trilho_lado.mover(y=-(MOD_L + 0.6) - 1.2)
    batente = Caixa(1.2, MOD_L, 1.5).mover(x=x0 + MOD_C + 1.6, y=PAREDE + 11, z=FUNDO + 0.75)
    # berco da bateria
    bercos = []
    for sx in (-22, 22):
        b = Caixa(3, BAT_D + 1, 6).mover(x=sx, y=Y_BAT, z=FUNDO + 3)
        bercos.append(b - Cilindro(BAT_D, 6).girar("y", 90).mover(x=sx, y=Y_BAT, z=FUNDO + BAT_D / 2))
    furos = uniao(*[uniao(Cilindro(2.4, 10).mover(x=x, y=y), Cilindro(4.4, 1.2).mover(x=x, y=y, z=0.4)) for x, y in PARAF])
    # pezinhos de borracha: rebaixos de 10 mm
    return (placa | trilho_lado | trilho_lado2 | batente | uniao(*bercos)) - furos


if __name__ == "__main__":
    os.makedirs("stl_k10", exist_ok=True)
    for nome, fn in [("k10_base_bip_sentado", base_impressao), ("k10_base_fundo", fundo)]:
        v, f = malha(fn(), 0.3)
        salvar_stl(f"stl_k10/{nome}.stl", v, f, nome)
        print(nome, len(f), "triangulos, fechada:", malha_fechada(f), "tamanho:", (v.max(0) - v.min(0)).round(1))
