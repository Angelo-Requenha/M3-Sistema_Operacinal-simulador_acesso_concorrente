#pragma once

#include <cstddef>
#include <string>
#include <vector>

// Utilitários de terminal: UTF-8 no Windows, cores ANSI, tabelas e entrada do usuário.
namespace console {

namespace cor {
constexpr const char* CIANO    = "\x1b[36m";
constexpr const char* AMARELO  = "\x1b[33m";
constexpr const char* MAGENTA  = "\x1b[35m";
constexpr const char* VERDE    = "\x1b[32m";
constexpr const char* VERMELHO = "\x1b[31m";
constexpr const char* CINZA    = "\x1b[90m";
constexpr const char* NEGRITO  = "\x1b[1m";
} // namespace cor

constexpr std::size_t LARGURA = 98; // largura padrão das linhas e tabelas

// Configura o console (UTF-8 e, se possível, cores ANSI).
void inicializar(bool permitirCores);

// Retorna o texto colorido (ou o texto puro, se as cores estiverem desativadas).
std::string pintar(const std::string& texto, const char* codigoAnsi);

// Largura visível de um texto UTF-8 (ignora sequências ANSI).
std::size_t larguraVisivel(const std::string& texto);

// Completa o texto com espaços à direita até a largura visível indicada.
std::string preencher(const std::string& texto, std::size_t largura);

void limparTela();
void titulo(const std::string& texto);
void secao(const std::string& texto);

// Imprime um texto quebrando as linhas para caber em LARGURA.
// recuo vai antes da primeira linha; recuoDemais, antes das linhas seguintes.
void paragrafo(const std::string& texto, const std::string& recuo = "", const std::string& recuoDemais = "");

// Lê uma linha digitada pelo usuário. Retorna false se a entrada acabou (EOF).
bool lerLinha(const std::string& prompt, std::string& destino);

// Espera ENTER. Com apagarDepois = true, a mensagem some da tela depois do ENTER.
void pausa(const std::string& mensagem, bool apagarDepois = false);

// Tabela de texto com bordas: +-----+ / | ... |
class Tabela {
public:
    struct Coluna {
        std::string titulo;
        std::size_t largura;
    };

    explicit Tabela(std::vector<Coluna> colunas);

    void cabecalho() const;  // borda + títulos + borda
    void separador() const;  // borda
    void linha(const std::vector<std::string>& celulas, const char* corLinha = nullptr) const;

private:
    std::vector<Coluna> colunas_;
};

} // namespace console
