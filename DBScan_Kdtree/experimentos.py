import csv
import os
from pathlib import Path
import subprocess
import shutil

os.environ["OPENBLAS_NUM_THREADS"] = "1"
os.environ["OMP_NUM_THREADS"] = "1"
os.environ["MKL_NUM_THREADS"] = "1"

from visualizar import contar_outliers, graficar, leer_resultado, medir_silueta, proyectar
import matplotlib.pyplot as plt
import numpy as np


def main():
    base = Path(__file__).resolve().parent
    salida = base / "resultados"
    salida.mkdir(exist_ok=True)
    graficas = base / "graficas"
    graficas.mkdir(exist_ok=True)
    casos = {
        "anillos": ("three_circles.csv", [(0.25, 5), (0.10, 5), (0.05, 5), (0.05, 12)]),
        "digits": ("digits.csv", [(1.25, 10), (1.50, 10), (1.60, 10), (1.60, 20), (1.80, 10)]),
    }
    with (salida / "resumen.csv").open("w", newline="") as archivo:
        tabla = csv.writer(archivo)
        tabla.writerow(["caso", "eps", "min_samples", "clusters", "outliers",
                        "porcentaje_ruido", "silueta", "bruta_ms", "kdtree_ms", "bruta_sobre_kd"])
        for nombre, (dataset, parametros) in casos.items():
            nombreDataset = Path(dataset).stem
            for numero, (eps, minimo) in enumerate(parametros, start=1):
                caso = f"{nombre}_{numero}"
                prefijo = salida / caso
                metodos = {"bruta": "output/DBSCAN_FuerzaBruta", "kdtree": "output/DBSCAN_KdTree"}
                with Path(f"{prefijo}_tiempos.csv").open("w", newline="") as archivo_tiempos:
                    tabla_tiempos = csv.writer(archivo_tiempos)
                    tabla_tiempos.writerow(["repeticion", "fuerza_bruta_ms", "kdtree_ms"])
                    for repeticion in range(1, 6):
                        orden = list(metodos)
                        if repeticion % 2 == 0:
                            orden.reverse()
                        tiempos = {}
                        for metodo in orden:
                            ejecutable = base / metodos[metodo]
                            if os.name == "nt":
                                ejecutable = ejecutable.with_suffix(".exe")
                            proceso = subprocess.run(
                                [str(ejecutable)],
                                input=f"{base / 'output' / dataset}\n{eps} {minimo}\n",
                                cwd=salida, capture_output=True, text=True, check=True,
                            )
                            tiempos[metodo] = float(proceso.stdout.rsplit("Tiempo (ms): ", 1)[1].split()[0])
                        archivos = [salida / f"resultado_{metodo}_{nombreDataset}.csv" for metodo in metodos]
                        if archivos[0].read_bytes() != archivos[1].read_bytes():
                            raise RuntimeError(f"Las etiquetas difieren en {caso}.")
                        tabla_tiempos.writerow([repeticion, tiempos["bruta"], tiempos["kdtree"]])
                for metodo, ruta in zip(metodos, archivos):
                    shutil.move(ruta, f"{prefijo}_{metodo}.csv")
                puntos, grupos = leer_resultado(f"{prefijo}_bruta.csv")
                if numero == 1:
                    coordenadas, nombres_ejes, varianza = proyectar(puntos)
                    if varianza is not None:
                        print(f"{nombre}: PCA explica {varianza:.2%}", flush=True)
                silueta = medir_silueta(puntos, grupos)
                ruido = contar_outliers(grupos)
                n_clusters = np.unique(grupos[grupos != -1]).size
                tiempos = np.loadtxt(f"{prefijo}_tiempos.csv", delimiter=",", skiprows=1)
                bruta, kd = np.median(tiempos[:, 1:], axis=0)
                tabla.writerow([caso, eps, minimo, n_clusters, ruido, f"{ruido/len(grupos):.2%}",
                                "NA" if silueta is None else f"{silueta:.4f}",
                                f"{bruta:.3f}", f"{kd:.3f}", f"{bruta/kd:.2f}"])
                letra = chr(ord("A" if nombre == "anillos" else "E") + numero - 1)
                fig, ax = plt.subplots(figsize=(7, 6), layout="constrained")
                graficar(ax, coordenadas, grupos, nombres_ejes,
                         f"{letra} · ε={eps:.2f}, min={minimo}")
                fig.savefig(graficas / f"{caso}.png", dpi=170)
                plt.close(fig)
    print(f"Gráficas PNG guardadas en: {graficas}")


if __name__ == "__main__":
    main()