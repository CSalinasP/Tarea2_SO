#include "lectores_escritores.hpp"

#include <stdexcept>

thread_local EstadisticasHebra* estadisticas_hebra_actual = nullptr;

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
            control.entrar_lectura();
            registrar_entrada_lectora(diagnostico);

            long v = registro.version;
            long dv = registro.doble_version;
            if (dv != 2 * v) {
                diagnostico.inconsistencias.fetch_add(1, std::memory_order_relaxed);
            }

            simular_trabajo(config.duracion_lectura_us);
            registrar_salida_lectora(diagnostico);

            control.salir_lectura();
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
            control.entrar_escritura();
            registrar_entrada_escritora(diagnostico);

            registro.version++;
            registro.doble_version = 2 * registro.version;

            simular_trabajo(config.duracion_escritura_us);
            registrar_salida_escritora(diagnostico);

            control.salir_escritura();
        }
    } catch (...) {
    }
}