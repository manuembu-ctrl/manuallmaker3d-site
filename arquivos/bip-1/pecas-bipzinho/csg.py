"""Mini biblioteca CSG: o mesmo modelo gera STL (por SDF + marching cubes) e codigo OpenSCAD."""
import numpy as np
from skimage import measure

FN = 64


def _fmt(v):
    return ("%.3f" % v).rstrip("0").rstrip(".") if isinstance(v, float) else str(v)


class No:
    def __or__(self, o): return Uniao(self, o)
    def __sub__(self, o): return Diferenca(self, o)
    def mover(self, x=0, y=0, z=0): return Mover(self, (x, y, z))
    def girar(self, eixo, graus): return Girar(self, eixo, graus)


class Caixa(No):
    """Caixa centrada na origem, com cantos verticais arredondados (raio r)."""
    def __init__(self, x, y, z, r=0.0):
        self.s = (x, y, z); self.r = min(r, x / 2 - 0.01, y / 2 - 0.01) if r > 0 else 0.0
    def sdf(self, p):
        x, y, z = self.s; r = self.r
        qx = np.abs(p[0]) - (x / 2 - r); qy = np.abs(p[1]) - (y / 2 - r)
        d2 = np.sqrt(np.maximum(qx, 0) ** 2 + np.maximum(qy, 0) ** 2) + np.minimum(np.maximum(qx, qy), 0) - r
        dz = np.abs(p[2]) - z / 2
        return np.sqrt(np.maximum(d2, 0) ** 2 + np.maximum(dz, 0) ** 2) + np.minimum(np.maximum(d2, dz), 0)
    def scad(self, i=""):
        x, y, z = self.s; r = self.r
        if r <= 0:
            return f"{i}cube([{_fmt(x)}, {_fmt(y)}, {_fmt(z)}], center=true);\n"
        return (f"{i}translate([0, 0, {_fmt(-z/2)}]) linear_extrude({_fmt(z)}) "
                f"offset(r={_fmt(r)}, $fn={FN}) square([{_fmt(x-2*r)}, {_fmt(y-2*r)}], center=true);\n")
    def caixa_limite(self):
        x, y, z = self.s; return np.array([[-x/2, -y/2, -z/2], [x/2, y/2, z/2]])


class Cilindro(No):
    """Cilindro em pe (eixo Z), centrado na origem."""
    def __init__(self, d, h):
        self.d = d; self.h = h
    def sdf(self, p):
        d2 = np.sqrt(p[0] ** 2 + p[1] ** 2) - self.d / 2
        dz = np.abs(p[2]) - self.h / 2
        return np.sqrt(np.maximum(d2, 0) ** 2 + np.maximum(dz, 0) ** 2) + np.minimum(np.maximum(d2, dz), 0)
    def scad(self, i=""):
        return f"{i}cylinder(d={_fmt(self.d)}, h={_fmt(self.h)}, center=true, $fn={FN});\n"
    def caixa_limite(self):
        r = self.d / 2; return np.array([[-r, -r, -self.h/2], [r, r, self.h/2]])


class Mover(No):
    def __init__(self, a, t):
        self.a = a; self.t = np.array(t, float)
    def sdf(self, p):
        return self.a.sdf(p - self.t.reshape(3, *([1] * (p.ndim - 1))))
    def scad(self, i=""):
        t = self.t; return f"{i}translate([{_fmt(float(t[0]))}, {_fmt(float(t[1]))}, {_fmt(float(t[2]))}])\n" + self.a.scad(i + "  ")
    def caixa_limite(self):
        return self.a.caixa_limite() + self.t


def _matriz(eixo, graus):
    a = np.radians(graus); c, s = np.cos(a), np.sin(a)
    if eixo == "x": return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
    if eixo == "y": return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
    return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])


class Girar(No):
    def __init__(self, a, eixo, graus):
        self.a = a; self.eixo = eixo; self.g = graus; self.M = _matriz(eixo, graus)
    def sdf(self, p):
        q = np.tensordot(self.M.T, p, axes=1)   # rotacao inversa
        return self.a.sdf(q)
    def scad(self, i=""):
        v = {"x": "[%s, 0, 0]", "y": "[0, %s, 0]", "z": "[0, 0, %s]"}[self.eixo] % _fmt(float(self.g))
        return f"{i}rotate({v})\n" + self.a.scad(i + "  ")
    def caixa_limite(self):
        b = self.a.caixa_limite()
        cantos = np.array([[b[i][0], b[j][1], b[k][2]] for i in (0, 1) for j in (0, 1) for k in (0, 1)])
        c = cantos @ self.M.T
        return np.array([c.min(0), c.max(0)])


class Uniao(No):
    def __init__(self, *a):
        self.a = [x for x in a if x is not None]
    def sdf(self, p):
        return np.minimum.reduce([x.sdf(p) for x in self.a])
    def scad(self, i=""):
        return f"{i}union() {{\n" + "".join(x.scad(i + "  ") for x in self.a) + f"{i}}}\n"
    def caixa_limite(self):
        b = [x.caixa_limite() for x in self.a]
        return np.array([np.min([x[0] for x in b], 0), np.max([x[1] for x in b], 0)])


class Diferenca(No):
    def __init__(self, a, *b):
        self.a = a; self.b = [x for x in b if x is not None]
    def sdf(self, p):
        d = self.a.sdf(p)
        for x in self.b:
            d = np.maximum(d, -x.sdf(p))
        return d
    def scad(self, i=""):
        return f"{i}difference() {{\n" + self.a.scad(i + "  ") + "".join(x.scad(i + "  ") for x in self.b) + f"{i}}}\n"
    def caixa_limite(self):
        return self.a.caixa_limite()


def uniao(*a): return Uniao(*a)


def malha(no, passo=0.3):
    """Gera a malha (vertices, faces) do solido por marching cubes."""
    b = no.caixa_limite(); lo = b[0] - 1.0 + 0.0137; hi = b[1] + 1.0   # deslocamento evita vertices exatamente na superficie
    eixos = [np.arange(lo[k], hi[k] + passo, passo, dtype=np.float32) for k in range(3)]
    vol = np.empty([len(e) for e in eixos], np.float32)
    Y, Z = np.meshgrid(eixos[1], eixos[2], indexing="ij")
    for i, x in enumerate(eixos[0]):   # fatia por fatia (economiza memoria)
        p = np.stack([np.full_like(Y, x), Y, Z])
        vol[i] = no.sdf(p)
    v, f, _, _ = measure.marching_cubes(vol, level=0.0, spacing=(passo, passo, passo))
    v = v + lo
    tri = v[f]
    vol_sinal = np.einsum("ij,ij->i", tri[:, 0], np.cross(tri[:, 1], tri[:, 2])).sum() / 6
    if vol_sinal < 0:
        f = f[:, ::-1]
    return v.astype(np.float32), f


def salvar_stl(caminho, v, f, nome="mini_bip"):
    tri = v[f]
    n = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
    dados = np.zeros(len(f), dtype=[("n", "<f4", 3), ("v", "<f4", (3, 3)), ("a", "<u2")])
    dados["n"] = n; dados["v"] = tri
    with open(caminho, "wb") as fh:
        fh.write(nome.encode().ljust(80, b" ")); fh.write(np.uint32(len(f)).tobytes()); fh.write(dados.tobytes())


def malha_fechada(f):
    """Toda aresta deve aparecer exatamente 2 vezes (malha fechada, sem buracos)."""
    a = np.sort(np.concatenate([f[:, [0, 1]], f[:, [1, 2]], f[:, [2, 0]]]), axis=1)
    _, c = np.unique(a, axis=0, return_counts=True)
    return bool(np.all(c == 2))
