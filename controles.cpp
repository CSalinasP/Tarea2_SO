#include "lectores_escritores.hpp"

#include <stdexcept>
#include <thread> //Para la implementación de los cuatros ControlAtomix

thread_local int id_hebra = -1;

namespace {
thread_local int turno = -1;
} // namespace

MonitorRW::MonitorRW(Politica p, bool habilitar_traza)
    : politica(p), registrar_traza(habilitar_traza) {}

namespace {
thread_local long turno = -1;
}

void MonitorRW::anotar(Tipo tipo, Accion accion) {
    if (registrar_traza) traza.push_back({id_hebra, tipo, accion, turno});
}

void MonitorRW::entrar_lectura() {
    std::unique_lock<std::mutex> lock(m);
    turno = politica == Politica::Fifo ? proximo++ : -1;
    anotar(Tipo::Lectora, Accion::Pide);
    ++esperan_leer;
    lectores_cv.wait(lock, [&] {
        return !escribiendo && (politica != Politica::Escritores || esperan_escribir == 0)
            && (politica != Politica::Fifo || turno == admision);
    });
    --esperan_leer;
    ++lectoras;
    if (politica == Politica::Fifo) {
        ++admision;
        lectores_cv.notify_all();
    }
    anotar(Tipo::Lectora, Accion::Entra);
}

void MonitorRW::salir_lectura() {
    std::lock_guard<std::mutex> lock(m);
    anotar(Tipo::Lectora, Accion::Sale);
    if (--lectoras == 0) escritores_cv.notify_all();
}

void MonitorRW::entrar_escritura() {
    std::unique_lock<std::mutex> lock(m);
    turno = politica == Politica::Fifo ? proximo++ : -1;
    anotar(Tipo::Escritora, Accion::Pide);
    ++esperan_escribir;
    escritores_cv.wait(lock, [&] {
        return !escribiendo && lectoras == 0 && (politica != Politica::Lectores || esperan_leer == 0)
            && (politica != Politica::Fifo || turno == admision);
    });
    --esperan_escribir;
    escribiendo = true;
    if (politica == Politica::Fifo) ++admision;
    anotar(Tipo::Escritora, Accion::Entra);
}

void MonitorRW::salir_escritura() {
    std::lock_guard<std::mutex> lock(m);
    anotar(Tipo::Escritora, Accion::Sale);
    escribiendo = false;
    lectores_cv.notify_all();
    escritores_cv.notify_all();
}
std::vector<AnotacionTraza> MonitorRW::obtener_traza() {
    std::unique_lock<std::mutex> lock(m);
    return traza;
}

void ControlAtomicoRW::entrar_lectura() {
    // TODO: comprobar condiciones y admitir mediante CAS.
    std::uint64_t actual = estado.load(std::memory_order_relaxed);

    while (true) {
        if ((actual & BIT_ESCRITORA_ACTIVA) != 0) {
            if (estadisticas_hebra_actual != nullptr) {
                ++estadisticas_hebra_actual->fallos_recurso_ocupado;
            }
            std::this_thread::yield();
            actual = estado.load(std::memory_order_relaxed);
            continue;
        }

        if ((actual & MASK_ESPERA_ESCRITORAS) != 0) {
            if (estadisticas_hebra_actual != nullptr) {
                ++estadisticas_hebra_actual->fallos_escritoras_esperando;
            }
            std::this_thread::yield();
            actual = estado.load(std::memory_order_relaxed);
            continue;
        }

        const std::uint64_t deseado = actual + INC_LECTORA;
        if (estado.compare_exchange_weak(
                actual,
                deseado,
                std::memory_order_acquire,
                std::memory_order_relaxed
            )) {
            return;
        }

        if (estadisticas_hebra_actual != nullptr) {
            ++estadisticas_hebra_actual->fallos_cas;
        }
    }
}

void ControlAtomicoRW::salir_lectura() {
    // TODO: descontar una lectora activa.
  estado.fetch_sub(INC_LECTORA, std::memory_order_release);
}

void ControlAtomicoRW::entrar_escritura() {
    // TODO: registrar espera y admitir mediante CAS.
   // Registra la espera antes de competir para bloquear el ingreso de nuevas lectoras.
    std::uint64_t actual =
        estado.fetch_add(INC_ESPERA_ESCRITORA, std::memory_order_relaxed) +
        INC_ESPERA_ESCRITORA;

    while (true) {
        if ((actual & MASK_RECURSO_OCUPADO) != 0) {
            if (estadisticas_hebra_actual != nullptr) {
                ++estadisticas_hebra_actual->fallos_recurso_ocupado;
            }
            std::this_thread::yield();
            actual = estado.load(std::memory_order_relaxed);
            continue;
        }

        // Descuenta esta escritora de la espera y marca escritora activa en una sola operación CAS.
        const std::uint64_t deseado =
            (actual - INC_ESPERA_ESCRITORA) | BIT_ESCRITORA_ACTIVA;

        if (estado.compare_exchange_weak(
                actual,
                deseado,
                std::memory_order_acquire,
                std::memory_order_relaxed
            )) {
            return;
        }

        if (estadisticas_hebra_actual != nullptr) {
            ++estadisticas_hebra_actual->fallos_cas;
        }
    }
}


void ControlAtomicoRW::salir_escritura() {
    // TODO: desmarcar la escritora activa.
    estado.fetch_and(~BIT_ESCRITORA_ACTIVA, std::memory_order_release);
}