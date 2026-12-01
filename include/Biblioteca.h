// SIBO | Biblioteca.h
// Fachada que converte os registros do núcleo para os tipos Qt usados pelas interfaces.
// Organização e comentários para leitura acadêmica.

#pragma once
#include <QString>
#include <QJsonArray>
#include <QJsonObject>
#include <QDate>
#include <memory>
#include "Sistema.h"
#include "Livro.h"
#include "Usuario.h"
class Biblioteca
{
    Sistema sistema;

    // Interface pública: operações acessíveis aos demais componentes.
  public:
    Biblioteca();
    QJsonArray lista(const QString &chave) const;
    QString gravar(const QString &chave, QJsonObject registro, bool editar = false);
    QString excluir(const QString &chave, int codigo);
    QString emprestar(int livro, int usuario, QDate data);
    QString devolver(int codigo, QDate data);
    QString renovar(int codigo);
    int diasRenovacao() const;
    int limiteRenovacao() const;
    bool emailRenovacao() const;
    QString configurarRenovacao(int dias, int limite, bool email);
    QString reservar(int livro, int usuario, int minutos = 1440, bool email = true);
    int reservadoPara(int id) const;
    bool atualizarReservas();
    QString editarPrazo(int id, int minutos);
    QString limparHistorico();
    bool coletarEmails();
    QString reenviarEmail(int id);
    QString reenviarReserva(int id);
    QString cancelarReserva(int codigo);
    QString lembrar(int codigo);
    QJsonObject buscar(const QString &chave, int codigo) const;
    QString nome(const QString &chave, int codigo) const;
    bool ocupado(int codigo) const;
    QString notificacao() const;
    QString enviarMensagem(int usuario, const QString &assunto, const QString &mensagem);
    QString testarEmail(const QString &destinatario);
};
