import csv
from pathlib import Path
import matplotlib.pyplot as plt

carpeta = Path(__file__).resolve().parent
salida = carpeta / "graficas_1b"
salida.mkdir(exist_ok=True)

archivo = "grupos_kd.csv"
metodo = "Fuerza bruta" if archivo == "grupos_bruta.csv" else "KD-Means"
corridas = [2, 10]  # Cambia estos números para mostrar otras corridas.

with (carpeta / archivo).open(newline="") as f:
    filas = list(csv.DictReader(f))

colores = plt.get_cmap("tab20")
for corrida in corridas:
    fig, ax = plt.subplots(figsize=(6, 6))
    datos = [fila for fila in filas if int(fila["corrida"]) == corrida]
    for tipo, marcador, tam, borde, grosor in [
        ("punto", "o", 13, "#333333", 0.25),
        ("final", "X", 125, "black", 1.4),
    ]:
        puntos = [fila for fila in datos if fila["tipo"] == tipo]
        ax.scatter(
            [float(p["x"]) for p in puntos],
            [float(p["y"]) for p in puntos],
            c=[colores(int(p["grupo"]) - 1) for p in puntos],
            marker=marcador, s=tam, edgecolors=borde, linewidths=grosor,
        )

    ax.set(title=f"{metodo} - Iteración {corrida}", xlabel="x", ylabel="y")
    ax.set_aspect("equal")
    ax.legend()
    fig.tight_layout()
    fig.savefig(salida / f"1b_{Path(archivo).stem}iter{corrida}.png", dpi=300)

plt.show()