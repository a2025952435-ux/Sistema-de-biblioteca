#include "Emprestimo.h"
#include "Sistema.h"

// Guarda os parâmetros da solicitação; o núcleo valida as regras de negócio.
Emprestimo::Emprestimo(int l, int u, std::string d) : livro(l), usuario(u), data(d)
{
}

// Sobrescrita: executa a operação específica no núcleo compartilhado.
std::string Emprestimo::executar(Sistema& sistema) const
{
    return sistema.emprestar(livro, usuario, data);
}
