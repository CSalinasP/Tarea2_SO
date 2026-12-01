#include "lectores_escritores.hpp"
#include <chrono>  //estadisticas para el punto E2
thread_local EstadisticasHebra* estadisticas_hebra_actual = nullptr;
typedef std::chrono::steady_clock Reloj;
typedef std::chrono::duration<double, std::micro> Microsegundos;

void ejecutar_lectora(
    int id,
    const Configuracion& config,
    ControlRW& control,
    Registro& registro,
    Diagnostico& diagnostico,
    EstadisticasHebra& estadisticas
) {
    id_hebra = id;
    estadisticas_hebra_actual = &estadisticas;

    try {
        // TODO: medir cada espera.
        for (long k = 0; k < config.operaciones; ++k) {
            const Reloj::time_point t0 = Reloj::now(); //registro de tiempo cuando inicia y termine
            control.entrar_lectura();
            const Reloj::time_point t1 = Reloj::now();

            registrar_entrada_lectora(diagnostico);

            long v = registro.version;
            long dv = registro.doble_version;
            if (dv != 2 * v) {
                diagnostico.inconsistencias.fetch_add(1, std::memory_order_relaxed);
            }
            
            simular_trabajo(config.duracion_lectura_us);
            registrar_salida_lectora(diagnostico);

            control.salir_lectura();

            const double tiempo_espera_m = Microsegundos(t1 - t0).count();
            estadisticas.espera_total_us += tiempo_espera_m;
            if (tiempo_espera_m > estadisticas.espera_maxima_us)
            {
                estadisticas.espera_maxima_us = tiempo_espera_m;
            }
            estadisticas.operaciones_completadas++;
        }
    } catch (...) {
    }
}

void ejecutar_escritora(
    int id,
    const Configuracion& config,
    ControlRW& control,
    Registro& registro,
    Diagnostico& diagnostico,
    EstadisticasHebra& estadisticas
) {
    id_hebra = id;
    estadisticas_hebra_actual = &estadisticas;

    try {
        // TODO: medir cada espera.
        for (long k = 0; k < config.operaciones; ++k) {
        const Reloj::time_point t0 = Reloj::now();
            control.entrar_escritura();
            const Reloj::time_point t1 = Reloj::now();

            registrar_entrada_escritora(diagnostico);

            registro.version++;
            registro.doble_version = 2 * registro.version;

            simular_trabajo(config.duracion_escritura_us);
            registrar_salida_escritora(diagnostico);

            control.salir_escritura();

            const double tiempo_espera_u = Microsegundos(t1 - t0).count();
            estadisticas.espera_total_us += tiempo_espera_u;
            if (tiempo_espera_u > estadisticas.espera_maxima_us) {
                estadisticas.espera_maxima_us = tiempo_espera_u;
            }
            estadisticas.operaciones_completadas++;
        }
    } catch (...) {
    }
}