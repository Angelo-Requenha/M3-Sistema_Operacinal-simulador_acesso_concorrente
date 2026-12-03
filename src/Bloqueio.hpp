#pragma once

#include <deque>

#include "Processo.hpp"

// Mecanismo simplificado de exclusão mútua (mutex com fila de espera).
// - tentarAdquirir(): se livre, o processo vira dono; se ocupado, o processo
//   fica BLOQUEADO e entra na fila.
// - liberar(): se houver alguém esperando, o bloqueio é repassado ao primeiro
//   da fila, que volta a ficar PRONTO.
class Bloqueio {
public:
    bool tentarAdquirir(Processo& p);
    Processo* liberar(Processo& p); // retorna o processo acordado (ou nullptr)

    bool ocupado() const { return ocupado_; }
    int dono() const { return donoPid_; }

private:
    bool ocupado_ = false;
    int donoPid_ = -1;
    std::deque<Processo*> fila_;
};
