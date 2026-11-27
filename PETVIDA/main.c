
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sql.h>
#include <sqlext.h>

SQLHENV ambiente;
SQLHDBC conexao;

void mostrarErro(SQLSMALLINT tipo, SQLHANDLE handle) {
    SQLCHAR estado[6], mensagem[1024];
    SQLINTEGER codigo;
    SQLSMALLINT tamanho;

    if (SQLGetDiagRec(tipo, handle, 1, estado, &codigo,
        mensagem, sizeof(mensagem), &tamanho) == SQL_SUCCESS) {
        printf("\nErro: %s\n", mensagem);
    }
}

int conectarBanco() {
    SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &ambiente);

    SQLSetEnvAttr(ambiente, SQL_ATTR_ODBC_VERSION,
                  (SQLPOINTER)SQL_OV_ODBC3, 0);

    SQLAllocHandle(SQL_HANDLE_DBC, ambiente, &conexao);

    SQLCHAR stringConexao[] =
        "DRIVER={ODBC Driver 18 for SQL Server};"
        "SERVER=localhost\\SQLEXPRESS2025;"
        "DATABASE=PetVida;"
        "Trusted_Connection=yes;"
        "TrustServerCertificate=yes;";

    SQLRETURN resultado = SQLDriverConnect(
        conexao, NULL, stringConexao, SQL_NTS,
        NULL, 0, NULL, SQL_DRIVER_COMPLETE
    );

    if (!SQL_SUCCEEDED(resultado)) {
        printf("\nNao foi possivel conectar ao banco PetVida.\n");
        mostrarErro(SQL_HANDLE_DBC, conexao);
        return 0;
    }

    return 1;
}

void lerTexto(char *destino, int tamanho) {
    if (fgets(destino, tamanho, stdin)) {
        destino[strcspn(destino, "\r\n")] = '\0';
    }
}

int lerOpcao() {
    char entrada[30];
    lerTexto(entrada, sizeof(entrada));
    return atoi(entrada);
}

void cadastrarCliente() {
    char nome[101], telefone[21], email[101], endereco[151];
    SQLHSTMT comando;
    SQLRETURN resultado;

    printf("\n===== CADASTRO DE CLIENTE =====\n");

    printf("Nome: ");
    lerTexto(nome, sizeof(nome));

    printf("Telefone: ");
    lerTexto(telefone, sizeof(telefone));

    printf("E-mail: ");
    lerTexto(email, sizeof(email));

    printf("Endereco: ");
    lerTexto(endereco, sizeof(endereco));

    if (strlen(nome) == 0) {
        printf("\nO nome e obrigatorio!\n");
        return;
    }

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR *)"INSERT INTO CLIENTE "
        "(nome, telefone, email, endereco) "
        "VALUES (?, ?, ?, ?)", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 100, 0,
        nome, sizeof(nome), NULL);

    SQLBindParameter(comando, 2, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 20, 0,
        telefone, sizeof(telefone), NULL);

    SQLBindParameter(comando, 3, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 100, 0,
        email, sizeof(email), NULL);

    SQLBindParameter(comando, 4, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 150, 0,
        endereco, sizeof(endereco), NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado)) {
        printf("\nCliente cadastrado com sucesso!\n");
    } else {
        printf("\nErro ao cadastrar cliente.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}

void listarClientes() {
    SQLHSTMT comando;
    SQLRETURN resultado;
    SQLINTEGER id;
    SQLCHAR nome[101], telefone[21], email[101], endereco[151];

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    resultado = SQLExecDirect(comando,
        (SQLCHAR *)"SELECT id_cliente, nome, telefone, email, endereco "
        "FROM CLIENTE ORDER BY id_cliente", SQL_NTS);

    if (!SQL_SUCCEEDED(resultado)) {
        printf("\nErro ao consultar clientes.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return;
    }

    printf("\n========== CLIENTES CADASTRADOS ==========\n");

    while (SQLFetch(comando) == SQL_SUCCESS ||
           SQLGetData(comando, 1, SQL_C_SLONG, &id,
                      0, NULL) == SQL_SUCCESS_WITH_INFO) {
        SQLGetData(comando, 1, SQL_C_SLONG, &id, 0, NULL);
        SQLGetData(comando, 2, SQL_C_CHAR, nome, sizeof(nome), NULL);
        SQLGetData(comando, 3, SQL_C_CHAR, telefone, sizeof(telefone), NULL);
        SQLGetData(comando, 4, SQL_C_CHAR, email, sizeof(email), NULL);
        SQLGetData(comando, 5, SQL_C_CHAR, endereco, sizeof(endereco), NULL);

        printf("\nID: %d\nNome: %s\nTelefone: %s\nE-mail: %s\nEndereco: %s\n",
               (int)id, nome, telefone, email, endereco);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}

void consultarCliente() {
    SQLHSTMT comando;
    SQLRETURN resultado;
    int id;
    SQLINTEGER idRetorno;
    SQLCHAR nome[101], telefone[21], email[101], endereco[151];

    printf("\n===== CONSULTAR CLIENTE =====\n");
    printf("Informe o ID do cliente: ");
    id = lerOpcao();

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR *)"SELECT id_cliente, nome, telefone, email, endereco "
        "FROM CLIENTE WHERE id_cliente = ?", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado) &&
        SQL_SUCCEEDED(SQLFetch(comando))) {

        SQLGetData(comando, 1, SQL_C_SLONG, &idRetorno, 0, NULL);
        SQLGetData(comando, 2, SQL_C_CHAR, nome, sizeof(nome), NULL);
        SQLGetData(comando, 3, SQL_C_CHAR, telefone, sizeof(telefone), NULL);
        SQLGetData(comando, 4, SQL_C_CHAR, email, sizeof(email), NULL);
        SQLGetData(comando, 5, SQL_C_CHAR, endereco, sizeof(endereco), NULL);

        printf("\nID: %d\nNome: %s\nTelefone: %s\nE-mail: %s\nEndereco: %s\n",
            (int)idRetorno, nome, telefone, email, endereco);

    } else {
        printf("\nCliente nao encontrado ou erro na consulta.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}

void alterarCliente() {
    SQLHSTMT comando;
    SQLRETURN resultado;
    int id;
    char nome[101], telefone[21], email[101], endereco[151];

    printf("\n===== ALTERAR CLIENTE =====\n");
    printf("ID do cliente: ");
    id = lerOpcao();

    printf("Novo nome: ");
    lerTexto(nome, sizeof(nome));

    printf("Novo telefone: ");
    lerTexto(telefone, sizeof(telefone));

    printf("Novo e-mail: ");
    lerTexto(email, sizeof(email));

    printf("Novo endereco: ");
    lerTexto(endereco, sizeof(endereco));

    if (strlen(nome) == 0) {
        printf("\nO nome e obrigatorio!\n");
        return;
    }

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR *)"UPDATE CLIENTE SET nome = ?, telefone = ?, "
        "email = ?, endereco = ? WHERE id_cliente = ?", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 100, 0, nome, sizeof(nome), NULL);

    SQLBindParameter(comando, 2, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 20, 0, telefone, sizeof(telefone), NULL);

    SQLBindParameter(comando, 3, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 100, 0, email, sizeof(email), NULL);

    SQLBindParameter(comando, 4, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 150, 0, endereco, sizeof(endereco), NULL);

    SQLBindParameter(comando, 5, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado) && SQLRowCount(comando, NULL) == SQL_SUCCESS) {
        printf("\nCliente atualizado! Verifique a consulta para confirmar.\n");
    } else {
        printf("\nErro ao atualizar cliente.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}

void excluirCliente() {
    SQLHSTMT comando;
    SQLRETURN resultado;
    int id;

    printf("\n===== EXCLUIR CLIENTE =====\n");
    printf("ID do cliente: ");
    id = lerOpcao();

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR *)"DELETE FROM CLIENTE WHERE id_cliente = ?", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado)) {
        SQLLEN linhas = 0;
        SQLRowCount(comando, &linhas);

        if (linhas > 0) {
            printf("\nCliente excluido com sucesso!\n");
        } else {
            printf("\nNenhum cliente encontrado com esse ID.\n");
        }
    } else {
        printf("\nNao foi possivel excluir o cliente.\n");
        printf("Verifique se existem animais vinculados a ele.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}


void menuClientes() {
    int opcao;

    do {
        printf("\n===== CLIENTES =====\n");
        printf("1 - Cadastrar cliente\n");
        printf("2 - Listar clientes\n");
        printf("3 - Consultar cliente por ID\n");
        printf("4 - Alterar cliente\n");
        printf("5 - Excluir cliente\n");
        printf("0 - Voltar ao menu principal\n");
        printf("Escolha: ");

        opcao = lerOpcao();

        switch (opcao) {
            case 1:
                cadastrarCliente();
                break;
            case 2:
                listarClientes();
                break;
            case 3:
                consultarCliente();
                break;
            case 4:
                alterarCliente();
                break;
            case 5:
                excluirCliente();
                break;
            case 0:
                break;
            default:
                printf("\nOpcao invalida!\n");
        }

        if (opcao != 0) {
            printf("\nPressione ENTER para continuar...");
            getchar();
        }

    } while (opcao != 0);
}

void cadastrarAnimal() {
    int id_cliente;
    char nome[101], especie[51], raca[51];
    char nascimento[11], observacoes[256];

    SQLHSTMT comando;
    SQLRETURN resultado;

    printf("\n===== CADASTRO DE ANIMAL =====\n");

    printf("ID do cliente responsavel: ");
    scanf("%d", &id_cliente);
    getchar();

    printf("Nome do animal: ");
    lerTexto(nome, sizeof(nome));

    printf("Especie (Cachorro/Gato): ");
    lerTexto(especie, sizeof(especie));

    printf("Raca: ");
    lerTexto(raca, sizeof(raca));

    printf("Nascimento (AAAA-MM-DD): ");
    lerTexto(nascimento, sizeof(nascimento));

    printf("Observacoes: ");
    lerTexto(observacoes, sizeof(observacoes));

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    resultado = SQLPrepare(comando,
        (SQLCHAR *)"INSERT INTO ANIMAL "
        "(id_cliente, nome, especie, raca, nascimento, observacoes) "
        "VALUES (?, ?, ?, ?, ?, ?)", SQL_NTS);

    if (SQL_SUCCEEDED(resultado)) {
        SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
            SQL_C_SLONG, SQL_INTEGER, 0, 0,
            &id_cliente, 0, NULL);

        SQLBindParameter(comando, 2, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 100, 0,
            nome, sizeof(nome), NULL);

        SQLBindParameter(comando, 3, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 50, 0,
            especie, sizeof(especie), NULL);

        SQLBindParameter(comando, 4, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 50, 0,
            raca, sizeof(raca), NULL);

        SQLBindParameter(comando, 5, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 10, 0,
            nascimento, sizeof(nascimento), NULL);

        SQLBindParameter(comando, 6, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 255, 0,
            observacoes, sizeof(observacoes), NULL);

        resultado = SQLExecute(comando);
    }

    if (SQL_SUCCEEDED(resultado)) {
        printf("\nAnimal cadastrado com sucesso!\n");
    } else {
        printf("\nErro ao cadastrar animal.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}
void listarAnimais() {
    SQLHSTMT comando;
    SQLRETURN resultado;

    SQLINTEGER id_animal, id_cliente;
    SQLCHAR nome[101], especie[51], raca[51];
    SQLCHAR nascimento[20], observacoes[256], nome_cliente[101];

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    resultado = SQLExecDirect(comando,
        (SQLCHAR *)
        "SELECT A.id_animal, A.nome, A.especie, A.raca, "
        "CONVERT(VARCHAR(10), A.nascimento, 103), "
        "A.observacoes, C.nome "
        "FROM ANIMAL A "
        "INNER JOIN CLIENTE C ON A.id_cliente = C.id_cliente "
        "ORDER BY A.id_animal",
        SQL_NTS);

    if (!SQL_SUCCEEDED(resultado)) {
        printf("\nErro ao consultar animais.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return;
    }

    printf("\n========== ANIMAIS CADASTRADOS ==========\n");

    while ((resultado = SQLFetch(comando)) == SQL_SUCCESS ||
           resultado == SQL_SUCCESS_WITH_INFO) {

        SQLGetData(comando, 1, SQL_C_SLONG, &id_animal, 0, NULL);
        SQLGetData(comando, 2, SQL_C_CHAR, nome, sizeof(nome), NULL);
        SQLGetData(comando, 3, SQL_C_CHAR, especie, sizeof(especie), NULL);
        SQLGetData(comando, 4, SQL_C_CHAR, raca, sizeof(raca), NULL);
        SQLGetData(comando, 5, SQL_C_CHAR, nascimento, sizeof(nascimento), NULL);
        SQLGetData(comando, 6, SQL_C_CHAR, observacoes, sizeof(observacoes), NULL);
        SQLGetData(comando, 7, SQL_C_CHAR, nome_cliente, sizeof(nome_cliente), NULL);

        printf("\nID: %d\nAnimal: %s\nEspecie: %s\nRaca: %s\nNascimento: %s\nObservacoes: %s\nResponsavel: %s\n",
            (int)id_animal, nome, especie, raca, nascimento,
            observacoes, nome_cliente);
        printf("----------------------------------------\n");
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}
void cadastrarProduto() {
    char nome[101], descricao[256], categoria[51];
    double preco;
    int quantidade, estoqueMinimo;

    SQLHSTMT comando;
    SQLRETURN resultado;

    printf("\n===== CADASTRO DE PRODUTO =====\n");

    printf("Nome: ");
    lerTexto(nome, sizeof(nome));

    printf("Descricao: ");
    lerTexto(descricao, sizeof(descricao));

    printf("Categoria: ");
    lerTexto(categoria, sizeof(categoria));

    printf("Preco de venda: ");
    scanf("%lf", &preco);
    getchar();

    printf("Quantidade em estoque: ");
    scanf("%d", &quantidade);
    getchar();

    printf("Estoque minimo: ");
    scanf("%d", &estoqueMinimo);
    getchar();

    if (strlen(nome) == 0 || preco < 0 ||
        quantidade < 0 || estoqueMinimo < 0) {
        printf("\nDados invalidos!\n");
        return;
    }

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    resultado = SQLPrepare(comando,
        (SQLCHAR *)"INSERT INTO PRODUTO "
        "(nome, descricao, categoria, preco_venda, quantidade_estoque, estoque_minimo) "
        "VALUES (?, ?, ?, ?, ?, ?)", SQL_NTS);

    if (SQL_SUCCEEDED(resultado)) {
        SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 100, 0,
            nome, sizeof(nome), NULL);

        SQLBindParameter(comando, 2, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 255, 0,
            descricao, sizeof(descricao), NULL);

        SQLBindParameter(comando, 3, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 50, 0,
            categoria, sizeof(categoria), NULL);

        SQLBindParameter(comando, 4, SQL_PARAM_INPUT,
            SQL_C_DOUBLE, SQL_DOUBLE, 0, 0,
            &preco, 0, NULL);

        SQLBindParameter(comando, 5, SQL_PARAM_INPUT,
            SQL_C_SLONG, SQL_INTEGER, 0, 0,
            &quantidade, 0, NULL);

        SQLBindParameter(comando, 6, SQL_PARAM_INPUT,
            SQL_C_SLONG, SQL_INTEGER, 0, 0,
            &estoqueMinimo, 0, NULL);

        resultado = SQLExecute(comando);
    }

    if (SQL_SUCCEEDED(resultado)) {
        printf("\nProduto cadastrado com sucesso!\n");
    } else {
        printf("\nErro ao cadastrar produto.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}
void listarProdutos() {
    SQLHSTMT comando;
    SQLRETURN resultado;
    SQLINTEGER id, quantidade, estoqueMinimo;
    double preco;
    SQLCHAR nome[101], categoria[51];

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    resultado = SQLExecDirect(comando,
        (SQLCHAR *)"SELECT id_produto, nome, categoria, preco_venda, quantidade_estoque, estoque_minimo "
        "FROM PRODUTO ORDER BY id_produto", SQL_NTS);

    if (!SQL_SUCCEEDED(resultado)) {
        printf("\nErro ao consultar produtos.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return;
    }

    printf("\n========== PRODUTOS CADASTRADOS ==========\n");

    while ((resultado = SQLFetch(comando)) == SQL_SUCCESS ||
           resultado == SQL_SUCCESS_WITH_INFO) {

        SQLGetData(comando, 1, SQL_C_SLONG, &id, 0, NULL);
        SQLGetData(comando, 2, SQL_C_CHAR, nome, sizeof(nome), NULL);
        SQLGetData(comando, 3, SQL_C_CHAR, categoria, sizeof(categoria), NULL);
        SQLGetData(comando, 4, SQL_C_DOUBLE, &preco, 0, NULL);
        SQLGetData(comando, 5, SQL_C_SLONG, &quantidade, 0, NULL);
        SQLGetData(comando, 6, SQL_C_SLONG, &estoqueMinimo, 0, NULL);

        printf("\nID: %d\nNome: %s\nCategoria: %s\nPreco: R$ %.2f\nEstoque: %d\nEstoque minimo: %d\n",
            (int)id, nome, categoria, preco, (int)quantidade, (int)estoqueMinimo);

        printf("----------------------------------------\n");
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}
void consultarEstoque() {
    SQLHSTMT comando;
    SQLRETURN resultado;

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLExecDirect(comando,
        (SQLCHAR*)
        "SELECT id_produto, nome, quantidade_estoque, estoque_minimo "
        "FROM PRODUTO ORDER BY nome",
        SQL_NTS);

    printf("\n========== CONTROLE DE ESTOQUE ==========\n");

    printf("\nID | PRODUTO | QUANTIDADE | ESTOQUE MINIMO\n");
    printf("-----------------------------------------\n");

    while ((resultado = SQLFetch(comando)) == SQL_SUCCESS ||
           resultado == SQL_SUCCESS_WITH_INFO) {

        int id;
        int quantidade;
        int minimo;
        char nome[100];

        SQLGetData(comando, 1, SQL_C_SLONG, &id, 0, NULL);
        SQLGetData(comando, 2, SQL_C_CHAR, nome, sizeof(nome), NULL);
        SQLGetData(comando, 3, SQL_C_SLONG, &quantidade, 0, NULL);
        SQLGetData(comando, 4, SQL_C_SLONG, &minimo, 0, NULL);

        printf("%d | %s | %d | %d",
               id, nome, quantidade, minimo);

        if (quantidade <= minimo) {
            printf("  <-- ESTOQUE BAIXO");
        }

        printf("\n");
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);

    printf("\n=========================================\n");
}
void cadastrarServico() {
    SQLHSTMT comando;
    SQLRETURN resultado;

    char nome[100];
    char descricao[200];
    int duracao;
    float preco;

    printf("\n===== CADASTRO DE SERVICO =====\n");

    printf("Nome do servico: ");
lerTexto(nome, sizeof(nome));

printf("Descricao: ");
lerTexto(descricao, sizeof(descricao));
    printf("Duracao em minutos: ");
    scanf("%d", &duracao);
    getchar();

    printf("Preco: R$ ");
    scanf("%f", &preco);
    getchar();

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"INSERT INTO SERVICO (nome, descricao, duracao_min, preco) VALUES (?, ?, ?, ?)",
        SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 100, 0, nome, 0, NULL);
    SQLBindParameter(comando, 2, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 200, 0, descricao, 0, NULL);
    SQLBindParameter(comando, 3, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &duracao, 0, NULL);
    SQLBindParameter(comando, 4, SQL_PARAM_INPUT, SQL_C_FLOAT, SQL_REAL, 0, 0, &preco, 0, NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado)) {
        printf("\nServico cadastrado com sucesso!\n");
    } else {
        printf("\nErro ao cadastrar servico.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}
void listarServicos() {
    SQLHSTMT comando;
    SQLRETURN resultado;

    int id;
    char nome[100];
    char descricao[200];
    int duracao;
    float preco;

    printf("\n===== LISTA DE SERVICOS =====\n");

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLExecDirect(comando,
        (SQLCHAR*)"SELECT id_servico, nome, descricao, duracao_min, preco FROM SERVICO",
        SQL_NTS);

    while ((resultado = SQLFetch(comando)) == SQL_SUCCESS ||
           resultado == SQL_SUCCESS_WITH_INFO) {

        SQLGetData(comando, 1, SQL_C_SLONG, &id, 0, NULL);
        SQLGetData(comando, 2, SQL_C_CHAR, nome, sizeof(nome), NULL);
        SQLGetData(comando, 3, SQL_C_CHAR, descricao, sizeof(descricao), NULL);
        SQLGetData(comando, 4, SQL_C_SLONG, &duracao, 0, NULL);
        SQLGetData(comando, 5, SQL_C_FLOAT, &preco, 0, NULL);

        printf("\nID: %d\n", id);
        printf("Nome: %s\n", nome);
        printf("Descricao: %s\n", descricao);
        printf("Duracao: %d minutos\n", duracao);
        printf("Preco: R$ %.2f\n", preco);
        printf("----------------------------------------\n");
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}
void cadastrarAgendamento() {
    SQLHSTMT comando;
    SQLRETURN resultado;

    int idAnimal;
    int idServico;
    char dataHora[30];
    char observacao[200];

    printf("\n===== CADASTRO DE AGENDAMENTO =====\n");

    printf("ID do animal: ");
    scanf("%d", &idAnimal);
    getchar();

    printf("ID do servico: ");
    scanf("%d", &idServico);
    getchar();

    printf("Data e horario (AAAA-MM-DD HH:MM:SS): ");
    lerTexto(dataHora, sizeof(dataHora));

    printf("Observacao: ");
    lerTexto(observacao, sizeof(observacao));

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"INSERT INTO AGENDAMENTO (id_animal, id_servico, data_hora, status, observacao) VALUES (?, ?, ?, 'Agendado', ?)",
        SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &idAnimal, 0, NULL);
    SQLBindParameter(comando, 2, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &idServico, 0, NULL);
    SQLBindParameter(comando, 3, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_TYPE_TIMESTAMP, 0, 0, dataHora, 0, NULL);
    SQLBindParameter(comando, 4, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 200, 0, observacao, 0, NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado)) {
        printf("\nAgendamento cadastrado com sucesso!\n");
    } else {
        printf("\nErro ao cadastrar agendamento.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}
void listarAgendamentos() {
    SQLHSTMT comando;
    SQLRETURN resultado;

    int id;
    int idAnimal;
    int idServico;
    char dataHora[30];
    char status[30];
    char observacao[200];

    printf("\n===== LISTA DE AGENDAMENTOS =====\n");

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLExecDirect(comando,
        (SQLCHAR*)"SELECT id_agendamento, id_animal, id_servico, CONVERT(VARCHAR, data_hora, 120), status, observacao FROM AGENDAMENTO",
        SQL_NTS);

    while ((resultado = SQLFetch(comando)) == SQL_SUCCESS ||
           resultado == SQL_SUCCESS_WITH_INFO) {

        SQLGetData(comando, 1, SQL_C_SLONG, &id, 0, NULL);
        SQLGetData(comando, 2, SQL_C_SLONG, &idAnimal, 0, NULL);
        SQLGetData(comando, 3, SQL_C_SLONG, &idServico, 0, NULL);
        SQLGetData(comando, 4, SQL_C_CHAR, dataHora, sizeof(dataHora), NULL);
        SQLGetData(comando, 5, SQL_C_CHAR, status, sizeof(status), NULL);
        SQLGetData(comando, 6, SQL_C_CHAR, observacao, sizeof(observacao), NULL);

        printf("\nID: %d\n", id);
        printf("ID do animal: %d\n", idAnimal);
        printf("ID do servico: %d\n", idServico);
        printf("Data e horario: %s\n", dataHora);
        printf("Status: %s\n", status);
        printf("Observacao: %s\n", observacao);
        printf("----------------------------------------\n");
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}
void cadastrarVenda() {
    SQLHSTMT comando;
    SQLRETURN resultado;

    int idCliente;
    int idProduto;
    int quantidade;
    int idVenda = 0;
    float preco;
    float total;

    printf("\n===== REGISTRO DE VENDA =====\n");

    printf("ID do cliente: ");
    scanf("%d", &idCliente);
    getchar();

    printf("ID do produto: ");
    scanf("%d", &idProduto);
    getchar();

    printf("Quantidade: ");
    scanf("%d", &quantidade);
    getchar();

    if (quantidade <= 0) {
        printf("\nQuantidade invalida!\n");
        return;
    }

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"INSERT INTO VENDA (id_cliente, data_hora, valor_total) OUTPUT INSERTED.id_venda VALUES (?, GETDATE(), 0)",
        SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &idCliente, 0, NULL);

    resultado = SQLExecute(comando);

    if (!SQL_SUCCEEDED(resultado) || SQLFetch(comando) != SQL_SUCCESS) {
        printf("\nErro ao registrar venda.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return;
    }

    SQLGetData(comando, 1, SQL_C_SLONG, &idVenda, 0, NULL);
    SQLFreeHandle(SQL_HANDLE_STMT, comando);

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"SELECT preco_venda FROM PRODUTO WHERE id_produto = ?",
        SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &idProduto, 0, NULL);

    resultado = SQLExecute(comando);

    if (!SQL_SUCCEEDED(resultado) || SQLFetch(comando) != SQL_SUCCESS) {
        printf("\nProduto nao encontrado.\n");
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return;
    }

    SQLGetData(comando, 1, SQL_C_FLOAT, &preco, 0, NULL);
    SQLFreeHandle(SQL_HANDLE_STMT, comando);

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"INSERT INTO ITEM_VENDA (id_venda, id_produto, quantidade, preco_unitario) VALUES (?, ?, ?, ?)",
        SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &idVenda, 0, NULL);

    SQLBindParameter(comando, 2, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &idProduto, 0, NULL);

    SQLBindParameter(comando, 3, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &quantidade, 0, NULL);

    SQLBindParameter(comando, 4, SQL_PARAM_INPUT,
        SQL_C_FLOAT, SQL_REAL, 0, 0, &preco, 0, NULL);

    resultado = SQLExecute(comando);

    if (!SQL_SUCCEEDED(resultado)) {
        printf("\nErro ao adicionar produto na venda.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return;
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);

    total = preco * quantidade;

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"UPDATE VENDA SET valor_total = ? WHERE id_venda = ?",
        SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_FLOAT, SQL_REAL, 0, 0, &total, 0, NULL);

    SQLBindParameter(comando, 2, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &idVenda, 0, NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado)) {
        printf("\nVenda registrada com sucesso!\n");
        printf("Numero da venda: %d\n", idVenda);
        printf("Valor total: R$ %.2f\n", total);
    } else {
        printf("\nVenda registrada, mas houve erro ao atualizar o valor total.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}
void listarVendas() {
    SQLHSTMT comando;
    SQLRETURN resultado;

    int idVenda;
    int idCliente;
    char dataHora[30];
    float valorTotal;

    printf("\n===== LISTA DE VENDAS =====\n");

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLExecDirect(comando,
        (SQLCHAR*)"SELECT id_venda, id_cliente, CONVERT(VARCHAR, data_hora, 120), valor_total FROM VENDA",
        SQL_NTS);

    while ((resultado = SQLFetch(comando)) == SQL_SUCCESS ||
           resultado == SQL_SUCCESS_WITH_INFO) {

        SQLGetData(comando, 1, SQL_C_SLONG, &idVenda, 0, NULL);
        SQLGetData(comando, 2, SQL_C_SLONG, &idCliente, 0, NULL);
        SQLGetData(comando, 3, SQL_C_CHAR, dataHora, sizeof(dataHora), NULL);
        SQLGetData(comando, 4, SQL_C_FLOAT, &valorTotal, 0, NULL);

        printf("\nVenda: %d\n", idVenda);
        printf("Cliente: %d\n", idCliente);
        printf("Data: %s\n", dataHora);
        printf("Valor total: R$ %.2f\n", valorTotal);
        printf("----------------------------------------\n");
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}
void relatorioProdutosMaisVendidos() {
    SQLHSTMT comando;
    SQLRETURN resultado;

    int idProduto;
    int quantidadeVendida;
    double totalVendido;
    SQLCHAR nome[101];

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    resultado = SQLExecDirect(comando,
        (SQLCHAR*)
        "SELECT P.id_produto, P.nome, "
        "SUM(IV.quantidade) AS quantidade_vendida, "
        "SUM(IV.quantidade * IV.preco_unitario) AS total_vendido "
        "FROM ITEM_VENDA IV "
        "INNER JOIN PRODUTO P ON IV.id_produto = P.id_produto "
        "GROUP BY P.id_produto, P.nome "
        "ORDER BY quantidade_vendida DESC",
        SQL_NTS);

    if (!SQL_SUCCEEDED(resultado)) {
        printf("\nErro ao gerar relatorio.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return;
    }

    printf("\n===== PRODUTOS MAIS VENDIDOS =====\n");

    while ((resultado = SQLFetch(comando)) == SQL_SUCCESS ||
           resultado == SQL_SUCCESS_WITH_INFO) {

        SQLGetData(comando, 1, SQL_C_SLONG, &idProduto, 0, NULL);
        SQLGetData(comando, 2, SQL_C_CHAR, nome, sizeof(nome), NULL);
        SQLGetData(comando, 3, SQL_C_SLONG, &quantidadeVendida, 0, NULL);
        SQLGetData(comando, 4, SQL_C_DOUBLE, &totalVendido, 0, NULL);

        printf("\nProduto: %s\n", nome);
        printf("ID: %d\n", idProduto);
        printf("Quantidade vendida: %d\n", quantidadeVendida);
        printf("Valor total vendido: R$ %.2f\n", totalVendido);
        printf("-----------------------------------\n");
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}
void relatorioEstoqueBaixo() {
    SQLHSTMT comando;
    SQLRETURN resultado;

    int idProduto;
    int quantidade;
    int estoqueMinimo;
    SQLCHAR nome[101];

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    resultado = SQLExecDirect(comando,
        (SQLCHAR*)
        "SELECT id_produto, nome, quantidade_estoque, estoque_minimo "
        "FROM PRODUTO "
        "WHERE quantidade_estoque <= estoque_minimo "
        "ORDER BY quantidade_estoque",
        SQL_NTS);

    if (!SQL_SUCCEEDED(resultado)) {
        printf("\nErro ao consultar estoque baixo.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return;
    }

    printf("\n===== PRODUTOS COM ESTOQUE BAIXO =====\n");

    while ((resultado = SQLFetch(comando)) == SQL_SUCCESS ||
           resultado == SQL_SUCCESS_WITH_INFO) {

        SQLGetData(comando, 1, SQL_C_SLONG, &idProduto, 0, NULL);
        SQLGetData(comando, 2, SQL_C_CHAR, nome, sizeof(nome), NULL);
        SQLGetData(comando, 3, SQL_C_SLONG, &quantidade, 0, NULL);
        SQLGetData(comando, 4, SQL_C_SLONG, &estoqueMinimo, 0, NULL);

        printf("\nProduto: %s\n", nome);
        printf("ID: %d\n", idProduto);
        printf("Quantidade atual: %d\n", quantidade);
        printf("Estoque minimo: %d\n", estoqueMinimo);
        printf("-----------------------------------\n");
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}
int main() {
    int opcao;
    int opcaoRelatorio;

    printf("Conectando ao banco de dados PetVida...\n");

    if (!conectarBanco()) {
        printf("\nVerifique a conexao antes de iniciar o sistema.\n");
        return 1;
    }

    printf("Conexao realizada com sucesso!\n");

    do {
        system("cls");

        printf("========================================\n");
        printf("             PETVIDA PET SHOP\n");
        printf("        SISTEMA DE GERENCIAMENTO\n");
        printf("========================================\n\n");

        printf("1 - Cadastro de clientes\n");
        printf("2 - Cadastro de animais\n");
        printf("3 - Cadastro de produtos\n");
        printf("4 - Cadastro de servicos\n");
        printf("5 - Agendamentos\n");
        printf("6 - Vendas\n");
        printf("7 - Controle de estoque\n");
        printf("8 - Relatorios\n");
        printf("0 - Sair\n");

        printf("\nEscolha uma opcao: ");
        opcao = lerOpcao();

        switch (opcao) {
            case 1:
                menuClientes();
                break;
            case 2:
    printf("\n===== ANIMAIS =====\n");
    printf("1 - Cadastrar animal\n");
    printf("2 - Listar animais\n");
    printf("0 - Voltar ao menu principal\n");
    printf("Escolha: ");

    opcao = lerOpcao();

    if (opcao == 1) {
        cadastrarAnimal();
    } else if (opcao == 2) {
        listarAnimais();
    } else if (opcao != 0) {
        printf("\nOpcao invalida!\n");
    }
    break;
           case 3:
    printf("\n===== PRODUTOS =====\n");
    printf("1 - Cadastrar produto\n");
    printf("2 - Listar produtos\n");
    printf("0 - Voltar ao menu principal\n");
    printf("Escolha: ");

    opcao = lerOpcao();

    if (opcao == 1) {
        cadastrarProduto();
    } else if (opcao == 2) {
        listarProdutos();
    } else if (opcao != 0) {
        printf("\nOpcao invalida!\n");
    }
    break;
            case 4:
    printf("\n===== SERVICOS =====\n");
    printf("1 - Cadastrar servico\n");
    printf("2 - Listar servicos\n");
    printf("0 - Voltar ao menu principal\n");
    printf("Escolha: ");

    opcao = lerOpcao();

    if (opcao == 1) {
        cadastrarServico();
    } else if (opcao == 2) {
        listarServicos();
    } else if (opcao != 0) {
        printf("\nOpcao invalida!\n");
    }
    break;
            case 5:
    printf("\n===== AGENDAMENTOS =====\n");
    printf("1 - Cadastrar agendamento\n");
    printf("2 - Listar agendamentos\n");
    printf("0 - Voltar ao menu principal\n");
    printf("Escolha: ");

    opcao = lerOpcao();

    if (opcao == 1) {
        cadastrarAgendamento();
    } else if (opcao == 2) {
        listarAgendamentos();
    } else if (opcao != 0) {
        printf("\nOpcao invalida!\n");
    }
    break;
            case 6:
    printf("\n===== VENDAS =====\n");
    printf("1 - Registrar venda\n");
    printf("2 - Listar vendas\n");
    printf("0 - Voltar ao menu principal\n");
    printf("Escolha: ");

    opcao = lerOpcao();

    if (opcao == 1) {
        cadastrarVenda();
    } else if (opcao == 2) {
        listarVendas();
    } else if (opcao != 0) {
        printf("\nOpcao invalida!\n");
    }
    break;
            case 7:
    printf("\n===== CONTROLE DE ESTOQUE =====\n");
    consultarEstoque();
    break;
           case 8:
    printf("\n===== RELATORIOS =====\n");
    printf("1 - Produtos mais vendidos\n");
    printf("2 - Produtos com estoque baixo\n");
    printf("0 - Voltar ao menu principal\n");
    printf("Escolha: ");

    opcaoRelatorio = lerOpcao();

    if (opcaoRelatorio == 1) {
        relatorioProdutosMaisVendidos();
    } else if (opcaoRelatorio == 2) {
        relatorioEstoqueBaixo();
    } else if (opcaoRelatorio != 0) {
        printf("\nOpcao invalida!\n");
    }
      break;

        default:
            printf("\nOpcao invalida!\n");
            break;
        }

        if (opcao != 0) {
            printf("\nPressione ENTER para voltar ao menu...");
            getchar();
        }

    } while (opcao != 0);

    printf("\nEncerrando o sistema PetVida...\n");

    SQLDisconnect(conexao);
    SQLFreeHandle(SQL_HANDLE_DBC, conexao);
    SQLFreeHandle(SQL_HANDLE_ENV, ambiente);

    return 0;
}