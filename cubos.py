import csv

archivo_csv = "cubos_1000.csv"
archivo_obj = "cubos_1000.obj"

cubos = []

with open(archivo_csv, newline="") as f:
    lector = csv.DictReader(f)
    for fila in lector:
        x = float(fila["x"])
        y = float(fila["y"])
        z = float(fila["z"])
        h = float(fila["height"])
        cubos.append((x, y, z, h))

print(f"Se leyeron {len(cubos)} cubos del CSV.")

offsets = [
            (-1, -1, -1), (1, -1, -1), (1, 1, -1), (-1, 1, -1),
            (-1, -1, 1), (1, -1, 1), (1, 1, 1), (-1, 1, 1),
]

caras_cubo = [
                (0, 1, 2, 3),  # cara de abajo
                (4, 5, 6, 7),  # cara de arriba
                (0, 1, 5, 4),  # cara frontal
                (2, 3, 7, 6),  # cara trasera
                (1, 2, 6, 5),  # cara derecha
                (3, 0, 4, 7),  # cara izquierda
]

vertices = []
caras = []

for (cx, cy, cz, h) in cubos:
    radio = h / 2.0

    base = len(vertices)

    for (ox, oy, oz) in offsets:
        vertices.append((cx + ox * radio, cy + oy * radio, cz + oz * radio))

    for (a, b, c, d) in caras_cubo:
        caras.append((base + a, base + b, base + c, base + d))

with open(archivo_obj, "w") as f:
    for (vx, vy, vz) in vertices:
        f.write(f"v {vx} {vy} {vz}\n")

    for (a, b, c, d) in caras:
        f.write(f"f {a+1} {b+1} {c+1} {d+1}\n")

print(f"Se genero '{archivo_obj}'")