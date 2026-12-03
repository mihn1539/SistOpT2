Tarea 2 de Sistemas Operativos 2026 — Lectores y escritores

ARCHIVOS

  control_rw.hpp          interfaz común ControlRW y enum Politica
  monitor_rw.hpp/.cpp     MonitorRW: mutex + condition_variable, políticas
                          lectores, escritores y fifo, traza de admisión (modo cond)
  control_atomico_rw.hpp/.cpp
                          ControlAtomicoRW: prioridad de escritores con una
                          palabra std::atomic<uint64_t> y CAS (modo atomic)
  verificador.hpp/.cpp    tipos de la traza y verificar_traza()
  rw.cpp                  programa principal: argumentos, hebras, registro,
                          invariantes, mediciones y resumen
  test_verificador.cpp    prueba del verificador con trazas sintéticas
  scripts/e1.sh           experimento E1 (corrección y prioridades)
  scripts/resumir_e1.py   promedios de E1 a partir de resultados/e1.csv
  scripts/e2.sh           experimento E2 (costo de sincronización)
  scripts/trazas.sh       trazas cortas por política para el anexo
  resultados/             CSV y trazas generados por los scripts

COMPILACIÓN (Linux o WSL, g++ con C++17)

  make            genera ./rw
  make tsan       genera ./rw-tsan con ThreadSanitizer
                  En algunos kernels rw-tsan falla con "unexpected memory
                  mapping"; ejecutar con setarch $(uname -m) -R ./rw-tsan ...
                  TSan solo revisa los entrelazamientos que ocurrieron en esa
                  ejecución: la ausencia de alertas no prueba que no haya
                  carreras ni que el programa sea correcto.
  make test       compila y ejecuta ./test_verificador
  make clean

EJECUCIÓN

  ./rw <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]

  modo       cond (monitor) | atomic (CAS; solo con politica escritores)
  politica   lectores | escritores | fifo
  L, E       L >= 1, E >= 1, L + E <= 1000
  K          operaciones por hebra, K >= 1
  dur_*_us   duración de cada lectura/escritura simulada, >= 0
  notraza    desactiva la traza y su verificación (para E2)

  Ejemplos:
    ./rw cond escritores 6 2 100 200 500
    ./rw atomic escritores 6 2 100 200 500
    ./rw cond escritores 6 2 100 200 500 notraza

  El programa termina con código 0 si correcto=SI y 1 en otro caso
  (argumentos inválidos, falla al crear hebras o verificación fallida).

  Con la variable de entorno RW_TRAZA=<archivo>, el modo cond con traza
  guarda además la traza completa, una anotación por línea:
  <n_anotacion> <hebra> <tipo> <accion> <turno>.

SALIDA

  Resumen en pares clave=valor: modo, política, L, E, K, operaciones,
  version y doble_version finales, inconsistencias, solapamientos de
  escritoras, máximo de lectoras simultáneas, tiempo de pared, tiempo de
  creación de hebras, tiempo de CPU del proceso, espera promedio y máxima
  de lectoras y escritoras, y correcto=SI/NO. El modo cond con traza agrega
  politica_ok=SI/NO y evidencia; el modo atomic agrega los intentos
  fallidos por causa (recurso ocupado, escritoras esperando, CAS fallido).

REPRODUCIR LOS RESULTADOS

  make
  scripts/e1.sh 5      # 5 configs x 4 variantes x 5 ejecuciones
                       # -> resultados/e1.csv y resultados/e1_promedios.csv
  scripts/e2.sh 5      # escritores cond vs atomic, notraza, 8/8 con K=10000
                       # -> resultados/e2.csv y resultados/e2_promedios.csv
  scripts/trazas.sh    # -> resultados/traza_{lectores,escritores,fifo}.txt

  Los tiempos dependen del equipo. E1 se midió en Linux Mint 22.1 (12 CPU
  x86_64, g++ 13.3) y E2 en WSL2 (16 CPU x86_64, g++ 15.2).

  Datos del informe versionados en resultados/:
    e1_promedios.csv   tabla E1 (promedios de 5 ejecuciones por caso)
    e2.csv             las 50 ejecuciones crudas de E2
    e2_promedios.csv   tabla E2 (promedios de 5 ejecuciones por caso)
  El resto de resultados/ (e1.csv, trazas) se genera y no se versiona.
  Volver a correr los scripts sobrescribe estos archivos con las mediciones
  del equipo donde se ejecuten; en otro equipo los tiempos cambian.
