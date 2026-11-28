#pragma once

#include "control_rw.hpp"

#include <cstddef>
#include <string>
#include <vector>

// Rol de la hebra que realiza la operación sobre el registro.
enum class Tipo { Lectora, Escritora };

// Hitos del ciclo de vida de una solicitud dentro del monitor:
// - Pide:  la hebra acaba de entrar al método y adquirió el mutex, antes de esperar.
// - Entra: obtuvo permiso para acceder al registro (justo antes de salir de entrar_*).
// - Sale:  terminó su operación y libera el recurso (en salir_*).
enum class Accion { Pide, Entra, Sale };

// Registro individual de un evento ocurrido dentro del monitor.
// Como se guarda bajo el mutex del monitor, el orden en el vector refleja
// fielmente la secuencia real en que cambió el estado de admisión.
struct AnotacionTraza {
    int hebra;      // ID lógico asignado a la hebra (0, 1, 2...).
    Tipo tipo;      // Si es lectora o escritora.
    Accion accion;  // Qué etapa de la solicitud ocurrió.
    long turno;     // Orden de llegada en política FIFO; -1 cuando no aplica.
};

// Identificador propio de cada hebra. Cada hilo lo inicializa al arrancar
// para que el monitor sepa quién está pidiendo o liberando el recurso sin
// tener que pasarlo como argumento en la interfaz de ControlRW.
extern thread_local int id_hebra;

// Resumen de la auditoría posterior a la ejecución de las hebras.
struct ResultadoTraza {
    bool ok = true;              // false si se violó alguna invariante o regla de prioridad.
    std::size_t evidencia = 0;   // Veces que la política realmente se puso a prueba en la corrida.
    std::size_t indice = 0;      // Índice (desde 0) de la anotación donde se detectó el primer fallo.
    std::string regla;           // Descripción breve de la regla incumplida, si ok == false.
};

// Recorre la traza completa tras el join() de todas las hebras, reconstruyendo
// cuántas lectoras y escritoras estaban activas o esperando en cada instante
// para comprobar que se respetaron tanto la exclusión mutua como la política.
ResultadoTraza verificar_traza(const std::vector<AnotacionTraza>& traza,
                               Politica politica);