# SIBO — guia de leitura do código

## Ordem sugerida

1. `src/main.cpp`: seleção da interface.
2. `src/main_terminal.cpp` e `src/Janela.cpp`: entrada e apresentação.
3. `src/Biblioteca.cpp`: fachada compartilhada, conversão Qt/registro.
4. `src/Sistema.cpp`: validação, persistência, empréstimos, reservas e e-mails.
6. `src/EmailService.cpp` e `gmail_oauth.py`: integração Gmail.

## Conceitos de POO

- Abstração: ItemAcervo possui métodos virtuais puros.
- Polimorfismo: Sistema::gravar e Sistema::emprestar chamam métodos virtuais por unique_ptr<ItemAcervo>.
- Composição: Biblioteca contém Sistema; Janela contém Biblioteca.


## Alterações desta edição

Formatação e comentários em português. A declaração de executarTerminal foi corrigida de int para void, conforme a correção já aplicada no computador. Não houve alteração intencional de regras de negócio. Comparação lexical dos arquivos C++ e comparação da árvore sintática Python realizadas. Compilação Qt completa não realizada neste ambiente.

## Compilar no Windows

```powershell
cmake -S . -B build-sibo -G "MinGW Makefiles" -DSIBO_GUI=ON
cmake --build build-sibo
.\build-sibo\SIBO.exe
```

Preserve os dados locais e copie suas credenciais OAuth apenas para uso local; não publique tokens ou segredos.

## Circulação
`OperacaoCirculacao` é abstrata; `Emprestimo`, `Devolucao` e `Renovacao` sobrescrevem `executar`. A fachada `Biblioteca` usa `realizarOperacao` por referência da classe base nas duas interfaces.
Um empréstimo ativo por usuário. Renovação: 7 dias e 2 vezes por padrão, configuráveis; bloqueada por atraso ou fila de espera. Registros antigos sem contador começam em zero.
