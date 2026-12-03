// Trabalho M3 - Sistemas Operacionais (UNIVALI)
// Simulação de Gerenciamento de Arquivos Abertos e Acesso Concorrente
//
// Sem argumentos, abre um menu para escolher a situação.
// Uso direto: simulador [valorInicial] [incrementoP1] [incrementoP2] [opções]
//   --situacao a|b|ambas   roda a situação escolhida sem abrir o menu
//   --passo                pausa (ENTER) depois de cada etapa
//   --ordem 1212           de quem é cada vez no escalonador (1 = Proc1, 2 = Proc2)
//   --sem-cor              desativa as cores
//   --ajuda                mostra esta ajuda

#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <vector>

#include "src/Cenario.hpp"
#include "src/Console.hpp"

namespace {

void mostrarAjuda() {
    std::cout << "Uso: simulador [valorInicial] [incrementoP1] [incrementoP2] [opções]\n"
                 "  Sem --situacao, abre o menu interativo. Valores padrão: 100 50 30\n"
                 "  --situacao a|b|ambas   roda a situação escolhida sem abrir o menu\n"
                 "  --passo                pausa (ENTER) depois de cada etapa\n"
                 "  --ordem 1212           de quem é cada vez no escalonador (1 = Proc1, 2 = Proc2);\n"
                 "                         depois da sequência os processos se alternam\n"
                 "  --sem-cor              desativa as cores\n"
                 "  --ajuda                mostra esta ajuda\n";
}

bool lerInteiro(const std::string& texto, int& destino) {
    try {
        std::size_t usados = 0;
        const int valor = std::stoi(texto, &usados);
        if (usados != texto.size()) {
            return false;
        }
        destino = valor;
        return true;
    } catch (...) {
        return false;
    }
}

bool ordemValida(const std::string& ordem) {
    return !ordem.empty() && ordem.find_first_not_of("12") == std::string::npos;
}

std::string minusculo(std::string texto) {
    std::transform(texto.begin(), texto.end(), texto.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return texto;
}

// qual: "a", "b" ou "ambas"
void rodar(const std::string& qual, const Configuracao& cfg) {
    if (qual == "a") {
        executarCenario(Situacao::A_SEM_SINCRONIZACAO, cfg);
    } else if (qual == "b") {
        executarCenario(Situacao::B_EXCLUSAO_MUTUA, cfg);
    } else {
        const ResultadoCenario a = executarCenario(Situacao::A_SEM_SINCRONIZACAO, cfg);
        std::cout << '\n';
        if (cfg.passoAPasso) {
            console::pausa("ENTER para ir para a Situação B...");
        }
        const ResultadoCenario b = executarCenario(Situacao::B_EXCLUSAO_MUTUA, cfg);
        std::cout << '\n';
        imprimirComparacao(a, b);
    }
}

// ----------------------------------------------------------------------------
// Menu interativo
// ----------------------------------------------------------------------------

void mostrarMenu(const Configuracao& cfg) {
    console::limparTela();
    console::titulo("SIMULAÇÃO DE ACESSO CONCORRENTE A ARQUIVO - Sistemas Operacionais M3");

    const int esperado = cfg.valorInicial + cfg.incrementoP1 + cfg.incrementoP2;
    std::cout << '\n' << console::pintar("  Configuração atual", console::cor::NEGRITO) << '\n'
              << "    " << cfg.arquivo << " começa com " << cfg.valorInicial << "  |  Proc1 soma " << cfg.incrementoP1
              << "  |  Proc2 soma " << cfg.incrementoP2 << "  |  esperado " << esperado << '\n'
              << "    Ordem das vezes: "
              << (cfg.ordem.empty() ? std::string("alternada (Proc1, Proc2, Proc1, ...)")
                                    : cfg.ordem + ", depois alternada")
              << '\n'
              << "    Passo a passo:   " << (cfg.passoAPasso ? "ligado (ENTER a cada etapa)" : "desligado") << "\n\n";

    std::cout << console::pintar("  O que deseja executar?", console::cor::NEGRITO) << '\n'
              << "    [1] Situação A - acesso sem sincronização (condição de corrida)\n"
              << "    [2] Situação B - acesso com exclusão mútua\n"
              << "    [3] Situações A e B + comparação\n"
              << "    [4] Alterar valores e ordem das vezes\n"
              << "    [5] " << (cfg.passoAPasso ? "Desligar" : "Ligar") << " o passo a passo\n"
              << "    [0] Sair\n\n";
}

// Retorna false se a entrada acabou.
bool perguntarInteiro(const std::string& pergunta, int& valor) {
    while (true) {
        std::string resposta;
        if (!console::lerLinha("    " + pergunta + " [" + std::to_string(valor) + "]: ", resposta)) {
            return false;
        }
        int novo = 0;
        if (resposta.empty()) {
            return true;
        }
        if (lerInteiro(resposta, novo)) {
            valor = novo;
            return true;
        }
        std::cout << console::pintar("    Digite um número inteiro.", console::cor::VERMELHO) << '\n';
    }
}

bool alterarValores(Configuracao& cfg) {
    console::limparTela();
    console::titulo("ALTERAR VALORES");
    std::cout << "\n    ENTER mantém o valor atual (entre colchetes).\n\n";

    if (!perguntarInteiro("Valor inicial de " + cfg.arquivo, cfg.valorInicial)) return false;
    if (!perguntarInteiro("Quanto Proc1 soma", cfg.incrementoP1)) return false;
    if (!perguntarInteiro("Quanto Proc2 soma", cfg.incrementoP2)) return false;

    std::cout << "\n    Ordem das vezes: sequência de 1 (Proc1) e 2 (Proc2). Ex.: 1122 = Proc1 faz duas\n"
                 "    etapas, depois Proc2 faz duas. Depois da sequência eles se alternam. 0 = alternada.\n";
    while (true) {
        std::string resposta;
        const std::string atual = cfg.ordem.empty() ? "alternada" : cfg.ordem;
        if (!console::lerLinha("    Ordem das vezes [" + atual + "]: ", resposta)) {
            return false;
        }
        if (resposta.empty()) {
            break;
        }
        if (resposta == "0") {
            cfg.ordem.clear();
            break;
        }
        if (ordemValida(resposta)) {
            cfg.ordem = resposta;
            break;
        }
        std::cout << console::pintar("    Use apenas os dígitos 1 e 2 (ou 0 para alternada).", console::cor::VERMELHO)
                  << '\n';
    }
    return true;
}

int executarMenu(Configuracao& cfg) {
    while (true) {
        mostrarMenu(cfg);
        std::string escolha;
        if (!console::lerLinha("  Opção: ", escolha)) {
            return 0;
        }

        if (escolha == "0") {
            return 0;
        }
        if (escolha == "1" || escolha == "2" || escolha == "3") {
            console::limparTela();
            rodar(escolha == "1" ? "a" : escolha == "2" ? "b" : "ambas", cfg);
            std::cout << '\n';
            console::pausa("ENTER para voltar ao menu...");
        } else if (escolha == "4") {
            if (!alterarValores(cfg)) {
                return 0;
            }
        } else if (escolha == "5") {
            cfg.passoAPasso = !cfg.passoAPasso;
        } else {
            console::pausa("  Opção inválida. ENTER para continuar...");
        }
    }
}

} // namespace

int main(int argc, char* argv[]) {
    Configuracao cfg;
    bool cores = true;
    std::string situacao; // vazio = menu
    std::vector<int> numeros;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--ajuda" || arg == "-h" || arg == "--help") {
            console::inicializar(false);
            mostrarAjuda();
            return 0;
        }
        if (arg == "--passo") {
            cfg.passoAPasso = true;
        } else if (arg == "--sem-cor") {
            cores = false;
        } else if ((arg == "--situacao" || arg == "-s") && i + 1 < argc) {
            situacao = minusculo(argv[++i]);
            if (situacao != "a" && situacao != "b" && situacao != "ambas") {
                std::cerr << "--situacao aceita: a, b ou ambas\n";
                return 1;
            }
        } else if (arg == "--ordem" && i + 1 < argc) {
            cfg.ordem = argv[++i];
            if (!ordemValida(cfg.ordem)) {
                std::cerr << "--ordem aceita apenas os dígitos 1 e 2 (ex.: --ordem 1212)\n";
                return 1;
            }
        } else {
            int valor = 0;
            if (!lerInteiro(arg, valor) || numeros.size() >= 3) {
                std::cerr << "Argumento inválido: " << arg << "\n\n";
                mostrarAjuda();
                return 1;
            }
            numeros.push_back(valor);
        }
    }
    if (numeros.size() > 0) cfg.valorInicial = numeros[0];
    if (numeros.size() > 1) cfg.incrementoP1 = numeros[1];
    if (numeros.size() > 2) cfg.incrementoP2 = numeros[2];

    console::inicializar(cores);

    if (!situacao.empty()) {
        rodar(situacao, cfg);
        std::cout << '\n';
        return 0;
    }
    return executarMenu(cfg);
}
