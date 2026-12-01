#include "monitor_rw.hpp"
#include "control_atomico_rw.hpp"


#include <charconv>
#include <climits>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <memory>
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

struct MetricasHebra {
    double espera_total_us = 0.0;
    double espera_max_us = 0.0;
    EstadisticasAtomicas atomicas{};
};

void simular_trabajo(long duracion_us) {
    // Los tramos mantienen acotada la conversión interna de sleep_for.
    while (duracion_us > 0) {
        const long tramo = std::min(duracion_us, 1000000000L);
        std::this_thread::sleep_for(std::chrono::microseconds(tramo));
        duracion_us -= tramo;
    }
}
double obtener_tiempo_cpu_ms() {
#if defined(CLOCK_PROCESS_CPUTIME_ID)
    struct timespec ts {};
    if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts) == 0) {
        return static_cast<double>(ts.tv_sec) * 1000.0 +
               static_cast<double>(ts.tv_nsec) / 1e6;
    }
#endif
    return 0.0;
}

const char* nombre_politica(Politica p) {
    switch (p) {
        case Politica::Lectores:
            return "lectores";
        case Politica::Escritores:
            return "escritores";
        case Politica::Fifo:
            return "fifo";
    }
    return "desconocida";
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

    std::unique_ptr<MonitorRW> monitor;
    std::unique_ptr<ControlAtomicoRW> atomico;
    ControlRW* control = nullptr;

    if (config.modo == "cond") {
        monitor = std::make_unique<MonitorRW>(config.politica, config.guardar_traza);
        control = monitor.get();
    } else {
        atomico = std::make_unique<ControlAtomicoRW>();
        control = atomico.get();
    }

    Registro registro{};

    // R2: cada lectora suma 1 y cada escritora suma 1024.
    // Como hay hasta 1000 hebras, una sola lectura distingue ambos grupos.
    constexpr int unidad_escritora = 1024;
    std::atomic<int> diagnostico{0};
    std::atomic<int> max_lectoras{0};
    std::atomic<long> inconsistencias{0};
    std::atomic<long> solapamientos{0};

    const int cantidad = static_cast<int>(config.lectoras + config.escritoras);
    std::vector<MetricasHebra> metricas(cantidad);
    std::vector<std::thread> hebras;
    hebras.reserve(cantidad);

    const auto trabajar = [&](int id) {
        id_hebra = id;
        ControlAtomicoRW::reiniciar_estadisticas_locales();

        const bool lectora = id < config.lectoras;
        double espera_acum_us = 0.0;
        double espera_max_us = 0.0;

        for (long i = 0; i < config.operaciones; ++i) {
            if (lectora) {
                const auto t0 = std::chrono::steady_clock::now();
                control->entrar_lectura();
                const auto t1 = std::chrono::steady_clock::now();

                const double espera_us =
                    std::chrono::duration<double, std::micro>(t1 - t0).count();
                espera_acum_us += espera_us;
                if (espera_us > espera_max_us) {
                    espera_max_us = espera_us;
                }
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
                control->salir_lectura();
            } else {
                const auto t0 = std::chrono::steady_clock::now();
                control->entrar_escritura();
                const auto t1 = std::chrono::steady_clock::now();

                const double espera_us =
                    std::chrono::duration<double, std::micro>(t1 - t0).count();
                espera_acum_us += espera_us;
                if (espera_us > espera_max_us) {
                    espera_max_us = espera_us;
                }

                const int anteriores = diagnostico.fetch_add(unidad_escritora);
                if (anteriores != 0) {
                    ++solapamientos;
                }

                ++registro.version;
                registro.doble_version = 2 * registro.version;

                simular_trabajo(config.dur_esc_us);
                diagnostico.fetch_sub(unidad_escritora);
                control->salir_escritura();
            }
        }
        metricas[id].espera_total_us = espera_acum_us;
        metricas[id].espera_max_us = espera_max_us;
        metricas[id].atomicas = ControlAtomicoRW::obtener_estadisticas_locales();
    };


    const auto pared_inicio = std::chrono::steady_clock::now();
    const double cpu_inicio_ms = obtener_tiempo_cpu_ms();
    bool creacion_ok = true;
    try {
        for (int id = 0; id < cantidad; ++id) {
            hebras.emplace_back(trabajar, id);
        }
    } catch (const std::system_error& error) {
        std::cerr << "Error al crear una hebra: " << error.what() << '\n';
        creacion_ok = false;
    }

    const auto pared_creacion = std::chrono::steady_clock::now();

    for (auto& hebra : hebras) {
        hebra.join();
    }

    const auto pared_fin = std::chrono::steady_clock::now();
    const double cpu_fin_ms = obtener_tiempo_cpu_ms();
    
    if (!creacion_ok) {
        return 1;
    }

    const double tiempo_pared_ms =
        std::chrono::duration<double, std::milli>(pared_fin - pared_inicio).count();
    const double tiempo_creacion_ms =
        std::chrono::duration<double, std::milli>(pared_creacion - pared_inicio).count();
    const double tiempo_cpu_ms = cpu_fin_ms - cpu_inicio_ms;

    // Agregación tras los join() de tiempos de espera y fallos atómicos
    double suma_espera_lec_us = 0.0;
    double max_espera_lec_us = 0.0;
    double suma_espera_esc_us = 0.0;
    double max_espera_esc_us = 0.0;
    EstadisticasAtomicas total_atomicas{};

    for (int id = 0; id < cantidad; ++id) {
        if (id < config.lectoras) {
            suma_espera_lec_us += metricas[id].espera_total_us;
            max_espera_lec_us = std::max(max_espera_lec_us, metricas[id].espera_max_us);
        } else {
            suma_espera_esc_us += metricas[id].espera_total_us;
            max_espera_esc_us = std::max(max_espera_esc_us, metricas[id].espera_max_us);
        }
        total_atomicas.recurso_ocupado += metricas[id].atomicas.recurso_ocupado;
        total_atomicas.escritoras_esperando += metricas[id].atomicas.escritoras_esperando;
        total_atomicas.cas_fallido += metricas[id].atomicas.cas_fallido;
    }

    const double prom_espera_lec_us =
        suma_espera_lec_us / static_cast<double>(config.lectoras * config.operaciones);
    const double prom_espera_esc_us =
        suma_espera_esc_us / static_cast<double>(config.escritoras * config.operaciones);

    const long esperada = config.escritoras * config.operaciones;
    const bool invariantes_ok = registro.version == esperada &&
                          registro.doble_version == 2 * esperada &&
                          inconsistencias.load() == 0 &&
                          solapamientos.load() == 0 &&
                          diagnostico.load() == 0;

    ResultadoTraza resultado;
    if (config.guardar_traza) {
        const auto traza = monitor->obtener_traza();
        resultado = verificar_traza(traza, config.politica);
        // Opcional: RW_TRAZA=<archivo> guarda la traza para los fragmentos del informe.
        if (const char* ruta = std::getenv("RW_TRAZA")) {
            std::ofstream salida(ruta);
            const char* acciones[] = {"Pide", "Entra", "Sale"};
            for (std::size_t i = 0; i < traza.size(); ++i) {
                const auto& a = traza[i];
                salida << i << ' ' << a.hebra << ' '
                       << (a.tipo == Tipo::Lectora ? "Lectora" : "Escritora") << ' '
                       << acciones[static_cast<int>(a.accion)] << ' ' << a.turno << '\n';
            }
        }
    }

    const bool correcto = invariantes_ok && resultado.ok;

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "modo=" << config.modo
              << " politica=" << nombre_politica(config.politica)
              << " L=" << config.lectoras
              << " E=" << config.escritoras
              << " K=" << config.operaciones
              << " operaciones_lectura=" << config.lectoras * config.operaciones
              << " operaciones_escritura=" << esperada << '\n'
              << "version=" << registro.version
              << " doble_version=" << registro.doble_version
              << " inconsistencias=" << inconsistencias.load()
              << " solapamientos=" << solapamientos.load()
              << " max_lectoras_simultaneas=" << max_lectoras.load() << '\n'
              << "tiempo_pared_ms=" << tiempo_pared_ms
              << " tiempo_creacion_ms=" << tiempo_creacion_ms
              << " tiempo_cpu_ms=" << tiempo_cpu_ms << '\n'
              << "espera_lec_prom_us=" << prom_espera_lec_us
              << " espera_lec_max_us=" << max_espera_lec_us
              << " espera_esc_prom_us=" << prom_espera_esc_us
              << " espera_esc_max_us=" << max_espera_esc_us << '\n';

    if (config.guardar_traza) {
        std::cout << "politica_ok=" << (resultado.ok ? "SI" : "NO")
                  << " evidencia=" << resultado.evidencia << '\n';
        if (!resultado.ok) {
            std::cerr << "Traza inválida en la anotación " << resultado.indice
                      << ": " << resultado.regla << '\n';
        }
    }

    if (config.modo == "atomic") {
        const std::uint64_t total_fallos = total_atomicas.recurso_ocupado +
                                           total_atomicas.escritoras_esperando +
                                           total_atomicas.cas_fallido;
        std::cout << "fallos_recurso_ocupado=" << total_atomicas.recurso_ocupado
                  << " fallos_escritoras_esperando=" << total_atomicas.escritoras_esperando
                  << " fallos_cas=" << total_atomicas.cas_fallido
                  << " fallos_totales=" << total_fallos << '\n';
    }

    std::cout << "correcto=" << (correcto ? "SI" : "NO") << '\n';

    return correcto ? 0 : 1;
}