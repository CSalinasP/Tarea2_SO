#include "lectores_escritores.hpp"

#include <stdexcept>

ResultadoTraza verificar_traza(
    const std::vector<AnotacionTraza>& /* traza */,
    Politica /* politica */
) {
    // TODO: reconstruir solicitudes pendientes y activas.
    // TODO: comprobar exclusión y reglas de la política.
    // TODO: contar evidencia e identificar la anotación inválida.
    throw std::logic_error("Verificador de traza pendiente.");
}

bool verificar_invariantes(
    const Configuracion& config,
    const ResultadoEjecucion& resultado
) {
    const long total_escrituras = config.escritores * config.operaciones;

    return resultado.version_final == total_escrituras &&
           resultado.doble_version_final == 2 * total_escrituras &&
           resultado.inconsistencias == 0 &&
           resultado.violaciones_exclusion == 0;
}