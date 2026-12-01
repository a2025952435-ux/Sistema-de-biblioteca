// SIBO | ItemAcervo.cpp
// Classe base abstrata: estado comum dos itens e operações virtuais.
// Organização e comentários para leitura acadêmica.

#include "../include/ItemAcervo.h"
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <cctype>


// Inicializa e valida os atributos comuns do item.
ItemAcervo::ItemAcervo(int cod, std::string tit)
    : codigo(cod), titulo(tit), emprestado(false), nomeLeitorAtual(""), emailLeitorAtual(""),
      dataDevolucao(0)
{
    if (cod <= 0)
        throw std::invalid_argument("Código inválido.");
    if (tit.empty() ||
        std::all_of(tit.begin(), tit.end(), [](unsigned char c) { return std::isspace(c); }))
        throw std::invalid_argument("Título vazio.");
}


// Inicializa e valida os atributos comuns do item.
ItemAcervo::~ItemAcervo() = default; // A fila não possui os usuários; não deve destruí-los.


// Consulta o atributo ou estado correspondente sem modificá-lo.
int ItemAcervo::getCodigo() const
{
    return codigo;
}

// Consulta o atributo ou estado correspondente sem modificá-lo.
std::string ItemAcervo::getTitulo() const
{
    return titulo;
}

// Consulta o atributo ou estado correspondente sem modificá-lo.
bool ItemAcervo::isEmprestado() const
{
    return emprestado;
}

// Consulta o atributo ou estado correspondente sem modificá-lo.
std::string ItemAcervo::getNomeLeitorAtual() const
{
    return nomeLeitorAtual;
}

// Consulta o atributo ou estado correspondente sem modificá-lo.
std::string ItemAcervo::getEmailLeitorAtual() const
{
    return emailLeitorAtual;
}

// Consulta o atributo ou estado correspondente sem modificá-lo.
std::time_t ItemAcervo::getDataDevolucao() const
{
    return dataDevolucao;
}


// Adiciona um usuário à fila interna do objeto.
void ItemAcervo::adicionarNaFila(Usuario *usuario)
{
    if (!usuario)
        throw std::invalid_argument("Usuário nulo.");
    filaEspera.push(usuario);
    std::cout << "⏳ " << usuario->getNome() << " foi adicionado(a) a fila de espera do item '"
              << titulo << "'.\n";
}


// Retira o primeiro usuário da fila interna.
Usuario *ItemAcervo::retirarDaFila()
{
    if (filaEspera.empty())
        return nullptr;
    Usuario *proximo = filaEspera.front();
    filaEspera.pop();
    return proximo;
}


// Consulta se a fila interna contém usuários.
bool ItemAcervo::temFilaEspera() const
{
    return !filaEspera.empty();
}


// Exibe os usuários da fila interna.
void ItemAcervo::mostrarFila() const
{
    if (filaEspera.empty())
    {
        std::cout << "Ninguem aguardando na fila.\n";
        return;
    }
    std::queue<Usuario *> temp = filaEspera;
    while (!temp.empty())
    {
        std::cout << "[" << temp.front()->getNome() << " (" << temp.front()->getTipoUsuario()
                  << ")] -> ";
        temp.pop();
    }
    std::cout << "(FIM DA FILA)\n";
}


// Executa as regras de empréstimo; no modelo ItemAcervo, altera o estado do próprio objeto.
bool ItemAcervo::emprestar(Usuario *leitor, const std::string &email)
{
    if (emprestado)
        return false;

    emprestado = true;
    nomeLeitorAtual = leitor->getNome();
    emailLeitorAtual = email;

    std::time_t agora = std::time(nullptr);
    int segundosPrazo = leitor->getPrazoEmprestimoDias() * 24 * 60 * 60;
    dataDevolucao = agora + segundosPrazo;

    return true;
}


// Processa a devolução; no núcleo, atualiza registros e a fila de reservas.
bool ItemAcervo::devolver()
{
    if (!emprestado)
        return false;

    if (temFilaEspera())
    {
        Usuario *proximo = retirarDaFila();
        nomeLeitorAtual = proximo->getNome();
        emailLeitorAtual = ""; // Fica vazio pois o utilizador da fila não forneceu e-mail ao entrar

        // CORREÇÃO: Calcular o novo prazo de devolução para a pessoa que estava na fila!
        std::time_t agora = std::time(nullptr);
        int segundosPrazo = proximo->getPrazoEmprestimoDias() * 24 * 60 * 60;
        dataDevolucao = agora + segundosPrazo;

        std::cout << "🔄 Item repassado para o proximo da fila: " << nomeLeitorAtual << " ("
                  << proximo->getTipoUsuario() << "). Novo prazo: " << getDataDevolucaoFormatada()
                  << "\n";

        // O usuário pertence ao chamador; a fila apenas referencia o objeto.
    }
    else
    {
        emprestado = false;
        nomeLeitorAtual = "";
        emailLeitorAtual = "";
        dataDevolucao = 0;
    }
    return true;
}


// Calcula o intervalo restante até a devolução.
int ItemAcervo::calcularDiasRestantes() const
{
    if (!emprestado)
        return 0;
    std::time_t agora = std::time(nullptr);
    double segundos = std::difftime(dataDevolucao, agora);
    return static_cast<int>(segundos / (60 * 60 * 24));
}


// Formata a data de devolução para exibição.
std::string ItemAcervo::getDataDevolucaoFormatada() const
{
    if (!emprestado)
        return "N/A";
    char buffer[80];
    struct std::tm *timeinfo = std::localtime(&dataDevolucao);
    std::strftime(buffer, sizeof(buffer), "%d/%m/%Y", timeinfo);
    return std::string(buffer);
}
