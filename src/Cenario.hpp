#pragma once

#include <string>
#include <vector>

#include "ControleEtapas.hpp"

enum class Situacao {
    A_SEM_SINCRONIZACAO,
    B_EXCLUSAO_MUTUA
};

struct Configuracao {
    int valorInicial = 100;
    int incrementoP1 = 50;
    int incrementoP2 = 30;
    std::string arquivo = "dados.txt";
    // Ordem das vezes no escalonador ('1' = Proc1, '2' = Proc2).
    // Vazia = alternada (P1, P2, P1, P2, ...). Ao terminar a sequência, volta a alternar.
    std::string ordem;
    bool passoAPasso = false;
};

struct ResultadoCenario {
    Situacao situacao = Situacao::A_SEM_SINCRONIZACAO;
    bool comExclusaoMutua = false;
    int valorEsperado = 0;
    int valorFinal = 0;
    std::vector<RegistroEtapa> registros;
};

// Executa uma situação completa: cria dados.txt e os processos Proc1 e Proc2 e
// alterna as etapas de cada um chamando executarEtapa(), mostrando tudo em tabelas.
ResultadoCenario executarCenario(Situacao situacao, const Configuracao& cfg);

// Compara as duas situações (usado na opção "rodar A e B").
void imprimirComparacao(const ResultadoCenario& a, const ResultadoCenario& b);
