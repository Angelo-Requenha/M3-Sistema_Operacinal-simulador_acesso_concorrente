#include "SistemaArquivos.hpp"

#include <fstream>
#include <iterator>
#include <sstream>

SistemaArquivos::SistemaArquivos(std::size_t capacidade) : tabelaGlobal_(capacidade) {}

bool SistemaArquivos::criarArquivo(const std::string& caminho, int valorInicial) {
    std::ofstream arquivo(caminho, std::ios::trunc);
    if (!arquivo) {
        return false;
    }
    arquivo << valorInicial;
    return static_cast<bool>(arquivo);
}

int SistemaArquivos::open(Processo& p, const std::string& caminho, int modo) {
    std::ifstream teste(caminho);
    if (!teste) {
        return -1; // arquivo inexistente
    }

    // 1) Procura uma entrada livre na tabela global de arquivos abertos.
    int global = -1;
    for (std::size_t i = 0; i < tabelaGlobal_.size(); ++i) {
        if (!tabelaGlobal_[i].emUso) {
            global = static_cast<int>(i);
            break;
        }
    }
    if (global < 0) {
        return -1; // tabela do sistema cheia
    }

    // 2) Procura o menor descritor livre na tabela do processo (como no UNIX).
    int fd = -1;
    for (int i = 0; i < MAX_FD; ++i) {
        if (p.tabelaFD[i] == FD_LIVRE) {
            fd = i;
            break;
        }
    }
    if (fd < 0) {
        return -1; // processo sem descritores livres
    }

    EntradaArquivoAberto& entrada = tabelaGlobal_[global];
    entrada.emUso = true;
    entrada.caminho = caminho;
    entrada.modo = modo;
    entrada.offset = 0;
    entrada.pidDono = p.pid;

    p.tabelaFD[fd] = global;
    return fd;
}

int SistemaArquivos::close(Processo& p, int fd) {
    const int global = indiceGlobal(p, fd);
    if (global < 0) {
        return -1;
    }
    tabelaGlobal_[global] = EntradaArquivoAberto{};
    p.tabelaFD[fd] = FD_LIVRE;
    return 0;
}

long SistemaArquivos::read(Processo& p, int fd, int& valor) {
    const int global = indiceGlobal(p, fd);
    if (global < 0) {
        return -1;
    }
    EntradaArquivoAberto& entrada = tabelaGlobal_[global];

    std::ifstream arquivo(entrada.caminho, std::ios::binary);
    if (!arquivo) {
        return -1;
    }
    arquivo.seekg(entrada.offset);
    const std::string conteudo((std::istreambuf_iterator<char>(arquivo)), std::istreambuf_iterator<char>());

    std::istringstream conversor(conteudo);
    if (!(conversor >> valor)) {
        return -1;
    }
    entrada.offset += static_cast<long>(conteudo.size()); // avança o offset da entrada
    return static_cast<long>(conteudo.size());
}

long SistemaArquivos::write(Processo& p, int fd, int valor) {
    const int global = indiceGlobal(p, fd);
    if (global < 0) {
        return -1;
    }
    EntradaArquivoAberto& entrada = tabelaGlobal_[global];

    // Simplificação: o arquivo guarda um único inteiro, então write() regrava o
    // conteúdo a partir do início (equivale a lseek(fd, 0) + write + truncar).
    std::ofstream arquivo(entrada.caminho, std::ios::binary | std::ios::trunc);
    if (!arquivo) {
        return -1;
    }
    const std::string texto = std::to_string(valor);
    arquivo << texto;
    if (!arquivo) {
        return -1;
    }
    entrada.offset = static_cast<long>(texto.size());
    return static_cast<long>(texto.size());
}

int SistemaArquivos::conteudoAtual(const std::string& caminho) const {
    std::ifstream arquivo(caminho);
    int valor = 0;
    if (!(arquivo >> valor)) {
        return -1;
    }
    return valor;
}

std::vector<ArquivoAbertoInfo> SistemaArquivos::listarAbertos(const std::vector<Processo*>& processos) const {
    std::vector<ArquivoAbertoInfo> lista;
    for (const Processo* p : processos) {
        for (int fd = 0; fd < MAX_FD; ++fd) {
            const int global = indiceGlobal(*p, fd);
            if (global >= 0) {
                const EntradaArquivoAberto& e = tabelaGlobal_[global];
                lista.push_back({p->nome, p->pid, fd, global, e.caminho, e.offset});
            }
        }
    }
    return lista;
}

int SistemaArquivos::indiceGlobal(const Processo& p, int fd) const {
    if (fd < 0 || fd >= MAX_FD) {
        return -1;
    }
    const int global = p.tabelaFD[fd];
    if (global < 0 || static_cast<std::size_t>(global) >= tabelaGlobal_.size() || !tabelaGlobal_[global].emUso) {
        return -1; // descritor inválido (EBADF)
    }
    return global;
}
