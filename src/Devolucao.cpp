#include "Devolucao.h"
#include "Sistema.h"

// Guarda os parâmetros da solicitação; o núcleo valida as regras de negócio.
Devolucao::Devolucao(int id, std::string d) : codigo(id), data(d)
{
}

// Sobrescrita: executa a operação específica no núcleo compartilhado.
std::string Devolucao::executar(Sistema& sistema) const
{
    return sistema.devolver(codigo, data);
}
