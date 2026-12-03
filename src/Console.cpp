#include "Console.hpp"

#include <iostream>
#include <utility>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

namespace console {

namespace {
bool g_terminalAnsi = false;   // a saída é um terminal que entende sequências ANSI
bool g_cores = false;          // cores ligadas
bool g_entradaTeclado = false; // a entrada vem do teclado (não de um arquivo/pipe)
} // namespace

void inicializar(bool permitirCores) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    DWORD modo = 0;
    HANDLE saida = GetStdHandle(STD_OUTPUT_HANDLE);
    // Se a saída for redirecionada para arquivo, GetConsoleMode falha e nada de ANSI é usado.
    if (saida != INVALID_HANDLE_VALUE && GetConsoleMode(saida, &modo)) {
        g_terminalAnsi = SetConsoleMode(saida, modo | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
    }
    HANDLE entrada = GetStdHandle(STD_INPUT_HANDLE);
    g_entradaTeclado = entrada != INVALID_HANDLE_VALUE && GetConsoleMode(entrada, &modo);
#else
    g_terminalAnsi = true;
    g_entradaTeclado = true;
#endif
    g_cores = permitirCores && g_terminalAnsi;
}

std::string pintar(const std::string& texto, const char* codigoAnsi) {
    if (!g_cores || codigoAnsi == nullptr || texto.empty()) {
        return texto;
    }
    return std::string(codigoAnsi) + texto + "\x1b[0m";
}

std::size_t larguraVisivel(const std::string& texto) {
    std::size_t largura = 0;
    for (std::size_t i = 0; i < texto.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(texto[i]);
        if (c == 0x1b) { // sequência ANSI: ESC [ ... m
            while (i < texto.size() && texto[i] != 'm') {
                ++i;
            }
            continue;
        }
        if ((c & 0xC0) != 0x80) { // conta apenas o primeiro byte de cada caractere UTF-8
            ++largura;
        }
    }
    return largura;
}

std::string preencher(const std::string& texto, std::size_t largura) {
    const std::size_t atual = larguraVisivel(texto);
    if (atual >= largura) {
        return texto;
    }
    return texto + std::string(largura - atual, ' ');
}

void limparTela() {
    if (g_terminalAnsi) {
        std::cout << "\x1b[2J\x1b[3J\x1b[H";
        std::cout.flush();
    }
}

void titulo(const std::string& texto) {
    std::cout << std::string(LARGURA, '=') << '\n'
              << pintar("  " + texto, cor::NEGRITO) << '\n'
              << std::string(LARGURA, '=') << '\n';
}

void secao(const std::string& texto) {
    std::cout << '\n' << pintar(texto, cor::NEGRITO) << '\n';
}

void paragrafo(const std::string& texto, const std::string& recuo, const std::string& recuoDemais) {
    std::string linhaAtual = recuo;
    std::size_t larguraAtual = larguraVisivel(recuo);
    bool linhaVazia = true;
    std::size_t inicio = 0;
    while (inicio < texto.size()) {
        std::size_t fim = texto.find(' ', inicio);
        if (fim == std::string::npos) {
            fim = texto.size();
        }
        const std::string palavra = texto.substr(inicio, fim - inicio);
        const std::size_t larguraPalavra = larguraVisivel(palavra);
        if (!linhaVazia && larguraAtual + 1 + larguraPalavra > LARGURA) {
            std::cout << linhaAtual << '\n';
            linhaAtual = recuoDemais;
            larguraAtual = larguraVisivel(recuoDemais);
            linhaVazia = true;
        }
        if (!linhaVazia) {
            linhaAtual += ' ';
            ++larguraAtual;
        }
        linhaAtual += palavra;
        larguraAtual += larguraPalavra;
        linhaVazia = false;
        inicio = fim + 1;
    }
    std::cout << linhaAtual << '\n';
}

bool lerLinha(const std::string& prompt, std::string& destino) {
    std::cout << prompt;
    std::cout.flush();
    if (!std::getline(std::cin, destino)) {
        return false;
    }
    const auto inicio = destino.find_first_not_of(" \t\r");
    const auto fim = destino.find_last_not_of(" \t\r");
    destino = inicio == std::string::npos ? std::string() : destino.substr(inicio, fim - inicio + 1);
    return true;
}

void pausa(const std::string& mensagem, bool apagarDepois) {
    std::string descarte;
    const bool leu = lerLinha(pintar(mensagem, cor::CINZA), descarte);
    if (!leu) {
        std::cout << '\n';
        return;
    }
    if (apagarDepois && g_terminalAnsi && g_entradaTeclado) {
        std::cout << "\x1b[1A\x1b[2K\r"; // sobe uma linha e apaga a mensagem
        std::cout.flush();
    }
}

Tabela::Tabela(std::vector<Coluna> colunas) : colunas_(std::move(colunas)) {}

void Tabela::separador() const {
    std::string borda = "+";
    for (const Coluna& c : colunas_) {
        borda += std::string(c.largura + 2, '-') + "+";
    }
    std::cout << borda << '\n';
}

void Tabela::cabecalho() const {
    std::vector<std::string> titulos;
    for (const Coluna& c : colunas_) {
        titulos.push_back(pintar(c.titulo, cor::NEGRITO));
    }
    separador();
    linha(titulos);
    separador();
}

void Tabela::linha(const std::vector<std::string>& celulas, const char* corLinha) const {
    std::string texto = "|";
    for (std::size_t i = 0; i < colunas_.size(); ++i) {
        std::string celula = i < celulas.size() ? celulas[i] : std::string();
        if (corLinha != nullptr) {
            celula = pintar(celula, corLinha);
        }
        texto += " " + preencher(celula, colunas_[i].largura) + " |";
    }
    std::cout << texto << '\n';
}

} // namespace console
