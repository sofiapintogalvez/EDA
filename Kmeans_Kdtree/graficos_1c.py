import csv
from pathlib import Path
import matplotlib.pyplot as plt

carpeta = Path(__file__).resolve().parent
salida = carpeta / "graficas_1c"
salida.mkdir(exist_ok=True)


def leer_tiempos(nombre):
    tiempos = {}
    with (carpeta / nombre).open(newline="") as archivo:
        for fila in csv.DictReader(archivo):
            if fila["ejercicio"] == "c":
                n = int(fila["n"])
                k = int(fila["k"])
                tiempos[n, k] = float(fila["tiempo_ms"])
    return tiempos


bruta = leer_tiempos("tiempos_bruta.csv")
kd = leer_tiempos("tiempos_kd.csv")

valores = [1000, 1150, 1300, 1450, 1600, 1750, 1900, 2050, 2200, 2400]
for k in [5, 15, 25, 50, 75]:
    claves = [(n, k) for n in valores]
    plt.figure(figsize=(6, 4))
    plt.plot(valores, [bruta[c] for c in claves], color="tab:blue", label="Fuerza bruta")
    plt.plot(valores, [kd[c] for c in claves], color="tab:orange", label="KD-Tree")
    plt.title(f"cluster_points, k = {k}")
    plt.xlabel("n")
    plt.ylabel("Tiempo (ms)")
    plt.legend(loc="upper left")
    plt.tight_layout()
    plt.savefig(salida / f"1c_k{k}.png", dpi=300)

plt.show()