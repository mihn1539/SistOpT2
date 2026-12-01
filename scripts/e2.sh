#!/usr/bin/env bash
# E2: costo de sincronización, política escritores, cond vs atomic, sin traza.
# La configuración sin pausas usa K=10000. Uso: scripts/e2.sh [reps]
set -euo pipefail
REPS=${1:-5}
OUT=resultados/e2.csv
PROM=resultados/e2_promedios.csv
mkdir -p resultados
COLS="modo L E K dur_lec_us dur_esc_us rep tiempo_pared_ms tiempo_creacion_ms tiempo_cpu_ms espera_lec_prom_us espera_lec_max_us espera_esc_prom_us espera_esc_max_us max_lectoras_simultaneas fallos_recurso_ocupado fallos_escritoras_esperando fallos_cas fallos_totales correcto"
echo "${COLS// /,}" > "$OUT"

CONFIGS=("1 1 20 500 500" "6 2 100 200 500" "2 6 100 500 200" "8 8 10000 0 0" "8 1 200 1000 100")

for cfg in "${CONFIGS[@]}"; do
  for modo in cond atomic; do
    for ((r = 1; r <= REPS; r++)); do
      salida=$(./rw $modo escritores $cfg notraza 2>&1 || true)
      echo "$salida" | tr ' ' '\n' | awk -F= -v cols="$COLS" -v fijo="$modo $cfg $r" '
        NF == 2 { v[$1] = $2 }
        END {
          split(fijo, f, " "); v["modo"]=f[1]; v["L"]=f[2]; v["E"]=f[3]; v["K"]=f[4]
          v["dur_lec_us"]=f[5]; v["dur_esc_us"]=f[6]; v["rep"]=f[7]
          n = split(cols, c, " ")
          for (i = 1; i <= n; i++) printf "%s%s", (c[i] in v ? v[c[i]] : "-"), (i < n ? "," : "\n")
        }' >> "$OUT"
    done
  done
done

# Promedio por (modo, configuración) de las columnas numéricas 8..19.
awk -F, 'NR == 1 { for (i = 1; i <= NF; i++) h[i] = $i; next }
  {
    k = $1 "," $2 "," $3 "," $4 "," $5 "," $6
    if (!(k in n)) orden[++m] = k
    n[k]++
    for (i = 8; i <= 19; i++) s[k, i] += ($i == "-" ? 0 : $i)
    if ($20 != "SI") malas[k]++
  }
  END {
    printf "modo,L,E,K,dur_lec_us,dur_esc_us,n"
    for (i = 8; i <= 19; i++) printf ",%s", h[i]
    print ",correcto_NO"
    for (j = 1; j <= m; j++) {
      k = orden[j]; printf "%s,%d", k, n[k]
      for (i = 8; i <= 19; i++) printf ",%.3f", s[k, i] / n[k]
      printf ",%d\n", malas[k] + 0
    }
  }' "$OUT" > "$PROM"
echo "E2: $(($(wc -l < "$OUT") - 1)) ejecuciones en $OUT; promedios en $PROM"
