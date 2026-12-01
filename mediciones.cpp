

#include "lectores_escritores.hpp"

#include <ctime>
#include <iomanip>
#include <iostream>
#include <stdexcept>


double obtener_tiempo_cpu_s() {
    timespec ts{};
    if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts) != 0) {
        throw std::runtime_error("Error al obtener el tiempo de CPU del proceso.");
    }
    return static_cast<double>(ts.tv_sec) +
           static_cast<double>(ts.tv_nsec) * 1e-9;
}

ResumenEspera resumir_esperas(
    const std::vector<EstadisticasHebra>& estadisticas 
) {
    ResumenEspera resumen{};
    long total_operaciones = 0;
    double suma_esperas_us = 0.0;

    for (const auto& e : estadisticas) {
        total_operaciones += e.operaciones_completadas;
        suma_esperas_us += e.espera_total_us;
        if (e.espera_maxima_us > resumen.maximo_us) {
            resumen.maximo_us = e.espera_maxima_us;
        }
    }

    if (total_operaciones > 0) {
        resumen.promedio_us = suma_esperas_us / static_cast<double>(total_operaciones);
    }

    return resumen;
}

void acumular_fallos(
   const std::vector<EstadisticasHebra>& estadisticas,
    ResultadoEjecucion& resultado
) {
    for (const auto& e : estadisticas) {
        resultado.fallos_recurso_ocupado += e.fallos_recurso_ocupado;
        resultado.fallos_escritoras_esperando += e.fallos_escritoras_esperando;
        resultado.fallos_cas += e.fallos_cas;
    }
}

void imprimir_resultados(
    const Configuracion&  config ,
    const ResultadoEjecucion&  resultado 
) {
const char* modo = (config.modo == Modo::Cond) ? "cond" : "atomic";
    const char* politica = (config.politica == Politica::Lectores)
        ? "lectores"
        : (config.politica == Politica::Escritores ? "escritores" : "fifo");

    std::cout << "modo=" << modo
              << " politica=" << politica
              << " L=" << config.lectores
              << " E=" << config.escritores
              << " K=" << config.operaciones
              << " dur_lec_us=" << config.duracion_lectura_us
              << " dur_esc_us=" << config.duracion_escritura_us
              << '\n';

    std::cout << "version_final=" << resultado.version_final
              << " doble_version_final=" << resultado.doble_version_final
              << " inconsistencias=" << resultado.inconsistencias
              << " violaciones_exclusion=" << resultado.violaciones_exclusion
              << " max_lectoras_simultaneas=" << resultado.max_lectoras_simultaneas
              << " correcto=" << (resultado.correcto ? "SI" : "NO")
              << '\n';

    std::cout << std::fixed << std::setprecision(6)
              << "tiempo_pared_s=" << resultado.tiempo_pared_s
              << " tiempo_cpu_s=" << resultado.tiempo_cpu_s
              << '\n';

    std::cout << std::fixed << std::setprecision(2)
              << "espera_lectoras_prom_us=" << resultado.espera_lectoras.promedio_us
              << " espera_lectoras_max_us=" << resultado.espera_lectoras.maximo_us
              << " espera_escritoras_prom_us=" << resultado.espera_escritoras.promedio_us
              << " espera_escritoras_max_us=" << resultado.espera_escritoras.maximo_us
              << '\n';

    if (config.modo == Modo::Atomic) {
        std::cout << "fallos_recurso_ocupado=" << resultado.fallos_recurso_ocupado
                  << " fallos_escritoras_esperando=" << resultado.fallos_escritoras_esperando
                  << " fallos_cas=" << resultado.fallos_cas
                  << '\n';
    }

    if (resultado.traza_verificada) {
        const auto& revision = resultado.resultado_traza;
        std::cout << "politica_ok=" << (revision.politica_ok ? "SI" : "NO")
                  << " evidencia=" << revision.evidencia
                  << '\n';
        if (!revision.politica_ok) {
            std::cerr << "Anotacion " << revision.indice_error
                      << ": " << revision.regla_incumplida << '\n';
        }
    }
}
