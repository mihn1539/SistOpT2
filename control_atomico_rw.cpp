#include "control_atomico_rw.hpp"

#include <thread>

namespace {

constexpr std::uint64_t UNA_LECTORA = 1;
constexpr std::uint64_t MASCARA_LECTORAS = 0xFFFF;
constexpr std::uint64_t ESCRITORA_ACTIVA = std::uint64_t{1} << 16;
constexpr std::uint64_t UNA_ESPERANDO = std::uint64_t{1} << 32;
constexpr std::uint64_t MASCARA_ESPERANDO = std::uint64_t{0xFFFF} << 32;

thread_local EstadisticasAtomicas estadisticas;

} // namespace

// Lectora: entra con un CAS s -> s + 1 solo si en ESA misma palabra no hay escritora activa
// ni esperando. Si otra hebra cambió la palabra entre el load y el CAS, el CAS falla y se reintenta.
void ControlAtomicoRW::entrar_lectura() {
    for (;;) {
        std::uint64_t s = estado.load();
        if (s & ESCRITORA_ACTIVA) {
            ++estadisticas.recurso_ocupado;
        } else if (s & MASCARA_ESPERANDO) {
            ++estadisticas.escritoras_esperando;
        } else if (estado.compare_exchange_weak(s, s + UNA_LECTORA)) {
            return;
        } else {
            ++estadisticas.cas_fallido;
        }
        std::this_thread::yield();
    }
}

void ControlAtomicoRW::salir_lectura() {
    estado.fetch_sub(UNA_LECTORA);
}

// Escritora: primero se registra como esperando (desde ahí ninguna lectora nueva entra) y luego
// reintenta un CAS que, en un solo paso, la descuenta de las esperando y la marca activa.
void ControlAtomicoRW::entrar_escritura() {
    estado.fetch_add(UNA_ESPERANDO);
    for (;;) {
        std::uint64_t s = estado.load();
        if ((s & ESCRITORA_ACTIVA) || (s & MASCARA_LECTORAS)) {
            ++estadisticas.recurso_ocupado;
        } else if (estado.compare_exchange_weak(s, s - UNA_ESPERANDO + ESCRITORA_ACTIVA)) {
            return;
        } else {
            ++estadisticas.cas_fallido;
        }
        std::this_thread::yield();
    }
}

void ControlAtomicoRW::salir_escritura() {
    estado.fetch_sub(ESCRITORA_ACTIVA);
}

void ControlAtomicoRW::reiniciar_estadisticas_locales() {
    estadisticas = {};
}

EstadisticasAtomicas ControlAtomicoRW::obtener_estadisticas_locales() {
    return estadisticas;
}
