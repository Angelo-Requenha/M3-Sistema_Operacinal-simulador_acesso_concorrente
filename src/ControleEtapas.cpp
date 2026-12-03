#include "ControleEtapas.hpp"

namespace {

void registrar(ContextoExecucao& ctx, const Processo& p, Etapa etapa, const std::string& operacao,
               const std::string& valor, bool bloqueou = false, const std::string& alerta = "") {
    RegistroEtapa r;
    r.numero = static_cast<int>(ctx.registros.size()) + 1;
    r.processo = p.nome;
    r.pid = p.pid;
    r.etapa = etapa;
    r.operacao = operacao;
    r.valor = valor;
    r.valorArquivo = ctx.fs.conteudoAtual(ctx.caminho);
    r.bloqueou = bloqueou;
    r.alerta = alerta;
    ctx.registros.push_back(r);
}

// Encerra o processo em caso de erro, sem deixar arquivo aberto nem bloqueio preso.
void abortar(Processo& p, ContextoExecucao& ctx, Etapa etapa, const std::string& motivo) {
    if (p.fd >= 0) {
        ctx.fs.close(p, p.fd);
        p.fd = FD_LIVRE;
    }
    if (ctx.bloqueio != nullptr) {
        ctx.bloqueio->liberar(p);
    }
    p.estado = EstadoProcesso::TERMINADO;
    p.etapa = Etapa::CONCLUIDO;
    registrar(ctx, p, etapa, "ERRO: " + motivo, "-", false, p.nome + " foi encerrado: " + motivo);
}

} // namespace

bool executarEtapa(Processo& p, ContextoExecucao& ctx) {
    if (p.estado != EstadoProcesso::PRONTO || p.etapa == Etapa::CONCLUIDO) {
        return false; // processo bloqueado ou já terminado: nada a executar
    }

    switch (p.etapa) {
    case Etapa::OBTER_BLOQUEIO: {
        if (ctx.bloqueio == nullptr) { // sem sincronização não há bloqueio a obter
            p.etapa = Etapa::LEITURA;
            return executarEtapa(p, ctx);
        }
        const bool repassado = ctx.bloqueio->dono() == p.pid;
        if (ctx.bloqueio->tentarAdquirir(p)) {
            p.etapa = Etapa::LEITURA; // entrou na seção crítica
            registrar(ctx, p, Etapa::OBTER_BLOQUEIO,
                      repassado ? "lock(): recebeu o bloqueio" : "lock(): entrou na seção crítica", "-");
        } else {
            // continua na mesma etapa; o escalonador não lhe dará a vez até ser acordado
            registrar(ctx, p, Etapa::OBTER_BLOQUEIO, "lock(): ocupado -> BLOQUEADO", "-", true);
        }
        return true;
    }

    case Etapa::LEITURA: {
        p.fd = ctx.fs.open(p, ctx.caminho, MODO_LEITURA_ESCRITA);
        if (p.fd < 0) {
            abortar(p, ctx, Etapa::LEITURA, "open() falhou");
            return true;
        }
        if (ctx.fs.read(p, p.fd, p.valorLocal) < 0) {
            abortar(p, ctx, Etapa::LEITURA, "read() falhou");
            return true;
        }
        p.etapa = Etapa::ATUALIZACAO;
        registrar(ctx, p, Etapa::LEITURA,
                  "open() -> fd " + std::to_string(p.fd) + ", read() -> " + std::to_string(p.valorLocal),
                  std::to_string(p.valorLocal));
        return true;
    }

    case Etapa::ATUALIZACAO: {
        p.novoValor = p.valorLocal + p.incremento; // só na memória do processo
        p.etapa = Etapa::ESCRITA;
        registrar(ctx, p, Etapa::ATUALIZACAO,
                  std::to_string(p.valorLocal) + " + " + std::to_string(p.incremento) + " = " +
                      std::to_string(p.novoValor) + " (só na memória)",
                  std::to_string(p.novoValor));
        return true;
    }

    case Etapa::ESCRITA: {
        const int antes = ctx.fs.conteudoAtual(ctx.caminho); // apenas para detectar a corrida
        if (ctx.fs.write(p, p.fd, p.novoValor) < 0) {
            abortar(p, ctx, Etapa::ESCRITA, "write() falhou");
            return true;
        }
        p.etapa = Etapa::FINALIZACAO;

        std::string alerta;
        if (antes != p.valorLocal) {
            alerta = p.nome + " gravou " + std::to_string(p.novoValor) + " por cima de " + std::to_string(antes) +
                     ". Ele somou em cima de " + std::to_string(p.valorLocal) +
                     " (valor antigo), então a soma do outro processo se perdeu.";
        }
        registrar(ctx, p, Etapa::ESCRITA,
                  "write(fd " + std::to_string(p.fd) + ", " + std::to_string(p.novoValor) + ")",
                  std::to_string(p.novoValor), false, alerta);
        return true;
    }

    case Etapa::FINALIZACAO: {
        const int fdFechado = p.fd;
        ctx.fs.close(p, p.fd);
        p.fd = FD_LIVRE;

        std::string operacao = "close(fd " + std::to_string(fdFechado) + ")";
        if (ctx.bloqueio != nullptr) {
            const Processo* acordado = ctx.bloqueio->liberar(p);
            operacao += acordado != nullptr ? "; unlock(): acorda " + acordado->nome : "; unlock()";
        } else {
            operacao += ": processo concluído";
        }
        p.estado = EstadoProcesso::TERMINADO;
        p.etapa = Etapa::CONCLUIDO;
        registrar(ctx, p, Etapa::FINALIZACAO, operacao, std::to_string(p.novoValor));
        return true;
    }

    case Etapa::CONCLUIDO:
        break;
    }
    return false;
}
