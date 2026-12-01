# SIBO — ajustes finais

- Lista de espera voluntária por exemplar, em ordem de cadastro. Notificação opcional.
- Prazo em minutos (1 para demonstração, 60 para uma hora, 1440 para 24 horas). Editar prazo reinicia a contagem da reserva ativa.
- A devolução promove o primeiro da fila; confirmar manualmente após resposta do usuário e registrar empréstimo normalmente. Reservas confirmadas ficam bloqueadas até empréstimo ou cancelamento manual.
- Expiração verificada a cada segundo quando não há diálogo modal aberto, ao iniciar e antes de emprestar. Com o programa fechado, não há envio de e-mails; processamento retoma ao abrir.
- Códigos e e-mails de usuários únicos; nomes de pessoas podem coincidir. Autores existentes são padronizados, e título igual ao autor é rejeitado.
- E-mails em fila de execução em segundo plano; mensagem de operação indica enfileiramento, não entrega. Falhas aparecem no log do aplicativo. Assinatura original preservada.
- Dados locais mantêm o mesmo caminho. Faça backup do arquivo biblioteca.txt antes de testar.
- Compilação Qt e envio Gmail precisam ser validados no Windows.
