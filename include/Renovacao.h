#pragma once
#include "OperacaoCirculacao.h"

// Herança: especializa a operação comum; parâmetros privados (encapsulamento).
class Renovacao final : public OperacaoCirculacao
{
private:
    int codigo;
public:
    Renovacao(int id);
    std::string executar(Sistema& sistema) const override;
};
