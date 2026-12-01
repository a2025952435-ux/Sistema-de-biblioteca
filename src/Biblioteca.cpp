// SIBO | Biblioteca.cpp
// Fachada que converte os registros do núcleo para os tipos Qt usados pelas interfaces.
// Organização e comentários para leitura acadêmica.

#include "Biblioteca.h"
#include "Emprestimo.h"
#include "Devolucao.h"
#include "Renovacao.h"
#include <QStandardPaths>
#include <QDir>

// Resolve a pasta de dados do aplicativo e garante sua existência.
static std::string caminho()
{
    auto p = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(p);
    return (p + "/biblioteca.txt").toStdString();
}

// Converte um mapa de strings em objeto JSON, preservando códigos numéricos.
static QJsonObject converter(const Registro &r, const QString &c)
{
    QJsonObject o;
    for (auto &kv : r)
    {
        auto k = QString::fromStdString(kv.first), v = QString::fromStdString(kv.second);
        if (k == "codigo" ||
            ((c == "emprestimos" || c == "reservas") && (k == "livro" || k == "usuario")))
            o[k] = v.toInt();
        else
            o[k] = v;
    }
    return o;
}

// Inicializa o núcleo com o caminho de armazenamento compartilhado.
Biblioteca::Biblioteca() : sistema(caminho())
{
}

// Delega lista ao núcleo Sistema, convertendo os tipos quando necessário.
QJsonArray Biblioteca::lista(const QString &c) const
{
    QJsonArray a;
    for (auto &r : sistema.lista(c.toStdString()))
        a.append(converter(r, c));
    return a;
}

// Delega buscar ao núcleo Sistema, convertendo os tipos quando necessário.
QJsonObject Biblioteca::buscar(const QString &c, int id) const
{
    return converter(sistema.buscar(c.toStdString(), id), c);
}

// Delega nome ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::nome(const QString &c, int id) const
{
    return QString::fromStdString(sistema.nome(c.toStdString(), id));
}

// Delega ocupado ao núcleo Sistema, convertendo os tipos quando necessário.
bool Biblioteca::ocupado(int id) const
{
    return sistema.ocupado(id);
}

// Delega gravar ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::gravar(const QString &c, QJsonObject o, bool e)
{
    Registro r;
    for (auto i = o.begin(); i != o.end(); ++i)
        r[i.key().toStdString()] = i.value().toVariant().toString().toStdString();
    return QString::fromStdString(sistema.gravar(c.toStdString(), r, e));
}

// Delega excluir ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::excluir(const QString &c, int id)
{
    return QString::fromStdString(sistema.excluir(c.toStdString(), id));
}

// Delega emprestar ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::emprestar(int l, int u, QDate d)
{
    const Emprestimo operacao(l, u, d.toString(Qt::ISODate).toStdString());
    return QString::fromStdString(realizarOperacao(sistema, operacao));
}

// Delega devolver ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::devolver(int id, QDate d)
{
    const Devolucao operacao(id, d.toString(Qt::ISODate).toStdString());
    return QString::fromStdString(realizarOperacao(sistema, operacao));
}

// As duas interfaces usam o mesmo despacho virtual e as mesmas validações.
QString Biblioteca::renovar(int id)
{
    const Renovacao operacao(id);
    return QString::fromStdString(realizarOperacao(sistema, operacao));
}
int Biblioteca::diasRenovacao() const { return sistema.diasRenovacao(); }
int Biblioteca::limiteRenovacao() const { return sistema.limiteRenovacao(); }
bool Biblioteca::emailRenovacao() const { return sistema.emailRenovacao(); }
QString Biblioteca::configurarRenovacao(int dias, int limite, bool email)
{
    return QString::fromStdString(sistema.configurarRenovacao(dias, limite, email));
}

// Delega reservar ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::reservar(int l, int u, int m, bool e)
{
    return QString::fromStdString(sistema.reservar(l, u, m, e));
}

// Delega reservadoPara ao núcleo Sistema, convertendo os tipos quando necessário.
int Biblioteca::reservadoPara(int id) const
{
    return sistema.reservadoPara(id);
}

// Delega atualizarReservas ao núcleo Sistema, convertendo os tipos quando necessário.
bool Biblioteca::atualizarReservas()
{
    return sistema.atualizarReservas();
}

// Delega editarPrazo ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::editarPrazo(int id, int m)
{
    return QString::fromStdString(sistema.editarPrazo(id, m));
}

// Delega limparHistorico ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::limparHistorico()
{
    return QString::fromStdString(sistema.limparHistorico());
}

// Delega coletarEmails ao núcleo Sistema, convertendo os tipos quando necessário.
bool Biblioteca::coletarEmails()
{
    return sistema.coletarEmails();
}

// Delega reenviarEmail ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::reenviarEmail(int id)
{
    return QString::fromStdString(sistema.reenviarEmail(id));
}

// Delega cancelarReserva ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::cancelarReserva(int id)
{
    return QString::fromStdString(sistema.cancelarReserva(id));
}

// Delega lembrar ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::lembrar(int id)
{
    return QString::fromStdString(sistema.lembrar(id));
}


// Delega notificacao ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::notificacao() const
{
    return QString::fromStdString(sistema.getNotificacao());
}


// Delega enviarMensagem ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::enviarMensagem(int usuario, const QString &assunto, const QString &mensagem)
{
    return QString::fromStdString(
        sistema.enviarMensagem(usuario, assunto.toStdString(), mensagem.toStdString()));
}

// Delega testarEmail ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::testarEmail(const QString &destino)
{
    return QString::fromStdString(sistema.testarEmail(destino.toStdString()));
}


// Delega reenviarReserva ao núcleo Sistema, convertendo os tipos quando necessário.
QString Biblioteca::reenviarReserva(int id)
{
    return QString::fromStdString(sistema.reenviarReserva(id));
}
