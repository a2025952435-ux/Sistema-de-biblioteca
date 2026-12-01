// SIBO | EmailService.h
// Ponte entre C++ e o script Python de autenticação e envio Gmail.
// Organização e comentários para leitura acadêmica.

#pragma once
#include <string>
class EmailService
{
    std::string erro;

    // Interface pública: operações acessíveis aos demais componentes.
  public:
    static bool conectarGoogle(std::string &erro);
    static bool configurado();
    static std::string emailConfigurado();
    bool enviarEmail(const std::string &destinatario, const std::string &assunto,
                     const std::string &mensagem);
    std::string getErro() const;
};
