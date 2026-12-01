// SIBO | main_terminal.cpp
// Interface textual: lê entradas e delega operações à fachada Biblioteca.
// Organização e comentários para leitura acadêmica.

#include "ModoTerminal.h"
#include "Biblioteca.h"
#include <QDateTime>
#include <QFile>
#include <QTextStream>
#include <iostream>
#include <stdexcept>
namespace
{

// Lê uma linha do terminal, remove espaços externos e trata fim de entrada.
QString ler(const char *p)
{
    std::cout << p << std::flush;
    std::string s;
    if (!std::getline(std::cin, s))
        throw std::runtime_error("Entrada encerrada.");
    return QString::fromStdString(s).trimmed();
}

// Imprime texto no terminal.
void mostrar(QString s)
{
    std::cout << s.toStdString() << '\n';
}

// Formata todos os menus com o mesmo cabeçalho e separadores.
QString menu(const QString& titulo, const QString& opcoes)
{
    const QString linha(52, '=');
    mostrar("\n" + linha + "\n" + titulo.centered(52) + "\n" + linha +
            "\n\n" + opcoes + "\n\n" + linha);
    return ler("Escolha uma opção: ");
}

// Converte a entrada em inteiro e trata valores inválidos.
int numero(const char *p, int max = 999999999)
{
    bool ok;
    int n = ler(p).toInt(&ok);
    if (!ok || n < 1 || n > max)
        throw std::runtime_error("Número inválido.");
    return n;
}

// Interpreta a resposta s como confirmação.
bool sim(const char *p)
{
    return ler(p).toLower() == "s";
}

// Extrai um campo JSON como texto.
QString campo(QJsonObject o, QString k)
{
    return o.value(k).toVariant().toString();
}

// Consulta empréstimo e reserva para determinar o estado exibido.
QString situacao(Biblioteca &b, int id)
{
    return b.ocupado(id) ? "Emprestado" : b.reservadoPara(id) ? "Reservado" : "Disponível";
}

// Exibe a mensagem de sucesso ou erro devolvida pela fachada.
void resultado(Biblioteca &b, QString e)
{
    const QString linha(52, '=');
    mostrar("\n" + linha + "\n" + (e.isEmpty() ? QString("OPERAÇÃO CONCLUÍDA") : QString("AVISO")) + "\n" + linha);
    mostrar(e.isEmpty() ? QString("Operação concluída. ") + b.notificacao() : e);
    mostrar(linha);
}

// Lê quantidade e unidade, converte para minutos e valida o limite.
int prazo()
{
    int n = numero("Prazo: ", 525600);
    bool ok = false;
    int u = menu("UNIDADE DO PRAZO", "1 - Minutos\n2 - Horas\n3 - Dias").toInt(&ok);
    if (!ok || u < 1 || u > 3)
        throw std::runtime_error("Unidade inválida.");
    long long m = 1LL * n * (u == 1 ? 1 : u == 2 ? 60 : 1440);
    if (m > 525600)
        throw std::runtime_error("Prazo muito longo.");
    return int(m);
}

// Filtra e apresenta registros da coleção selecionada.
void listar(Biblioteca &b, QString c, int filtro = 0)
{
    auto busca = ler("Pesquisar (Enter para todos): ");
    for (auto v : b.lista(c))
    {
        auto o = v.toObject();
        int id = o["codigo"].toInt();
        if (filtro == 1 && campo(o, "situacao") != "Ativo")
            continue;
        if (filtro == 2 &&
            (campo(o, "situacao") != "Ativo" ||
             QDate::fromString(campo(o, "prazo"), Qt::ISODate) >= QDate::currentDate()))
            continue;
        if (filtro == 3 && !campo(o, "assunto").contains("Lembrete") &&
            !campo(o, "assunto").contains("Aviso de atraso"))
            continue;
        QString s = QString::number(id);
        if (c == "livros")
            s += " | " + campo(o, "titulo") + " | " + campo(o, "autor") + " | " + situacao(b, id);
        else if (c == "usuarios")
            s += " | " + campo(o, "nome") + " | " + campo(o, "email");
        else if (c == "emails")
            s += " | " + campo(o, "destino") + " | " + campo(o, "assunto") + " | " +
                 campo(o, "data") + " | " + campo(o, "situacao");
        else
        {
            s += " | " + b.nome("livros", campo(o, "livro").toInt()) + " | " +
                 b.nome("usuarios", campo(o, "usuario").toInt()) + " | " + campo(o, "data") +
                 " | " + campo(o, "situacao") + " " + campo(o, "acao") + " " + campo(o, "prazo");
            if (c == "emprestimos")
                s += " | Renovações: " + QString::number(campo(o, "renovacoes").toInt());
            if (c == "reservas")
            {
                auto fim = campo(o, "fim").toLongLong();
                s += " | Prazo: " + campo(o, "minutos") + " min";
                if (fim > 0)
                    s += " | Vencimento: " +
                         QDateTime::fromSecsSinceEpoch(fim).toString("dd/MM/yyyy HH:mm") +
                         " | Restante: " +
                         QString::number(qMax<qint64>(
                             0, (fim - QDateTime::currentSecsSinceEpoch() + 59) / 60)) +
                         " min";
            }
        }
        if (s.contains(busca, Qt::CaseInsensitive))
            mostrar(s);
    }
}

// Monta ou lê os campos de cadastro e encaminha os dados à fachada.
void cadastro(Biblioteca &b, QString c, bool editar)
{
    int id = numero("Código: ");
    auto o = b.buscar(c, id);
    if (editar && o.isEmpty())
        throw std::runtime_error("Registro não encontrado.");
    bool livro = c == "livros";
    QJsonObject r{{"codigo", id}, {"tipo", livro ? campo(o, "tipo") : QString("Usuario")}};
    if (livro && campo(r, "tipo").isEmpty())
        r["tipo"] = "Livro";
    r[livro ? "titulo" : "nome"] = ler(livro ? "Título: " : "Nome: ");
    r[livro ? "autor" : "email"] = ler(livro ? "Autor: " : "E-mail: ");
    resultado(b, b.gravar(c, r, editar));
}

// Reúne dados de empréstimo ou reserva e delega a operação ao núcleo.
void movimento(Biblioteca &b, bool reserva)
{
    int l = numero("Código do livro: "), u = numero("Código do usuário: ");
    b.atualizarReservas();
    if (reserva || b.ocupado(l) || (b.reservadoPara(l) && b.reservadoPara(l) != u))
    {
        if (!sim("Participar voluntariamente da lista de espera? (s/n): "))
            return;
        int m = prazo();
        bool e = sim("Autoriza notificação por e-mail? (s/n): ");
        resultado(b, b.reservar(l, u, m, e));
    }
    else
    {
        auto s = ler("Data (AAAA-MM-DD, Enter para hoje): ");
        auto d = s.isEmpty() ? QDate::currentDate() : QDate::fromString(s, Qt::ISODate);
        if (!d.isValid())
            throw std::runtime_error("Data inválida.");
        resultado(b, b.emprestar(l, u, d));
    }
}

// Grava o acervo em CSV, escapando aspas dos campos textuais.
void exportar(Biblioteca &b)
{
    auto p = ler("Arquivo CSV: ");
    if (p.isEmpty())
        return;
    QFile f(p);
    if (!f.open(QIODevice::WriteOnly))
        throw std::runtime_error("Não foi possível salvar.");
    QTextStream s(&f);
    s << "Código;Título;Autor;Situação\n";
    auto esc = [](QString x) { return QString("\"") + x.replace("\"", "\"\"") + "\""; };
    for (auto v : b.lista("livros"))
    {
        auto o = v.toObject();
        s << o["codigo"].toInt() << ';' << esc(campo(o, "titulo")) << ';' << esc(campo(o, "autor"))
          << ';' << situacao(b, o["codigo"].toInt()) << '\n';
    }
    mostrar("Acervo exportado.");
}
} // namespace

// Mantém o menu textual e encaminha as opções à mesma fachada usada pelo Qt.
void executarTerminal()
{
    try
    {
        Biblioteca b;
        while (std::cin)
        {
            try
            {
                b.atualizarReservas();
                b.coletarEmails();
                auto op = menu("SIBO - MENU PRINCIPAL",
                    "1 - Acervo\n2 - Usuários\n3 - Empréstimos e devoluções\n4 - Reservas\n"
                    "5 - Atrasos\n6 - Lembretes\n7 - Histórico\n8 - Relatórios\n"
                    "9 - E-mails\n10 - Escrever e-mail\n11 - Configurar Gmail\n"
                    "12 - Configurar renovação\n0 - Voltar");
                // Retorna ao menu inicial.
                if (op == "0")
                    return;
                // Gerencia acervo ou usuários.
                if (op == "1" || op == "2")
                {
                    QString c = op == "1" ? "livros" : "usuarios";
                    listar(b, c);
                    auto a = menu(op == "1" ? "ACERVO" : "USUÁRIOS", "1 - Novo\n2 - Editar\n3 - Excluir\n0 - Voltar");
                    if (a == "1" || a == "2")
                        cadastro(b, c, a == "2");
                    else if (a == "3")
                    {
                        int id = numero("Código: ");
                        if (sim("Confirmar exclusão? (s/n): "))
                            resultado(b, b.excluir(c, id));
                    }
                }
                // Gerencia empréstimos ou atrasos.
                else if (op == "3" || op == "5")
                {
                    listar(b, "emprestimos", op == "5" ? 2 : 1);
                    auto a = menu("EMPRÉSTIMOS E DEVOLUÇÕES", "1 - Novo empréstimo\n2 - Devolver\n3 - Enviar lembrete\n4 - Renovar empréstimo\n0 - Voltar");
                    if (a == "1")
                        movimento(b, false);
                    else if (a == "2")
                        resultado(
                            b, b.devolver(numero("Código do empréstimo: "), QDate::currentDate()));
                    else if (a == "3")
                        resultado(b, b.lembrar(numero("Código do empréstimo: ")));
                    else if (a == "4")
                    {
                        int id = numero("Código do empréstimo: ");
                        if (sim("Confirmar renovação? (s/n): "))
                            resultado(b, b.renovar(id));
                    }
                }
                // Gerencia a fila de reservas.
                else if (op == "4")
                {
                    listar(b, "reservas");
                    auto a = menu("RESERVAS", "1 - Nova reserva\n2 - Cancelar\n3 - Editar prazo\n4 - Reenviar e-mail\n0 - Voltar");
                    if (a == "1")
                        movimento(b, true);
                    else if (a == "2")
                        resultado(b, b.cancelarReserva(numero("Código: ")));
                    else if (a == "3")
                    {
                        int id = numero("Código: ");
                        resultado(b, b.editarPrazo(id, prazo()));
                    }
                    else if (a == "4")
                    {
                        int id = numero("Código: ");
                        if (sim("Usuário autorizou o envio? (s/n): "))
                            resultado(b, b.reenviarReserva(id));
                    }
                }
                // Consulta lembretes ou e-mails.
                else if (op == "6" || op == "9")
                {
                    listar(b, "emails", op == "6" ? 3 : 0);
                    auto a = menu("E-MAILS", "1 - Detalhes\n2 - Reenviar\n0 - Voltar");
                    if (a == "1")
                    {
                        auto o = b.buscar("emails", numero("Código: "));
                        mostrar(campo(o, "mensagem") + "\n" + campo(o, "erro"));
                    }
                    else if (a == "2")
                    {
                        int id = numero("Código: ");
                        if (sim("Confirmar reenvio? (s/n): "))
                            resultado(b, b.reenviarEmail(id));
                    }
                }
                // Consulta e limpa o histórico mediante confirmação.
                else if (op == "7")
                {
                    listar(b, "historico");
                    if (sim("Apagar histórico? Empréstimos ativos serão preservados. (s/n): "))
                        resultado(b, b.limparHistorico());
                }
                // Consulta e exporta o acervo.
                else if (op == "8")
                {
                    listar(b, "livros");
                    if (sim("Exportar CSV? (s/n): "))
                        exportar(b);
                }
                // Envia mensagem personalizada.
                else if (op == "10")
                {
                    int id = numero("Código do usuário: ");
                    auto assunto = ler("Assunto: ");
                    auto msg = ler("Mensagem: ");
                    resultado(b, b.enviarMensagem(id, assunto, msg));
                }
                // Configura e testa a conta Gmail.
                else if (op == "11")
                {
                    mostrar(QString("Conta: ") +
                            QString::fromStdString(EmailService::emailConfigurado()));
                    auto a = menu("CONFIGURAR GMAIL", "1 - Conectar\n2 - Testar\n0 - Voltar");
                    if (a == "1")
                    {
                        std::string e;
                        mostrar(EmailService::conectarGoogle(e) ? QString("Gmail conectado.")
                                                                : QString::fromStdString(e));
                    }
                    else if (a == "2")
                        resultado(b, b.testarEmail(
                                         QString::fromStdString(EmailService::emailConfigurado())));
                }
                else if (op == "12")
                {
                    mostrar("Dias atuais: " + QString::number(b.diasRenovacao()) +
                            " | Limite: " + QString::number(b.limiteRenovacao()));
                    int dias = numero("Dias adicionais (1 a 365): ", 365);
                    bool ok = false;
                    int limite = ler("Limite (0 a 20): ").toInt(&ok);
                    if (!ok || limite < 0 || limite > 20)
                        throw std::runtime_error("Limite inválido.");
                    bool email = sim("Enviar confirmação por e-mail? (s/n): ");
                    resultado(b, b.configurarRenovacao(dias, limite, email));
                }
                else
                    mostrar("Opção inválida.");
            }
            catch (const std::exception &e)
            {
                mostrar(QString::fromUtf8(e.what()));
            }
        }
    }
    catch (const std::exception &e)
    {
        mostrar(QString::fromUtf8(e.what()));
    }
}
