#include "monitor_rw.hpp"

#include <charconv>
#include <climits>
#include <iostream>
#include <string_view>
#include <system_error>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

namespace {

struct Registro {
    long version = 0;
    long doble_version = 0;
};

void simular_trabajo(long duracion_us) {
    // Los tramos mantienen acotada la conversión interna de sleep_for.
    while (duracion_us > 0) {
        const long tramo = std::min(duracion_us, 1000000000L);
        std::this_thread::sleep_for(std::chrono::microseconds(tramo));
        duracion_us -= tramo;
    }
}

struct Configuracion {
    std::string_view modo;
    Politica politica;
    long lectoras;
    long escritoras;
    long operaciones;
    long dur_lec_us;
    long dur_esc_us;
    bool guardar_traza;
};

bool leer_entero(std::string_view texto, long& valor) {
    const char* fin = texto.data() + texto.size();
    const auto resultado = std::from_chars(texto.data(), fin, valor);
    return resultado.ec == std::errc{} && resultado.ptr == fin;
}

const char* leer_configuracion(int argc, char* argv[], Configuracion& config) {
    if (argc != 8 && argc != 9) {
        return "cantidad de argumentos inválida";
    }

    config.modo = argv[1];
    if (config.modo != "cond" && config.modo != "atomic") {
        return "el modo debe ser cond o atomic";
    }

    const std::string_view politica = argv[2];
    if (politica == "lectores") {
        config.politica = Politica::Lectores;
    } else if (politica == "escritores") {
        config.politica = Politica::Escritores;
    } else if (politica == "fifo") {
        config.politica = Politica::Fifo;
    } else {
        return "la política debe ser lectores, escritores o fifo";
    }

    if (config.modo == "atomic" && config.politica != Politica::Escritores) {
        return "el modo atomic solo admite la política escritores";
    }

    if (argc == 9 && std::string_view(argv[8]) != "notraza") {
        return "el argumento opcional debe ser notraza";
    }
    config.guardar_traza = config.modo == "cond" && argc == 8;

    if (!leer_entero(argv[3], config.lectoras) ||
        !leer_entero(argv[4], config.escritoras) ||
        config.lectoras < 1 || config.lectoras >= 1000 ||
        config.escritoras < 1 || config.escritoras > 1000 - config.lectoras) {
        return "L y E deben ser positivos y sumar como máximo 1000";
    }

    if (!leer_entero(argv[5], config.operaciones) || config.operaciones < 1) {
        return "K debe ser un entero positivo";
    }

    if (!leer_entero(argv[6], config.dur_lec_us) ||
        !leer_entero(argv[7], config.dur_esc_us) ||
        config.dur_lec_us < 0 || config.dur_esc_us < 0) {
        return "las duraciones deben ser enteros no negativos";
    }

    // R1: dividir primero evita desbordar durante la propia validación.
    if (config.operaciones > LONG_MAX / (2 * config.escritoras) ||
        config.operaciones > LONG_MAX / (config.lectoras + config.escritoras)) {
        return "2*E*K o (L+E)*K excede LONG_MAX";
    }

    return nullptr;
}

} // namespace

int main(int argc, char* argv[]) {
    Configuracion config{};
    if (const char* error = leer_configuracion(argc, argv, config)) {
        std::cerr << "Error: " << error << '\n'
                  << "Uso: ./rw <modo> <politica> <L> <E> <K> "
                     "<dur_lec_us> <dur_esc_us> [notraza]\n";
        return 1;
    }

    if (config.modo == "atomic") {
        std::cerr << "Error: el modo atomic aún no está conectado\n";
        return 1;
    }

    MonitorRW monitor(config.politica, config.guardar_traza);
    ControlRW& control = monitor;
    Registro registro;

    // R2: cada lectora suma 1 y cada escritora suma 1024.
    // Como hay hasta 1000 hebras, una sola lectura distingue ambos grupos.
    constexpr int unidad_escritora = 1024;
    std::atomic<int> diagnostico{0};
    std::atomic<int> max_lectoras{0};
    std::atomic<long> inconsistencias{0};
    std::atomic<long> solapamientos{0};

    const int cantidad = static_cast<int>(config.lectoras + config.escritoras);
    std::vector<std::thread> hebras;
    hebras.reserve(cantidad);

    const auto trabajar = [&](int id) {
        id_hebra = id;
        const bool lectora = id < config.lectoras;

        for (long i = 0; i < config.operaciones; ++i) {
            if (lectora) {
                control.entrar_lectura();

                const int anteriores = diagnostico.fetch_add(1);
                if (anteriores >= unidad_escritora) {
                    ++solapamientos;
                }

                const int simultaneas = anteriores % unidad_escritora + 1;
                int maximo = max_lectoras.load();
                while (maximo < simultaneas &&
                       !max_lectoras.compare_exchange_weak(maximo, simultaneas)) {
                    // Si otra hebra actualizó el máximo, CAS refresca maximo.
                }

                const long version = registro.version;
                const long doble_version = registro.doble_version;
                if (doble_version != 2 * version) {
                    ++inconsistencias;
                }

                simular_trabajo(config.dur_lec_us);
                diagnostico.fetch_sub(1);
                control.salir_lectura();
            } else {
                control.entrar_escritura();

                const int anteriores = diagnostico.fetch_add(unidad_escritora);
                if (anteriores != 0) {
                    ++solapamientos;
                }

                ++registro.version;
                registro.doble_version = 2 * registro.version;

                simular_trabajo(config.dur_esc_us);
                diagnostico.fetch_sub(unidad_escritora);
                control.salir_escritura();
            }
        }
    };

    bool creacion_ok = true;
    try {
        for (int id = 0; id < cantidad; ++id) {
            hebras.emplace_back(trabajar, id);
        }
    } catch (const std::system_error& error) {
        std::cerr << "Error al crear una hebra: " << error.what() << '\n';
        creacion_ok = false;
    }

    for (auto& hebra : hebras) {
        hebra.join();
    }
    if (!creacion_ok) {
        return 1;
    }

    const long esperada = config.escritoras * config.operaciones;
    const bool invariantes_ok = registro.version == esperada &&
                          registro.doble_version == 2 * esperada &&
                          inconsistencias.load() == 0 &&
                          solapamientos.load() == 0 &&
                          diagnostico.load() == 0;

    ResultadoTraza resultado;
    if (config.guardar_traza) {
        resultado = verificar_traza(monitor.obtener_traza(), config.politica);

        std::cout << "politica_ok=" << (resultado.ok ? "SI" : "NO")
                  << " evidencia=" << resultado.evidencia << '\n';

        if (!resultado.ok) {
            std::cerr << "Traza inválida en la anotación " << resultado.indice
                      << ": " << resultado.regla << '\n';
        }
    }

    const bool correcto = invariantes_ok && resultado.ok;

    std::cout << "version=" << registro.version
              << " doble_version=" << registro.doble_version << '\n'
              << "inconsistencias=" << inconsistencias.load()
              << " solapamientos=" << solapamientos.load()
              << " max_lectoras_simultaneas=" << max_lectoras.load() << '\n'
              << "correcto=" << (correcto ? "SI" : "NO") << '\n';

    return correcto ? 0 : 1;
}