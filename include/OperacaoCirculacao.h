#pragma once
#include <string>
class Sistema;

// Abstração: contrato comum das operações de circulação.
class OperacaoCirculacao
{
public:
    virtual ~OperacaoCirculacao();
    virtual std::string executar(Sistema& sistema) const = 0;
};

// Polimorfismo: a referência base seleciona a implementação concreta.
std::string realizarOperacao(Sistema& sistema, const OperacaoCirculacao& operacao);
