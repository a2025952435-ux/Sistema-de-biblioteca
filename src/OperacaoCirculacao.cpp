#include "OperacaoCirculacao.h"
OperacaoCirculacao::~OperacaoCirculacao() = default;

std::string realizarOperacao(Sistema& sistema, const OperacaoCirculacao& operacao)
{
    return operacao.executar(sistema);
}
