#include "lectores_escritores.hpp"

#include <stdexcept>

thread_local int id_hebra = -1;

namespace {

[[noreturn]] void pendiente() {
    throw std::logic_error("Protocolo de sincronizacion pendiente.");
}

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
    pendiente();
}

void ControlAtomicoRW::salir_lectura() {
    // TODO: descontar una lectora activa.
    pendiente();
}

void ControlAtomicoRW::entrar_escritura() {
    // TODO: registrar espera y admitir mediante CAS.
    pendiente();
}

void ControlAtomicoRW::salir_escritura() {
    // TODO: desmarcar la escritora activa.
    pendiente();
}