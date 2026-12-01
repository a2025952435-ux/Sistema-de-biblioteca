// SIBO | Historico.cpp
// Modelo de uma movimentação; o histórico persistente é gerenciado por Sistema.
// Organização e comentários para leitura acadêmica.

#include "../include/Historico.h"
#include <iostream>


// Inicializa os dados de uma movimentação.
Historico::Historico(int cod, std::string tit, std::string ac)
    : codigoItem(cod), tituloItem(tit), acao(ac)
{
}


// Apresenta os dados da movimentação no terminal.
void Historico::exibir() const
{
    std::cout << "[" << acao << "] Codigo: " << codigoItem << " | Item: " << tituloItem << "\n";
}
