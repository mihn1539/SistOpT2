// Prueba del verificador con trazas sintéticas: válidas y con una violación conocida.
// Compilar y ejecutar con: make test
#include "verificador.hpp"

#include <cassert>
#include <iostream>

namespace {

constexpr Tipo L = Tipo::Lectora;
constexpr Tipo E = Tipo::Escritora;
constexpr Accion P = Accion::Pide;
constexpr Accion N = Accion::Entra;
constexpr Accion S = Accion::Sale;

void esperar_ok(const std::vector<AnotacionTraza>& t, Politica p, std::size_t evidencia) {
    const ResultadoTraza r = verificar_traza(t, p);
    assert(r.ok);
    assert(r.evidencia == evidencia);
}

void esperar_falla(const std::vector<AnotacionTraza>& t, Politica p, std::size_t indice) {
    const ResultadoTraza r = verificar_traza(t, p);
    assert(!r.ok);
    assert(r.indice == indice);
}

}  // namespace

int main() {
    // Todas: una lectora entra con una escritora activa.
    esperar_falla({{0, E, P, -1}, {0, E, N, -1}, {1, L, P, -1}, {1, L, N, -1}},
                  Politica::Escritores, 3);
    // Todas: una escritora entra con una lectora activa.
    esperar_falla({{0, L, P, -1}, {0, L, N, -1}, {1, E, P, -1}, {1, E, N, -1}},
                  Politica::Lectores, 3);

    // Lectores: la lectora pendiente entra antes que la escritora (evidencia 1).
    const std::vector<AnotacionTraza> lectores_ok = {
        {0, E, P, -1}, {0, E, N, -1}, {1, L, P, -1}, {2, E, P, -1},
        {0, E, S, -1}, {1, L, N, -1}, {1, L, S, -1}, {2, E, N, -1}, {2, E, S, -1}};
    esperar_ok(lectores_ok, Politica::Lectores, 1);
    // Lectores: la escritora adelanta a la lectora pendiente.
    esperar_falla({{0, E, P, -1}, {0, E, N, -1}, {1, L, P, -1}, {2, E, P, -1},
                   {0, E, S, -1}, {2, E, N, -1}},
                  Politica::Lectores, 5);
    // Lectores: una lectora pide sin escritora activa y no entra de inmediato.
    esperar_falla({{0, L, P, -1}, {1, E, P, -1}, {0, L, N, -1}}, Politica::Lectores, 0);

    // Escritores: la lectora pide con escritora pendiente y entra después (evidencia 1).
    const std::vector<AnotacionTraza> escritores_ok = {
        {0, L, P, -1}, {0, L, N, -1}, {1, E, P, -1}, {2, L, P, -1},
        {0, L, S, -1}, {1, E, N, -1}, {1, E, S, -1}, {2, L, N, -1}, {2, L, S, -1}};
    esperar_ok(escritores_ok, Politica::Escritores, 1);
    // Escritores: la lectora entra con la escritora aún pendiente.
    esperar_falla({{0, L, P, -1}, {0, L, N, -1}, {1, E, P, -1}, {2, L, P, -1}, {2, L, N, -1}},
                  Politica::Escritores, 4);

    // FIFO: dos lectoras consecutivas juntas y luego la escritora (evidencia 1).
    const std::vector<AnotacionTraza> fifo_ok = {
        {0, L, P, 0}, {0, L, N, 0}, {1, L, P, 1}, {1, L, N, 1}, {2, E, P, 2},
        {0, L, S, 0}, {1, L, S, 1}, {2, E, N, 2}, {2, E, S, 2}};
    esperar_ok(fifo_ok, Politica::Fifo, 1);
    // FIFO: la lectora con turno 2 adelanta a la escritora con turno 1.
    esperar_falla({{0, L, P, 0}, {0, L, N, 0}, {1, E, P, 1}, {2, L, P, 2}, {2, L, N, 2}},
                  Politica::Fifo, 4);
    // FIFO: turnos de Pide no consecutivos.
    esperar_falla({{0, L, P, 0}, {1, L, P, 2}}, Politica::Fifo, 1);

    // Solicitud que nunca termina.
    esperar_falla({{0, L, P, -1}, {0, L, N, -1}}, Politica::Lectores, 2);

    std::cout << "test_verificador: todos los casos OK\n";
    return 0;
}
