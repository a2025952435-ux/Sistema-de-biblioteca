# Sistema de Biblioteca — COLTEC/UFMG

Projeto em **C++17 e Qt 6 Widgets**. Mantém a navegação, o estilo, as tabelas e os formulários originais, acrescentando apenas um campo opcional de e-mail ao cadastro de livros e mensagens de confirmação do envio.

## Requisitos

- CMake >= 3.16; compilador C++17; Qt 6 com módulo Widgets.
- Python 3.8+ disponível para o envio de e-mails (biblioteca padrão `smtplib`).

## Compilar

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="CAMINHO_DA_INSTALACAO_QT6"
cmake --build build --config Release
```

No Windows, use um kit de compilação compatível com a instalação do Qt 6. Execute `Biblioteca.exe` no diretório de compilação. No Linux/macOS, execute `Biblioteca`.

## Configurar SMTP (opcional)

O aplicativo **não** guarda senha no código ou no arquivo de dados. Configure as variáveis de ambiente **antes de abrir** o programa:

| Variável | Exemplo | Observação |
|---|---|---|
| `SMTP_EMAIL` | `conta@gmail.com` | Remetente autenticado |
| `SMTP_APP_PASSWORD` | senha de app | **Não** é a senha comum da conta |
| `SMTP_HOST` | `smtp.gmail.com` | Padrão |
| `SMTP_PORT` | `465` | Padrão, SMTP sobre TLS |
| `BIB_PYTHON` | `python` | Opcional: caminho do Python; padrão `python3` |

Windows PowerShell (na mesma sessão usada para abrir o programa):

```powershell
$env:SMTP_EMAIL="conta@gmail.com"
$env:SMTP_APP_PASSWORD="SENHA_DE_APP"
$env:BIB_PYTHON="python"
```

Linux/macOS: `export SMTP_EMAIL=...`, `export SMTP_APP_PASSWORD=...`.

**Nunca compartilhe a Senha de App nem a salve no repositório.** O script `send_email.py` usa TLS com verificação de certificado, recebe o conteúdo da mensagem por stdin e devolve falhas pela saída de erro. O aplicativo exibe o resultado na caixa de diálogo da operação. O envio é síncrono e tem timeout de 12 segundos: pode haver pequena espera na interface durante o SMTP.

## Três gatilhos

1. **Cadastro de livro**: ao salvar um **novo** livro com o campo opcional `E-mail de confirmação`, envia título e código. A interface sugere automaticamente o próximo código numérico, que pode ser alterado antes de salvar.
2. **Devolução**: após registrar uma devolução, busca o e-mail do usuário do empréstimo e envia confirmação.
3. **Lembrete**: em empréstimo ativo, envia alerta se `hoje > prazo`, ou lembrete de prazo caso contrário.

As operações de cadastro, devolução e lembrete permanecem registradas mesmo quando a tentativa de envio falha. **O envio não é simulado como sucesso**: a interface informa a falha ou a ausência de configuração.

## Organização e POO

- `include/`: um cabeçalho por classe; `src/`: uma implementação por classe; `src/main.cpp` contém `main`.
- `Usuario` é abstrata; `Aluno` (7 dias) e `Professor` (14 dias) sobrescrevem métodos virtuais.
- `Sistema.cpp` usa `std::unique_ptr<Usuario>` e `std::unique_ptr<ItemAcervo>` e invoca métodos virtuais durante cadastro e empréstimo.
- Atributos de domínio são privados; setters de nome, e-mail, autor e edição lançam `std::invalid_argument` para valores inválidos; o código do item é imutável e validado no construtor. A camada de interface converte validações de operações em mensagens amigáveis.

## Dados

Os registros ficam no diretório de dados da aplicação definido por `QStandardPaths::AppDataLocation`, em `biblioteca.txt`. Na primeira execução são criados dados demonstrativos, inclusive empréstimos de exemplo. **Não use e-mails de demonstração para testar envios reais.** Faça backup do arquivo antes de testar operações destrutivas.

## Verificação

A compilação da interface gráfica Qt 6 **não pôde ser executada no ambiente de preparação**, pois o SDK Qt 6 Widgets não está instalado nele. Compile e faça testes de cadastro, edição, empréstimo, devolução, lembrete e SMTP na máquina de apresentação. Não há garantia de que todas as plataformas ou provedores SMTP funcionem sem ajustes locais.

## Confirmação automática de empréstimo

Ao registrar um empréstimo, o sistema salva o registro e tenta enviar uma confirmação para o e-mail do usuário cadastrado, informando título, código, data e prazo de devolução. A interface existente exibe o resultado do envio. É necessário configurar `SMTP_EMAIL`, `SMTP_APP_PASSWORD` e `BIB_PYTHON` conforme as instruções acima. Uma falha de SMTP não desfaz o empréstimo.

## Enviar e-mails pela interface (Windows)

No programa, abra **E-mail > Configurações de e-mail**, informe o Gmail remetente e uma **Senha de App do Google** (não é a senha normal do Gmail), e clique em **Salvar e testar**. A configuração é persistida pelo QSettings; no Windows, a senha é criptografada usando DPAPI e vinculada ao usuário do Windows. A senha não é exibida novamente. Para alterar, informe outra senha. Não compartilhe a Senha de App.

Para escrever uma mensagem, abra **E-mail > Escrever e enviar e-mail**, escolha um usuário cadastrado, preencha assunto e mensagem e clique em **Enviar e-mail**. O sistema também envia notificações automaticamente nos empréstimos, nas devoluções e ao usar o botão de lembrete.

O envio usa `send_email.py` e Python 3 (`python` por padrão, ou o executável indicado em `BIB_PYTHON`). É necessário acesso à internet e SMTP habilitado. A interface mostra sucesso somente se o script de envio terminar com sucesso. Um empréstimo é registrado mesmo quando o envio do e-mail falha.

Para compilar no VS Code/MinGW, abra a pasta **Sistema-de-biblioteca-main** (que contém o `CMakeLists.txt`) e execute `cmake -S . -B build -G "MinGW Makefiles"`, `cmake --build build` e `./build/Biblioteca.exe`. A compilação Qt precisa de Qt 6 Widgets e MinGW compatíveis instalados.


## Gmail via OAuth 2.0 (sem Senha de App)

1. Instale Python 3 e execute `python -m pip install -r requirements-email.txt`.
2. No [Google Cloud Console](https://console.cloud.google.com/), crie um projeto, ative **Gmail API**, configure a tela de consentimento OAuth e crie um **ID do cliente OAuth para aplicativo de computador (Desktop)**. Para aplicativo em modo de teste, adicione seu Gmail como usuário de teste.
3. Baixe o JSON das credenciais e renomeie para `client_secret.json`; coloque-o na mesma pasta de `gmail_oauth.py` (no projeto durante o desenvolvimento; ao distribuir, ao lado do executável/script). **Não compartilhe esse arquivo nem tokens.**
4. Abra **E-mail > Configurações de e-mail > Conectar com Google**. O navegador pedirá autorização. Em seguida use **Enviar e-mail de teste**.
5. Os tokens são guardados em `%LOCALAPPDATA%\COLTEC\SistemaBiblioteca\gmail_token.json` e podem ser revogados na Conta Google. Não envie essa pasta a terceiros.

O fluxo requer conexão com a internet e autorização OAuth. A API Gmail pode exigir verificação do aplicativo caso seja distribuído a outras pessoas. O token pode expirar ou ser revogado, exigindo nova conexão. **A interface Qt é mantida; somente a janela de configuração de e-mail foi substituída.**


## Acentos em português

O CMake configura explicitamente UTF-8 para literais C++ no Windows
(`-finput-charset=UTF-8 -fexec-charset=UTF-8` com MinGW e `/utf-8` com MSVC).
O envio via Gmail declara o corpo da mensagem como UTF-8. Para aplicar as
mudanças, reconfigure e recompile:

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build --clean-first
.\build\Biblioteca.exe
```

Se mensagens antigas já chegaram com caracteres incorretos, elas não serão
alteradas retroativamente; faça um novo envio para testar.

**Segurança:** não inclua `client_secret.json` ou `gmail_token.json` em ZIPs
ou repositórios. Caso uma credencial tenha sido exposta, substitua-a no
Google Cloud antes de usá-la novamente.

## Circulação
`OperacaoCirculacao` é abstrata; `Emprestimo`, `Devolucao` e `Renovacao` sobrescrevem `executar`. A fachada `Biblioteca` usa `realizarOperacao` por referência da classe base nas duas interfaces.
Um empréstimo ativo por usuário. Renovação: 7 dias e 2 vezes por padrão, configuráveis; bloqueada por atraso ou fila de espera. Registros antigos sem contador começam em zero.
