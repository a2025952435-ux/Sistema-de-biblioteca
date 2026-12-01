// SIBO | Sistema.cpp
// Núcleo das regras de negócio e da persistência, compartilhado pelas duas interfaces.
// Organização e comentários para leitura acadêmica.

#include "Sistema.h"
#include "Usuario.h"
#include "Livro.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <ctime>
#include <memory>
#include <stdexcept>
#include <algorithm>
#include <iostream>
#include <cctype>
#include <QString>
#include <QDateTime>
#include <QThreadPool>
#include <QDebug>
#include <QCoreApplication>
#include <QMetaObject>
#include <QMessageBox>
#include <mutex>
#include <QSaveFile>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QRegularExpression>

// Mantém uma fila de execução com apenas uma tarefa de e-mail por vez.
static QThreadPool &filaEmail()
{
    static QThreadPool pool;
    pool.setMaxThreadCount(1);
    return pool;
}

// Normaliza espaços, caixa e Unicode para comparar textos.
static QString normal(const std::string &s)
{
    return QString::fromStdString(s).simplified().toCaseFolded().normalized(
        QString::NormalizationForm_C);
}

// Obtém o instante atual em segundos desde a época Unix.
static long long agora()
{
    return QDateTime::currentSecsSinceEpoch();
}

// Converte texto em instante numérico; retorna zero em caso de falha.
static long long instante(const std::string &s)
{
    try
    {
        return std::stoll(s);
    }
    catch (...)
    {
        return 0;
    }
}
using namespace std;

// Busca um campo do registro sem inserir uma chave ausente.
static string valor(const Registro &r, const string &k)
{
    auto i = r.find(k);
    return i == r.end() ? "" : i->second;
}

// Converte a entrada em inteiro e trata valores inválidos.
static int numero(const Registro &r, const string &k)
{
    try
    {
        return stoi(valor(r, k));
    }
    catch (...)
    {
        return 0;
    }
}

// Valida uma data ISO e calcula uma nova data com o deslocamento informado.
string Sistema::somarDias(string d, int dias)
{
    tm t{};
    istringstream s(d);
    s >> get_time(&t, "%Y-%m-%d");
    if (s.fail() || d.size() != 10)
        return "";
    t.tm_hour = 12;
    t.tm_isdst = -1;
    auto original = t;
    if (mktime(&t) == -1 || t.tm_mday != original.tm_mday || t.tm_mon != original.tm_mon)
        return "";
    t.tm_mday += dias;
    if (mktime(&t) == -1)
        return "";
    ostringstream o;
    o << put_time(&t, "%Y-%m-%d");
    return o.str();
}

// Calcula a data local atual, com deslocamento opcional.
string Sistema::hoje(int dias)
{
    auto n = time(nullptr);
    auto t = *localtime(&n);
    ostringstream o;
    o << put_time(&t, "%Y-%m-%d");
    return somarDias(o.str(), dias);
}

// Carrega os registros persistidos ou inicializa os dados de exemplo na primeira execução.
Sistema::Sistema(string caminho) : arquivo(move(caminho))
{
    const QString caminhoQt = QString::fromStdString(arquivo);
    // Abre o arquivo local; se existir, recupera os registros antes de criar exemplos.
    QFile entrada(caminhoQt);
    if (entrada.exists())
    {
        if (!entrada.open(QIODevice::ReadOnly))
            throw runtime_error(
                ("Falha ao ler " + caminhoQt + ": " + entrada.errorString()).toStdString());
        const auto bytes = entrada.readAll();
        if (entrada.error() != QFileDevice::NoError)
            throw runtime_error(
                ("Falha ao ler " + caminhoQt + ": " + entrada.errorString()).toStdString());
        entrada.close();
        istringstream f(bytes.toStdString());
        string c;
        size_t n;
        // Cada registro contém a coleção, a quantidade de campos e pares chave/valor.
        while (f >> ws, f.peek() != char_traits<char>::eof())
        {
            if (!(f >> quoted(c) >> n) || n > 100)
                throw runtime_error("Dados invalidos: " + arquivo);
            Registro r;
            for (size_t i = 0; i < n; ++i)
            {
                string k, v;
                if (!(f >> quoted(k) >> quoted(v)))
                    throw runtime_error("Dados invalidos: " + arquivo);
                r[k] = v;
            }
            dados[c].push_back(r);
        }
        // Migra classificações antigas e marca envios interrompidos.
        // Controla se houve alteração que exige nova gravação.
    bool mudou = false;
        for (auto &r : dados["usuarios"])
            if (valor(r, "tipo") != "Usuario")
            {
                r["tipo"] = "Usuario";
                mudou = true;
            }
        for (auto &r : dados["emails"])
        {
            if (valor(r, "situacao") == "Pendente")
            {
                r["situacao"] = "Interrompido";
                r["erro"] =
                    "Envio anterior sem resultado confirmado; confira o Gmail antes de reenviar.";
                mudou = true;
            }
        }
        if (mudou)
            salvar();
        return;
    }

    const string tit[] = {"Dom Casmurro", "O Hobbit", "Capitães da Areia", "O Pequeno Príncipe",
                          "1984"},
                 aut[] = {"Machado de Assis", "J. R. R. Tolkien", "Jorge Amado",
                          "Antoine de Saint-Exupéry", "George Orwell"},
                 nomes[] = {"Ana Costa", "Bruno Lima", "Carla Mendes", "Diego Souza",
                            "Elisa Rocha"};
    for (int i = 0; i < 5; i++)
    {
        gravar("livros", {{"codigo", to_string(101 + i)}, {"titulo", tit[i]}, {"autor", aut[i]}});
        gravar("usuarios", {{"codigo", to_string(201 + i)},
                            {"nome", nomes[i]},
                            {"email", "teste" + to_string(i + 1) + "@example.com"},
                            {"tipo", "Usuario"}});
    }
    emprestar(101, 201, hoje(-10));
    emprestar(102, 202, hoje(-2));
    emprestar(103, 203, hoje());
}

// Carrega os registros persistidos ou inicializa os dados de exemplo na primeira execução.
Sistema::~Sistema()
{
    filaEmail().waitForDone();
    try
    {
        coletarEmails();
    }
    catch (...)
    {
    }
}

// Serializa os registros e usa QSaveFile para confirmar a gravação em disco.
void Sistema::salvar() const
{
    const QString caminhoQt = QString::fromStdString(arquivo);
    if (!QDir().mkpath(QFileInfo(caminhoQt).absolutePath()))
        throw runtime_error("Nao foi possivel criar a pasta de dados: " + arquivo);
    // A gravação temporária só substitui o arquivo final após commit bem-sucedido.
    QSaveFile f(caminhoQt);
    auto falha = [&]()
    {
        return runtime_error(
            ("Falha ao salvar " + caminhoQt + ": " + f.errorString()).toStdString());
    };
    if (!f.open(QIODevice::WriteOnly))
        throw falha();
    ostringstream o;
    for (const auto &p : dados)
        for (const auto &r : p.second)
        {
            o << quoted(p.first) << ' ' << r.size();
            for (const auto &kv : r)
                o << ' ' << quoted(kv.first) << ' ' << quoted(kv.second);
            o << '\n';
        }
    const auto bytes = QByteArray::fromStdString(o.str());
    if (f.write(bytes) != bytes.size())
        throw falha();
    if (!f.commit())
        throw falha();
}

// Limpa somente a coleção de histórico e persiste a alteração.
string Sistema::limparHistorico()
{
    notificacao.clear();
    dados["historico"].clear();
    salvar();
    return "";
}

// Retorna os registros da coleção solicitada.
Registros Sistema::lista(const string &c) const
{
    auto i = dados.find(c);
    return i == dados.end() ? Registros{} : i->second;
}

// Localiza um registro pelo código; retorna vazio se não existir.
Registro Sistema::buscar(const string &c, int id) const
{
    auto it = dados.find(c);
    if (it != dados.end())
        for (const auto &r : it->second)
            if (numero(r, "codigo") == id)
                return r;
    return {};
}

// Obtém o título ou nome associado ao código informado.
string Sistema::nome(const string &c, int id) const
{
    return valor(buscar(c, id), c == "livros" ? "titulo" : "nome");
}

// Verifica se há empréstimo ativo para o item.
bool Sistema::ocupado(int id) const
{
    auto it = dados.find("emprestimos");
    if (it != dados.end())
        for (const auto &r : it->second)
            if (numero(r, "livro") == id && valor(r, "situacao") == "Ativo")
                return true;
    return false;
}

// Calcula um código a partir do maior código existente.
int Sistema::proximo(const string &c) const
{
    int n = 0;
    for (auto &r : lista(c))
        n = max(n, numero(r, "codigo"));
    return n + 1;
}
// Cadastro: valida o modelo antes de persistir e despacha aviso apenas após sucesso.

// Valida e cadastra ou edita registros, utilizando os modelos de domínio.
string Sistema::gravar(const string &c, Registro r, bool editar)
{
    notificacao.clear();
    try
    {
        int id = numero(r, "codigo");
        if (id <= 0)
            throw invalid_argument("Código inválido.");
        if (c != "livros" && c != "usuarios")
            throw invalid_argument("Cadastro inválido.");
        if (c == "livros")
        {
            // O acervo contém exclusivamente livros. O construtor valida os campos.
            if (!valor(r, "tipo").empty() && valor(r, "tipo") != "Livro")
                throw invalid_argument("Tipo de item inválido.");
            Livro item(id, valor(r, "titulo"), valor(r, "autor"));
            r["tipo"] = item.getTipo();
            r.erase("email_notificacao");
        }
        else
        {
            unique_ptr<Usuario> usuario;
            usuario = make_unique<Usuario>(valor(r, "nome"), valor(r, "email"));
            r["tipo"] = usuario->getTipoUsuario();
            if (!QRegularExpression(R"(^[^\s@]+@[^\s@]+\.[^\s@]+$)")
                     .match(QString::fromStdString(valor(r, "email")))
                     .hasMatch())
                throw invalid_argument("Informe um e-mail válido.");
        }
        // As verificações seguintes são compartilhadas pelas duas interfaces.
        auto &registros = dados[c];
        if (c == "livros" && normal(valor(r, "titulo")) == normal(valor(r, "autor")))
            throw invalid_argument("Título e autor não podem ser iguais.");
        if (c == "usuarios")
            for (const auto &x : registros)
                if (numero(x, "codigo") != id &&
                    normal(valor(x, "email")) == normal(valor(r, "email")))
                    throw invalid_argument("E-mail já cadastrado para outro usuário.");
        if (c == "livros")
            for (const auto &x : registros)
                if (normal(valor(x, "autor")) == normal(valor(r, "autor")))
                {
                    r["autor"] = valor(x, "autor");
                    break;
                }
        // Localiza o código para distinguir inclusão de edição.
        auto it = find_if(registros.begin(), registros.end(),
                          [&](const Registro &x) { return numero(x, "codigo") == id; });
        if (editar && it == registros.end())
            throw invalid_argument("Registro não encontrado para edição.");
        if (!editar && it != registros.end())
            throw invalid_argument("Código já cadastrado.");
        if (editar)
        {
            // Não permitir trocar o tipo de um item/usuário que já tem movimentações.
            if (valor(*it, "tipo") != valor(r, "tipo"))
                throw invalid_argument("Edição inválida: tipo não pode ser alterado.");
            *it = std::move(r);
        }
        else
            registros.push_back(r);
        salvar();

        return "";
    }
    catch (const invalid_argument &e)
    {
        return e.what();
    }
}

// Valida a exclusão e verifica vínculos antes de remover o registro.
string Sistema::excluir(const string &c, int id)
{
    notificacao.clear();
    if (c != "livros" && c != "usuarios")
        return "Cadastro inválido.";
    for (auto k : {"emprestimos", "reservas"})
        for (auto &r : lista(k))
            if (numero(r, c == "livros" ? "livro" : "usuario") == id)
                return "Registro vinculado a movimentações.";
    auto &a = dados[c];
    for (auto i = a.begin(); i != a.end(); ++i)
        if (numero(*i, "codigo") == id)
        {
            a.erase(i);
            salvar();
            return "";
        }
    return "Registro não encontrado.";
}

// Acrescenta uma movimentação à coleção de histórico.
void Sistema::registrar(const string &acao, int l, int u, const string &d)
{
    dados["historico"].push_back({{"codigo", to_string(proximo("historico"))},
                                  {"acao", acao},
                                  {"livro", nome("livros", l)},
                                  {"usuario", nome("usuarios", u)},
                                  {"data", d}});
    salvar();
}

// Executa as regras de empréstimo; no modelo ItemAcervo, altera o estado do próprio objeto.
string Sistema::emprestar(int l, int u, string d)
{
    notificacao.clear();
    atualizarReservas();
    auto p = buscar("usuarios", u);
    if (buscar("livros", l).empty() || p.empty() || somarDias(d, 0).empty())
        return "Livro, usuário ou data inválidos.";
    // Um usuário só pode ter um empréstimo ativo, inclusive quando atrasado.
    for (const auto& ativo : lista("emprestimos"))
        if (numero(ativo, "usuario") == u && valor(ativo, "situacao") == "Ativo")
            return "Usuário possui empréstimo ativo. Devolva o livro antes de retirar outro.";
    if (ocupado(l))
        return "Livro indisponível.";
    auto &a = dados["reservas"];
    for (auto i = a.begin(); i != a.end(); ++i)
        if (numero(*i, "livro") == l)
        {
            if (numero(*i, "usuario") != u)
                return "Livro reservado para outro usuário.";
            if (valor(*i, "situacao") != "Reservado")
                return "O livro ainda não está disponível para retirada.";
            a.erase(i);
            dados["historico"].push_back({{"codigo", to_string(proximo("historico"))},
                                          {"acao", "Retirada de reserva"},
                                          {"livro", nome("livros", l)},
                                          {"usuario", nome("usuarios", u)},
                                          {"data", d}});
            break;
        }
    // Cria o modelo de usuário para consultar o prazo de empréstimo.
    unique_ptr<Usuario> leitor;
    leitor = make_unique<Usuario>(valor(p, "nome"), valor(p, "email"));
    auto livroRegistro = buscar("livros", l);
    // O prazo vem do modelo Usuario; o registro persistido guarda a data calculada.
    const string prazo = somarDias(d, leitor->getPrazoEmprestimoDias());
    dados["emprestimos"].push_back({{"codigo", to_string(proximo("emprestimos"))},
                                    {"livro", to_string(l)},
                                    {"usuario", to_string(u)},
                                    {"data", d},
                                    {"prazo", prazo},
                                    {"situacao", "Ativo"},
                                    {"renovacoes", "0"}});
    // Persiste o empréstimo antes de tentar o e-mail: falhas no envio não desfazem a operação.
    registrar("Empréstimo", l, u, d);
    const string assunto = "Confirmação de empréstimo - Biblioteca";
    const string mensagem = "Olá, " + valor(p, "nome") +
                            "!\n\nSeu empréstimo foi registrado com sucesso.\n"
                            "Livro: " +
                            valor(livroRegistro, "titulo") +
                            "\nCódigo do exemplar: " + to_string(l) + "\nData do empréstimo: " + d +
                            "\nPrazo para devolução: " + prazo + "\n\nSIBO";
    if (valor(p, "email").find("@example.com") == string::npos)
        notificar(valor(p, "email"), assunto, mensagem);
    return "";
}

// Processa a devolução; no núcleo, atualiza registros e a fila de reservas.
string Sistema::devolver(int id, string d)
{
    notificacao.clear();
    for (auto &r : dados["emprestimos"])
        if (numero(r, "codigo") == id && valor(r, "situacao") == "Ativo")
        {
            if (somarDias(d, 0).empty() || d < valor(r, "data"))
                return "Data inválida.";
            r["situacao"] = "Devolvido";
            r["devolucao"] = d;
            registrar("Devolução", numero(r, "livro"), numero(r, "usuario"), d);
            auto u = buscar("usuarios", numero(r, "usuario"));
            notificar(valor(u, "email"), "Confirmação de devolução",
                      "Devolução registrada: " + nome("livros", numero(r, "livro")) +
                          "\nData: " + d);
            promover(numero(r, "livro"));
            return "";
        }
    return "Selecione um empréstimo ativo. Este registro pode já ter sido devolvido.";
}

// Configurações persistidas no mesmo arquivo; registros antigos usam os padrões.
int Sistema::diasRenovacao() const
{
    auto r = buscar("configuracao", 1);
    return r.empty() ? 7 : numero(r, "dias");
}
int Sistema::limiteRenovacao() const
{
    auto r = buscar("configuracao", 1);
    return r.empty() ? 2 : numero(r, "limite");
}
bool Sistema::emailRenovacao() const
{
    auto r = buscar("configuracao", 1);
    return r.empty() || valor(r, "email") == "1";
}
string Sistema::configurarRenovacao(int dias, int limite, bool email)
{
    notificacao.clear();
    if (dias < 1 || dias > 365 || limite < 0 || limite > 20)
        return "Configuração inválida.";
    auto anterior = dados["configuracao"];
    dados["configuracao"] = {{{"codigo", "1"}, {"dias", to_string(dias)},
                              {"limite", to_string(limite)}, {"email", email ? "1" : "0"}}};
    try { salvar(); }
    catch (...) { dados["configuracao"] = anterior; throw; }
    return "";
}

// Renova a partir do vencimento atual, sem alterar a data original do empréstimo.
string Sistema::renovar(int id)
{
    notificacao.clear();
    atualizarReservas();
    for (auto& r : dados["emprestimos"])
    {
        if (numero(r, "codigo") != id || valor(r, "situacao") != "Ativo")
            continue;
        const string prazo = valor(r, "prazo");
        if (somarDias(prazo, 0).empty() || prazo < hoje())
            return "Não é possível renovar um empréstimo atrasado ou com prazo inválido.";
        const int l = numero(r, "livro"), u = numero(r, "usuario");
        for (const auto& reserva : lista("reservas"))
            if (numero(reserva, "livro") == l)
                return "Renovação bloqueada: existe fila de espera para este livro.";
        const int quantidade = numero(r, "renovacoes");
        if (quantidade >= limiteRenovacao())
            return "Limite de renovações atingido.";
        const string novoPrazo = somarDias(prazo, diasRenovacao());
        if (novoPrazo.empty())
            return "Novo prazo inválido.";
        // Persiste a renovação e o histórico juntos; restaura em caso de falha.
        const Registro anterior = r;
        const auto historicoAnterior = dados["historico"];
        r["prazo"] = novoPrazo;
        r["renovacoes"] = to_string(quantidade + 1);
        try
        {
            registrar("Renovação", l, u, hoje());
        }
        catch (...)
        {
            r = anterior;
            dados["historico"] = historicoAnterior;
            throw;
        }
        const auto destinatario = valor(buscar("usuarios", u), "email");
        if (emailRenovacao() && destinatario.find("@example.com") == string::npos)
            notificar(destinatario, "Confirmação de renovação - SIBO",
                      "Livro: " + nome("livros", l) + "\nNovo prazo: " + novoPrazo + "\n\nSIBO");
        return "";
    }
    return "Selecione um empréstimo ativo.";
}

// Consulta o usuário que possui a reserva disponível para retirada.
int Sistema::reservadoPara(int l) const
{
    auto it = dados.find("reservas");
    if (it != dados.end())
        for (const auto &r : it->second)
            if (numero(r, "livro") == l)
                return numero(r, "usuario");
    return 0;
}

// Seleciona a próxima reserva elegível e inicia o prazo de retirada.
void Sistema::promover(int l)
{
    if (ocupado(l))
        return;
    for (auto &r : dados["reservas"])
        if (numero(r, "livro") == l)
        {
            if (valor(r, "situacao") == "Reservado" || valor(r, "situacao") == "Confirmada")
                return;
            int minutos = numero(r, "minutos");
            if (minutos <= 0)
                minutos = 1440;
            r["situacao"] = "Reservado";
            r["fim"] = to_string(agora() + 60LL * minutos);
            salvar();
            if (valor(r, "email") == "1")
                notificarReserva(r);
            return;
        }
}

// Prepara a notificação da reserva conforme os dados e a autorização registrados.
void Sistema::notificarReserva(const Registro &r)
{
    const int u = numero(r, "usuario"), l = numero(r, "livro");
    const auto fim = QDateTime::fromSecsSinceEpoch(instante(valor(r, "fim")))
                         .toString("dd/MM/yyyy 'às' HH:mm")
                         .toStdString();
    notificar(valor(buscar("usuarios", u), "email"), "Seu livro está disponível — SIBO",
              "Olá, " + nome("usuarios", u) + "!\n\nO livro " + nome("livros", l) +
                  " está reservado para você.\nCódigo do exemplar: " + to_string(l) +
                  "\nPrazo para retirada: " + fim +
                  "\nCompareça à biblioteca para retirar o livro. Após o prazo, a reserva expira "
                  "automaticamente.\n\nSIBO");
}

// Verifica a reserva e solicita nova notificação.
string Sistema::reenviarReserva(int id)
{
    notificacao.clear();
    atualizarReservas();
    for (auto &r : dados["reservas"])
        if (numero(r, "codigo") == id)
        {
            if (valor(r, "situacao") != "Reservado")
                return "O livro ainda não está disponível para retirada. Aguarde a devolução.";
            if (valor(buscar("usuarios", numero(r, "usuario")), "email").find('@') == string::npos)
                return "Usuário sem e-mail válido.";
            r["email"] = "1";
            salvar();
            notificarReserva(r);
            return "";
        }
    return "Reserva não encontrada.";
}

// Verifica vencimentos e promove usuários da fila quando necessário.
bool Sistema::atualizarReservas()
{
    bool mudou = false;
    vector<int> livros;
    auto &a = dados["reservas"];
    for (auto i = a.begin(); i != a.end();)
    {
        if (valor(*i, "situacao") == "Confirmada")
        {
            (*i)["situacao"] = "Reservado";
            (*i)["fim"] = to_string(
                agora() + 60LL * (numero(*i, "minutos") > 0 ? numero(*i, "minutos") : 1440));
            mudou = true;
        }
        if (valor(*i, "situacao") == "Reservado" && instante(valor(*i, "fim")) <= agora())
        {
            int l = numero(*i, "livro"), u = numero(*i, "usuario");
            i = a.erase(i);
            registrar("Reserva expirada", l, u, hoje());
            mudou = true;
        }
        else
        {
            if (valor(*i, "situacao").empty())
            {
                (*i)["situacao"] = "Aguardando";
                (*i)["minutos"] = "1440";
                (*i)["email"] = "0";
                mudou = true;
            }
            ++i;
        }
    }
    // Reúne os códigos dos livros para verificar quais filas podem avançar.
    for (const auto &r : a)
        if (find(livros.begin(), livros.end(), numero(r, "livro")) == livros.end())
            livros.push_back(numero(r, "livro"));
    for (int l : livros)
        if (!ocupado(l))
        {
            for (const auto &r : a)
                if (numero(r, "livro") == l)
                {
                    if (valor(r, "situacao") == "Aguardando")
                    {
                        promover(l);
                        mudou = true;
                    }
                    break;
                }
        }
    if (mudou)
        salvar();
    return mudou;
}

// Valida a solicitação e registra a entrada na fila de espera.
string Sistema::reservar(int l, int u, int minutos, bool email)
{
    notificacao.clear();
    atualizarReservas();
    if (buscar("livros", l).empty() || buscar("usuarios", u).empty() || minutos < 1 ||
        minutos > 525600)
        return "Registro ou prazo inválido.";
    for (const auto &r : lista("emprestimos"))
        if (numero(r, "livro") == l && numero(r, "usuario") == u && valor(r, "situacao") == "Ativo")
            return "Usuário já possui este exemplar.";
    for (auto &r : lista("reservas"))
        if (numero(r, "livro") == l && numero(r, "usuario") == u)
            return "Este usuário já está na lista de espera deste livro.";
    dados["reservas"].push_back({{"codigo", to_string(proximo("reservas"))},
                                 {"livro", to_string(l)},
                                 {"usuario", to_string(u)},
                                 {"data", hoje()},
                                 {"situacao", "Aguardando"},
                                 {"minutos", to_string(minutos)},
                                 {"email", email ? "1" : "0"}});
    registrar("Reserva", l, u, hoje());
    promover(l);
    return "";
}

// Remove a reserva selecionada e verifica a necessidade de promover outra.
string Sistema::cancelarReserva(int id)
{
    notificacao.clear();
    auto &a = dados["reservas"];
    for (auto i = a.begin(); i != a.end(); ++i)
        if (numero(*i, "codigo") == id)
        {
            int l = numero(*i, "livro"), u = numero(*i, "usuario");
            a.erase(i);
            registrar("Cancelamento", l, u, hoje());
            promover(l);
            return "";
        }
    return "Reserva não encontrada.";
}

// Valida e atualiza o prazo de retirada.
string Sistema::editarPrazo(int id, int minutos)
{
    notificacao.clear();
    atualizarReservas();
    if (minutos < 1 || minutos > 525600)
        return "Prazo inválido.";
    for (auto &r : dados["reservas"])
        if (numero(r, "codigo") == id)
        {
            r["minutos"] = to_string(minutos);
            if (valor(r, "situacao") == "Reservado")
                r["fim"] = to_string(agora() + 60LL * minutos);
            salvar();
            return "";
        }
    return "Reserva não encontrada.";
}

// Prepara um lembrete para um empréstimo ativo.
string Sistema::lembrar(int id)
{
    notificacao.clear();
    auto r = buscar("emprestimos", id);
    if (valor(r, "situacao") != "Ativo")
        return "Selecione um empréstimo ativo. Este registro pode já ter sido devolvido.";
    auto prazo = valor(r, "prazo");
    const bool atraso = hoje() > prazo;
    const auto usuario = buscar("usuarios", numero(r, "usuario"));
    const string assunto =
        atraso ? "Aviso de atraso - Biblioteca" : "Lembrete de devolução - Biblioteca";
    const string corpo =
        "Olá, " + valor(usuario, "nome") + ".\nItem: " + nome("livros", numero(r, "livro")) +
        "\nPrazo: " + prazo + "\n" +
        (atraso ? "O prazo de devolução foi ultrapassado." : "Lembrete do prazo de devolução.");
    registrar(atraso ? "Aviso de atraso" : "Lembrete", numero(r, "livro"), numero(r, "usuario"),
              hoje());
    notificar(valor(usuario, "email"), assunto, corpo);
    return "";
}


// Registra o envio e despacha o trabalho de e-mail em segundo plano.
void Sistema::notificar(const string &destino, const string &assunto, const string &mensagem)
{
    if (destino.empty())
    {
        notificacao = "Notificação não enviada: destinatário sem e-mail.";
        return;
    }
    int id = proximo("emails");
    dados["emails"].push_back(
        {{"codigo", to_string(id)},
         {"destino", destino},
         {"assunto", assunto},
         {"mensagem", mensagem},
         {"data", QDateTime::currentDateTime().toString("dd/MM/yyyy HH:mm:ss").toStdString()},
         {"situacao", "Pendente"}});
    salvar();
    notificacao = "E-mail colocado na fila. Acompanhe o resultado na aba E-mails.";
    filaEmail().start(
        [this, id, destino, assunto, mensagem]
        {
            EmailService servico;
            bool ok = servico.enviarEmail(destino, assunto, mensagem);
            std::lock_guard<std::mutex> lock(emailMutex);
            resultados.push_back({{"codigo", to_string(id)},
                                  {"situacao", ok ? "Enviado" : "Falha"},
                                  {"erro", ok ? "" : servico.getErro()}});
        });
}

// Recolhe resultados das tarefas com proteção por mutex e atualiza os registros.
bool Sistema::coletarEmails()
{
    Registros lote;
    {
        std::lock_guard<std::mutex> lock(emailMutex);
        lote.swap(resultados);
    }
    for (auto &x : lote)
        for (auto &r : dados["emails"])
            if (numero(r, "codigo") == numero(x, "codigo"))
            {
                r["situacao"] = valor(x, "situacao");
                r["erro"] = valor(x, "erro");
            }
    if (!lote.empty())
    {
        try
        {
            salvar();
        }
        catch (...)
        {
            std::lock_guard<std::mutex> lock(emailMutex);
            resultados.insert(resultados.begin(), lote.begin(), lote.end());
            throw;
        }
    }
    return !lote.empty();
}

// Consulta o registro de envio e solicita nova tentativa.
string Sistema::reenviarEmail(int id)
{
    notificacao.clear();
    coletarEmails();
    auto r = buscar("emails", id);
    if (r.empty())
        return "Selecione um e-mail.";
    if (valor(r, "situacao") == "Pendente")
        return "Este e-mail ainda está aguardando envio.";
    if (valor(r, "assunto") == "Seu livro está disponível — SIBO")
        return "Para evitar avisos de reservas vencidas, reenvie pela Lista de espera.";
    notificar(valor(r, "destino"), valor(r, "assunto"), valor(r, "mensagem"));
    return "";
}

// Retorna a mensagem complementar da última operação.
string Sistema::getNotificacao() const
{
    return notificacao;
}

// Mensagem manual: só usuários cadastrados podem receber notificações.

// Valida destinatário, assunto e mensagem antes de solicitar envio.
string Sistema::enviarMensagem(int usuario, const string &assunto, const string &mensagem)
{
    notificacao.clear();
    auto r = buscar("usuarios", usuario);
    if (r.empty())
        return "Selecione um usuário cadastrado.";
    if (assunto.find_first_not_of(" \t\r\n") == string::npos ||
        mensagem.find_first_not_of(" \t\r\n") == string::npos)
        return "Preencha assunto e mensagem.";
    notificar(valor(r, "email"), assunto, mensagem);
    return notificacao.rfind("E-mail colocado", 0) == 0 ? "" : notificacao;
}

// Solicita uma mensagem de teste para o destinatário informado.
string Sistema::testarEmail(const string &destinatario)
{
    notificacao.clear();
    notificar(destinatario, "Teste de e-mail - Sistema Biblioteca",
              "Este é um teste de envio do Sistema de Biblioteca.");
    return notificacao.rfind("E-mail colocado", 0) == 0 ? "" : notificacao;
}
