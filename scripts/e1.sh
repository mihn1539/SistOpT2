#!/usr/bin/env bash
# E1: corrección y prioridades. 5 configuraciones x 4 variantes x REPS ejecuciones, con traza.
# Uso: scripts/e1.sh [reps]   (desde la raíz; requiere make)
set -euo pipefail
REPS=${1:-5}
OUT=resultados/e1.csv
mkdir -p resultados
COLS="modo politica L E K dur_lec_us dur_esc_us rep tiempo_pared_ms espera_lec_prom_us espera_lec_max_us espera_esc_prom_us espera_esc_max_us version doble_version inconsistencias solapamientos max_lectoras_simultaneas politica_ok evidencia fallos_recurso_ocupado fallos_escritoras_esperando fallos_cas correcto"
echo "${COLS// /,}" > "$OUT"

CONFIGS=("1 1 20 500 500" "6 2 100 200 500" "2 6 100 500 200" "8 8 100 0 0" "8 1 200 1000 100")
VARIANTES=("cond lectores" "cond escritores" "cond fifo" "atomic escritores")

for cfg in "${CONFIGS[@]}"; do
  for var in "${VARIANTES[@]}"; do
    for ((r = 1; r <= REPS; r++)); do
      read -r L E K DL DE <<< "$cfg"
      salida=$(./rw $var $cfg 2>&1 || true)
      echo "$salida" | tr ' ' '\n' | awk -F= -v cols="$COLS" -v fijo="$var $cfg $r" '
        NF == 2 { v[$1] = $2 }
        END {
          split(fijo, f, " "); v["modo"]=f[1]; v["politica"]=f[2]; v["L"]=f[3]; v["E"]=f[4]
          v["K"]=f[5]; v["dur_lec_us"]=f[6]; v["dur_esc_us"]=f[7]; v["rep"]=f[8]
          n = split(cols, c, " ")
          for (i = 1; i <= n; i++) printf "%s%s", (c[i] in v ? v[c[i]] : "-"), (i < n ? "," : "\n")
        }' >> "$OUT"
    done
  done
done
echo "E1: $(($(wc -l < "$OUT") - 1)) ejecuciones en $OUT"
echo "Ejecuciones con correcto=NO: $(grep -c ',NO$' "$OUT" || true)"
if command -v python3 >/dev/null 2>&1; then
  python3 scripts/resumir_e1.py
  echo "E1: promedios en resultados/e1_promedios.csv"
else
  echo "E1: python3 no encontrado; no se generó resultados/e1_promedios.csv" >&2
fi
