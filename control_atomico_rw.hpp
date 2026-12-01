#pragma once

#include "control_rw.hpp"

#include <atomic>
#include <cstdint>

// Intentos de admisión fallidos de una hebra, separados por causa (R10).
struct EstadisticasAtomicas {
    std::uint64_t recurso_ocupado = 0;       // escritora activa o, para una escritora, lectoras activas
    std::uint64_t escritoras_esperando = 0;  // solo lectoras
    std::uint64_t cas_fallido = 0;           // otra hebra cambió la palabra o fallo espurio
};

// Prioridad de escritores (R4) con una sola palabra atómica y CAS (R8–R9). No es un monitor:
// no hay mutex y la espera es activa.
//
// Formato de la palabra `estado`:
//   bits  0–15  lectoras activas
//   bit   16    escritora activa
//   bits 32–47  escritoras esperando
// Con L + E <= 1000 ningún contador supera 999 < 2^16, así que no se desbordan ni invaden el
// campo vecino. Los bits 17–31 y 48–63 quedan en cero.
class ControlAtomicoRW : public ControlRW {
public:
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free);

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

    // Contadores de la hebra que llama (thread_local); se suman en rw.cpp después de los join().
    static void reiniciar_estadisticas_locales();
    static EstadisticasAtomicas obtener_estadisticas_locales();

private:
    std::atomic<std::uint64_t> estado{0};
};
