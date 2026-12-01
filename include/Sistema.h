// SIBO | Sistema.h
// Núcleo das regras de negócio e da persistência, compartilhado pelas duas interfaces.
// Organização e comentários para leitura acadêmica.

#pragma once
#include <string>
#include <map>
#include <vector>
#include <mutex>
#include "EmailService.h"
using Registro = std::map<std::string, std::string>;
using Registros = std::vector<Registro>;
class Sistema
{
    std::map<std::string, Registros> dados;
    std::string arquivo;
    EmailService emailService;
    std::string notificacao;
    std::mutex emailMutex;
    Registros resultados;
    void notificar(const std::string &destino, const std::string &assunto,
                   const std::string &mensagem);
    void promover(int livro);
    void notificarReserva(const Registro &reserva);
    void salvar() const;
    int proximo(const std::string &chave) const;
    void registrar(const std::string &acao, int l, int u, const std::string &d);

    // Interface pública: operações acessíveis aos demais componentes.
  public:
    explicit Sistema(std::string caminho);
    Registros lista(const std::string &c) const;
    Registro buscar(const std::string &c, int id) const;
    std::string nome(const std::string &c, int id) const;
    bool ocupado(int id) const;
    int reservadoPara(int id) const;
    bool atualizarReservas();
    std::string editarPrazo(int id, int minutos);
    ~Sistema();
    std::string limparHistorico();
    bool coletarEmails();
    std::string reenviarEmail(int id);
    std::string reenviarReserva(int id);
    std::string gravar(const std::string &c, Registro r, bool editar = false);
    std::string excluir(const std::string &c, int id);
    std::string emprestar(int l, int u, std::string d);
    std::string devolver(int id, std::string d);
    std::string renovar(int id);
    int diasRenovacao() const;
    int limiteRenovacao() const;
    bool emailRenovacao() const;
    std::string configurarRenovacao(int dias, int limite, bool email);
    std::string reservar(int l, int u, int minutos = 1440, bool email = true);
    std::string cancelarReserva(int id);
    std::string lembrar(int id);
    std::string getNotificacao() const;
    std::string enviarMensagem(int usuario, const std::string &assunto,
                               const std::string &mensagem);
    std::string testarEmail(const std::string &destinatario);
    static std::string hoje(int dias = 0);
    static std::string somarDias(std::string d, int dias);
};
