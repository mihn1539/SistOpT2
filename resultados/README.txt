Resultados de la Tarea 2 (lectores y escritores)

ARCHIVOS VERSIONADOS

  e1_promedios.csv      Promedios reales de E1 usados en el informe. Se
                        calculan a partir de las 100 ejecuciones de e1.csv
                        con scripts/resumir_e1.py (lo llama e1.sh).
  e2_tabla_informe.csv  Copia literal de la tabla E2 del informe, no un
                        promedio recalculado. Sirve para auditar que la tabla
                        del PDF se transcribió sin errores. El CSV crudo de
                        WSL2 no se conservó; por eso las columnas que el
                        informe no publica (tiempo_creacion_ms,
                        max_lectoras_simultaneas, correcto_NO) quedan como "-".

ARCHIVOS GENERADOS (NO VERSIONADOS)

  e1.csv            100 ejecuciones crudas de E1: 5 configuraciones x 4
                    variantes x 5 repeticiones. Lo genera scripts/e1.sh 5.
  e2.csv            Ejecuciones crudas de E2. Lo genera scripts/e2.sh 5.
  e2_promedios.csv  Promedio real de E2 calculado por scripts/e2.sh 5 en el
                    equipo donde se ejecute. No se versiona porque depende
                    del equipo; si se corre en el WSL2 original (16 CPU), los
                    valores deberían quedar cerca de los de e2_tabla_informe.csv.
  traza_*.txt       Trazas cortas del anexo, generadas por scripts/trazas.sh.

EQUIPOS

  E1: Linux Mint 22.1, 12 CPU x86_64, g++ 13.3.
  E2: WSL2, 16 CPU x86_64, g++ 15.2.

REPRODUCIR

  make
  scripts/e1.sh 5          # e1.csv + e1_promedios.csv
  scripts/e2.sh 5          # e2.csv + e2_promedios.csv
  scripts/trazas.sh        # traza_lectores.txt, traza_escritores.txt, traza_fifo.txt

NOTAS

  - Los tiempos dependen del equipo. e1_promedios.csv es un promedio real y
    coincide con la tabla E1 del informe porque E1 se volvió a medir en este
    equipo.
  - e2_tabla_informe.csv no es evidencia nueva: es una copia de la tabla E2
    del informe. La evidencia se regenera con scripts/e2.sh 5. En un equipo
    distinto los números cambiarán; eso no contradice el informe, porque el
    informe declara el equipo usado (WSL2, 16 CPU).
  - La réplica local de E2 (scripts/e2.sh 5) se usó solo para registrar
    max_lectoras_simultaneas; la tabla E2 del informe sigue siendo la de WSL2.
