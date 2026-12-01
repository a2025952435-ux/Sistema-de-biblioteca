#pragma once
#include "OperacaoCirculacao.h"

// Herança: especializa a operação comum; parâmetros privados (encapsulamento).
class Emprestimo final : public OperacaoCirculacao
{
private:
    int livro, usuario;
    std::string data;
public:
    Emprestimo(int l, int u, std::string d);
    std::string executar(Sistema& sistema) const override;
};
