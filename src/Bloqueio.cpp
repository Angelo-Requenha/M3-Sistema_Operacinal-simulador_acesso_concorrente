#include "Bloqueio.hpp"

#include <algorithm>

bool Bloqueio::tentarAdquirir(Processo& p) {
    if (!ocupado_) {
        ocupado_ = true;
        donoPid_ = p.pid;
        return true;
    }
    if (donoPid_ == p.pid) {
        return true; // bloqueio já foi repassado a este processo ao ser acordado
    }
    if (std::find(fila_.begin(), fila_.end(), &p) == fila_.end()) {
        fila_.push_back(&p);
    }
    p.estado = EstadoProcesso::BLOQUEADO;
    return false;
}

Processo* Bloqueio::liberar(Processo& p) {
    if (!ocupado_ || donoPid_ != p.pid) {
        return nullptr; // só o dono pode liberar
    }
    if (fila_.empty()) {
        ocupado_ = false;
        donoPid_ = -1;
        return nullptr;
    }
    Processo* proximo = fila_.front();
    fila_.pop_front();
    donoPid_ = proximo->pid;                  // repassa o bloqueio
    proximo->estado = EstadoProcesso::PRONTO; // BLOQUEADO -> PRONTO
    return proximo;
}
