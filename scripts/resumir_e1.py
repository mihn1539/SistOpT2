#!/usr/bin/env python3
"""Genera resultados/e1_promedios.csv a partir de resultados/e1.csv.

El resumen contiene solo los promedios que se usan en el informe: evidencia
de R6 para las tres políticas de cond, fallos por causa de atomic, esperas
máximas y tiempos de pared. El CSV crudo (e1.csv) sigue siendo la fuente.
"""
import csv
from collections import defaultdict

ENTRADA = "resultados/e1.csv"
SALIDA = "resultados/e1_promedios.csv"
CONFIGS = ("L", "E", "K", "dur_lec_us", "dur_esc_us")
VARIANTES = (
    ("cond", "lectores"),
    ("cond", "escritores"),
    ("cond", "fifo"),
    ("atomic", "escritores"),
)

COLUMNAS = [
    "config", "L", "E", "K", "dur_lec_us", "dur_esc_us", "reps",
    "correcto", "politica_ok_cond",
    "evidencia_lectores", "evidencia_escritores", "evidencia_fifo",
    "atomic_fallos_recurso_ocupado", "atomic_fallos_escritoras_esperando",
    "atomic_fallos_cas",
    "espera_lec_max_lectores_us", "espera_esc_max_lectores_us",
    "espera_lec_max_escritores_us", "espera_esc_max_escritores_us",
    "espera_lec_max_fifo_us", "espera_esc_max_fifo_us",
    "tiempo_pared_lectores_ms", "tiempo_pared_escritores_ms",
    "tiempo_pared_fifo_ms", "tiempo_pared_atomic_ms",
]


def promedio(valores):
    numeros = [float(v) for v in valores if v not in ("", "-")]
    return sum(numeros) / len(numeros) if numeros else None


def texto(valor, decimales=3):
    return "" if valor is None else f"{valor:.{decimales}f}"


def main():
    with open(ENTRADA, newline="") as archivo:
        filas = list(csv.DictReader(archivo))

    grupos = defaultdict(list)
    for fila in filas:
        grupos[tuple(fila[c] for c in CONFIGS)].append(fila)

    with open(SALIDA, "w", newline="") as archivo:
        salida = csv.writer(archivo)
        salida.writerow(COLUMNAS)

        for clave, ejecuciones in grupos.items():
            def de(modo, politica):
                return [
                    r for r in ejecuciones
                    if r["modo"] == modo and r["politica"] == politica
                ]

            def media(modo, politica, columna):
                return promedio([r[columna] for r in de(modo, politica)])

            reps = {len(de(*variante)) for variante in VARIANTES}
            if len(reps) != 1:
                raise SystemExit(
                    f"repeticiones desiguales en {'/'.join(clave)}: {sorted(reps)}"
                )

            correcto = (
                "SI" if all(r["correcto"] == "SI" for r in ejecuciones) else "NO"
            )
            cond = [r for r in ejecuciones if r["modo"] == "cond"]
            politica_ok = (
                "SI" if all(r["politica_ok"] == "SI" for r in cond) else "NO"
            )

            salida.writerow([
                "/".join(clave),
                *clave,
                reps.pop(),
                correcto,
                politica_ok,
                texto(media("cond", "lectores", "evidencia"), 1),
                texto(media("cond", "escritores", "evidencia"), 1),
                texto(media("cond", "fifo", "evidencia"), 1),
                texto(media("atomic", "escritores", "fallos_recurso_ocupado"), 3),
                texto(media("atomic", "escritores", "fallos_escritoras_esperando"), 3),
                texto(media("atomic", "escritores", "fallos_cas"), 3),
                texto(media("cond", "lectores", "espera_lec_max_us"), 3),
                texto(media("cond", "lectores", "espera_esc_max_us"), 3),
                texto(media("cond", "escritores", "espera_lec_max_us"), 3),
                texto(media("cond", "escritores", "espera_esc_max_us"), 3),
                texto(media("cond", "fifo", "espera_lec_max_us"), 3),
                texto(media("cond", "fifo", "espera_esc_max_us"), 3),
                texto(media("cond", "lectores", "tiempo_pared_ms"), 3),
                texto(media("cond", "escritores", "tiempo_pared_ms"), 3),
                texto(media("cond", "fifo", "tiempo_pared_ms"), 3),
                texto(media("atomic", "escritores", "tiempo_pared_ms"), 3),
            ])


if __name__ == "__main__":
    main()
