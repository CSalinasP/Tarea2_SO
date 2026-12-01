#include "lectores_escritores.hpp"

#include <chrono>
#include <memory>
#include <iostream>
#include <stdexcept>
#include <thread>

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
    // 2. Crear L lectoras y E escritoras con std::thread. 
    std::vector<std::thread> hebras;
    hebras.reserve(config.lectores + config.escritores);

    try{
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
    }
    catch (...) {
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

    ResultadoEjecucion resultado{};
    resultado.version_final = registro.version;
    resultado.doble_version_final = registro.doble_version;
    resultado.inconsistencias = diagnostico.inconsistencias.load(std::memory_order_relaxed);
    resultado.violaciones_exclusion = diagnostico.violaciones_exclusion.load(std::memory_order_relaxed);
    resultado.max_lectoras_simultaneas = diagnostico.max_lectoras_simultaneas.load(std::memory_order_relaxed);

    resultado.correcto = verificar_invariantes(config, resultado);
    acumular_fallos(stats_lectoras, resultado);
    acumular_fallos(stats_escritoras, resultado);

    if (config.modo == Modo::Cond && config.traza) {
        auto& monitor = static_cast<MonitorRW&>(*control);
        resultado.resultado_traza = verificar_traza(monitor.obtener_traza(), config.politica);
        resultado.traza_verificada = true;
        const auto& revision = resultado.resultado_traza;
        std::cout << "politica_ok=" << (revision.politica_ok ? "SI" : "NO")
                  << " evidencia=" << revision.evidencia << '\n';
        if (!revision.politica_ok)
            std::cerr << "Anotacion " << revision.indice_error << ": " << revision.regla_incumplida << '\n';
    } else if (config.modo == Modo::Atomic) {
        std::cout << "correcto=" << (resultado.correcto ? "SI" : "NO")
                  << " version_final=" << resultado.version_final
                  << " doble_version_final=" << resultado.doble_version_final
                  << " inconsistencias=" << resultado.inconsistencias
                  << " violaciones_exclusion=" << resultado.violaciones_exclusion
                  << " fallos_recurso_ocupado=" << resultado.fallos_recurso_ocupado
                  << " fallos_escritoras_esperando=" << resultado.fallos_escritoras_esperando
                  << " fallos_cas=" << resultado.fallos_cas << '\n';
    }
}
