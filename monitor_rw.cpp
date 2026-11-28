#include "monitor_rw.hpp"

namespace {

// El programa usa un monitor y cada hebra realiza una solicitud a la vez.
// Guardamos el turno para registrarlo también en Sale.
thread_local long turno_activo = -1;

} // namespace

MonitorRW::MonitorRW(Politica p) : MonitorRW(p, true) {}

MonitorRW::MonitorRW(Politica p, bool guardar)
    : politica(p), guardar_traza(guardar) {}

void MonitorRW::entrar_lectura() {
    entrar(Tipo::Lectora);
}

void MonitorRW::salir_lectura() {
    salir(Tipo::Lectora);
}

void MonitorRW::entrar_escritura() {
    entrar(Tipo::Escritora);
}

void MonitorRW::salir_escritura() {
    salir(Tipo::Escritora);
}

void MonitorRW::entrar(Tipo tipo) {
    std::unique_lock<std::mutex> lock(m);

    const bool lectora = tipo == Tipo::Lectora;
    int& pendientes = lectora ? lectoras_pendientes : escritoras_pendientes;
    const long turno = politica == Politica::Fifo ? siguiente_turno++ : -1;

    ++pendientes;
    anotar(tipo, Accion::Pide, turno);

    // R3–R5: primero comprobamos la exclusión y luego la prioridad.
    cv.wait(lock, [&] {
        if (escritora_activa || (!lectora && lectoras_activas > 0)) {
            return false;
        }

        if (politica == Politica::Fifo) {
            return turno == turno_admision;
        }

        if (lectora) {
            return politica != Politica::Escritores || escritoras_pendientes == 0;
        }

        return politica != Politica::Lectores || lectoras_pendientes == 0;
    });

    --pendientes;
    if (lectora) {
        ++lectoras_activas;
    } else {
        escritora_activa = true;
    }

    turno_activo = turno;
    anotar(tipo, Accion::Entra, turno);

    if (politica == Politica::Fifo) {
        ++turno_admision;
        if (lectora) {
            // La siguiente lectora puede entrar mientras esta sigue leyendo.
            cv.notify_all();
        }
    }
}

void MonitorRW::salir(Tipo tipo) {
    std::lock_guard<std::mutex> lock(m);

    if (tipo == Tipo::Lectora) {
        --lectoras_activas;
    } else {
        escritora_activa = false;
    }

    anotar(tipo, Accion::Sale, turno_activo);

    // Al salir la escritora o la última lectora, el recurso queda libre.
    if (lectoras_activas == 0) {
        cv.notify_all();
    }
}

void MonitorRW::anotar(Tipo tipo, Accion accion, long turno) {
    if (guardar_traza) {
        traza.push_back({id_hebra, tipo, accion, turno});
    }
}

std::vector<AnotacionTraza> MonitorRW::obtener_traza() {
    std::lock_guard<std::mutex> lock(m);
    return traza;
}