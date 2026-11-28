Tarea 2 de Sistemas Operativos — Lectores y escritores

ESTADO DEL PROYECTO

Está implementado el modo cond. El monitor admite tres políticas:
lectores, escritores y fifo. El programa valida los argumentos,
crea las hebras y comprueba las invariantes del registro compartido.

Con la traza habilitada, el verificador revisa la política de admisión.
El argumento notraza desactiva esa verificación.

Se probaron las tres políticas con 6 lectoras, 2 escritoras y 20
operaciones por hebra. Las tres dieron politica_ok=SI, correcto=SI,
version=40, doble_version=80 y cero inconsistencias y solapamientos.
También se probó FIFO con notraza.

CÓMO PROBAR EL AVANCE

Desde la raíz del repositorio, en Linux o WSL:

  g++ -std=c++17 -O2 -Wall -Wextra -pthread rw.cpp monitor_rw.cpp verificador.cpp -o rw
  ./rw cond fifo 6 2 20 2000 5000

En Windows, con g++ desde PowerShell:

  g++ -std=c++17 -O2 -Wall -Wextra -pthread rw.cpp monitor_rw.cpp verificador.cpp -o rw.exe
  .\rw.exe cond fifo 6 2 20 2000 5000

Cambiar fifo por lectores o escritores para probar las otras políticas.
Agregar notraza al final para desactivar el registro de eventos.

PLAN PARA CONTINUAR

1. Implementar ControlAtomicoRW con prioridad de escritores, estado
   empaquetado y CAS. Conectar atomic escritores en rw.cpp y sumar los
   intentos fallidos por causa después de los join().
2. Agregar las mediciones de pared, CPU y espera por tipo de hebra.
   Usar la misma región de medición para cond y atomic.
3. Crear el Makefile para generar ./rw y actualizar estas instrucciones.
4. Ejecutar E1 y E2 según el PDF, con cinco repeticiones por caso.
   Guardar ejemplos de trazas. Para E2, usar notraza y K=10000 en
   la configuración sin pausas.
5. Preparar el informe y la presentación con el diseño, los resultados
   y la comparación entre espera bloqueante y espera activa.