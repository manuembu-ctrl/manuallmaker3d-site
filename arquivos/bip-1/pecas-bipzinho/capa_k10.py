"""
CAPA "BIPZINHO" PARA A UNIHIKER K10
===================================
Duas pecas: frente (rosto, com orelhas e antena) e tampa traseira (com furo da camera).
Medidas em mm. Coordenadas: X positivo = lado ESQUERDO de quem olha a tela (lado direito de quem olha as costas), Y para cima (lado do USB-C),
Z da frente da tela (0) para as costas.
"""
import os
from csg import Caixa, Cilindro, uniao, malha, salvar_stl, malha_fechada

# ---- K10 (medidas do professor) ----
K_L, K_A = 51.3, 83.1          # largura x altura da placa
K_ESP = 11.0                   # da tela ate o conector mais alto atras
CAM_D = 8.0                    # camera
CAM_Y = K_A / 2 - (K_A - 57.2) + 2.2 # camera a 57,2 mm da borda dos contatos dourados -> y = +15,65
# ---- medidas tiradas das fotos (conferir no teste) ----
TELA_L, TELA_A, TELA_Y = 44.5, 59.0, -1.5     # janela da tela
SENS_L, SENS_A, SENS_Y = 40.0, 6.0, 38.3      # fresta dos sensores (luz e microfone) no topo da frente
BOT_Y0, BOT_Y1 = 8.0, 40.0     # botoes RST, A e B: lateral esquerda de quem olha a TELA (x negativo)
SD_Y0, SD_Y1 = -32.5, -16.5    # cartao microSD, mesma lateral dos botoes
LED_Y = -31.5                  # 3 LEDs RGB nas costas, embaixo
FALANTE_X, FALANTE_Y = 14.5, -17.0
BAT_X, BAT_Y = -15.4, -12.0      # conector BAT IN (passagem do cabo da bateria na tampa)           # alto-falante nas costas
# ---- capa ----
FOLGA = 0.5
PAREDE = 2.4
FRENTE = 1.8                   # espessura da frente
APERTO = 0.3                   # folga entre os conectores e a tampa (a tampa segura a placa)
TAMPA = 2.0
ORELHA_L, ORELHA_A, ORELHA_Y = 7.0, 26.0, -8.0
PARAF_Y = (-15.0, -1.0)        # 2 parafusos M2 x 10 em cada orelha
ANTENA_X = -15.0

cav_l, cav_a = K_L + 2 * FOLGA, K_A + 2 * FOLGA
ext_l, ext_a = cav_l + 2 * PAREDE, cav_a + 2 * PAREDE
PROF = FRENTE + K_ESP + APERTO           # altura das paredes da frente
X_PAR = ext_l / 2 + ORELHA_L / 2 - 0.5


def contorno(h, z0):
    """Corpo + orelhas, extrudado de z0 a z0+h."""
    corpo = Caixa(ext_l, ext_a, h, 7).mover(z=z0 + h / 2)
    orelhas = [Caixa(ORELHA_L * 2 + 2, ORELHA_A, h, 5).mover(x=s * (ext_l / 2 + ORELHA_L / 2), y=ORELHA_Y, z=z0 + h / 2)
               for s in (-1, 1)]
    return uniao(corpo, *orelhas)


def frente():
    """Rosto. Imprime com a frente na mesa, sem suporte."""
    casca = contorno(PROF, 0)
    vazio = Caixa(cav_l, cav_a, PROF, 2).mover(z=FRENTE + PROF / 2)
    tela = Caixa(TELA_L, TELA_A, 10, 2.5).mover(y=TELA_Y)
    sensores = Caixa(SENS_L, SENS_A, 10, SENS_A / 2 - 0.01).mover(y=SENS_Y)
    usb = Caixa(13, PAREDE * 4, PROF).mover(y=ext_a / 2, z=FRENTE + 3.5 + PROF / 2)
    botoes = uniao(Caixa(PAREDE * 4, BOT_Y1 - BOT_Y0, 7.0, 1).mover(x=-ext_l / 2, y=(BOT_Y0 + BOT_Y1) / 2, z=FRENTE + 3 + 3.5),
                   Caixa(PAREDE * 6, SD_Y1 - SD_Y0, 6.0, 1).mover(x=-ext_l / 2 - 1, y=(SD_Y0 + SD_Y1) / 2, z=FRENTE + 3 + 3))
    furos = [Cilindro(1.8, 9).mover(x=s * X_PAR, y=py, z=PROF - 4.5) for s in (-1, 1) for py in PARAF_Y]
    # marca redonda gravada em cada orelha (como o "ouvido" do robo)
    marcas = [(Cilindro(10, 1.2) - Cilindro(7, 2)).mover(x=s * (ext_l / 2 + 1.5), y=ORELHA_Y, z=0.3) for s in (-1, 1)]
    # antena: haste + bolinha, so 6 mm de espessura (imprime deitada)
    antena = uniao(Caixa(3, 9, 6, 0.5).mover(x=ANTENA_X, y=ext_a / 2 + 3.5, z=3),
                   Cilindro(8, 6).mover(x=ANTENA_X, y=ext_a / 2 + 10, z=3))
    return (casca | antena) - vazio - tela - sensores - usb - botoes - uniao(*furos) - uniao(*marcas)


def tampa():
    """Tampa traseira, montada (Z cresce para fora). Para imprimir, use tampa_impressao()."""
    z0 = PROF
    placa = contorno(TAMPA, z0)
    # ressalto que entra 1,5 mm na boca da capa (centraliza a tampa)
    ll, la = cav_l - 0.5, cav_a - 0.5
    ressalto = (Caixa(ll, la, 1.5, 1.8) - Caixa(ll - 3, la - 3, 3, 1)).mover(z=z0 - 0.75)
    ressalto = ressalto - Caixa(15, 10, 4).mover(y=cav_a / 2, z=z0 - 0.75)         # passagem do USB
    camera = uniao(Cilindro(CAM_D + 3, TAMPA + 0.2).mover(y=CAM_Y, z=z0 + TAMPA / 2),
                   Cilindro(CAM_D + 7, 1.0).mover(y=CAM_Y, z=z0 + TAMPA - 0.4))       # funil: nao corta a visao
    leds = Caixa(26, 5, 10, 2.4).mover(y=LED_Y, z=z0)
    grade = [Cilindro(2.0, 10).mover(x=FALANTE_X + gx * 4, y=FALANTE_Y + gy * 4, z=z0)
             for gx in (-1, 0, 1) for gy in range(-3, 4)]
    furos = []
    for s in (-1, 1):
        for py in PARAF_Y:
            furos += [Cilindro(2.4, 10).mover(x=s * X_PAR, y=py, z=z0),
                      Cilindro(4.4, 1.2).mover(x=s * X_PAR, y=py, z=z0 + TAMPA - 0.6)]
    bat = Caixa(12, 12, 10, 2).mover(x=BAT_X, y=BAT_Y, z=z0)
    return (placa | ressalto) - camera - leds - bat - uniao(*grade) - uniao(*furos)


def tampa_impressao():
    """Face externa na mesa."""
    return tampa().mover(z=-(PROF + TAMPA)).girar("y", 180)


if __name__ == "__main__":
    os.makedirs("stl_k10", exist_ok=True)
    for nome, fn in [("k10_frente", frente), ("k10_tampa", tampa_impressao)]:
        v, f = malha(fn(), 0.25)
        salvar_stl(f"stl_k10/{nome}.stl", v, f, nome)
        print(nome, len(f), "triangulos, fechada:", malha_fechada(f), "tamanho:", (v.max(0) - v.min(0)).round(1))
