#pragma once

#include "verificador.hpp"

#include <condition_variable>
#include <mutex>

class MonitorRW : public ControlRW {
public:
    explicit MonitorRW(Politica p);
    MonitorRW(Politica p, bool guardar_traza);

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

    // Devuelve una copia de la traza bajo el mutex del monitor.
    std::vector<AnotacionTraza> obtener_traza();

private:
    // Rutinas comunes; se llaman con el mutex m ya tomado por el método público.
    void entrar(std::unique_lock<std::mutex>& lock, Tipo tipo);
    void salir(Tipo tipo);
    void anotar(Tipo tipo, Accion accion, long turno);

    Politica politica;
    bool guardar_traza;
    std::mutex m;
    std::condition_variable cv;

    int lectoras_activas = 0;
    int lectoras_pendientes = 0;
    int escritoras_pendientes = 0;
    bool escritora_activa = false;

    long siguiente_turno = 0;
    long turno_admision = 0;
    std::vector<AnotacionTraza> traza;
};