#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "Processo.hpp"

constexpr int MODO_LEITURA_ESCRITA = 2; // equivalente a O_RDWR

// Entrada da tabela global de arquivos abertos do sistema.
// Cada chamada a open() cria uma entrada própria, com seu próprio offset,
// mesmo que dois processos abram o mesmo arquivo.
struct EntradaArquivoAberto {
    bool emUso = false;
    std::string caminho;
    int modo = 0;
    long offset = 0;
    int pidDono = -1;
};

// Uma linha da listagem de arquivos abertos (usada para exibir as tabelas).
struct ArquivoAbertoInfo {
    std::string processo;
    int pid = 0;
    int fd = 0;
    int entrada = 0; // índice na tabela global
    std::string caminho;
    long offset = 0;
};

// Simulação simplificada das chamadas de sistema de arquivos.
// O conteúdo é lido e gravado de verdade no arquivo em disco (dados.txt).
class SistemaArquivos {
public:
    explicit SistemaArquivos(std::size_t capacidade = 16);

    // Cria/reinicia o arquivo com o valor inicial.
    bool criarArquivo(const std::string& caminho, int valorInicial);

    // Equivalentes simplificados de open(), close(), read() e write().
    int open(Processo& p, const std::string& caminho, int modo); // retorna fd ou -1
    int close(Processo& p, int fd);                              // retorna 0 ou -1
    long read(Processo& p, int fd, int& valor);                  // retorna bytes lidos ou -1
    long write(Processo& p, int fd, int valor);                  // retorna bytes gravados ou -1

    // Inspeção do conteúdo do arquivo (usada só para exibir, fora da simulação).
    int conteudoAtual(const std::string& caminho) const;

    // Lista os descritores abertos dos processos e a entrada global de cada um.
    std::vector<ArquivoAbertoInfo> listarAbertos(const std::vector<Processo*>& processos) const;

private:
    int indiceGlobal(const Processo& p, int fd) const; // índice na tabela global ou -1

    std::vector<EntradaArquivoAberto> tabelaGlobal_;
};
