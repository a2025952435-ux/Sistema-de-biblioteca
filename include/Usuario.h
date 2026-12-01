// SIBO | Usuario.h
// Modelo de usuário com atributos protegidos e validação nos setters.
// Organização e comentários para leitura acadêmica.

#pragma once
#include <string>
class Usuario
{
    // Estado interno: acesso controlado pela classe.
  private:
    std::string nome;
    std::string email;

    // Interface pública: operações acessíveis aos demais componentes.
  public:
    explicit Usuario(std::string nome, std::string email = "");
    virtual ~Usuario() = default;
    std::string getNome() const;
    std::string getEmail() const;
    void setNome(const std::string &nome);
    void setEmail(const std::string &email);
    virtual int getPrazoEmprestimoDias() const;
    virtual std::string getTipoUsuario() const;
};
