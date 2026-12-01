// SIBO | Usuario.cpp
// Modelo de usuário com atributos protegidos e validação nos setters.
// Organização e comentários para leitura acadêmica.

#include "Usuario.h"
#include <stdexcept>
#include <algorithm>
#include <cctype>

// Verifica se todos os caracteres são espaços em branco.
static bool branco(const std::string &s)
{
    return std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isspace(c); });
}

// Inicializa o usuário por meio dos métodos de validação.
Usuario::Usuario(std::string n, std::string e)
{
    setNome(n);
    if (!e.empty())
        setEmail(e);
}

// Consulta o atributo ou estado correspondente sem modificá-lo.
std::string Usuario::getNome() const
{
    return nome;
}

// Consulta o atributo ou estado correspondente sem modificá-lo.
std::string Usuario::getEmail() const
{
    return email;
}

// Encapsulamento: rejeita nomes vazios antes de alterar o atributo privado.
void Usuario::setNome(const std::string &n)
{
    if (n.empty() || branco(n))
        throw std::invalid_argument("Nome vazio.");
    nome = n;
}

// Encapsulamento: valida o formato básico antes de armazenar o e-mail.
void Usuario::setEmail(const std::string &e)
{
    if (e.empty() || e.find('@') == std::string::npos || e.find(' ') != std::string::npos)
        throw std::invalid_argument("E-mail inválido.");
    email = e;
}


// Retorna o prazo padrão de sete dias.
int Usuario::getPrazoEmprestimoDias() const
{
    return 7;
}

// Retorna a classificação única de usuário.
std::string Usuario::getTipoUsuario() const
{
    return "Usuario";
}
