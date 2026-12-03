#pragma once

#include <string>
#include <vector>

#include "Bloqueio.hpp"
#include "Processo.hpp"
#include "SistemaArquivos.hpp"

// Uma linha do registro de execução (uma etapa executada).
struct RegistroEtapa {
    int numero = 0;
    std::string processo;
    int pid = 0;
    Etapa etapa = Etapa::LEITURA;
    std::string operacao;   // o que foi feito (ex.: "write(fd 3, 150)")
    std::string valor;      // valor envolvido (lido, calculado ou escrito)
    int valorArquivo = 0;   // conteúdo de dados.txt após a etapa
    bool bloqueou = false;  // o processo tentou obter o bloqueio e ficou BLOQUEADO
    std::string alerta;     // preenchido quando a etapa causou inconsistência
};

// Recursos compartilhados usados pela função de controle das etapas.
struct ContextoExecucao {
    SistemaArquivos& fs;
    Bloqueio* bloqueio;  // nullptr = Situação A (sem sincronização)
    std::string caminho;
    std::vector<RegistroEtapa>& registros;
};

// FUNÇÃO OBRIGATÓRIA (seção 4 do enunciado).
// Executa exatamente UMA etapa do processo p e avança seu estado:
//   [OBTER_BLOQUEIO] -> LEITURA -> ATUALIZACAO -> ESCRITA -> FINALIZACAO -> CONCLUIDO
// O estado (etapa atual, fd, valor local, novo valor) fica guardado no próprio
// Processo, o que permite intercalar as etapas de P1 e P2 em qualquer ordem.
// Cada etapa executada é adicionada em ctx.registros.
// Retorna true se alguma etapa foi executada (mesmo que o processo tenha bloqueado).
bool executarEtapa(Processo& p, ContextoExecucao& ctx);
