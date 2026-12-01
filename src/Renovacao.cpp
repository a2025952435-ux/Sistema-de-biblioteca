#include "Renovacao.h"
#include "Sistema.h"

// Guarda os parâmetros da solicitação; o núcleo valida as regras de negócio.
Renovacao::Renovacao(int id) : codigo(id)
{
}

// Sobrescrita: executa a operação específica no núcleo compartilhado.
std::string Renovacao::executar(Sistema& sistema) const
{
    return sistema.renovar(codigo);
}
