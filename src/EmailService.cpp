// SIBO | EmailService.cpp
// Ponte entre C++ e o script Python de autenticação e envio Gmail.
// Organização e comentários para leitura acadêmica.

#include "EmailService.h"
#include <QProcess>
#include <QProcessEnvironment>
#include <QJsonObject>
#include <QJsonDocument>
#include <QCoreApplication>
#include <QFileInfo>
#include <QString>

namespace
{

// Localiza o script Python responsável pela integração Gmail.
QString scriptPath()
{
    const QString bundled = QCoreApplication::applicationDirPath() + "/gmail_oauth.py";
    return QFileInfo::exists(bundled) ? bundled : QStringLiteral(BIB_EMAIL_SCRIPT);
}

// Obtém o executável Python configurado no ambiente.
QString pythonExecutable()
{
    return QProcessEnvironment::systemEnvironment().value("BIB_PYTHON", "python");
}

// Executa o script, transmite a entrada e captura saída, erros e timeout.
bool runPython(const QStringList &args, const QByteArray &input, int timeout, QString &output,
               QString &error)
{
    QProcess process;
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("PYTHONIOENCODING", "utf-8");
    process.setProcessEnvironment(env);
    process.start(pythonExecutable(), QStringList{scriptPath()} + args);
    if (!process.waitForStarted(5000))
    {
        error = "Python não encontrado. Instale Python 3 e reinicie o programa.";
        return false;
    }
    if (!input.isEmpty())
        process.write(input);
    process.closeWriteChannel();
    if (!process.waitForFinished(timeout))
    {
        process.kill();
        process.waitForFinished();
        error = "Tempo esgotado. Tente novamente.";
        return false;
    }
    output = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    error = QString::fromUtf8(process.readAllStandardError()).trimmed();
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
    {
        if (error.isEmpty())
            error = "Não foi possível concluir a operação com o Gmail.";
        return false;
    }
    return true;
}
} // namespace

// Solicita autenticação interativa por meio do script OAuth.
bool EmailService::conectarGoogle(std::string &erro)
{
    QString output, failure;
    // O navegador oficial do Google solicita autorização; nenhuma senha é coletada pelo aplicativo.
    if (!runPython({"connect"}, {}, 180000, output, failure))
    {
        erro = failure.toStdString();
        return false;
    }
    return true;
}

// Consulta se há uma conta Gmail disponível.
bool EmailService::configurado()
{
    QString output, failure;
    return runPython({"status"}, {}, 10000, output, failure) && !output.isEmpty();
}

// Consulta o endereço da conta autenticada.
std::string EmailService::emailConfigurado()
{
    QString output, failure;
    if (runPython({"status"}, {}, 10000, output, failure))
        return output.toStdString();
    return {};
}

// Retorna o erro armazenado pela operação de envio.
std::string EmailService::getErro() const
{
    return erro;
}

// Serializa os dados da mensagem e solicita o envio ao script Python.
bool EmailService::enviarEmail(const std::string &to, const std::string &subject,
                               const std::string &body)
{
    erro.clear();
    if (to.find('@') == std::string::npos)
    {
        erro = "Destinatário inválido.";
        return false;
    }
    // O Python renova o token OAuth e chama a API Gmail com o escopo gmail.send.
    const QJsonObject payload{{"to", QString::fromStdString(to)},
                              {"subject", QString::fromStdString(subject)},
                              {"body", QString::fromStdString(body)}};
    QString output, failure;
    if (!runPython({"send"}, QJsonDocument(payload).toJson(QJsonDocument::Compact), 30000, output,
                   failure))
    {
        erro = failure.toStdString();
        return false;
    }
    return true;
}
