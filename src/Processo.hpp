#pragma once

#include <array>
#include <string>

// Etapas da operação de cada processo. A função executarEtapa() executa UMA
// etapa por chamada e avança o processo para a próxima.
enum class Etapa {
    OBTER_BLOQUEIO, // apenas na Situação B (com exclusão mútua)
    LEITURA,        // open() + read(): valor do arquivo -> variável local
    ATUALIZACAO,    // novo valor = valor local + incremento
    ESCRITA,        // write(): grava o novo valor no arquivo
    FINALIZACAO,    // close() (+ liberação do bloqueio na Situação B)
    CONCLUIDO
};

// Estado do processo do ponto de vista do escalonador.
enum class EstadoProcesso {
    PRONTO,     // pode receber a vez
    BLOQUEADO,  // aguardando o bloqueio (não recebe a vez)
    TERMINADO
};

constexpr int MAX_FD = 8;         // tamanho da tabela de descritores de cada processo
constexpr int FD_LIVRE = -1;      // posição livre na tabela de descritores
constexpr int FD_RESERVADO = -2;  // 0, 1 e 2: stdin, stdout e stderr

// Bloco de controle do processo simulado (PCB simplificado).
// Todos os campos de estado são mantidos entre as chamadas de executarEtapa().
struct Processo {
    int pid = 0;
    std::string nome;
    int incremento = 0;

    Etapa etapa = Etapa::LEITURA;
    EstadoProcesso estado = EstadoProcesso::PRONTO;

    int fd = FD_LIVRE;    // descritor de arquivo em uso
    int valorLocal = 0;   // valor lido do arquivo (variável local do processo)
    int novoValor = 0;    // valor calculado na atualização

    // Tabela de descritores do processo: índice = fd, conteúdo = índice na
    // tabela global de arquivos abertos do sistema (ou FD_LIVRE / FD_RESERVADO).
    std::array<int, MAX_FD> tabelaFD{};
};

Processo criarProcesso(int pid, const std::string& nome, int incremento, bool usaBloqueio);

// Nome da etapa para exibição (ex.: "ATUALIZAÇÃO").
const char* nomeFase(Etapa etapa);
