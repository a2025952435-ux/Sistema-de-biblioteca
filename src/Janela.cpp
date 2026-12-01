// SIBO | Janela.cpp
// Interface gráfica Qt: formulários, navegação, tabelas e atualização visual.
// Organização e comentários para leitura acadêmica.

#include "Janela.h"
#include <QtWidgets>
#include <QTextStream>
#include <QFile>
#include "EmailService.h"
static QStringList nomes = {"Início",     "Acervo",          "Usuários",         "Empréstimos",
                            "Devoluções", "Lista de espera", "Prazos e atrasos", "Lembretes",
                            "Histórico",  "Relatórios",      "E-mails"};

// Cria um botão e o insere no layout recebido.
static QPushButton *botao(QString s, QLayout *l)
{
    auto b = new QPushButton(s);
    l->addWidget(b);
    return b;
}

// Converte um valor JSON em texto para exibição.
static QString texto(QJsonValue v)
{
    return v.isDouble() ? QString::number(v.toInt()) : v.toString();
}

// Decompõe minutos em dias, horas e minutos para apresentação.
static QString duracao(qint64 m)
{
    if (m <= 0)
        return "0 minutos";
    QStringList partes;
    auto add = [&](qint64 n, QString singular, QString plural)
    {
        if (n)
            partes << QString::number(n) + " " + (n == 1 ? singular : plural);
    };
    add(m / 1440, "dia", "dias");
    add((m % 1440) / 60, "hora", "horas");
    add(m % 60, "minuto", "minutos");
    return partes.join(" e ");
}

// Exibe o diálogo de prazo e converte a unidade escolhida em minutos.
static int escolherPrazo(QWidget *parent, int atual = 1440)
{
    QDialog d(parent);
    d.setWindowTitle("Prazo para retirada");
    QFormLayout f(&d);
    QSpinBox valor;
    QComboBox unidade;
    unidade.addItems({"Minutos", "Horas", "Dias"});
    QLabel resumo;
    QDialogButtonBox b(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    const int fatores[] = {1, 60, 1440};
    int idx = atual % 60 == 0 ? 1 : 0;
    if (atual % 1440 == 0 && atual != 1440)
        idx = 2;
    unidade.setCurrentIndex(idx);
    valor.setRange(1, 525600 / fatores[idx]);
    valor.setValue(qMax(1, atual / fatores[idx]));
    auto atualizar = [&]
    {
        int fator = fatores[unidade.currentIndex()];
        valor.setMaximum(525600 / fator);
        resumo.setText("Prazo: " + duracao(qint64(valor.value()) * fator));
    };
    QObject::connect(&unidade, &QComboBox::currentIndexChanged, &d, [&](int) { atualizar(); });
    QObject::connect(&valor, &QSpinBox::valueChanged, &d, [&](int) { atualizar(); });
    f.addRow("Quantidade", &valor);
    f.addRow("Unidade", &unidade);
    f.addRow(&resumo);
    f.addRow(&b);
    atualizar();
    QObject::connect(&b, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    QObject::connect(&b, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    return d.exec() == QDialog::Accepted ? valor.value() * fatores[unidade.currentIndex()] : 0;
}

namespace
{
class Banner : public QWidget
{
  public:
    Banner(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumHeight(150);
        setMaximumHeight(220);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        static const QPixmap imagem(":/sibo/assets/banner.png");
        p.drawPixmap(rect(), imagem);
        p.setPen(QColor("#512e1c"));
        QRect r(width() * 0.28, height() * 0.18, width() * 0.44, height() * 0.22);
        p.setFont(QFont("Georgia", 15));
        p.drawText(r, Qt::AlignCenter, "Bem-vindo ao");
        p.setFont(QFont("Georgia", 34, QFont::Bold));
        r.moveTop(height() * 0.36);
        r.setHeight(height() * 0.30);
        p.drawText(r, Qt::AlignCenter, "SIBO");
        p.setFont(QFont("Tahoma", 9));
        r.moveTop(height() * 0.66);
        r.setHeight(height() * 0.14);
        p.drawText(r, Qt::AlignCenter, "Sistema Integrado de Biblioteca e Organização");
    }
};
} // namespace

// Constrói a janela, aplica o estilo e conecta a navegação e os eventos.
Janela::Janela()
{
    setWindowTitle("SIBO — Sistema Integrado de Biblioteca e Organização | Reservas");
    setWindowIcon(QIcon(":/sibo/assets/logo.png"));
    resize(1280, 850);
    setMinimumSize(960, 650);
    auto central = new QWidget;
    setCentralWidget(central);
    auto raiz = new QHBoxLayout(central);
    raiz->setContentsMargins(0, 0, 0, 0);
    raiz->setSpacing(0);
    // Menu superior: conecta ações aos métodos da janela.
    auto arquivo = menuBar()->addMenu("Arquivo");
    arquivo->addAction("Sair", this, &QWidget::close);
    auto menu = menuBar()->addMenu("Biblioteca");
    for (int i = 0; i < nomes.size(); ++i)
    {
        auto a = menu->addAction(nomes[i]);
        connect(a, &QAction::triggered, this, [=] { abrir(i); });
    }
    menu->addAction("Configurar renovação", this, [this]
    {
        QDialog dialog(this);
        dialog.setWindowTitle("Configurar renovação");
        QFormLayout form(&dialog);
        QSpinBox dias, limite;
        dias.setRange(1, 365);
        dias.setValue(biblioteca.diasRenovacao());
        limite.setRange(0, 20);
        limite.setValue(biblioteca.limiteRenovacao());
        QCheckBox emailConfirmacao("Enviar confirmação por e-mail");
        emailConfirmacao.setChecked(biblioteca.emailRenovacao());
        form.addRow("Dias adicionais", &dias);
        form.addRow("Máximo de renovações", &limite);
        form.addRow(&emailConfirmacao);
        QDialogButtonBox botoes(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        form.addRow(&botoes);
        connect(&botoes, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(&botoes, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        if (dialog.exec() == QDialog::Accepted)
            executar([&] { return biblioteca.configurarRenovacao(dias.value(), limite.value(), emailConfirmacao.isChecked()); });
    });
    auto email = menuBar()->addMenu("E-mail");
    email->addAction("Configurar Gmail", this, [this] { configurarEmail(); });
    email->addAction("Escrever e enviar", this, [this] { escreverEmail(); });
    // Barra lateral: logo e botões de navegação.
    auto lateral = new QWidget;
    lateral->setObjectName("lateral");
    lateral->setFixedWidth(205);
    auto nav = new QVBoxLayout(lateral);
    nav->setContentsMargins(12, 12, 12, 12);
    nav->setSpacing(3);
    auto logo = new QLabel;
    logo->setPixmap(QPixmap(":/sibo/assets/logo.png")
                        .scaled(155, 95, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);
    nav->addWidget(logo);
    auto marca = new QLabel("SIBO");
    marca->setObjectName("marca");
    marca->setAlignment(Qt::AlignCenter);
    nav->addWidget(marca);
    auto sub = new QLabel("Sistema Integrado de Biblioteca\ne Organização");
    sub->setAlignment(Qt::AlignCenter);
    nav->addWidget(sub);
    nav->addSpacing(12);
    auto grupo = new QButtonGroup(this);
    grupo->setExclusive(true);
    for (int i = 0; i < nomes.size(); ++i)
    {
        auto b = botao(nomes[i], nav);
        b->setObjectName("nav");
        b->setCheckable(true);
        grupo->addButton(b, i);
        connect(b, &QPushButton::clicked, this, [=] { abrir(i); });
    }
    nav->addSpacing(8);
    connect(botao("Escrever e-mail", nav), &QPushButton::clicked, this,
            [this] { escreverEmail(); });
    connect(botao("Configurar Gmail", nav), &QPushButton::clicked, this,
            [this] { configurarEmail(); });
    nav->addStretch();
    raiz->addWidget(lateral);
    paginas = new QStackedWidget;
    raiz->addWidget(paginas, 1);
    connect(paginas, &QStackedWidget::currentChanged, this,
            [=](int i)
            {
                if (auto b = grupo->button(i))
                    b->setChecked(true);
            });
    statusBar()->showMessage("SIBO  |  Biblioteca  |  Dados locais");
    // Estilo visual original em QSS; não interfere nas regras de negócio.
    setStyleSheet(R"QSS(
 QWidget{background:#ffffff;color:#35251d;font-family:Tahoma;font-size:13px;}
 QMenuBar,QMenu,QStatusBar{background:#f7f4f1;} QMenu::item:selected,QMenuBar::item:selected{background:#e8c7a4;}
 QWidget#lateral{border-right:1px solid #ded8d1;} QLabel#marca{font:bold 42px Georgia;color:#512e1c;} QLabel#titulo{font:bold 23px Georgia;color:#512e1c;padding:5px;}
 QPushButton{background:#faf8f5;border:1px solid #c9b8a9;border-radius:4px;padding:7px 12px;} QPushButton:hover{background:#f0dfce;} QPushButton:pressed{background:#e3bd96;} QPushButton#nav{text-align:left;border:0;padding:7px 10px;} QPushButton#nav:checked{background:#e8b785;font-weight:bold;}
 QLineEdit,QComboBox,QDateEdit,QSpinBox,QTextEdit{background:white;border:1px solid #c9b8a9;border-radius:3px;padding:5px;} QTableWidget{background:white;alternate-background-color:#faf8f5;border:1px solid #d8d0c7;gridline-color:#e8e3de;selection-background-color:#e8c7a4;selection-color:#35251d;} QHeaderView::section{background:#eee0d0;border:0;border-right:1px solid #d8c8b7;padding:7px;font-weight:bold;} QGroupBox{border:1px solid #d8d0c7;border-radius:5px;margin-top:12px;padding-top:12px;font:bold 16px Georgia;} QGroupBox::title{subcontrol-origin:margin;left:10px;padding:0 4px;} QFrame#metric{border:1px solid #d8d0c7;border-radius:5px;} QLabel#numero{font:bold 26px Georgia;color:#512e1c;}
 )QSS");
    biblioteca.atualizarReservas();
    atualizar();
    // Atualização periódica dos dados e dos resultados de e-mail.
    auto timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this,
            [this]
            {
                try
                {
                    if (QApplication::activeModalWidget())
                        return;
                    bool mudou = biblioteca.atualizarReservas();
                    if (biblioteca.coletarEmails() || mudou)
                        atualizar();
                }
                catch (const std::exception &e)
                {
                    statusBar()->showMessage(e.what());
                }
            });
    timer->start(1000);
    if (auto b = grupo->button(0))
        b->setChecked(true);
}

// Seleciona a página indicada na pilha de telas.
void Janela::abrir(int p)
{
    paginas->setCurrentIndex(p);
}

// Executa uma operação, apresenta seu resultado e trata exceções.
void Janela::executar(const std::function<QString()> &a)
{
    try
    {
        auto e = a();
        if (!e.isEmpty())
            QMessageBox::warning(this, "Aviso", e);
        else
        {
            QMessageBox::information(this, "Biblioteca",
                                     "Operação concluída." +
                                         (biblioteca.notificacao().isEmpty()
                                              ? QString()
                                              : "\n" + biblioteca.notificacao()));
            atualizar();
        }
    }
    catch (const std::exception &e)
    {
        QMessageBox::critical(this, "Erro", e.what());
    }
}

// Monta ou lê os campos de cadastro e encaminha os dados à fachada.
void Janela::cadastro(QString c, int id)
{
    auto o = biblioteca.buscar(c, id);
    QDialog d(this);
    d.setWindowTitle(c == "livros" ? "Cadastro de livro" : "Cadastro de usuário");
    auto f = new QFormLayout(&d);
    auto cod = new QSpinBox;
    cod->setRange(1, 999999999);
    int proximoCodigo = 1;
    if (!id)
        for (auto v : biblioteca.lista(c))
            proximoCodigo = qMax(proximoCodigo, v.toObject().value("codigo").toInt() + 1);
    cod->setValue(id ? id : proximoCodigo);
    cod->setEnabled(!id);
    f->addRow("Código", cod);
    auto n = new QLineEdit(o.value(c == "livros" ? "titulo" : "nome").toString());
    f->addRow(c == "livros" ? "Título" : "Nome", n);
    auto a = new QLineEdit(o.value(c == "livros" ? "autor" : "email").toString());
    f->addRow(c == "livros" ? "Autor" : "E-mail", a);
    auto b = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    f->addRow(b);
    connect(b, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(b, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    if (d.exec() != QDialog::Accepted)
        return;
    if (n->text().trimmed().isEmpty() || a->text().trimmed().isEmpty())
    {
        QMessageBox::warning(this, "Aviso", "Preencha os campos.");
        return;
    }
    if (c == "usuarios" && !a->text().contains('@'))
    {
        QMessageBox::warning(this, "Aviso", "E-mail inválido.");
        return;
    }
    QJsonObject r{{"codigo", cod->value()}};
    r[c == "livros" ? "titulo" : "nome"] = n->text().trimmed();
    r[c == "livros" ? "autor" : "email"] = a->text().trimmed();
    if (c == "usuarios")
        r["tipo"] = "Usuario";
    else
    {
        r["tipo"] = o.value("tipo").toString("Livro");
    }
    executar([&] { return biblioteca.gravar(c, r, id != 0); });
}

// Reúne dados de empréstimo ou reserva e delega a operação ao núcleo.
void Janela::movimento(bool reserva)
{
    QDialog d(this);
    d.setWindowTitle(reserva ? "Nova reserva" : "Novo empréstimo");
    auto f = new QFormLayout(&d);
    auto l = new QComboBox;
    auto u = new QComboBox;
    for (auto v : biblioteca.lista("livros"))
    {
        auto o = v.toObject();
        l->addItem(o["titulo"].toString() + " (exemplar " + QString::number(o["codigo"].toInt()) +
                       ")",
                   o["codigo"].toInt());
    }
    for (auto v : biblioteca.lista("usuarios"))
    {
        auto o = v.toObject();
        u->addItem(o["nome"].toString(), o["codigo"].toInt());
    }
    f->addRow("Livro", l);
    f->addRow("Usuário", u);
    auto data = new QDateEdit(QDate::currentDate(), &d);
    data->setCalendarPopup(true);
    data->setDisplayFormat("dd/MM/yyyy");
    if (!reserva)
        f->addRow("Data", data);
    else
        data->hide();
    auto b = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    f->addRow(b);
    connect(b, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(b, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    if (d.exec() != QDialog::Accepted)
        return;
    int livro = l->currentData().toInt(), usuario = u->currentData().toInt();
    if (!livro || !usuario)
        return;
    biblioteca.atualizarReservas();
    if (reserva || biblioteca.ocupado(livro) ||
        (biblioteca.reservadoPara(livro) && biblioteca.reservadoPara(livro) != usuario))
    {
        if (QMessageBox::question(this, "Lista de espera",
                                  "O usuário deseja participar voluntariamente da lista de espera?",
                                  QMessageBox::Yes | QMessageBox::No,
                                  QMessageBox::No) != QMessageBox::Yes)
            return;
        int minutos = escolherPrazo(this);
        if (!minutos)
            return;
        bool email = QMessageBox::question(
                         this, "Notificação",
                         "O usuário deseja receber e-mail quando o livro estiver disponível?",
                         QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
        executar([&] { return biblioteca.reservar(livro, usuario, minutos, email); });
    }
    else
        executar([&] { return biblioteca.emprestar(livro, usuario, data->date()); });
}

// Monta a tabela, a pesquisa e os controles de ação da coleção.
void Janela::tabela(QVBoxLayout *layout, QString chave, QStringList campos, QStringList titulos,
                    int modo)
{
    // Campo de pesquisa e configuração da tabela somente para leitura.
    auto busca = new QLineEdit;
    busca->setPlaceholderText("Pesquisar por código, nome ou título...");
    layout->addWidget(busca);
    auto t = new QTableWidget(0, campos.size());
    t->setHorizontalHeaderLabels(titulos);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setAlternatingRowColors(true);
    layout->addWidget(t, 1);
    // Consulta a fachada e aplica os filtros específicos de cada página.
    for (auto v : biblioteca.lista(chave))
    {
        auto o = v.toObject();
        if (modo == 3 && !o["assunto"].toString().contains("Lembrete") &&
            !o["assunto"].toString().contains("Aviso de atraso"))
            continue;
        if (modo == 1 && o["situacao"].toString() != "Ativo")
            continue;
        if (modo == 2 &&
            (o["situacao"].toString() != "Ativo" ||
             QDate::fromString(o["prazo"].toString(), Qt::ISODate) >= QDate::currentDate()))
            continue;
        int row = t->rowCount();
        t->insertRow(row);
        // Converte os campos armazenados em informações legíveis na interface.
        for (int j = 0; j < campos.size(); ++j)
        {
            auto c = campos[j];
            QString s = texto(o.value(c));
            if (chave == "livros" && c == "situacao")
                s = biblioteca.ocupado(o["codigo"].toInt())
                        ? "Emprestado"
                        : (biblioteca.reservadoPara(o["codigo"].toInt()) ? "Reservado"
                                                                         : "Disponível");
            if ((chave == "emprestimos" || chave == "reservas") && (c == "livro" || c == "usuario"))
                s = biblioteca.nome(c == "livro" ? "livros" : "usuarios", o[c].toInt());
            if (chave == "reservas" && c == "situacao")
                s = s == "Reservado" ? "Disponível para retirada"
                                     : (s == "Aguardando" ? "Aguardando devolução" : s);
            if (chave == "reservas" && c == "minutos")
                s = duracao(o[c].toString().toLongLong());
            if (chave == "reservas" && c == "restante")
            {
                auto fim = o["fim"].toString().toLongLong();
                s = fim > 0 ? duracao(qMax<qint64>(
                                  0, (fim - QDateTime::currentSecsSinceEpoch() + 59) / 60))
                            : "Aguardando devolução";
            }
            if (chave == "reservas" && c == "fim")
                s = o[c].toString().isEmpty()
                        ? "—"
                        : QDateTime::fromSecsSinceEpoch(o[c].toString().toLongLong())
                              .toString("dd/MM/yyyy 'às' HH:mm");
            if (c == "renovacoes" && s.isEmpty())
                s = "0";
            if (c == "atraso")
                s = QString::number(
                    qMax<qint64>(0, QDate::fromString(o["prazo"].toString(), Qt::ISODate)
                                        .daysTo(QDate::currentDate())));
            auto item = new QTableWidgetItem(s);
            if (s == "Disponível" || s == "Ativo")
                item->setForeground(QColor("#28603b"));
            else if (s == "Emprestado")
                item->setForeground(QColor("#a0392d"));
            item->setData(Qt::UserRole, o["codigo"].toInt());
            t->setItem(row, j, item);
            if (chave == "reservas" && c == "restante" && o["fim"].toString().toLongLong() > 0)
            {
                auto timer = new QTimer(t);
                auto fim = o["fim"].toString().toLongLong();
                connect(timer, &QTimer::timeout, t,
                        [item, fim]
                        {
                            item->setText(duracao(qMax<qint64>(
                                0, (fim - QDateTime::currentSecsSinceEpoch() + 59) / 60)));
                        });
                timer->start(1000);
            }
        }
    }
    connect(busca, &QLineEdit::textChanged, t,
            [=](QString s)
            {
                for (int i = 0; i < t->rowCount(); ++i)
                {
                    bool ok = false;
                    for (int j = 0; j < t->columnCount(); ++j)
                        ok |= t->item(i, j)->text().contains(s, Qt::CaseInsensitive);
                    t->setRowHidden(i, !ok);
                }
            });
    auto acoes = new QHBoxLayout;
    layout->addLayout(acoes);
    auto selecionado = [=]()
    { return t->currentRow() < 0 ? 0 : t->item(t->currentRow(), 0)->data(Qt::UserRole).toInt(); };
    if (chave == "livros" || chave == "usuarios")
    {
        connect(botao("Novo", acoes), &QPushButton::clicked, this, [=] { cadastro(chave); });
        connect(botao("Editar", acoes), &QPushButton::clicked, this,
                [=]
                {
                    if (int id = selecionado())
                        cadastro(chave, id);
                });
        connect(botao("Excluir", acoes), &QPushButton::clicked, this,
                [=]
                {
                    if (int id = selecionado())
                        if (QMessageBox::question(this, "Confirmar", "Excluir registro?") ==
                            QMessageBox::Yes)
                            executar([=] { return biblioteca.excluir(chave, id); });
                });
    }
    else if (chave == "reservas")
    {
        connect(botao("Reenviar e-mail", acoes), &QPushButton::clicked, this,
                [=]
                {
                    if (int id = selecionado())
                        if (QMessageBox::question(this, "Notificação",
                                                  "O usuário autorizou o envio deste e-mail?",
                                                  QMessageBox::Yes | QMessageBox::No,
                                                  QMessageBox::No) == QMessageBox::Yes)
                            executar([=] { return biblioteca.reenviarReserva(id); });
                });
        connect(botao("Editar prazo", acoes), &QPushButton::clicked, this,
                [=]
                {
                    if (int id = selecionado())
                    {
                        int m = escolherPrazo(
                            this, biblioteca.buscar("reservas", id)["minutos"].toString().toInt());
                        if (m)
                            executar([=] { return biblioteca.editarPrazo(id, m); });
                    }
                });
        connect(botao("Nova reserva", acoes), &QPushButton::clicked, this,
                [=] { movimento(true); });
        connect(botao("Cancelar reserva", acoes), &QPushButton::clicked, this,
                [=]
                {
                    if (int id = selecionado())
                        executar([=] { return biblioteca.cancelarReserva(id); });
                });
    }
    else if (chave == "historico")
    {
        connect(botao("Apagar histórico", acoes), &QPushButton::clicked, this,
                [=]
                {
                    if (QMessageBox::question(
                            this, "Apagar histórico",
                            "Deseja apagar todos os registros do histórico? Empréstimos ativos "
                            "serão preservados. Esta ação não poderá ser desfeita.",
                            QMessageBox::Yes | QMessageBox::No,
                            QMessageBox::No) == QMessageBox::Yes)
                        executar([=] { return biblioteca.limparHistorico(); });
                });
    }
    else if (chave == "emails")
    {
        connect(botao("Reenviar e-mail", acoes), &QPushButton::clicked, this,
                [=]
                {
                    if (int id = selecionado())
                        if (QMessageBox::question(this, "Reenvio",
                                                  "Deseja enviar novamente? Confira se o "
                                                  "destinatário já recebeu a mensagem.") ==
                            QMessageBox::Yes)
                            executar([=] { return biblioteca.reenviarEmail(id); });
                });
        connect(botao("Ver detalhes", acoes), &QPushButton::clicked, this,
                [=]
                {
                    if (int id = selecionado())
                    {
                        auto r = biblioteca.buscar("emails", id);
                        QMessageBox::information(this, "Detalhes do e-mail",
                                                 r["mensagem"].toString() + "\n\n" +
                                                     r["erro"].toString());
                    }
                });
    }
    else if (chave == "emprestimos")
    {
        connect(botao("Novo empréstimo", acoes), &QPushButton::clicked, this,
                [=] { movimento(false); });
        connect(botao("Registrar devolução", acoes), &QPushButton::clicked, this,
                [=]
                {
                    if (int id = selecionado())
                        executar([=] { return biblioteca.devolver(id, QDate::currentDate()); });
                });
        connect(botao("Renovar empréstimo", acoes), &QPushButton::clicked, this,
                [=]
                {
                    if (int id = selecionado())
                        if (QMessageBox::question(this, "Renovação", "Confirmar renovação?") == QMessageBox::Yes)
                            executar([=] { return biblioteca.renovar(id); });
                });
        connect(botao("Enviar lembrete", acoes), &QPushButton::clicked, this,
                [=]
                {
                    if (int id = selecionado())
                        executar([=] { return biblioteca.lembrar(id); });
                });
    }
    acoes->addStretch();
    connect(botao("Atualizar", acoes), &QPushButton::clicked, this, [=] { atualizar(); });
}

// Reconstrói as páginas com os registros atuais.
void Janela::atualizar()
{
    paginas->setUpdatesEnabled(false);
    int atual = qMax(0, paginas->currentIndex());
    while (paginas->count())
    {
        auto w = paginas->widget(0);
        paginas->removeWidget(w);
        w->deleteLater();
    }
    for (int i = 0; i < nomes.size(); ++i)
    {
        auto w = new QWidget;
        auto l = new QVBoxLayout(w);
        auto h = new QLabel(nomes[i]);
        h->setObjectName("titulo");
        l->addWidget(h);
        paginas->addWidget(w);
        if (i == 0)
        {
            h->hide();
            l->addWidget(new Banner);
            auto metricas = new QHBoxLayout;
            l->addLayout(metricas);
            int ativos = 0, atrasos = 0;
            auto emprestimos = biblioteca.lista("emprestimos");
            for (auto v : emprestimos)
            {
                auto o = v.toObject();
                if (o["situacao"].toString() == "Ativo")
                {
                    ++ativos;
                    auto prazo = QDate::fromString(o["prazo"].toString(), Qt::ISODate);
                    if (prazo.isValid() && prazo < QDate::currentDate())
                        ++atrasos;
                }
            }
            QStringList labels = {"Livros no acervo", "Usuários cadastrados", "Empréstimos ativos",
                                  "Atrasos"};
            QList<qsizetype> valores = {biblioteca.lista("livros").size(),
                                        biblioteca.lista("usuarios").size(), ativos, atrasos};
            for (int j = 0; j < 4; ++j)
            {
                auto f = new QFrame;
                f->setObjectName("metric");
                auto m = new QVBoxLayout(f);
                auto t = new QLabel(labels[j]);
                t->setAlignment(Qt::AlignCenter);
                m->addWidget(t);
                auto n = new QLabel(QString::number(static_cast<qlonglong>(valores[j])));
                n->setObjectName("numero");
                n->setAlignment(Qt::AlignCenter);
                m->addWidget(n);
                metricas->addWidget(f);
            }
            auto meio = new QHBoxLayout;
            l->addLayout(meio, 1);
            auto catalogo = new QGroupBox("Catálogo de livros");
            auto cl = new QVBoxLayout(catalogo);
            tabela(cl, "livros", {"codigo", "titulo", "autor", "situacao"},
                   {"Código", "Título", "Autor", "Situação"});
            meio->addWidget(catalogo, 3);
            auto acoes = new QGroupBox("Ações rápidas");
            auto al = new QHBoxLayout(acoes);
            connect(botao("Novo livro", al), &QPushButton::clicked, this,
                    [=] { cadastro("livros"); });
            connect(botao("Novo usuário", al), &QPushButton::clicked, this,
                    [=] { cadastro("usuarios"); });
            connect(botao("Registrar empréstimo", al), &QPushButton::clicked, this,
                    [=] { movimento(false); });
            connect(botao("Devoluções", al), &QPushButton::clicked, this, [=] { abrir(4); });
            l->addWidget(acoes);
        }
        else if (i == 1)
            tabela(l, "livros", {"codigo", "titulo", "autor", "situacao"},
                   {"Código", "Título", "Autor", "Situação"});
        else if (i == 2)
            tabela(l, "usuarios", {"codigo", "nome", "email"}, {"Código", "Nome", "E-mail"});
        else if (i == 5)
            tabela(l, "reservas",
                   {"codigo", "livro", "usuario", "data", "situacao", "minutos", "fim", "restante"},
                   {"Código", "Livro", "Usuário", "Data", "Situação", "Prazo para retirada",
                    "Vencimento", "Tempo restante"});
        else if (i == 10 || i == 7)
        {
            if (i == 7)
                l->addWidget(
                    new QLabel("Lembretes registrados. Para enviar um novo, use Empréstimos."));
            tabela(l, "emails", {"codigo", "destino", "assunto", "data", "situacao"},
                   {"Código", "Destinatário", "Assunto", "Data e hora", "Situação"},
                   i == 7 ? 3 : 0);
        }
        else if (i == 8)
            tabela(l, "historico", {"codigo", "acao", "livro", "usuario", "data"},
                   {"Código", "Ação", "Livro", "Usuário", "Data"});
        else if (i == 9)
        {
            tabela(l, "livros", {"codigo", "titulo", "autor", "situacao"},
                   {"Código", "Título", "Autor", "Situação"});
            connect(
                botao("Exportar acervo CSV", l), &QPushButton::clicked, this,
                [=]
                {
                    auto p =
                        QFileDialog::getSaveFileName(this, "Exportar", "acervo.csv", "CSV (*.csv)");
                    if (p.isEmpty())
                        return;
                    QFile f(p);
                    if (!f.open(QIODevice::WriteOnly))
                    {
                        QMessageBox::warning(this, "Erro", "Não foi possível salvar.");
                        return;
                    }
                    QTextStream s(&f);
                    s << "Código;Título;Autor;Situação\n";
                    for (auto v : biblioteca.lista("livros"))
                    {
                        auto o = v.toObject();
                        auto esc = [](QString x)
                        { return QString("\"") + x.replace("\"", "\"\"") + "\""; };
                        s << o["codigo"].toInt() << ';' << esc(o["titulo"].toString()) << ';'
                          << esc(o["autor"].toString()) << ';'
                          << (biblioteca.ocupado(o["codigo"].toInt())
                                  ? "Emprestado"
                                  : (biblioteca.reservadoPara(o["codigo"].toInt()) ? "Reservado"
                                                                                   : "Disponível"))
                          << '\n';
                    }
                });
        }
        else
        {
            if (i == 7)
                l->addWidget(new QLabel("Lembretes: envio Gmail quando configurado; resultado "
                                        "exibido após a operação."));
            tabela(l, "emprestimos",
                   {"codigo", "livro", "usuario", "data", "prazo", "situacao", "atraso", "renovacoes"},
                   {"Código", "Livro", "Usuário", "Empréstimo", "Prazo", "Situação", "Dias atraso", "Renovações"},
                   i == 6 ? 2 : 1);
        }
    }
    abrir(qMin(atual, int(nomes.size()) - 1));
    paginas->setUpdatesEnabled(true);
}

// A autorização OAuth é iniciada dentro do Qt e concluída no navegador do Google.

// Apresenta os controles de conexão e teste do Gmail.
void Janela::configurarEmail()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Conectar Gmail");
    dialog.setMinimumWidth(480);
    QVBoxLayout layout(&dialog);
    auto info = new QLabel(
        "Conta conectada: " + QString::fromStdString(EmailService::emailConfigurado()) +
        "\n"
        "Para conectar, crie um cliente OAuth de aplicativo Desktop no Google Cloud,\n"
        "ative a Gmail API e salve o JSON como client_secret.json na pasta do programa.\n"
        "Depois clique em Conectar com Google. Não é necessária Senha de App.");
    info->setWordWrap(true);
    layout.addWidget(info);
    auto conectar = new QPushButton("Conectar com Google");
    layout.addWidget(conectar);
    auto testar = new QPushButton("Enviar e-mail de teste para minha conta");
    layout.addWidget(testar);
    auto fechar = new QPushButton("Fechar");
    layout.addWidget(fechar);
    connect(fechar, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(conectar, &QPushButton::clicked, &dialog,
            [&]
            {
                std::string erro;
                if (!EmailService::conectarGoogle(erro))
                    QMessageBox::warning(&dialog, "Google", QString::fromStdString(erro));
                else
                {
                    info->setText("Conta conectada: " +
                                  QString::fromStdString(EmailService::emailConfigurado()));
                    QMessageBox::information(&dialog, "Google", "Gmail conectado com sucesso.");
                }
            });
    connect(testar, &QPushButton::clicked, &dialog,
            [&]
            {
                auto email = QString::fromStdString(EmailService::emailConfigurado());
                if (email.isEmpty())
                {
                    QMessageBox::warning(&dialog, "Google", "Conecte sua conta primeiro.");
                    return;
                }
                auto erro = biblioteca.testarEmail(email);
                if (erro.isEmpty())
                    QMessageBox::information(&dialog, "Teste", biblioteca.notificacao());
                else
                    QMessageBox::warning(&dialog, "Teste", erro);
            });
    dialog.exec();
}
// Envio manual para o endereço já associado ao usuário cadastrado.

// Reúne destinatário, assunto e mensagem para envio.
void Janela::escreverEmail()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Enviar e-mail para usuário");
    dialog.setMinimumWidth(500);
    QFormLayout form(&dialog);
    auto destinatario = new QComboBox;
    for (auto v : biblioteca.lista("usuarios"))
    {
        auto r = v.toObject();
        destinatario->addItem(r.value("nome").toString() + " <" + r.value("email").toString() + ">",
                              r.value("codigo").toInt());
    }
    auto assunto = new QLineEdit;
    auto corpo = new QTextEdit;
    corpo->setMinimumHeight(160);
    form.addRow("Destinatário:", destinatario);
    form.addRow("Assunto:", assunto);
    form.addRow("Mensagem:", corpo);
    auto botoes = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    botoes->button(QDialogButtonBox::Ok)->setText("Enviar e-mail");
    form.addRow(botoes);
    connect(botoes, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(botoes, &QDialogButtonBox::accepted, &dialog,
            [&]
            {
                if (destinatario->currentIndex() < 0)
                {
                    QMessageBox::warning(&dialog, "Aviso", "Cadastre um usuário primeiro.");
                    return;
                }
                const auto erro = biblioteca.enviarMensagem(destinatario->currentData().toInt(),
                                                            assunto->text().trimmed(),
                                                            corpo->toPlainText().trimmed());
                if (!erro.isEmpty())
                {
                    QMessageBox::warning(&dialog, "E-mail", erro);
                    return;
                }
                QMessageBox::information(&dialog, "E-mail", biblioteca.notificacao());
                dialog.accept();
            });
    dialog.exec();
}
