#include "Processo.hpp"

Processo criarProcesso(int pid, const std::string& nome, int incremento, bool usaBloqueio) {
    Processo p;
    p.pid = pid;
    p.nome = nome;
    p.incremento = incremento;
    p.etapa = usaBloqueio ? Etapa::OBTER_BLOQUEIO : Etapa::LEITURA;
    p.estado = EstadoProcesso::PRONTO;
    p.tabelaFD.fill(FD_LIVRE);
    p.tabelaFD[0] = FD_RESERVADO; // stdin
    p.tabelaFD[1] = FD_RESERVADO; // stdout
    p.tabelaFD[2] = FD_RESERVADO; // stderr
    return p;
}

const char* nomeFase(Etapa etapa) {
    switch (etapa) {
    case Etapa::OBTER_BLOQUEIO: return "BLOQUEIO";
    case Etapa::LEITURA:        return "LEITURA";
    case Etapa::ATUALIZACAO:    return "ATUALIZAÇÃO";
    case Etapa::ESCRITA:        return "ESCRITA";
    case Etapa::FINALIZACAO:    return "FINALIZAÇÃO";
    case Etapa::CONCLUIDO:      return "CONCLUÍDO";
    }
    return "?";
}
