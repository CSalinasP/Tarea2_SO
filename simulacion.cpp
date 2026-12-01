
#include "lectores_escritores.hpp"

#include <chrono>
#include <memory>
#include <thread>
#include <vector>

typedef std::chrono::steady_clock Reloj;
typedef std::chrono::duration<double> Segundos;

void simular_trabajo(long duracion_us) {
    if (duracion_us > 0) {
        std::this_thread::sleep_for(
            std::chrono::microseconds(duracion_us)
        );
    }
}

void ejecutar(const Configuracion& config) {
    std::unique_ptr<ControlRW> control;

    if (config.modo == Modo::Cond) {
        control = std::make_unique<MonitorRW>(
            config.politica, config.traza
        );
    } else {
        control = std::make_unique<ControlAtomicoRW>();
    }

    Registro registro;
    Diagnostico diagnostico;
    std::vector<EstadisticasHebra> stats_lectoras(config.lectores);
    std::vector<EstadisticasHebra> stats_escritoras(config.escritores);
    std::vector<std::thread> hebras;
    hebras.reserve(config.lectores + config.escritores);

    const Reloj::time_point inicio_pared = Reloj::now();
    const double inicio_cpu = obtener_tiempo_cpu_s();

    try {
        for (long i = 0; i < config.lectores; ++i) {
            hebras.emplace_back(
                ejecutar_lectora,
                static_cast<int>(i),
                std::cref(config),
                std::ref(*control),
                std::ref(registro),
                std::ref(diagnostico),
                std::ref(stats_lectoras[i])
            );
        }

        for (long i = 0; i < config.escritores; ++i) {
            hebras.emplace_back(
                ejecutar_escritora,
                static_cast<int>(config.lectores + i),
                std::cref(config),
                std::ref(*control),
                std::ref(registro),
                std::ref(diagnostico),
                std::ref(stats_escritoras[i])
            );
        }
    } catch (...) {
        for (auto& hebra : hebras) {
            if (hebra.joinable()) {
                hebra.join();
            }
        }
        throw;
    }

    for (auto& hebra : hebras) {
        if (hebra.joinable()) {
            hebra.join();
        }
    }

    const Reloj::time_point fin_pared = Reloj::now();
    const double fin_cpu = obtener_tiempo_cpu_s();

    ResultadoEjecucion resultado{};
    resultado.version_final = registro.version;
    resultado.doble_version_final = registro.doble_version;
    resultado.inconsistencias = diagnostico.inconsistencias.load(std::memory_order_relaxed);
    resultado.violaciones_exclusion = diagnostico.violaciones_exclusion.load(std::memory_order_relaxed);
    resultado.max_lectoras_simultaneas = diagnostico.max_lectoras_simultaneas.load(std::memory_order_relaxed);

    resultado.tiempo_pared_s = Segundos(fin_pared - inicio_pared).count();
    resultado.tiempo_cpu_s = fin_cpu - inicio_cpu;
    resultado.espera_lectoras = resumir_esperas(stats_lectoras);
    resultado.espera_escritoras = resumir_esperas(stats_escritoras);

    acumular_fallos(stats_lectoras, resultado);
    acumular_fallos(stats_escritoras, resultado);
    resultado.correcto = verificar_invariantes(config, resultado);

    if (config.modo == Modo::Cond && config.traza) {
        auto& monitor = static_cast<MonitorRW&>(*control);
        resultado.resultado_traza = verificar_traza(monitor.obtener_traza(), config.politica);
        resultado.traza_verificada = true;
    }

    imprimir_resultados(config, resultado);
}


