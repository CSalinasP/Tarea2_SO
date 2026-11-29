#include "lectores_escritores.hpp"

#include <algorithm>
#include <exception>
#include <functional>
#include <iostream>
#include <thread>

int main(int argc, char* argv[]) {
    try {
        const auto config = leer_argumentos(argc, argv);
        if (config.modo != Modo::Cond || !config.traza) {
            std::cerr << "E1 requiere modo cond con traza.\n";
            return 2;
        }
        MonitorRW monitor(config.politica);
        Registro registro{};
        Diagnostico diagnostico{};
        const long cantidad = config.lectores + config.escritores;
        std::vector<EstadisticasHebra> estadisticas(cantidad);
        std::vector<std::thread> hebras;
        hebras.reserve(cantidad);
        try {
            for (int id = 0; id < cantidad; ++id) {
                auto ejecutar_hebra = id < config.lectores ? ejecutar_lectora : ejecutar_escritora;
                hebras.emplace_back(ejecutar_hebra, id, std::cref(config), std::ref(monitor),
                                    std::ref(registro), std::ref(diagnostico),
                                    std::ref(estadisticas[id]));
            }
        } catch (...) {
            for (auto& hebra : hebras) hebra.join();
            throw;
        }
        for (auto& hebra : hebras) hebra.join();

        ResultadoEjecucion resultado{};
        resultado.version_final = registro.version;
        resultado.doble_version_final = registro.doble_version;
        resultado.inconsistencias = diagnostico.inconsistencias.load();
        resultado.violaciones_exclusion = diagnostico.violaciones_exclusion.load();
        const bool correcto = verificar_invariantes(config, resultado);
        const auto traza = monitor.obtener_traza();
        const auto revision = verificar_traza(traza, config.politica);
        const auto completadas = std::count_if(traza.begin(), traza.end(), [](const auto& a) {
            return a.accion == Accion::Sale;
        });
        const long esperado = config.escritores * config.operaciones;
        std::cout << registro.version << ',' << esperado << ',' << registro.doble_version
                  << ',' << 2 * esperado << ',' << resultado.inconsistencias << ','
                  << resultado.violaciones_exclusion << ',' << (correcto ? "SI" : "NO")
                  << ',' << (revision.politica_ok ? "SI" : "NO") << ',' << revision.evidencia << '\n';
        if (!revision.politica_ok)
            std::cerr << "Anotacion " << revision.indice_error << ": " << revision.regla_incumplida << '\n';
        if (completadas != cantidad * config.operaciones)
            std::cerr << "Cantidad de operaciones completadas incorrecta.\n";
        return correcto && revision.politica_ok && completadas == cantidad * config.operaciones ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 2;
    }
}
