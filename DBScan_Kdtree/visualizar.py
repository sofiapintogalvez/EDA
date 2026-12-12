import argparse

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from sklearn.decomposition import PCA
from sklearn.metrics import silhouette_score


def leer_resultado(ruta):
    tabla = np.loadtxt(ruta, delimiter=",", skiprows=1, ndmin=2)
    return tabla[:, :-1], tabla[:, -1].astype(int)


def contar_outliers(grupos):
    return int(np.count_nonzero(grupos == -1))


def medir_silueta(puntos, grupos):
    dentro = grupos != -1
    cantidad = np.unique(grupos[dentro]).size
    if 2 <= cantidad < np.count_nonzero(dentro):
        return float(silhouette_score(puntos[dentro], grupos[dentro]))
    return None


def proyectar(puntos):
    if puntos.shape[1] == 2:
        return puntos, ("x", "y"), None
    if puntos.shape[0] == 1:
        return np.zeros((1, 2)), ("PC1", "PC2"), None
    pca = PCA(n_components=2, svd_solver="full")
    coordenadas = pca.fit_transform(puntos)
    return coordenadas, ("PC1", "PC2"), pca.explained_variance_ratio_.sum()


def graficar(ax, coordenadas, grupos, ejes, titulo):
    ruido = grupos == -1
    ax.scatter(*coordenadas[ruido].T, color="#626872", s=5, alpha=0.35, label="Outliers")
    colores = plt.get_cmap("tab20")
    for grupo in np.unique(grupos[~ruido]):
        ax.scatter(*coordenadas[grupos == grupo].T, color=colores(int(grupo) % 20),
                   s=6, alpha=0.82)
    ax.set_title(titulo)
    ax.set_xlabel(ejes[0])
    ax.set_ylabel(ejes[1])
    ax.set_aspect("equal", adjustable="box")
    if ruido.any():
        ax.legend(loc="upper right", fontsize=8, frameon=False, markerscale=2)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("csv")
    parser.add_argument("--salida", default="clusters.png")
    args = parser.parse_args()
    puntos, grupos = leer_resultado(args.csv)
    coordenadas, ejes, varianza = proyectar(puntos)
    silueta = medir_silueta(puntos, grupos)
    cantidad = np.unique(grupos[grupos != -1]).size
    ruido = contar_outliers(grupos)
    print(f"Clusters: {cantidad} | Outliers: {ruido}/{len(grupos)} ({ruido/len(grupos):.1%})")
    print("Silueta:", f"{silueta:.4f}" if silueta is not None else "no definida")
    if varianza is not None and np.isfinite(varianza):
        print(f"Varianza explicada por PCA: {varianza:.1%}")
    fig, ax = plt.subplots(figsize=(7, 6), layout="constrained")
    graficar(ax, coordenadas, grupos, ejes, f"DBSCAN · {cantidad} grupos")
    fig.savefig(args.salida, dpi=170)
    plt.close(fig)


if __name__ == "__main__":
    main()