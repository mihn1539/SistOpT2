#include "verificador.hpp"

#include <unordered_map>

thread_local int id_hebra = -1;

ResultadoTraza verificar_traza(const std::vector<AnotacionTraza>& traza,
                               Politica politica) {
    struct Solicitud {
        Tipo tipo;
        long turno;
        bool activa;
    };

    std::unordered_map<int, Solicitud> solicitudes;
    int lectoras_activas = 0;
    int escritoras_activas = 0;
    int lectoras_pendientes = 0;
    int escritoras_pendientes = 0;
    long siguiente_pide = 0;
    long siguiente_entra = 0;
    ResultadoTraza resultado;

    const auto error = [&](std::size_t indice, const char* regla) {
        resultado.ok = false;
        resultado.indice = indice;
        resultado.regla = regla;
        return resultado;
    };

    for (std::size_t i = 0; i < traza.size(); ++i) {
        const auto& evento = traza[i];
        const bool lectora = evento.tipo == Tipo::Lectora;
        int& pendientes = lectora ? lectoras_pendientes : escritoras_pendientes;
        int& activas = lectora ? lectoras_activas : escritoras_activas;

        if (evento.accion == Accion::Pide) {
            const long turno = politica == Politica::Fifo ? siguiente_pide++ : -1;
            if (evento.turno != turno) {
                return error(i, "turno de solicitud incorrecto");
            }

            const auto insercion = solicitudes.emplace(
                evento.hebra, Solicitud{evento.tipo, evento.turno, false});
            if (!insercion.second) {
                return error(i, "la hebra ya tiene una solicitud");
            }

            ++pendientes;
            if (lectora && politica == Politica::Lectores && escritoras_activas == 0) {
                if (i + 1 == traza.size() ||
                    traza[i + 1].hebra != evento.hebra ||
                    traza[i + 1].accion != Accion::Entra) {
                    return error(i, "la lectora debía entrar inmediatamente");
                }
            }
            if (lectora && politica == Politica::Escritores && escritoras_pendientes > 0) {
                ++resultado.evidencia;
            }
            continue;
        }

        auto it = solicitudes.find(evento.hebra);
        if (it == solicitudes.end() || it->second.tipo != evento.tipo ||
            it->second.turno != evento.turno) {
            return error(i, "evento sin una solicitud correspondiente");
        }

        if (evento.accion == Accion::Sale) {
            if (!it->second.activa) {
                return error(i, "salida antes de entrar");
            }
            --activas;
            solicitudes.erase(it);
            continue;
        }

        if (it->second.activa) {
            return error(i, "admisión duplicada");
        }

        // Comprobamos las reglas contra el estado anterior a esta admisión.
        if (escritoras_activas > 0 || (!lectora && lectoras_activas > 0)) {
            return error(i, "se violó la exclusión de escritoras");
        }
        if (politica == Politica::Lectores && !lectora && lectoras_pendientes > 0) {
            return error(i, "una escritora adelantó a lectoras pendientes");
        }
        if (politica == Politica::Escritores && lectora && escritoras_pendientes > 0) {
            return error(i, "una lectora adelantó a escritoras pendientes");
        }
        if (politica == Politica::Fifo && evento.turno != siguiente_entra++) {
            return error(i, "se alteró el orden FIFO");
        }

        if (lectora && ((politica == Politica::Lectores && escritoras_pendientes > 0) ||
                        (politica == Politica::Fifo && lectoras_activas > 0))) {
            ++resultado.evidencia;
        }

        --pendientes;
        ++activas;
        it->second.activa = true;
    }

    if (!solicitudes.empty()) {
        return error(traza.size(), "fin de la traza con solicitudes sin completar");
    }

    return resultado;
}