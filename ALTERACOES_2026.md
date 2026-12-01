# Revisão SIBO
- Reserva automática por prazo de retirada (padrão 1440 minutos, editável); sem confirmação por resposta. Reservas antigas confirmadas recebem novo prazo na migração. Expiração e cancelamento registrados no histórico; retirada registrada no histórico.
- E-mails e lembretes persistidos com assunto, destinatário, data, estado e erro; reenvio de reserva somente pela lista de espera para evitar mensagens vencidas. Envios interrompidos exigem revisão manual.
- Removidos empréstimos recentes e campo de e-mail opcional de cadastro de livro. Limpeza de histórico não remove empréstimos. Empréstimos e devoluções exibem ativos; exemplares identificados pelo código. E-mail validado e duplicidades de código/e-mail rejeitadas; títulos iguais com códigos distintos são permitidos para múltiplos exemplares.
- Dados locais e identidade visual preservados. Não inclui credenciais. Faça backup da pasta de dados antes de atualizar. Não execute duas versões simultaneamente.
- Teste pendente: compilação Qt6/MinGW, envio Gmail real, devolução da usuária Kesia e expiração com dois usuários. Qt6 não está disponível no ambiente de edição.
