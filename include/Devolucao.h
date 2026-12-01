#pragma once
#include "OperacaoCirculacao.h"

// Herança: especializa a operação comum; parâmetros privados (encapsulamento).
class Devolucao final : public OperacaoCirculacao
{
private:
    int codigo;
    std::string data;
public:
    Devolucao(int id, std::string d);
    std::string executar(Sistema& sistema) const override;
};
