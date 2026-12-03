#include "Cenario.hpp"

#include <algorithm>
#include <iostream>

#include "Console.hpp"

using console::pintar;
namespace cor = console::cor;

namespace {

constexpr int PID_PROC1 = 1001;
constexpr int PID_PROC2 = 1002;

const char* corDoProcesso(int pid) {
    return pid == PID_PROC1 ? cor::CIANO : cor::AMARELO;
}

std::string rotulo(const std::string& nome, int pid) {
    return pintar(nome + " (" + std::to_string(pid) + ")", corDoProcesso(pid));
}

std::string nomeSituacao(Situacao s) {
    return s == Situacao::A_SEM_SINCRONIZACAO ? "SITUAÇÃO A - Acesso sem sincronização"
                                              : "SITUAÇÃO B - Acesso com exclusão mútua";
}

std::string nomeCurto(Situacao s) {
    return s == Situacao::A_SEM_SINCRONIZACAO ? "A - sem sincronização" : "B - com exclusão mútua";
}

std::string descricaoOrdem(const Configuracao& cfg) {
    if (cfg.ordem.empty()) {
        return "alterna Proc1 e Proc2, uma etapa por vez";
    }
    return "segue a ordem " + cfg.ordem + " (1 = Proc1, 2 = Proc2) e depois alterna";
}

// Decide de quem é a próxima vez: segue cfg.ordem e depois alterna P1/P2.
std::size_t proximaVez(const Configuracao& cfg, std::size_t vez, std::size_t quantidade) {
    if (vez < cfg.ordem.size()) {
        return static_cast<std::size_t>(cfg.ordem[vez] - '1');
    }
    return (vez - cfg.ordem.size()) % quantidade;
}

bool todosTerminados(const std::vector<Processo*>& ps) {
    return std::all_of(ps.begin(), ps.end(), [](const Processo* p) { return p->estado == EstadoProcesso::TERMINADO; });
}

bool ninguemPronto(const std::vector<Processo*>& ps) {
    return std::none_of(ps.begin(), ps.end(), [](const Processo* p) { return p->estado == EstadoProcesso::PRONTO; });
}

const console::Tabela& tabelaExecucao() {
    static const console::Tabela tabela({{"Etapa", 5},
                                         {"Processo (PID)", 14},
                                         {"Fase", 11},
                                         {"Operação", 35},
                                         {"Valor", 5},
                                         {"dados.txt", 9}});
    return tabela;
}

void imprimirRegistro(const RegistroEtapa& r) {
    std::string fase = nomeFase(r.etapa);
    std::string operacao = r.operacao;
    std::string arquivo = std::to_string(r.valorArquivo);

    if (r.etapa == Etapa::OBTER_BLOQUEIO) {
        fase = pintar(fase, cor::MAGENTA);
        operacao = pintar(operacao, cor::MAGENTA);
    }
    if (!r.alerta.empty()) {
        arquivo = pintar(arquivo + " (!)", cor::VERMELHO);
        operacao = pintar(operacao, cor::VERMELHO);
    }
    tabelaExecucao().linha(
        {std::to_string(r.numero), rotulo(r.processo, r.pid), fase, operacao, r.valor, arquivo});
}

const RegistroEtapa* leituraDe(const ResultadoCenario& r, const std::string& processo) {
    for (const RegistroEtapa& reg : r.registros) {
        if (reg.etapa == Etapa::LEITURA && reg.processo == processo && reg.alerta.empty()) {
            return &reg;
        }
    }
    return nullptr;
}

// Monta a explicação do resultado a partir do que realmente aconteceu na execução.
std::string explicar(const ResultadoCenario& r) {
    std::vector<const RegistroEtapa*> leituras;
    std::vector<const RegistroEtapa*> escritas;
    const RegistroEtapa* bloqueado = nullptr;
    for (const RegistroEtapa& reg : r.registros) {
        if (reg.etapa == Etapa::LEITURA && reg.alerta.empty()) leituras.push_back(&reg);
        if (reg.etapa == Etapa::ESCRITA) escritas.push_back(&reg);
        if (reg.bloqueou && bloqueado == nullptr) bloqueado = &reg;
    }
    if (leituras.size() < 2 || escritas.size() < 2) {
        return "Algum processo não completou a operação, veja a tabela acima.";
    }
    const RegistroEtapa& l1 = *leituras[0];
    const RegistroEtapa& l2 = *leituras[1];
    const std::string e1 = std::to_string(l1.numero);
    const std::string e2 = std::to_string(l2.numero);

    if (r.valorFinal != r.valorEsperado) {
        const RegistroEtapa& ultima = *escritas.back();
        return "Por quê? " + l1.processo + " (etapa " + e1 + ") e " + l2.processo + " (etapa " + e2 + ") leram " +
               l2.valor + " antes de o outro gravar. Os dois somaram em cima do mesmo valor, e " + ultima.processo +
               ", que gravou por último (etapa " + std::to_string(ultima.numero) + "), apagou a soma feita por " +
               escritas.front()->processo + ". Isso é uma condição de corrida.";
    }
    if (bloqueado != nullptr) {
        return "Por quê? " + bloqueado->processo + " tentou entrar na etapa " + std::to_string(bloqueado->numero) +
               ", mas " + l1.processo + " (PID " + std::to_string(l1.pid) +
               ") estava com o bloqueio, então ficou BLOQUEADO. Ele só leu na etapa " + e2 +
               ", depois que " + l1.processo + " gravou e liberou o bloqueio. Por isso leu " + l2.valor +
               " (valor já atualizado) e o resultado ficou correto.";
    }
    if (r.comExclusaoMutua) {
        return "Por quê? " + l1.processo + " terminou antes de " + l2.processo + " pedir o bloqueio, então " +
               l2.processo + " leu " + l2.valor + " (valor já atualizado).";
    }
    return "Por quê? Nesta ordem, " + l1.processo + " gravou antes de " + l2.processo + " ler (leu " + l2.valor +
           "), então não houve corrida. Mas, sem sincronização, nada garante essa ordem.";
}

std::string textoResultado(const ResultadoCenario& r) {
    if (r.valorFinal == r.valorEsperado) {
        return pintar("CONSISTENTE", cor::VERDE);
    }
    return pintar("INCONSISTENTE", cor::VERMELHO);
}

} // namespace

ResultadoCenario executarCenario(Situacao situacao, const Configuracao& cfg) {
    const bool comExclusao = situacao == Situacao::B_EXCLUSAO_MUTUA;

    ResultadoCenario resultado;
    resultado.situacao = situacao;
    resultado.comExclusaoMutua = comExclusao;
    resultado.valorEsperado = cfg.valorInicial + cfg.incrementoP1 + cfg.incrementoP2;

    console::titulo(nomeSituacao(situacao));

    SistemaArquivos fs;
    if (!fs.criarArquivo(cfg.arquivo, cfg.valorInicial)) {
        std::cout << pintar("Não foi possível criar " + cfg.arquivo, cor::VERMELHO) << '\n';
        resultado.valorFinal = -1;
        return resultado;
    }

    Bloqueio bloqueio;
    Processo p1 = criarProcesso(PID_PROC1, "Proc1", cfg.incrementoP1, comExclusao);
    Processo p2 = criarProcesso(PID_PROC2, "Proc2", cfg.incrementoP2, comExclusao);
    std::vector<Processo*> processos{&p1, &p2};
    ContextoExecucao ctx{fs, comExclusao ? &bloqueio : nullptr, cfg.arquivo, resultado.registros};

    // ---- Introdução ----
    std::cout << cfg.arquivo << " começa com " << cfg.valorInicial << ". "
              << pintar("Proc1 (PID " + std::to_string(PID_PROC1) + ")", corDoProcesso(PID_PROC1)) << " soma "
              << cfg.incrementoP1 << " e "
              << pintar("Proc2 (PID " + std::to_string(PID_PROC2) + ")", corDoProcesso(PID_PROC2)) << " soma "
              << cfg.incrementoP2
              << ". Esperado: " << pintar(std::to_string(resultado.valorEsperado), cor::NEGRITO) << ".\n";
    std::cout << (comExclusao ? "Com exclusão mútua: só quem tem o bloqueio (lock) pode ler, somar e escrever.\n"
                              : "Sem nenhuma proteção: os dois processos podem usar o arquivo ao mesmo tempo.\n");
    std::cout << "O escalonador " << descricaoOrdem(cfg) << ".\n";

    // ---- Execução: uma linha da tabela por etapa ----
    console::secao("EXECUÇÃO");
    tabelaExecucao().cabecalho();

    std::vector<ArquivoAbertoInfo> maiorUso;
    int etapaMaiorUso = 0;
    std::size_t vez = 0;
    const std::size_t limiteVezes = 1000; // proteção contra laço infinito

    while (!todosTerminados(processos) && vez < limiteVezes) {
        if (ninguemPronto(processos)) {
            tabelaExecucao().linha({"-", "", "", pintar("DEADLOCK: todos bloqueados", cor::VERMELHO)});
            break;
        }

        Processo& atual = *processos[proximaVez(cfg, vez, processos.size())];
        ++vez;

        if (atual.estado == EstadoProcesso::TERMINADO) {
            continue;
        }
        if (atual.estado == EstadoProcesso::BLOQUEADO) {
            // O processo perde a vez: está esperando o bloqueio ser liberado.
            tabelaExecucao().linha({"-", atual.nome + " (" + std::to_string(atual.pid) + ")", "ESPERA",
                                    "BLOQUEADO: espera o bloqueio", "", std::to_string(fs.conteudoAtual(cfg.arquivo))},
                                   cor::CINZA);
            continue;
        }

        const std::size_t antes = resultado.registros.size();
        executarEtapa(atual, ctx); // <- função obrigatória: executa UMA etapa do processo
        for (std::size_t i = antes; i < resultado.registros.size(); ++i) {
            imprimirRegistro(resultado.registros[i]);
        }

        const std::vector<ArquivoAbertoInfo> abertos = fs.listarAbertos(processos);
        if (abertos.size() > maiorUso.size()) {
            maiorUso = abertos;
            etapaMaiorUso = resultado.registros.back().numero;
        }

        if (cfg.passoAPasso) {
            console::pausa("  ENTER: próxima etapa", true);
        }
    }
    tabelaExecucao().separador();

    for (const RegistroEtapa& r : resultado.registros) {
        if (!r.alerta.empty()) {
            console::paragrafo(pintar("(!) Etapa " + std::to_string(r.numero) + ":", cor::VERMELHO) + " " + r.alerta);
        }
    }

    // ---- Descritores e tabela de arquivos abertos ----
    if (!maiorUso.empty()) {
        console::secao("ARQUIVOS ABERTOS (momento com mais arquivos abertos: após a etapa " +
                       std::to_string(etapaMaiorUso) + ")");
        const console::Tabela tabela({{"Processo", 12}, {"FD", 3}, {"Entrada na tabela do sistema", 28},
                                      {"Arquivo", 9}, {"Offset", 6}});
        tabela.cabecalho();
        for (const ArquivoAbertoInfo& a : maiorUso) {
            tabela.linha({rotulo(a.processo, a.pid), std::to_string(a.fd), "#" + std::to_string(a.entrada), a.caminho,
                          std::to_string(a.offset)});
        }
        tabela.separador();
        if (maiorUso.size() >= 2) {
            console::paragrafo("Os dois processos estavam com o arquivo aberto ao mesmo tempo. Cada processo tem sua "
                               "própria tabela de FDs e cada open() criou uma entrada própria na tabela do sistema, "
                               "com offset independente. Nada impede que um sobrescreva o que o outro gravou.");
        } else {
            console::paragrafo("O arquivo nunca esteve aberto por dois processos ao mesmo tempo: um processo só "
                               "abriu o arquivo depois que o outro o fechou.");
        }
    }

    // ---- Resultado ----
    resultado.valorFinal = fs.conteudoAtual(cfg.arquivo);
    console::secao("RESULTADO");
    std::cout << cfg.arquivo << " = " << pintar(std::to_string(resultado.valorFinal), cor::NEGRITO)
              << "   |   esperado = " << resultado.valorEsperado << "   |   " << textoResultado(resultado);
    if (resultado.valorFinal != resultado.valorEsperado) {
        std::cout << pintar(" (diferença de " + std::to_string(resultado.valorEsperado - resultado.valorFinal) + ")",
                            cor::VERMELHO);
    }
    std::cout << '\n';
    console::paragrafo(explicar(resultado));
    return resultado;
}

void imprimirComparacao(const ResultadoCenario& a, const ResultadoCenario& b) {
    console::titulo("COMPARAÇÃO: SITUAÇÃO A x SITUAÇÃO B");

    const console::Tabela tabela({{"Situação", 25}, {"O que cada processo leu", 23}, {"Final", 5}, {"Esperado", 8},
                                  {"Resultado", 13}});
    tabela.cabecalho();
    for (const ResultadoCenario* r : {&a, &b}) {
        const RegistroEtapa* l1 = leituraDe(*r, "Proc1");
        const RegistroEtapa* l2 = leituraDe(*r, "Proc2");
        const std::string leituras =
            "Proc1=" + (l1 ? l1->valor : std::string("?")) + ", Proc2=" + (l2 ? l2->valor : std::string("?"));
        tabela.linha({nomeCurto(r->situacao), leituras, std::to_string(r->valorFinal),
                      std::to_string(r->valorEsperado), textoResultado(*r)});
    }
    tabela.separador();

    std::cout << '\n';
    console::paragrafo("- Na Situação A, as etapas de Proc1 e Proc2 se intercalaram dentro da seção crítica "
                       "(ler -> somar -> escrever). Quando os dois leem o mesmo valor, a última escrita apaga a "
                       "anterior: é a condição de corrida.",
                       "", "  ");
    console::paragrafo("- Na Situação B, o bloqueio obriga um processo a esperar o outro terminar a seção crítica "
                       "inteira. O segundo processo sempre lê o valor já atualizado, e o resultado é consistente.",
                       "", "  ");
}
