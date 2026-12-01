#!/usr/bin/env bash
# Guarda una traza corta por política del modo cond (para el anexo del informe).
# Formato de cada línea: <n_anotacion> <hebra> <tipo> <accion> <turno>
set -euo pipefail
mkdir -p resultados
for pol in lectores escritores fifo; do
  RW_TRAZA="resultados/traza_$pol.txt" ./rw cond "$pol" 3 2 2 300 300 | grep -E 'politica_ok|correcto'
done
