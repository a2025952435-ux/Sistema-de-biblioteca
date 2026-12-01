// SIBO | Historico.h
// Modelo de uma movimentação; o histórico persistente é gerenciado por Sistema.
// Organização e comentários para leitura acadêmica.

#ifndef HISTORICO_H
#define HISTORICO_H

#include <string>

class Historico
{
    // Estado interno: acesso controlado pela classe.
  private:
    int codigoItem;
    std::string tituloItem;
    std::string acao; // "EMPRESTADO", "DEVOLVIDO", "REMOVIDO"

    // Interface pública: operações acessíveis aos demais componentes.
  public:
    Historico(int cod, std::string tit, std::string ac);

    void exibir() const;
};

#endif
