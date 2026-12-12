import csv
from pathlib import Path
import matplotlib.pyplot as plt

carpeta = Path(__file__).resolve().parent
salida = carpeta / "graficas_1d"
salida.mkdir(exist_ok=True)


def leer_tiempos(nombre):
    tiempos = {}
    with (carpeta / nombre).open(newline="") as archivo:
        for fila in csv.DictReader(archivo):
            if fila["ejercicio"] == "d":
                n = int(fila["n"])
                k = int(fila["k"])
                tiempos[n, k] = float(fila["tiempo_ms"])
    return tiempos


bruta = leer_tiempos("tiempos_bruta.csv")
kd = leer_tiempos("tiempos_kd.csv")

valores = [5, 15, 25, 50, 75, 100, 125, 150, 200]
for n in [1000, 1450, 1900, 2400]:
    claves = [(n, k) for k in valores]
    plt.figure(figsize=(6, 4))
    plt.plot(valores, [bruta[c] for c in claves], color="tab:blue", label="Fuerza bruta")
    plt.plot(valores, [kd[c] for c in claves], color="tab:orange", label="KD-Tree")
    plt.title(f"cluster_points, n = {n}")
    plt.xlabel("k")
    plt.ylabel("Tiempo (ms)")
    plt.legend(loc="upper left")
    plt.tight_layout()
    plt.savefig(salida / f"1d_n{n}.png", dpi=300)

plt.show()