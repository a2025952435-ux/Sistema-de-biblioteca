# Verificação final no Windows

Faça backup do arquivo biblioteca.txt na pasta de dados do aplicativo antes de testar. Não exclua dados existentes. Use usuários e livros de teste e desative a confirmação de renovação se não quiser enviar e-mails.

1. Compile com `cmake -S . -B build-sibo -G "MinGW Makefiles" -DSIBO_GUI=ON` e `cmake --build build-sibo`.
2. Execute `./build-sibo/SIBO.exe` e selecione terminal. Cadastre dois livros e dois usuários de teste.
3. Empreste o primeiro livro ao primeiro usuário. Tente emprestar o segundo ao mesmo usuário: deve bloquear.
4. Renove o primeiro empréstimo: o vencimento anterior deve avançar sete dias (padrão) e o contador deve aumentar.
5. Faça uma reserva do primeiro livro para o segundo usuário: a renovação deve bloquear. Cancele a reserva e teste o limite de renovações.
6. Teste empréstimo atrasado e empréstimo devolvido: renovação deve bloquear.
7. Devolva o primeiro livro e empreste o segundo ao primeiro usuário: deve permitir.
8. Volte ao menu inicial e abra o gráfico: confira os registros, histórico, contador e configurações.
9. Altere as configurações no menu Biblioteca > Configurar renovação; reabra no terminal e confira os valores.
10. Confira a fila de e-mails com uma conta autorizada e um destinatário de teste.

A compilação completa depende do Qt 6. Os novos arquivos de operações de circulação foram verificados sintaticamente com g++ C++17, mas os testes de integração acima ainda devem ser executados.
