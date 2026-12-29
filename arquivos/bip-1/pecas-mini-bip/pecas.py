"""
MINI BIP v0.2 - pecas para impressao 3D (estilo do conceito: base quadrada, pescoco pan/tilt, moldura de tablet)
==============================================================================================================
Rode:  python pecas.py      (precisa de numpy e scikit-image)
Gera os STL na pasta stl/, ja virados na posicao de impressao (sem suporte).
Medidas em milimetros. CONFIRA AS MARCADAS COM (MEDIR).
"""
import os, sys
from csg import Caixa, Cilindro, uniao, malha, salvar_stl, malha_fechada

# ---------------- CYD (ESP32-2432S024, 2,4") ----------------
CYD_L = 74.0                 # (MEDIR) comprimento da placa
CYD_A = 43.0                 # (MEDIR) altura da placa
CYD_FRENTE_ATE_COSTAS = 6.0  # (MEDIR) do vidro ate as costas da placa
JANELA_L, JANELA_A = 51.0, 39.0   # area da tela que acende + 1 mm
JANELA_DX = 0.0              # (MEDIR) desvio da tela em relacao ao centro da placa
USB_LADO = -1                # -1: USB do lado direito de quem olha o rosto
USB_L, USB_A, USB_Y, USB_PROF = 11.0, 6.5, 0.0, 7.6
USB_FURO_L, USB_FURO_A = 13.0, 9.0   # recorte na moldura: cabe a capa do plugue, com folga
FOLGA = 0.4

# ---------------- cabeca (moldura branca + mascara preta) ----------------
MASC_L, MASC_A, MASC_E = 86.0, 56.0, 1.6   # mascara preta (parece a tela de um tablet)
ABERTURA_L, ABERTURA_A = 80.0, 50.0        # parte da mascara que aparece
MOLD_PAREDE = 4.0
FACE = 2.0
CAB_PROF = 22.0
CAB_R = 9.0
LABIO = 3.0
FURO_FIXACAO = 3.4
PARAF_X = 28.0                 # 4 parafusos M2 x 8 prendem a tampa traseira (2 em cima, 2 embaixo)
TOQUE_L, TOQUE_A = 15.5, 11.5   # sensor capacitivo TTP223 (por dentro da parede de cima)
TOQUE_PELE = 1.2               # plastico que sobra na frente do sensor (ele sente atraves dele)           # rasgos para parafusar a cabeca no suporte do tilt (M2 ou M3)

# ---------------- base ----------------
BASE_X, BASE_Y, BASE_Z = 100.0, 110.0, 50.0    # frente-tras, largura, altura
BASE_R = 14.0
PAREDE = 2.4
PISO = 2.4
ALTURA_DO_CHAO = 6.0         # vao entre a base e a mesa (altura dos patins)
# motor N20 (caixa de reducao + motor)
N20_L, N20_A, N20_COMP = 12.0, 10.0, 24.0       # (MEDIR) largura, altura e comprimento sem o eixo
# rodas que voce ja tem
RODA_D, RODA_LARG = 44.3, 18.0                  # (medido) diametro e largura do pneu
FOLGA_RODA = 2.5
# rodizio de esfera (frente e tras)
ESFERA_D = 10.5              # esfera de aco
BUCHA_ESF_D = 15.0           # diametro externo da bucha de PETG
ESF_X = 40.0                 # distancia do centro ate cada rodizio
ESF_FOLGA = 0.5              # a esfera fica 0,5 mm acima do chao: o peso fica nas rodas (nao patinam)
# kit pan/tilt
KIT_BASE = 33.0              # (MEDIR) lado da placa quadrada de baixo do kit pan/tilt
# janelas
CHAVE_Y, CHAVE_Z = 13.2, 8.8
IR_Y, IR_Z = 16.0, 6.0
LUZ_Y, LUZ_Z = 50.0, 5.0     # faixa de luz na frente (parede fina: a luz atravessa o PLA branco)

PASSO, PASSO_GRANDE = 0.3, 0.4

# ======================================================================
cav_l, cav_a = MASC_L + FOLGA, MASC_A + FOLGA
ext_l, ext_a = cav_l + 2 * MOLD_PAREDE, cav_a + 2 * MOLD_PAREDE
ix, iy = BASE_X - 2 * PAREDE, BASE_Y - 2 * PAREDE
EIXO_Z = RODA_D / 2 - ALTURA_DO_CHAO            # altura do eixo medida do fundo da base
POCO = RODA_LARG + 2 * FOLGA_RODA                # largura do vao da roda
Y_PLACA = BASE_Y / 2 - POCO - 2                  # face interna da parede do vao (onde encosta o motor)


def furo_gota(d, comprimento):
    """Furo horizontal (eixo Y) em gota: imprime sem suporte."""
    ponta = Caixa(d, comprimento, d).girar("y", 45) - Caixa(3 * d, comprimento + 1, 3 * d).mover(z=-1.5 * d)
    return uniao(Cilindro(d, comprimento).girar("x", 90), ponta)


def cabeca_moldura():
    """Moldura branca. Imprime com a frente na mesa."""
    zc = CAB_PROF / 2
    casca = uniao(Caixa(ext_l - 2, ext_a - 2, 1.2, CAB_R - 1).mover(z=0.6),          # borda chanfrada
                  Caixa(ext_l, ext_a, CAB_PROF - 1, CAB_R).mover(z=1 + (CAB_PROF - 1) / 2))
    vazio = Caixa(cav_l, cav_a, CAB_PROF, CAB_R - MOLD_PAREDE).mover(z=zc + FACE)
    abertura = Caixa(ABERTURA_L, ABERTURA_A, FACE * 3, 4)
    usb = Caixa(MOLD_PAREDE * 3, USB_FURO_L, USB_FURO_A, 2.5).mover(x=USB_LADO * ext_l / 2, y=USB_Y, z=FACE + MASC_E + USB_PROF)
    fios = furo_gota(8, MOLD_PAREDE * 3).mover(y=-ext_a / 2, z=FACE + MASC_E + 9)
    # encaixe do sensor de carinho (TTP223) por dentro da parede de cima, com marca gravada por fora
    prof = MOLD_PAREDE - TOQUE_PELE
    zt = FACE + MASC_E + 8.5
    toque = Caixa(TOQUE_L, prof + 1, TOQUE_A, 1).mover(y=cav_a / 2 + (prof - 1) / 2, z=zt)
    marca = (Cilindro(11, 1.2) - Cilindro(8.6, 2)).girar("x", 90).mover(y=ext_a / 2, z=zt)
    z_par = CAB_PROF - LABIO / 2
    parafusos = []
    for sx in (-1, 1):
        for sy in (-1, 1):
            parafusos.append(Cilindro(2.4, MOLD_PAREDE * 3).girar("x", 90).mover(x=sx * PARAF_X, y=sy * ext_a / 2, z=z_par))
            parafusos.append(Cilindro(4.2, 2.0).girar("x", 90).mover(x=sx * PARAF_X, y=sy * ext_a / 2, z=z_par))   # rebaixo da cabeca
    return casca - vazio - abertura - usb - fios - toque - marca - uniao(*parafusos)


def cabeca_mascara():
    """Mascara preta com a janela da tela e o encaixe da CYD. Imprima em PLA preto, com a frente na mesa.
    E tambem o TESTE DE ENCAIXE: imprima primeiro e veja se a CYD entra."""
    placa = Caixa(MASC_L, MASC_A, MASC_E, 4).mover(z=MASC_E / 2)
    pl, pa = CYD_L + FOLGA * 2, CYD_A + FOLGA * 2
    h = CYD_FRENTE_ATE_COSTAS - 0.5          # a borda abraca o vidro e a placa, ate 0,5 mm abaixo das costas
    borda = (Caixa(pl + 3.2, pa + 3.2, h, 2) - Caixa(pl, pa, h + 1, 1)).mover(z=MASC_E + h / 2)
    janela = Caixa(JANELA_L, JANELA_A, 10, 2).mover(x=JANELA_DX)
    z_usb = MASC_E + USB_PROF                # recorte na borda para o plugue do USB-C
    recorte = Caixa(6, USB_L + 2, USB_A).mover(x=USB_LADO * (pl / 2 + 1.6), y=USB_Y, z=z_usb)
    return (placa | borda) - janela - recorte


def cabeca_tras():
    """Tampa traseira: prende a CYD e parafusa no suporte do tilt. Imprime com a face externa na mesa."""
    placa = Caixa(ext_l, ext_a, 2.4, CAB_R).mover(z=1.2)
    ll, la = cav_l - 0.4, cav_a - 0.4
    labio = (Caixa(ll, la, LABIO, CAB_R - MOLD_PAREDE - 0.2) -
             Caixa(ll - 3.2, la - 3.2, LABIO + 1, CAB_R - MOLD_PAREDE - 1.8)).mover(z=2.4 + LABIO / 2)
    h = CAB_PROF - FACE - MASC_E - CYD_FRENTE_ATE_COSTAS - 0.3
    pinos = [Cilindro(5, h).mover(x=sx * (CYD_L / 2 - 4), y=sy * (CYD_A / 2 - 4), z=2.4 + h / 2)
             for sx in (-1, 1) for sy in (-1, 1)]
    rasgos = uniao(Caixa(FURO_FIXACAO, 26, 10, FURO_FIXACAO / 2 - 0.01).mover(y=-6),
                   Caixa(26, FURO_FIXACAO, 10, FURO_FIXACAO / 2 - 0.01).mover(y=-6))
    grade = [Cilindro(2.2, 8).mover(x=gx * 4.5, y=14 + gy * 4.5) for gx in range(-2, 3) for gy in range(-1, 1)]
    reforcos, guias = [], []
    for sx in (-1, 1):
        for sy in (-1, 1):
            reforcos.append(Caixa(8, 4.6, LABIO).mover(x=sx * PARAF_X, y=sy * (la / 2 - 2.3), z=2.4 + LABIO / 2))
            guias.append(Cilindro(1.8, 14).girar("x", 90).mover(x=sx * PARAF_X, y=sy * la / 2, z=2.4 + LABIO / 2))
    return uniao(placa, labio, *pinos, *reforcos) - rasgos - uniao(*grade) - uniao(*guias)


def base():
    """Base com os vaos das rodas e os berços dos motores N20. Imprime com o piso na mesa."""
    zc = BASE_Z / 2
    casca = Caixa(BASE_X, BASE_Y, BASE_Z, BASE_R).mover(z=zc) - \
            Caixa(ix, iy, BASE_Z, BASE_R - PAREDE).mover(z=zc + PISO)
    add, tirar = [], []
    dr = RODA_D + 2 * FOLGA_RODA
    for lado in (-1, 1):
        yp = lado * (Y_PLACA + 1)                                   # parede do vao (2 mm)
        y_ini, y_fim = Y_PLACA + 2, BASE_Y / 2                      # o vao vai da parede ate a lateral
        ym, comp_vao = lado * (y_ini + y_fim) / 2, y_fim - y_ini
        # paralama: arco por cima da roda
        arco = Cilindro(dr + 4, comp_vao).girar("x", 90).mover(y=ym, z=EIXO_Z)
        parede_vao = uniao(Cilindro(dr + 4, 2).girar("x", 90).mover(y=yp, z=EIXO_Z),
                           Caixa(dr + 4, 2, EIXO_Z).mover(y=yp, z=EIXO_Z / 2))
        add += [arco, parede_vao]
        vao = uniao(Cilindro(dr, comp_vao + 4).girar("x", 90).mover(y=ym + lado * 2, z=EIXO_Z),
                    Caixa(dr, comp_vao + 4, EIXO_Z + 1).mover(y=ym + lado * 2, z=EIXO_Z / 2 - 0.5))
        tirar.append(vao)
        tirar.append(Cilindro(5.0, 8).girar("x", 90).mover(y=yp, z=EIXO_Z))     # passagem do eixo
        # berco do motor
        y0 = lado * (Y_PLACA - N20_COMP / 2)
        berco = Caixa(N20_L + 6, N20_COMP - 1, EIXO_Z - PISO).mover(y=y0, z=PISO + (EIXO_Z - PISO) / 2)
        add.append(berco)
        tirar.append(Caixa(N20_L + 0.4, N20_COMP + 2, N20_A + 20).mover(y=y0, z=EIXO_Z + 10))   # canal do motor
        tirar.append(Caixa(N20_L + 12, 3.5, 2.2).mover(y=y0, z=EIXO_Z - N20_A / 2 - 1.6))       # abracadeira
    fx = BASE_X / 2
    tirar.append(Caixa(4, LUZ_Y, LUZ_Z, 1).mover(x=fx - PAREDE - 2 + 1.6, z=30))   # faixa de luz (deixa 0,8 mm)
    tirar.append(Caixa(PAREDE * 4, IR_Y, IR_Z, 1).mover(x=fx, z=PISO + 10))       # sensor IR
    tirar.append(Caixa(PAREDE * 4, CHAVE_Y, CHAVE_Z).mover(x=-fx, y=-20, z=32))    # chave liga/desliga
    # soquetes dos rodizios de esfera: a bucha entra por baixo; a esfera encosta no teto do soquete
    zc_esf = ESFERA_D / 2 + ESF_FOLGA - ALTURA_DO_CHAO          # centro da esfera (medido do fundo da base; fica abaixo)
    topo_bucha = zc_esf + ESFERA_D / 2 - 0.75       # a bucha sobe ate aqui
    teto = zc_esf + ESFERA_D / 2 + 0.25             # folga de 0,25 mm acima da esfera
    for px in (-1, 1):
        add.append(Cilindro(BUCHA_ESF_D + 5, teto + 1.6).mover(x=px * ESF_X, z=(teto + 1.6) / 2))
        tirar.append(Cilindro(BUCHA_ESF_D + 0.3, topo_bucha * 2).mover(x=px * ESF_X))
        tirar.append(Cilindro(ESFERA_D + 0.5, teto * 2).mover(x=px * ESF_X))
    abaixo_do_piso = Caixa(BASE_X * 2, BASE_Y * 2, 50).mover(z=-25)
    return uniao(casca, *add) - uniao(*tirar) - abaixo_do_piso


def base_tampa():
    """Tampa da base. Imprime de cabeca para baixo (a face de cima na mesa)."""
    aba = Caixa(BASE_X, BASE_Y, 2.4, BASE_R).mover(z=1.2)
    lx, ly = ix - 0.4, iy - 0.4
    r = BASE_R - PAREDE - 0.2
    labio = (Caixa(lx, ly, 4, r) - Caixa(lx - 3.2, ly - 3.2, 5, r - 1.6)).mover(z=2.4 + 2)
    k = KIT_BASE + 0.6
    marca = Caixa(k + 1.2, k + 1.2, 0.8) - Caixa(k, k, 2)                  # contorno gravado (0,4 mm) para colar o kit
    fios = Cilindro(12, 20).mover(x=-(k / 2 + 9))                          # fios da cabeca, atras do pan
    return uniao(aba, labio) - marca - fios


def rodizio_esfera():
    """Bucha do rodizio (2 unidades, PETG). Coloque a esfera por cima, dentro da bucha, e depois
    encaixe a bucha por baixo no soquete da base (sob pressao ou com cola). O labio de baixo segura
    a esfera e o teto do soquete recebe o peso do robo."""
    zc = ESFERA_D / 2                           # medidas a partir do chao
    chao = ALTURA_DO_CHAO - ESF_FOLGA          # a bucha e desenhada como se o chao estivesse 0,5 mm mais alto
    base_ = zc - chao                           # (negativo) centro da esfera em relacao ao fundo da base
    topo = base_ + ESFERA_D / 2 - 0.75 + chao   # topo da bucha
    fundo = 1.8                                 # a esfera aparece 1,8 mm abaixo da bucha
    alt = topo - fundo
    tubo = Cilindro(BUCHA_ESF_D, alt) - Cilindro(ESFERA_D + 0.4, alt + 2)
    import math
    r_labio = math.sqrt((ESFERA_D / 2) ** 2 - (zc - fundo - 0.5) ** 2) - 0.15   # raio que segura a esfera
    labio = (Cilindro(BUCHA_ESF_D, 1.0) - Cilindro(2 * r_labio, 2)).mover(z=-alt / 2 + 0.5)
    corpo = uniao(tubo, labio).mover(z=alt / 2)
    # imprime de cabeca para baixo: o topo (que entra na base) fica na mesa e o labio para cima
    return corpo.girar("x", 180).mover(z=alt)


def patim():
    base_ = uniao(Cilindro(10, 1.2).mover(z=0.6), Cilindro(12, ALTURA_DO_CHAO - 1.2).mover(z=1.2 + (ALTURA_DO_CHAO - 1.2) / 2))
    return base_ | Cilindro(4.0, PISO).mover(z=ALTURA_DO_CHAO + PISO / 2)


PECAS = {
    "1_cabeca_mascara_PRETA": (cabeca_mascara, 1),
    "2_cabeca_moldura": (cabeca_moldura, 1),
    "3_cabeca_tras": (cabeca_tras, 1),
    "4_base": (base, 1),
    "5_base_tampa": (base_tampa, 1),
    "6_rodizio_esfera_PETG": (rodizio_esfera, 2),
}

if __name__ == "__main__":
    os.makedirs("stl", exist_ok=True)
    so = sys.argv[1:]
    for nome, (fn, qtd) in PECAS.items():
        if so and not any(s in nome for s in so):
            continue
        v, f = malha(fn(), PASSO_GRANDE if nome in ("4_base", "5_base_tampa") else PASSO)
        arq = f"stl/{nome}" + (f"_x{qtd}" if qtd > 1 else "") + ".stl"
        salvar_stl(arq, v, f, nome)
        tam = v.max(0) - v.min(0)
        print(f"{arq}: {len(f)} triangulos, {tam[0]:.1f} x {tam[1]:.1f} x {tam[2]:.1f} mm, fechada={malha_fechada(f)}")
