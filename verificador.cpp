#include "lectores_escritores.hpp"

#include <map>

ResultadoTraza verificar_traza(const std::vector<AnotacionTraza>& traza, Politica politica) {
    ResultadoTraza resultado;
    std::map<int, AnotacionTraza> solicitudes;
    long lectoras = 0, escritoras = 0, esperan_leer = 0, esperan_escribir = 0;
    long pedidos = 0, ingresos = 0;
    for (std::size_t i = 0; i < traza.size(); ++i) {
        const auto& a = traza[i];
        auto error = [&](const char* regla) {
            resultado.indice_error = i;
            resultado.regla_incumplida = regla;
            return resultado;
        };
        bool lectura = a.tipo == Tipo::Lectora;
        long& pendientes = lectura ? esperan_leer : esperan_escribir;
        long& activas = lectura ? lectoras : escritoras;
        auto it = solicitudes.find(a.hebra);
        if (a.accion == Accion::Pide) {
            if (it != solicitudes.end()) return error("Solicitud duplicada");
            if (a.turno != (politica == Politica::Fifo ? pedidos : -1))
                return error("Turno de registro incorrecto");
            ++pedidos;
            solicitudes.emplace(a.hebra, a);
            ++pendientes;
            if (politica == Politica::Lectores && lectura && escritoras == 0) {
                if (i + 1 == traza.size() || traza[i+1].accion != Accion::Entra ||
                    traza[i+1].hebra != a.hebra)
                    return error("La lectora debia entrar inmediatamente");
            }
            if (politica == Politica::Escritores && lectura && esperan_escribir)
                ++resultado.evidencia;
            continue;
        }
        if (it == solicitudes.end() || it->second.tipo != a.tipo || it->second.turno != a.turno)
            return error("Solicitud sin registro correspondiente");
        if (a.accion == Accion::Entra) {
            if (it->second.accion != Accion::Pide) return error("Ingreso duplicado");
            if (escritoras || (!lectura && lectoras)) return error("Exclusion incumplida");
            if (politica == Politica::Lectores && !lectura && esperan_leer)
                return error("Hay lectoras pendientes");
            if (politica == Politica::Escritores && lectura && esperan_escribir)
                return error("Hay escritoras pendientes");
            if (politica == Politica::Fifo && a.turno != ingresos)
                return error("Ingreso fuera del orden FIFO");
            if (lectura && ((politica == Politica::Fifo && lectoras) ||
                (politica == Politica::Lectores && esperan_escribir)))
                ++resultado.evidencia;
            ++ingresos;
            --pendientes;
            ++activas;
            it->second = a;
        } else {
            if (it->second.accion != Accion::Entra) return error("Salida sin ingreso");
            --activas;
            solicitudes.erase(it);
        }
    }
    resultado.politica_ok = solicitudes.empty();
    if (!resultado.politica_ok) {
        resultado.indice_error = traza.size();
        resultado.regla_incumplida = "Traza incompleta";
    }
    return resultado;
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