// SIBO | Livro.cpp
// Especialização de ItemAcervo com autor e apresentação própria.
// Organização e comentários para leitura acadêmica.

#include "../include/Livro.h"
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <cctype>


// Inicializa a parte herdada e valida o autor pelo setter.
Livro::Livro(int cod, std::string tit, std::string aut) : ItemAcervo(cod, tit)
{
    setAutor(aut);
}


// Consulta o atributo ou estado correspondente sem modificá-lo.
std::string Livro::getAutor() const
{
    return autor;
}


// Encapsulamento: rejeita autor vazio ou composto somente por espaços.
void Livro::setAutor(const std::string &aut)
{
    if (aut.empty() ||
        std::all_of(aut.begin(), aut.end(), [](unsigned char c) { return std::isspace(c); }))
        throw std::invalid_argument("Autor vazio.");
    autor = aut;
}


// Sobrescrita virtual: apresenta os detalhes específicos do tipo concreto.
void Livro::exibirDetalhes() const
{
    std::cout << "ID/Codigo : " << getCodigo() << "\n";
    std::cout << "Tipo      : " << getTipo() << "\n";
    std::cout << "Titulo    : " << getTitulo() << "\n";
    std::cout << "Autor     : " << autor << "\n";
    if (isEmprestado())
    {
        std::cout << "Status    : [EMPRESTADO] para " << getNomeLeitorAtual() << "\n";
        std::cout << "Espera    : ";
        mostrarFila();
    }
    else
    {
        std::cout << "Status    : [DISPONIVEL] na estante\n";
    }
}


// Sobrescrita virtual: identifica o tipo concreto do item.
std::string Livro::getTipo() const
{
    return "Livro";
}
