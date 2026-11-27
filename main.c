#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <sql.h>
#include <sqlext.h>

SQLHENV ambiente;
SQLHDBC conexao;

/* ============================================================
   CONEXAO E ERROS
   ============================================================ */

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

/* ============================================================
   FUNCOES AUXILIARES DE LEITURA E VALIDACAO
   ============================================================ */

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

/* Le um inteiro validando a digitacao. Retorna 1 se OK, 0 se invalido. */
int lerInteiro(const char *msg, int *valor) {
    char entrada[30];
    char *fim;
    long v;

    printf("%s", msg);
    lerTexto(entrada, sizeof(entrada));

    if (strlen(entrada) == 0) return 0;

    v = strtol(entrada, &fim, 10);
    if (*fim != '\0') return 0;

    *valor = (int)v;
    return 1;
}

/* Le um numero decimal (aceita virgula ou ponto). */
int lerDecimal(const char *msg, double *valor) {
    char entrada[30];
    char *fim;
    char *p;
    double v;

    printf("%s", msg);
    lerTexto(entrada, sizeof(entrada));

    if (strlen(entrada) == 0) return 0;

    for (p = entrada; *p; p++) {
        if (*p == ',') *p = '.';
    }

    v = strtod(entrada, &fim);
    if (*fim != '\0') return 0;

    *valor = v;
    return 1;
}

/* Versoes "ou manter": ENTER em branco mantem o valor atual.
   Retornam 1 se OK (ou vazio), 0 se a digitacao for invalida. */
void lerTextoOuManter(char *destino, int tamanho) {
    char temp[512];
    lerTexto(temp, sizeof(temp));
    if (strlen(temp) > 0) {
        strncpy(destino, temp, tamanho - 1);
        destino[tamanho - 1] = '\0';
    }
}

int lerInteiroOuManter(int *valor) {
    char entrada[30];
    char *fim;
    long v;

    lerTexto(entrada, sizeof(entrada));
    if (strlen(entrada) == 0) return 1;

    v = strtol(entrada, &fim, 10);
    if (*fim != '\0') return 0;

    *valor = (int)v;
    return 1;
}

int lerDecimalOuManter(double *valor) {
    char entrada[30];
    char *fim;
    char *p;
    double v;

    lerTexto(entrada, sizeof(entrada));
    if (strlen(entrada) == 0) return 1;

    for (p = entrada; *p; p++) {
        if (*p == ',') *p = '.';
    }

    v = strtod(entrada, &fim);
    if (*fim != '\0') return 0;

    *valor = v;
    return 1;
}

int confirmar(const char *msg) {
    char entrada[10];
    printf("%s (S/N): ", msg);
    lerTexto(entrada, sizeof(entrada));
    return toupper((unsigned char)entrada[0]) == 'S';
}

void pausar() {
    printf("\nPressione ENTER para continuar...");
    getchar();
}

/* Data no formato AAAA-MM-DD (confere dia/mes/ano bissexto) */
int dataValida(const char *s) {
    int a, m, d;
    char extra;
    int dias[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (strlen(s) != 10 || s[4] != '-' || s[7] != '-') return 0;
    if (sscanf(s, "%4d-%2d-%2d%c", &a, &m, &d, &extra) != 3) return 0;
    if (a < 1900 || a > 2100 || m < 1 || m > 12 || d < 1) return 0;

    if ((a % 4 == 0 && a % 100 != 0) || a % 400 == 0) dias[1] = 29;

    return d <= dias[m - 1];
}

/* Data e hora no formato AAAA-MM-DD HH:MM:SS */
int dataHoraValida(const char *s) {
    char data[11];
    int h, mi, se;
    char extra;

    if (strlen(s) != 19 || s[10] != ' ' || s[13] != ':' || s[16] != ':') return 0;

    strncpy(data, s, 10);
    data[10] = '\0';
    if (!dataValida(data)) return 0;

    if (sscanf(s + 11, "%2d:%2d:%2d%c", &h, &mi, &se, &extra) != 3) return 0;

    return h >= 0 && h <= 23 && mi >= 0 && mi <= 59 && se >= 0 && se <= 59;
}

void agoraStr(char *buf, size_t tam) {
    time_t t = time(NULL);
    struct tm *info = localtime(&t);
    strftime(buf, tam, "%Y-%m-%d %H:%M:%S", info);
}

/* 1 se a data (AAAA-MM-DD) for depois de hoje */
int dataFutura(const char *data) {
    char agora[30];
    agoraStr(agora, sizeof(agora));
    return strncmp(data, agora, 10) > 0;
}

/* 1 se data e hora forem anteriores ao momento atual */
int dataHoraPassada(const char *dataHora) {
    char agora[30];
    agoraStr(agora, sizeof(agora));
    return strcmp(dataHora, agora) < 0;
}

/* ============================================================
   FUNCOES AUXILIARES DE BANCO
   ============================================================ */

/* Le uma coluna de texto tratando NULL como string vazia */
void pegarTexto(SQLHSTMT comando, int coluna, char *destino, int tamanho) {
    SQLLEN indicador = 0;
    destino[0] = '\0';
    SQLGetData(comando, coluna, SQL_C_CHAR, destino, tamanho, &indicador);
    if (indicador == SQL_NULL_DATA) destino[0] = '\0';
}

/* Executa "SELECT ... WHERE x = ?" e diz se achou alguma linha */
int existeRegistro(const char *sql, int id) {
    SQLHSTMT comando;
    int achou = 0;

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);
    SQLPrepare(comando, (SQLCHAR *)sql, SQL_NTS);
    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    if (SQL_SUCCEEDED(SQLExecute(comando)) &&
        SQL_SUCCEEDED(SQLFetch(comando))) {
        achou = 1;
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
    return achou;
}

/* Executa "SELECT COUNT(*) ... WHERE x = ?" */
int contar(const char *sql, int id) {
    SQLHSTMT comando;
    SQLINTEGER total = 0;

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);
    SQLPrepare(comando, (SQLCHAR *)sql, SQL_NTS);
    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    if (SQL_SUCCEEDED(SQLExecute(comando)) &&
        SQL_SUCCEEDED(SQLFetch(comando))) {
        SQLGetData(comando, 1, SQL_C_SLONG, &total, 0, NULL);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
    return (int)total;
}

/* Executa UPDATE/DELETE com um unico parametro (o ID). */
int executarPorId(const char *sql, int id, SQLLEN *linhas) {
    SQLHSTMT comando;
    SQLRETURN resultado;

    *linhas = 0;

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);
    SQLPrepare(comando, (SQLCHAR *)sql, SQL_NTS);
    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado)) {
        SQLRowCount(comando, linhas);
    } else {
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
    return SQL_SUCCEEDED(resultado);
}

int clienteExiste(int id)     { return existeRegistro("SELECT 1 FROM CLIENTE WHERE id_cliente = ?", id); }
int animalExiste(int id)      { return existeRegistro("SELECT 1 FROM ANIMAL WHERE id_animal = ?", id); }
int produtoExiste(int id)     { return existeRegistro("SELECT 1 FROM PRODUTO WHERE id_produto = ?", id); }
int servicoExiste(int id)     { return existeRegistro("SELECT 1 FROM SERVICO WHERE id_servico = ?", id); }
int agendamentoExiste(int id) { return existeRegistro("SELECT 1 FROM AGENDAMENTO WHERE id_agendamento = ?", id); }

/* ============================================================
   CLIENTES
   ============================================================ */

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
    char nome[101], telefone[21], email[101], endereco[151];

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

    while (SQL_SUCCEEDED(SQLFetch(comando))) {
        SQLGetData(comando, 1, SQL_C_SLONG, &id, 0, NULL);
        pegarTexto(comando, 2, nome, sizeof(nome));
        pegarTexto(comando, 3, telefone, sizeof(telefone));
        pegarTexto(comando, 4, email, sizeof(email));
        pegarTexto(comando, 5, endereco, sizeof(endereco));

        printf("\nID: %d\nNome: %s\nTelefone: %s\nE-mail: %s\nEndereco: %s\n",
               (int)id, nome, telefone, email, endereco);
        printf("----------------------------------------\n");
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}

void consultarCliente() {
    SQLHSTMT comando;
    SQLRETURN resultado;
    int id;
    SQLINTEGER idRetorno;
    char nome[101], telefone[21], email[101], endereco[151];

    printf("\n===== CONSULTAR CLIENTE =====\n");
    if (!lerInteiro("Informe o ID do cliente: ", &id)) {
        printf("\nID invalido!\n");
        return;
    }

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
        pegarTexto(comando, 2, nome, sizeof(nome));
        pegarTexto(comando, 3, telefone, sizeof(telefone));
        pegarTexto(comando, 4, email, sizeof(email));
        pegarTexto(comando, 5, endereco, sizeof(endereco));

        printf("\nID: %d\nNome: %s\nTelefone: %s\nE-mail: %s\nEndereco: %s\n",
            (int)idRetorno, nome, telefone, email, endereco);

    } else {
        printf("\nCliente nao encontrado.\n");
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}

void alterarCliente() {
    SQLHSTMT comando;
    SQLRETURN resultado;
    SQLLEN linhas = 0;
    int id;
    char nome[101], telefone[21], email[101], endereco[151];

    printf("\n===== ALTERAR CLIENTE =====\n");
    if (!lerInteiro("ID do cliente: ", &id)) {
        printf("\nID invalido!\n");
        return;
    }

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

    if (SQL_SUCCEEDED(resultado)) {
        SQLRowCount(comando, &linhas);
        if (linhas > 0) {
            printf("\nCliente atualizado com sucesso!\n");
        } else {
            printf("\nNenhum cliente encontrado com esse ID.\n");
        }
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
    if (!lerInteiro("ID do cliente: ", &id)) {
        printf("\nID invalido!\n");
        return;
    }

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
        printf("Verifique se existem animais ou vendas vinculados a ele.\n");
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
            case 1: cadastrarCliente(); break;
            case 2: listarClientes();   break;
            case 3: consultarCliente(); break;
            case 4: alterarCliente();   break;
            case 5: excluirCliente();   break;
            case 0: break;
            default: printf("\nOpcao invalida!\n");
        }

        if (opcao != 0) pausar();

    } while (opcao != 0);
}

/* ============================================================
   ANIMAIS
   ============================================================ */

void cadastrarAnimal() {
    int id_cliente;
    char nome[101], especie[51], raca[51];
    char nascimento[11], observacoes[256];
    SQLLEN indNascimento;

    SQLHSTMT comando;
    SQLRETURN resultado;

    printf("\n===== CADASTRO DE ANIMAL =====\n");

    if (!lerInteiro("ID do cliente responsavel: ", &id_cliente) || id_cliente <= 0) {
        printf("\nID de cliente invalido!\n");
        return;
    }

    if (!clienteExiste(id_cliente)) {
        printf("\nCliente nao encontrado. Cadastre o cliente primeiro.\n");
        return;
    }

    printf("Nome do animal: ");
    lerTexto(nome, sizeof(nome));

    printf("Especie (Cachorro/Gato): ");
    lerTexto(especie, sizeof(especie));

    printf("Raca: ");
    lerTexto(raca, sizeof(raca));

    printf("Nascimento (AAAA-MM-DD, ENTER para deixar em branco): ");
    lerTexto(nascimento, sizeof(nascimento));

    printf("Observacoes: ");
    lerTexto(observacoes, sizeof(observacoes));

    if (strlen(nome) == 0 || strlen(especie) == 0) {
        printf("\nNome e especie sao obrigatorios!\n");
        return;
    }

    if (strlen(nascimento) > 0) {
        if (!dataValida(nascimento)) {
            printf("\nData de nascimento invalida! Use AAAA-MM-DD.\n");
            return;
        }
        if (dataFutura(nascimento)) {
            printf("\nA data de nascimento nao pode ser no futuro!\n");
            return;
        }
        indNascimento = SQL_NTS;
    } else {
        indNascimento = SQL_NULL_DATA;
    }

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    resultado = SQLPrepare(comando,
        (SQLCHAR *)"INSERT INTO ANIMAL "
        "(id_cliente, nome, especie, raca, nascimento, observacoes) "
        "VALUES (?, ?, ?, ?, ?, ?)", SQL_NTS);

    if (SQL_SUCCEEDED(resultado)) {
        SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
            SQL_C_SLONG, SQL_INTEGER, 0, 0, &id_cliente, 0, NULL);

        SQLBindParameter(comando, 2, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 100, 0, nome, sizeof(nome), NULL);

        SQLBindParameter(comando, 3, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 50, 0, especie, sizeof(especie), NULL);

        SQLBindParameter(comando, 4, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 50, 0, raca, sizeof(raca), NULL);

        SQLBindParameter(comando, 5, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 10, 0, nascimento, sizeof(nascimento), &indNascimento);

        SQLBindParameter(comando, 6, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 255, 0, observacoes, sizeof(observacoes), NULL);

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

/* id = 0 lista todos; id > 0 mostra apenas o animal informado.
   Retorna quantos registros foram exibidos. */
int exibirAnimais(int id) {
    SQLHSTMT comando;
    SQLRETURN resultado;
    SQLINTEGER id_animal;
    char nome[101], especie[51], raca[51];
    char nascimento[20], observacoes[256], nome_cliente[101];
    int exibidos = 0;

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR *)
        "SELECT A.id_animal, A.nome, A.especie, A.raca, "
        "CONVERT(VARCHAR(10), A.nascimento, 103), "
        "A.observacoes, C.nome "
        "FROM ANIMAL A "
        "INNER JOIN CLIENTE C ON A.id_cliente = C.id_cliente "
        "WHERE (? = 0 OR A.id_animal = ?) "
        "ORDER BY A.id_animal",
        SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);
    SQLBindParameter(comando, 2, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    resultado = SQLExecute(comando);

    if (!SQL_SUCCEEDED(resultado)) {
        printf("\nErro ao consultar animais.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return 0;
    }

    while (SQL_SUCCEEDED(SQLFetch(comando))) {
        SQLGetData(comando, 1, SQL_C_SLONG, &id_animal, 0, NULL);
        pegarTexto(comando, 2, nome, sizeof(nome));
        pegarTexto(comando, 3, especie, sizeof(especie));
        pegarTexto(comando, 4, raca, sizeof(raca));
        pegarTexto(comando, 5, nascimento, sizeof(nascimento));
        pegarTexto(comando, 6, observacoes, sizeof(observacoes));
        pegarTexto(comando, 7, nome_cliente, sizeof(nome_cliente));

        printf("\nID: %d\nAnimal: %s\nEspecie: %s\nRaca: %s\nNascimento: %s\nObservacoes: %s\nResponsavel: %s\n",
            (int)id_animal, nome, especie, raca, nascimento,
            observacoes, nome_cliente);
        printf("----------------------------------------\n");
        exibidos++;
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
    return exibidos;
}

void listarAnimais() {
    printf("\n========== ANIMAIS CADASTRADOS ==========\n");
    if (exibirAnimais(0) == 0) {
        printf("\nNenhum animal cadastrado.\n");
    }
}

void consultarAnimal() {
    int id;

    printf("\n===== CONSULTAR ANIMAL =====\n");
    if (!lerInteiro("ID do animal: ", &id) || id <= 0) {
        printf("\nID invalido!\n");
        return;
    }

    if (exibirAnimais(id) == 0) {
        printf("\nAnimal nao encontrado.\n");
    }
}

void alterarAnimal() {
    SQLHSTMT comando;
    SQLRETURN resultado;
    SQLLEN indNascimento, linhas = 0;
    SQLINTEGER idClienteAtual = 0;
    int id, idCliente;
    char nome[101], especie[51], raca[51], nascimento[11], observacoes[256];

    printf("\n===== ALTERAR ANIMAL =====\n");
    if (!lerInteiro("ID do animal: ", &id) || id <= 0) {
        printf("\nID invalido!\n");
        return;
    }

    /* Busca os dados atuais */
    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR *)"SELECT id_cliente, nome, especie, raca, "
        "CONVERT(VARCHAR(10), nascimento, 23), observacoes "
        "FROM ANIMAL WHERE id_animal = ?", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    if (!SQL_SUCCEEDED(SQLExecute(comando)) ||
        !SQL_SUCCEEDED(SQLFetch(comando))) {
        printf("\nAnimal nao encontrado.\n");
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return;
    }

    SQLGetData(comando, 1, SQL_C_SLONG, &idClienteAtual, 0, NULL);
    pegarTexto(comando, 2, nome, sizeof(nome));
    pegarTexto(comando, 3, especie, sizeof(especie));
    pegarTexto(comando, 4, raca, sizeof(raca));
    pegarTexto(comando, 5, nascimento, sizeof(nascimento));
    pegarTexto(comando, 6, observacoes, sizeof(observacoes));
    SQLFreeHandle(SQL_HANDLE_STMT, comando);

    idCliente = (int)idClienteAtual;

    printf("\n(Pressione ENTER para manter o valor atual)\n");

    printf("ID do cliente responsavel [%d]: ", idCliente);
    if (!lerInteiroOuManter(&idCliente) || idCliente <= 0) {
        printf("\nID de cliente invalido!\n");
        return;
    }

    printf("Nome [%s]: ", nome);
    lerTextoOuManter(nome, sizeof(nome));

    printf("Especie [%s]: ", especie);
    lerTextoOuManter(especie, sizeof(especie));

    printf("Raca [%s]: ", raca);
    lerTextoOuManter(raca, sizeof(raca));

    printf("Nascimento AAAA-MM-DD [%s]: ", nascimento);
    lerTextoOuManter(nascimento, sizeof(nascimento));

    printf("Observacoes [%s]: ", observacoes);
    lerTextoOuManter(observacoes, sizeof(observacoes));

    if (!clienteExiste(idCliente)) {
        printf("\nCliente nao encontrado.\n");
        return;
    }

    if (strlen(nome) == 0 || strlen(especie) == 0) {
        printf("\nNome e especie sao obrigatorios!\n");
        return;
    }

    if (strlen(nascimento) > 0) {
        if (!dataValida(nascimento)) {
            printf("\nData de nascimento invalida! Use AAAA-MM-DD.\n");
            return;
        }
        if (dataFutura(nascimento)) {
            printf("\nA data de nascimento nao pode ser no futuro!\n");
            return;
        }
        indNascimento = SQL_NTS;
    } else {
        indNascimento = SQL_NULL_DATA;
    }

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR *)"UPDATE ANIMAL SET id_cliente = ?, nome = ?, especie = ?, "
        "raca = ?, nascimento = ?, observacoes = ? WHERE id_animal = ?", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &idCliente, 0, NULL);
    SQLBindParameter(comando, 2, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 100, 0, nome, sizeof(nome), NULL);
    SQLBindParameter(comando, 3, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 50, 0, especie, sizeof(especie), NULL);
    SQLBindParameter(comando, 4, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 50, 0, raca, sizeof(raca), NULL);
    SQLBindParameter(comando, 5, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 10, 0, nascimento, sizeof(nascimento), &indNascimento);
    SQLBindParameter(comando, 6, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 255, 0, observacoes, sizeof(observacoes), NULL);
    SQLBindParameter(comando, 7, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado)) {
        SQLRowCount(comando, &linhas);
        printf(linhas > 0 ? "\nAnimal atualizado com sucesso!\n"
                          : "\nNenhum animal foi atualizado.\n");
    } else {
        printf("\nErro ao atualizar animal.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}

void excluirAnimal() {
    int id, qtd;
    SQLLEN linhas;

    printf("\n===== EXCLUIR ANIMAL =====\n");
    if (!lerInteiro("ID do animal: ", &id) || id <= 0) {
        printf("\nID invalido!\n");
        return;
    }

    if (exibirAnimais(id) == 0) {
        printf("\nAnimal nao encontrado.\n");
        return;
    }

    qtd = contar("SELECT COUNT(*) FROM AGENDAMENTO WHERE id_animal = ?", id);
    if (qtd > 0) {
        printf("\nNao e possivel excluir: o animal possui %d agendamento(s).\n", qtd);
        printf("Exclua ou cancele os agendamentos antes.\n");
        return;
    }

    if (!confirmar("Confirma a exclusao deste animal?")) {
        printf("\nOperacao cancelada.\n");
        return;
    }

    if (executarPorId("DELETE FROM ANIMAL WHERE id_animal = ?", id, &linhas)) {
        printf(linhas > 0 ? "\nAnimal excluido com sucesso!\n"
                          : "\nNenhum animal foi excluido.\n");
    } else {
        printf("\nNao foi possivel excluir o animal.\n");
    }
}

void menuAnimais() {
    int opcao;

    do {
        printf("\n===== ANIMAIS =====\n");
        printf("1 - Cadastrar animal\n");
        printf("2 - Listar animais\n");
        printf("3 - Consultar animal por ID\n");
        printf("4 - Alterar animal\n");
        printf("5 - Excluir animal\n");
        printf("0 - Voltar ao menu principal\n");
        printf("Escolha: ");

        opcao = lerOpcao();

        switch (opcao) {
            case 1: cadastrarAnimal();  break;
            case 2: listarAnimais();    break;
            case 3: consultarAnimal();  break;
            case 4: alterarAnimal();    break;
            case 5: excluirAnimal();    break;
            case 0: break;
            default: printf("\nOpcao invalida!\n");
        }

        if (opcao != 0) pausar();

    } while (opcao != 0);
}

/* ============================================================
   PRODUTOS
   ============================================================ */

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

    if (!lerDecimal("Preco de venda: ", &preco)) {
        printf("\nPreco invalido!\n");
        return;
    }

    if (!lerInteiro("Quantidade em estoque: ", &quantidade)) {
        printf("\nQuantidade invalida!\n");
        return;
    }

    if (!lerInteiro("Estoque minimo: ", &estoqueMinimo)) {
        printf("\nEstoque minimo invalido!\n");
        return;
    }

    if (strlen(nome) == 0) {
        printf("\nO nome e obrigatorio!\n");
        return;
    }

    if (preco <= 0 || quantidade < 0 || estoqueMinimo < 0) {
        printf("\nDados invalidos! O preco deve ser maior que zero e as quantidades nao podem ser negativas.\n");
        return;
    }

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    resultado = SQLPrepare(comando,
        (SQLCHAR *)"INSERT INTO PRODUTO "
        "(nome, descricao, categoria, preco_venda, quantidade_estoque, estoque_minimo) "
        "VALUES (?, ?, ?, ?, ?, ?)", SQL_NTS);

    if (SQL_SUCCEEDED(resultado)) {
        SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 100, 0, nome, sizeof(nome), NULL);

        SQLBindParameter(comando, 2, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 255, 0, descricao, sizeof(descricao), NULL);

        SQLBindParameter(comando, 3, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR, 50, 0, categoria, sizeof(categoria), NULL);

        SQLBindParameter(comando, 4, SQL_PARAM_INPUT,
            SQL_C_DOUBLE, SQL_DOUBLE, 0, 0, &preco, 0, NULL);

        SQLBindParameter(comando, 5, SQL_PARAM_INPUT,
            SQL_C_SLONG, SQL_INTEGER, 0, 0, &quantidade, 0, NULL);

        SQLBindParameter(comando, 6, SQL_PARAM_INPUT,
            SQL_C_SLONG, SQL_INTEGER, 0, 0, &estoqueMinimo, 0, NULL);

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

/* id = 0 lista todos; id > 0 mostra apenas o produto informado. */
int exibirProdutos(int id) {
    SQLHSTMT comando;
    SQLRETURN resultado;
    SQLINTEGER idProduto, quantidade, estoqueMinimo;
    double preco;
    char nome[101], descricao[256], categoria[51];
    int exibidos = 0;

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR *)"SELECT id_produto, nome, descricao, categoria, "
        "preco_venda, quantidade_estoque, estoque_minimo "
        "FROM PRODUTO WHERE (? = 0 OR id_produto = ?) "
        "ORDER BY id_produto", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);
    SQLBindParameter(comando, 2, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    resultado = SQLExecute(comando);

    if (!SQL_SUCCEEDED(resultado)) {
        printf("\nErro ao consultar produtos.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return 0;
    }

    while (SQL_SUCCEEDED(SQLFetch(comando))) {
        SQLGetData(comando, 1, SQL_C_SLONG, &idProduto, 0, NULL);
        pegarTexto(comando, 2, nome, sizeof(nome));
        pegarTexto(comando, 3, descricao, sizeof(descricao));
        pegarTexto(comando, 4, categoria, sizeof(categoria));
        SQLGetData(comando, 5, SQL_C_DOUBLE, &preco, 0, NULL);
        SQLGetData(comando, 6, SQL_C_SLONG, &quantidade, 0, NULL);
        SQLGetData(comando, 7, SQL_C_SLONG, &estoqueMinimo, 0, NULL);

        printf("\nID: %d\nNome: %s\nDescricao: %s\nCategoria: %s\nPreco: R$ %.2f\nEstoque: %d\nEstoque minimo: %d\n",
            (int)idProduto, nome, descricao, categoria, preco,
            (int)quantidade, (int)estoqueMinimo);

        if (quantidade <= estoqueMinimo) {
            printf("*** ESTOQUE BAIXO ***\n");
        }

        printf("----------------------------------------\n");
        exibidos++;
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
    return exibidos;
}

void listarProdutos() {
    printf("\n========== PRODUTOS CADASTRADOS ==========\n");
    if (exibirProdutos(0) == 0) {
        printf("\nNenhum produto cadastrado.\n");
    }
}

void consultarProduto() {
    int id;

    printf("\n===== CONSULTAR PRODUTO =====\n");
    if (!lerInteiro("ID do produto: ", &id) || id <= 0) {
        printf("\nID invalido!\n");
        return;
    }

    if (exibirProdutos(id) == 0) {
        printf("\nProduto nao encontrado.\n");
    }
}

void alterarProduto() {
    SQLHSTMT comando;
    SQLRETURN resultado;
    SQLLEN linhas = 0;
    SQLINTEGER qtdAtual = 0, minAtual = 0;
    int id, quantidade, estoqueMinimo;
    double preco = 0;
    char nome[101], descricao[256], categoria[51];

    printf("\n===== ALTERAR PRODUTO =====\n");
    if (!lerInteiro("ID do produto: ", &id) || id <= 0) {
        printf("\nID invalido!\n");
        return;
    }

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR *)"SELECT nome, descricao, categoria, preco_venda, "
        "quantidade_estoque, estoque_minimo "
        "FROM PRODUTO WHERE id_produto = ?", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    if (!SQL_SUCCEEDED(SQLExecute(comando)) ||
        !SQL_SUCCEEDED(SQLFetch(comando))) {
        printf("\nProduto nao encontrado.\n");
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return;
    }

    pegarTexto(comando, 1, nome, sizeof(nome));
    pegarTexto(comando, 2, descricao, sizeof(descricao));
    pegarTexto(comando, 3, categoria, sizeof(categoria));
    SQLGetData(comando, 4, SQL_C_DOUBLE, &preco, 0, NULL);
    SQLGetData(comando, 5, SQL_C_SLONG, &qtdAtual, 0, NULL);
    SQLGetData(comando, 6, SQL_C_SLONG, &minAtual, 0, NULL);
    SQLFreeHandle(SQL_HANDLE_STMT, comando);

    quantidade = (int)qtdAtual;
    estoqueMinimo = (int)minAtual;

    printf("\n(Pressione ENTER para manter o valor atual)\n");

    printf("Nome [%s]: ", nome);
    lerTextoOuManter(nome, sizeof(nome));

    printf("Descricao [%s]: ", descricao);
    lerTextoOuManter(descricao, sizeof(descricao));

    printf("Categoria [%s]: ", categoria);
    lerTextoOuManter(categoria, sizeof(categoria));

    printf("Preco de venda [%.2f]: ", preco);
    if (!lerDecimalOuManter(&preco)) {
        printf("\nPreco invalido!\n");
        return;
    }

    printf("Quantidade em estoque [%d]: ", quantidade);
    if (!lerInteiroOuManter(&quantidade)) {
        printf("\nQuantidade invalida!\n");
        return;
    }

    printf("Estoque minimo [%d]: ", estoqueMinimo);
    if (!lerInteiroOuManter(&estoqueMinimo)) {
        printf("\nEstoque minimo invalido!\n");
        return;
    }

    if (strlen(nome) == 0) {
        printf("\nO nome e obrigatorio!\n");
        return;
    }

    if (preco <= 0 || quantidade < 0 || estoqueMinimo < 0) {
        printf("\nDados invalidos! O preco deve ser maior que zero e as quantidades nao podem ser negativas.\n");
        return;
    }

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR *)"UPDATE PRODUTO SET nome = ?, descricao = ?, categoria = ?, "
        "preco_venda = ?, quantidade_estoque = ?, estoque_minimo = ? "
        "WHERE id_produto = ?", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 100, 0, nome, sizeof(nome), NULL);
    SQLBindParameter(comando, 2, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 255, 0, descricao, sizeof(descricao), NULL);
    SQLBindParameter(comando, 3, SQL_PARAM_INPUT,
        SQL_C_CHAR, SQL_VARCHAR, 50, 0, categoria, sizeof(categoria), NULL);
    SQLBindParameter(comando, 4, SQL_PARAM_INPUT,
        SQL_C_DOUBLE, SQL_DOUBLE, 0, 0, &preco, 0, NULL);
    SQLBindParameter(comando, 5, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &quantidade, 0, NULL);
    SQLBindParameter(comando, 6, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &estoqueMinimo, 0, NULL);
    SQLBindParameter(comando, 7, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado)) {
        SQLRowCount(comando, &linhas);
        printf(linhas > 0 ? "\nProduto atualizado com sucesso!\n"
                          : "\nNenhum produto foi atualizado.\n");
    } else {
        printf("\nErro ao atualizar produto.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}

void excluirProduto() {
    int id, qtd;
    SQLLEN linhas;

    printf("\n===== EXCLUIR PRODUTO =====\n");
    if (!lerInteiro("ID do produto: ", &id) || id <= 0) {
        printf("\nID invalido!\n");
        return;
    }

    if (exibirProdutos(id) == 0) {
        printf("\nProduto nao encontrado.\n");
        return;
    }

    qtd = contar("SELECT COUNT(*) FROM ITEM_VENDA WHERE id_produto = ?", id);
    if (qtd > 0) {
        printf("\nNao e possivel excluir: o produto aparece em %d item(ns) de venda.\n", qtd);
        printf("Para tirar o produto de uso, altere o estoque para 0.\n");
        return;
    }

    if (!confirmar("Confirma a exclusao deste produto?")) {
        printf("\nOperacao cancelada.\n");
        return;
    }

    if (executarPorId("DELETE FROM PRODUTO WHERE id_produto = ?", id, &linhas)) {
        printf(linhas > 0 ? "\nProduto excluido com sucesso!\n"
                          : "\nNenhum produto foi excluido.\n");
    } else {
        printf("\nNao foi possivel excluir o produto.\n");
    }
}

void menuProdutos() {
    int opcao;

    do {
        printf("\n===== PRODUTOS =====\n");
        printf("1 - Cadastrar produto\n");
        printf("2 - Listar produtos\n");
        printf("3 - Consultar produto por ID\n");
        printf("4 - Alterar produto\n");
        printf("5 - Excluir produto\n");
        printf("0 - Voltar ao menu principal\n");
        printf("Escolha: ");

        opcao = lerOpcao();

        switch (opcao) {
            case 1: cadastrarProduto();  break;
            case 2: listarProdutos();    break;
            case 3: consultarProduto();  break;
            case 4: alterarProduto();    break;
            case 5: excluirProduto();    break;
            case 0: break;
            default: printf("\nOpcao invalida!\n");
        }

        if (opcao != 0) pausar();

    } while (opcao != 0);
}

/* ============================================================
   ESTOQUE
   ============================================================ */

void consultarEstoque() {
    SQLHSTMT comando;
    int id, quantidade, minimo;
    char nome[101];

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLExecDirect(comando,
        (SQLCHAR*)
        "SELECT id_produto, nome, quantidade_estoque, estoque_minimo "
        "FROM PRODUTO ORDER BY nome",
        SQL_NTS);

    printf("\n========== CONTROLE DE ESTOQUE ==========\n");

    printf("\nID | PRODUTO | QUANTIDADE | ESTOQUE MINIMO\n");
    printf("-----------------------------------------\n");

    while (SQL_SUCCEEDED(SQLFetch(comando))) {
        SQLGetData(comando, 1, SQL_C_SLONG, &id, 0, NULL);
        pegarTexto(comando, 2, nome, sizeof(nome));
        SQLGetData(comando, 3, SQL_C_SLONG, &quantidade, 0, NULL);
        SQLGetData(comando, 4, SQL_C_SLONG, &minimo, 0, NULL);

        printf("%d | %s | %d | %d", id, nome, quantidade, minimo);

        if (quantidade <= minimo) {
            printf("  <-- ESTOQUE BAIXO");
        }

        printf("\n");
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);

    printf("\n=========================================\n");
}

/* ============================================================
   SERVICOS
   ============================================================ */

void cadastrarServico() {
    SQLHSTMT comando;
    SQLRETURN resultado;

    char nome[101];
    char descricao[201];
    int duracao;
    double preco;

    printf("\n===== CADASTRO DE SERVICO =====\n");

    printf("Nome do servico: ");
    lerTexto(nome, sizeof(nome));

    printf("Descricao: ");
    lerTexto(descricao, sizeof(descricao));

    if (!lerInteiro("Duracao em minutos: ", &duracao)) {
        printf("\nDuracao invalida!\n");
        return;
    }

    if (!lerDecimal("Preco: R$ ", &preco)) {
        printf("\nPreco invalido!\n");
        return;
    }

    if (strlen(nome) == 0) {
        printf("\nO nome do servico e obrigatorio!\n");
        return;
    }

    if (duracao <= 0 || preco <= 0) {
        printf("\nDuracao e preco devem ser maiores que zero!\n");
        return;
    }

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"INSERT INTO SERVICO (nome, descricao, duracao_min, preco) VALUES (?, ?, ?, ?)",
        SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 100, 0, nome, sizeof(nome), NULL);
    SQLBindParameter(comando, 2, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 200, 0, descricao, sizeof(descricao), NULL);
    SQLBindParameter(comando, 3, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &duracao, 0, NULL);
    SQLBindParameter(comando, 4, SQL_PARAM_INPUT, SQL_C_DOUBLE, SQL_DOUBLE, 0, 0, &preco, 0, NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado)) {
        printf("\nServico cadastrado com sucesso!\n");
    } else {
        printf("\nErro ao cadastrar servico.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}

/* id = 0 lista todos; id > 0 mostra apenas o servico informado. */
int exibirServicos(int id) {
    SQLHSTMT comando;
    SQLRETURN resultado;
    SQLINTEGER idServico, duracao;
    double preco;
    char nome[101], descricao[201];
    int exibidos = 0;

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"SELECT id_servico, nome, descricao, duracao_min, preco "
        "FROM SERVICO WHERE (? = 0 OR id_servico = ?) ORDER BY id_servico",
        SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);
    SQLBindParameter(comando, 2, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    resultado = SQLExecute(comando);

    if (!SQL_SUCCEEDED(resultado)) {
        printf("\nErro ao consultar servicos.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return 0;
    }

    while (SQL_SUCCEEDED(SQLFetch(comando))) {
        SQLGetData(comando, 1, SQL_C_SLONG, &idServico, 0, NULL);
        pegarTexto(comando, 2, nome, sizeof(nome));
        pegarTexto(comando, 3, descricao, sizeof(descricao));
        SQLGetData(comando, 4, SQL_C_SLONG, &duracao, 0, NULL);
        SQLGetData(comando, 5, SQL_C_DOUBLE, &preco, 0, NULL);

        printf("\nID: %d\n", (int)idServico);
        printf("Nome: %s\n", nome);
        printf("Descricao: %s\n", descricao);
        printf("Duracao: %d minutos\n", (int)duracao);
        printf("Preco: R$ %.2f\n", preco);
        printf("----------------------------------------\n");
        exibidos++;
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
    return exibidos;
}

void listarServicos() {
    printf("\n===== LISTA DE SERVICOS =====\n");
    if (exibirServicos(0) == 0) {
        printf("\nNenhum servico cadastrado.\n");
    }
}

void consultarServico() {
    int id;

    printf("\n===== CONSULTAR SERVICO =====\n");
    if (!lerInteiro("ID do servico: ", &id) || id <= 0) {
        printf("\nID invalido!\n");
        return;
    }

    if (exibirServicos(id) == 0) {
        printf("\nServico nao encontrado.\n");
    }
}

void alterarServico() {
    SQLHSTMT comando;
    SQLRETURN resultado;
    SQLLEN linhas = 0;
    SQLINTEGER duracaoAtual = 0;
    int id, duracao;
    double preco = 0;
    char nome[101], descricao[201];

    printf("\n===== ALTERAR SERVICO =====\n");
    if (!lerInteiro("ID do servico: ", &id) || id <= 0) {
        printf("\nID invalido!\n");
        return;
    }

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"SELECT nome, descricao, duracao_min, preco "
        "FROM SERVICO WHERE id_servico = ?", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    if (!SQL_SUCCEEDED(SQLExecute(comando)) ||
        !SQL_SUCCEEDED(SQLFetch(comando))) {
        printf("\nServico nao encontrado.\n");
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return;
    }

    pegarTexto(comando, 1, nome, sizeof(nome));
    pegarTexto(comando, 2, descricao, sizeof(descricao));
    SQLGetData(comando, 3, SQL_C_SLONG, &duracaoAtual, 0, NULL);
    SQLGetData(comando, 4, SQL_C_DOUBLE, &preco, 0, NULL);
    SQLFreeHandle(SQL_HANDLE_STMT, comando);

    duracao = (int)duracaoAtual;

    printf("\n(Pressione ENTER para manter o valor atual)\n");

    printf("Nome [%s]: ", nome);
    lerTextoOuManter(nome, sizeof(nome));

    printf("Descricao [%s]: ", descricao);
    lerTextoOuManter(descricao, sizeof(descricao));

    printf("Duracao em minutos [%d]: ", duracao);
    if (!lerInteiroOuManter(&duracao)) {
        printf("\nDuracao invalida!\n");
        return;
    }

    printf("Preco [%.2f]: ", preco);
    if (!lerDecimalOuManter(&preco)) {
        printf("\nPreco invalido!\n");
        return;
    }

    if (strlen(nome) == 0) {
        printf("\nO nome do servico e obrigatorio!\n");
        return;
    }

    if (duracao <= 0 || preco <= 0) {
        printf("\nDuracao e preco devem ser maiores que zero!\n");
        return;
    }

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"UPDATE SERVICO SET nome = ?, descricao = ?, duracao_min = ?, "
        "preco = ? WHERE id_servico = ?", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 100, 0, nome, sizeof(nome), NULL);
    SQLBindParameter(comando, 2, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 200, 0, descricao, sizeof(descricao), NULL);
    SQLBindParameter(comando, 3, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &duracao, 0, NULL);
    SQLBindParameter(comando, 4, SQL_PARAM_INPUT, SQL_C_DOUBLE, SQL_DOUBLE, 0, 0, &preco, 0, NULL);
    SQLBindParameter(comando, 5, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado)) {
        SQLRowCount(comando, &linhas);
        printf(linhas > 0 ? "\nServico atualizado com sucesso!\n"
                          : "\nNenhum servico foi atualizado.\n");
    } else {
        printf("\nErro ao atualizar servico.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}

void excluirServico() {
    int id, qtd;
    SQLLEN linhas;

    printf("\n===== EXCLUIR SERVICO =====\n");
    if (!lerInteiro("ID do servico: ", &id) || id <= 0) {
        printf("\nID invalido!\n");
        return;
    }

    if (exibirServicos(id) == 0) {
        printf("\nServico nao encontrado.\n");
        return;
    }

    qtd = contar("SELECT COUNT(*) FROM AGENDAMENTO WHERE id_servico = ?", id);
    if (qtd > 0) {
        printf("\nNao e possivel excluir: o servico possui %d agendamento(s).\n", qtd);
        printf("Exclua ou cancele os agendamentos antes.\n");
        return;
    }

    if (!confirmar("Confirma a exclusao deste servico?")) {
        printf("\nOperacao cancelada.\n");
        return;
    }

    if (executarPorId("DELETE FROM SERVICO WHERE id_servico = ?", id, &linhas)) {
        printf(linhas > 0 ? "\nServico excluido com sucesso!\n"
                          : "\nNenhum servico foi excluido.\n");
    } else {
        printf("\nNao foi possivel excluir o servico.\n");
    }
}

void menuServicos() {
    int opcao;

    do {
        printf("\n===== SERVICOS =====\n");
        printf("1 - Cadastrar servico\n");
        printf("2 - Listar servicos\n");
        printf("3 - Consultar servico por ID\n");
        printf("4 - Alterar servico\n");
        printf("5 - Excluir servico\n");
        printf("0 - Voltar ao menu principal\n");
        printf("Escolha: ");

        opcao = lerOpcao();

        switch (opcao) {
            case 1: cadastrarServico();  break;
            case 2: listarServicos();    break;
            case 3: consultarServico();  break;
            case 4: alterarServico();    break;
            case 5: excluirServico();    break;
            case 0: break;
            default: printf("\nOpcao invalida!\n");
        }

        if (opcao != 0) pausar();

    } while (opcao != 0);
}

/* ============================================================
   AGENDAMENTOS
   ============================================================ */

void cadastrarAgendamento() {
    SQLHSTMT comando;
    SQLRETURN resultado;

    int idAnimal;
    int idServico;
    char dataHora[30];
    char observacao[201];

    printf("\n===== CADASTRO DE AGENDAMENTO =====\n");

    if (!lerInteiro("ID do animal: ", &idAnimal) || idAnimal <= 0) {
        printf("\nID de animal invalido!\n");
        return;
    }

    if (!animalExiste(idAnimal)) {
        printf("\nAnimal nao encontrado.\n");
        return;
    }

    if (!lerInteiro("ID do servico: ", &idServico) || idServico <= 0) {
        printf("\nID de servico invalido!\n");
        return;
    }

    if (!servicoExiste(idServico)) {
        printf("\nServico nao encontrado.\n");
        return;
    }

    printf("Data e horario (AAAA-MM-DD HH:MM:SS): ");
    lerTexto(dataHora, sizeof(dataHora));

    if (!dataHoraValida(dataHora)) {
        printf("\nData/horario invalido! Use o formato AAAA-MM-DD HH:MM:SS.\n");
        return;
    }

    if (dataHoraPassada(dataHora)) {
        printf("\nNao e possivel agendar em uma data/horario que ja passou!\n");
        return;
    }

    printf("Observacao: ");
    lerTexto(observacao, sizeof(observacao));

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"INSERT INTO AGENDAMENTO (id_animal, id_servico, data_hora, status, observacao) VALUES (?, ?, ?, 'Agendado', ?)",
        SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &idAnimal, 0, NULL);
    SQLBindParameter(comando, 2, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &idServico, 0, NULL);
    SQLBindParameter(comando, 3, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_TYPE_TIMESTAMP, 19, 0, dataHora, sizeof(dataHora), NULL);
    SQLBindParameter(comando, 4, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 200, 0, observacao, sizeof(observacao), NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado)) {
        printf("\nAgendamento cadastrado com sucesso!\n");
    } else {
        printf("\nErro ao cadastrar agendamento.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}

/* id = 0 lista todos; id > 0 mostra apenas o agendamento informado. */
int exibirAgendamentos(int id) {
    SQLHSTMT comando;
    SQLRETURN resultado;
    SQLINTEGER idAgendamento;
    char animal[101], servico[101], data[20], hora[10];
    char status[31], observacao[201];
    int exibidos = 0;

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)
        "SELECT A.id_agendamento, AN.nome, S.nome, "
        "CONVERT(VARCHAR(10), A.data_hora, 103), "
        "CONVERT(VARCHAR(5), A.data_hora, 108), "
        "A.status, A.observacao "
        "FROM AGENDAMENTO A "
        "LEFT JOIN ANIMAL AN ON A.id_animal = AN.id_animal "
        "LEFT JOIN SERVICO S ON A.id_servico = S.id_servico "
        "WHERE (? = 0 OR A.id_agendamento = ?) "
        "ORDER BY A.data_hora",
        SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);
    SQLBindParameter(comando, 2, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    resultado = SQLExecute(comando);

    if (!SQL_SUCCEEDED(resultado)) {
        printf("\nErro ao consultar agendamentos.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return 0;
    }

    while (SQL_SUCCEEDED(SQLFetch(comando))) {
        SQLGetData(comando, 1, SQL_C_SLONG, &idAgendamento, 0, NULL);
        pegarTexto(comando, 2, animal, sizeof(animal));
        pegarTexto(comando, 3, servico, sizeof(servico));
        pegarTexto(comando, 4, data, sizeof(data));
        pegarTexto(comando, 5, hora, sizeof(hora));
        pegarTexto(comando, 6, status, sizeof(status));
        pegarTexto(comando, 7, observacao, sizeof(observacao));

        printf("\n>>> HORARIO: %s as %s <<<\n", data, hora);
        printf("ID do agendamento: %d\n", (int)idAgendamento);
        printf("Animal: %s\n", animal);
        printf("Servico: %s\n", servico);
        printf("Status: %s\n", status);
        printf("Observacao: %s\n", observacao);
        printf("----------------------------------------\n");
        exibidos++;
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
    return exibidos;
}

void listarAgendamentos() {
    printf("\n===== LISTA DE AGENDAMENTOS =====\n");
    if (exibirAgendamentos(0) == 0) {
        printf("\nNenhum agendamento cadastrado.\n");
    }
}

void consultarAgendamento() {
    int id;

    printf("\n===== CONSULTAR AGENDAMENTO =====\n");
    if (!lerInteiro("ID do agendamento: ", &id) || id <= 0) {
        printf("\nID invalido!\n");
        return;
    }

    if (exibirAgendamentos(id) == 0) {
        printf("\nAgendamento nao encontrado.\n");
    }
}

void alterarAgendamento() {
    SQLHSTMT comando;
    SQLRETURN resultado;
    SQLLEN linhas = 0;
    SQLINTEGER idAnimalAtual = 0, idServicoAtual = 0;
    int id, idAnimal, idServico, opcaoStatus;
    char dataHora[30], status[31], observacao[201], entrada[10];

    printf("\n===== ALTERAR AGENDAMENTO =====\n");
    if (!lerInteiro("ID do agendamento: ", &id) || id <= 0) {
        printf("\nID invalido!\n");
        return;
    }

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"SELECT id_animal, id_servico, "
        "CONVERT(VARCHAR(19), data_hora, 120), status, observacao "
        "FROM AGENDAMENTO WHERE id_agendamento = ?", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    if (!SQL_SUCCEEDED(SQLExecute(comando)) ||
        !SQL_SUCCEEDED(SQLFetch(comando))) {
        printf("\nAgendamento nao encontrado.\n");
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return;
    }

    SQLGetData(comando, 1, SQL_C_SLONG, &idAnimalAtual, 0, NULL);
    SQLGetData(comando, 2, SQL_C_SLONG, &idServicoAtual, 0, NULL);
    pegarTexto(comando, 3, dataHora, sizeof(dataHora));
    pegarTexto(comando, 4, status, sizeof(status));
    pegarTexto(comando, 5, observacao, sizeof(observacao));
    SQLFreeHandle(SQL_HANDLE_STMT, comando);

    idAnimal = (int)idAnimalAtual;
    idServico = (int)idServicoAtual;

    printf("\n(Pressione ENTER para manter o valor atual)\n");

    printf("ID do animal [%d]: ", idAnimal);
    if (!lerInteiroOuManter(&idAnimal) || idAnimal <= 0) {
        printf("\nID de animal invalido!\n");
        return;
    }

    printf("ID do servico [%d]: ", idServico);
    if (!lerInteiroOuManter(&idServico) || idServico <= 0) {
        printf("\nID de servico invalido!\n");
        return;
    }

    printf("Data e horario AAAA-MM-DD HH:MM:SS [%s]: ", dataHora);
    lerTextoOuManter(dataHora, sizeof(dataHora));

    printf("Status atual: %s\n", status);
    printf("Novo status (1-Agendado, 2-Concluido, 3-Cancelado) [manter]: ");
    lerTexto(entrada, sizeof(entrada));
    opcaoStatus = atoi(entrada);
    if (strlen(entrada) > 0) {
        if (opcaoStatus == 1)      strcpy(status, "Agendado");
        else if (opcaoStatus == 2) strcpy(status, "Concluido");
        else if (opcaoStatus == 3) strcpy(status, "Cancelado");
        else {
            printf("\nStatus invalido!\n");
            return;
        }
    }

    printf("Observacao [%s]: ", observacao);
    lerTextoOuManter(observacao, sizeof(observacao));

    if (!animalExiste(idAnimal)) {
        printf("\nAnimal nao encontrado.\n");
        return;
    }

    if (!servicoExiste(idServico)) {
        printf("\nServico nao encontrado.\n");
        return;
    }

    if (!dataHoraValida(dataHora)) {
        printf("\nData/horario invalido! Use o formato AAAA-MM-DD HH:MM:SS.\n");
        return;
    }

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"UPDATE AGENDAMENTO SET id_animal = ?, id_servico = ?, "
        "data_hora = ?, status = ?, observacao = ? WHERE id_agendamento = ?",
        SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &idAnimal, 0, NULL);
    SQLBindParameter(comando, 2, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &idServico, 0, NULL);
    SQLBindParameter(comando, 3, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_TYPE_TIMESTAMP, 19, 0, dataHora, sizeof(dataHora), NULL);
    SQLBindParameter(comando, 4, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 30, 0, status, sizeof(status), NULL);
    SQLBindParameter(comando, 5, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 200, 0, observacao, sizeof(observacao), NULL);
    SQLBindParameter(comando, 6, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado)) {
        SQLRowCount(comando, &linhas);
        printf(linhas > 0 ? "\nAgendamento atualizado com sucesso!\n"
                          : "\nNenhum agendamento foi atualizado.\n");
    } else {
        printf("\nErro ao atualizar agendamento.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}

void cancelarAgendamento() {
    int id;
    SQLLEN linhas;

    printf("\n===== CANCELAR AGENDAMENTO =====\n");
    if (!lerInteiro("ID do agendamento: ", &id) || id <= 0) {
        printf("\nID invalido!\n");
        return;
    }

    if (exibirAgendamentos(id) == 0) {
        printf("\nAgendamento nao encontrado.\n");
        return;
    }

    if (contar("SELECT COUNT(*) FROM AGENDAMENTO WHERE id_agendamento = ? AND status = 'Cancelado'", id) > 0) {
        printf("\nEste agendamento ja esta cancelado.\n");
        return;
    }

    if (!confirmar("Confirma o cancelamento?")) {
        printf("\nOperacao cancelada.\n");
        return;
    }

    if (executarPorId("UPDATE AGENDAMENTO SET status = 'Cancelado' WHERE id_agendamento = ?", id, &linhas)) {
        printf(linhas > 0 ? "\nAgendamento cancelado com sucesso!\n"
                          : "\nNenhum agendamento foi cancelado.\n");
    } else {
        printf("\nNao foi possivel cancelar o agendamento.\n");
    }
}

void excluirAgendamento() {
    int id;
    SQLLEN linhas;

    printf("\n===== EXCLUIR AGENDAMENTO =====\n");
    if (!lerInteiro("ID do agendamento: ", &id) || id <= 0) {
        printf("\nID invalido!\n");
        return;
    }

    if (exibirAgendamentos(id) == 0) {
        printf("\nAgendamento nao encontrado.\n");
        return;
    }

    if (!confirmar("Confirma a exclusao definitiva deste agendamento?")) {
        printf("\nOperacao cancelada.\n");
        return;
    }

    if (executarPorId("DELETE FROM AGENDAMENTO WHERE id_agendamento = ?", id, &linhas)) {
        printf(linhas > 0 ? "\nAgendamento excluido com sucesso!\n"
                          : "\nNenhum agendamento foi excluido.\n");
    } else {
        printf("\nNao foi possivel excluir o agendamento.\n");
    }
}

void menuAgendamentos() {
    int opcao;

    do {
        printf("\n===== AGENDAMENTOS =====\n");
        printf("1 - Cadastrar agendamento\n");
        printf("2 - Listar agendamentos\n");
        printf("3 - Consultar agendamento por ID\n");
        printf("4 - Alterar agendamento\n");
        printf("5 - Cancelar agendamento\n");
        printf("6 - Excluir agendamento\n");
        printf("0 - Voltar ao menu principal\n");
        printf("Escolha: ");

        opcao = lerOpcao();

        switch (opcao) {
            case 1: cadastrarAgendamento();  break;
            case 2: listarAgendamentos();    break;
            case 3: consultarAgendamento();  break;
            case 4: alterarAgendamento();    break;
            case 5: cancelarAgendamento();   break;
            case 6: excluirAgendamento();    break;
            case 0: break;
            default: printf("\nOpcao invalida!\n");
        }

        if (opcao != 0) pausar();

    } while (opcao != 0);
}

/* ============================================================
   VENDAS
   ============================================================ */

/* Encerra a transacao (commit ou rollback) e religa o autocommit */
void finalizarTransacao(int efetivar) {
    SQLEndTran(SQL_HANDLE_DBC, conexao, efetivar ? SQL_COMMIT : SQL_ROLLBACK);
    SQLSetConnectAttr(conexao, SQL_ATTR_AUTOCOMMIT,
                      (SQLPOINTER)SQL_AUTOCOMMIT_ON, 0);
}

/* Busca nome, preco e estoque de um produto. Retorna 1 se encontrou. */
int buscarProdutoVenda(int idProduto, char *nome, int tamNome,
                       double *preco, int *estoque) {
    SQLHSTMT comando;
    SQLINTEGER est = 0;
    int achou = 0;

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"SELECT nome, preco_venda, quantidade_estoque "
        "FROM PRODUTO WHERE id_produto = ?", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &idProduto, 0, NULL);

    if (SQL_SUCCEEDED(SQLExecute(comando)) &&
        SQL_SUCCEEDED(SQLFetch(comando))) {
        pegarTexto(comando, 1, nome, tamNome);
        SQLGetData(comando, 2, SQL_C_DOUBLE, preco, 0, NULL);
        SQLGetData(comando, 3, SQL_C_SLONG, &est, 0, NULL);
        *estoque = (int)est;
        achou = 1;
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
    return achou;
}

void cadastrarVenda() {
    SQLHSTMT comando;
    SQLRETURN resultado;
    SQLLEN linhas;

    int idCliente, idProduto, quantidade;
    int idVenda = 0;
    int itens = 0;
    int falha = 0;
    double total = 0.0;

    printf("\n===== REGISTRO DE VENDA =====\n");

    if (!lerInteiro("ID do cliente: ", &idCliente) || idCliente <= 0) {
        printf("\nID de cliente invalido!\n");
        return;
    }

    if (!clienteExiste(idCliente)) {
        printf("\nCliente nao encontrado.\n");
        return;
    }

    /* Inicia transacao: ou grava a venda inteira, ou nada */
    SQLSetConnectAttr(conexao, SQL_ATTR_AUTOCOMMIT,
                      (SQLPOINTER)SQL_AUTOCOMMIT_OFF, 0);

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"INSERT INTO VENDA (id_cliente, data_hora, valor_total) OUTPUT INSERTED.id_venda VALUES (?, GETDATE(), 0)",
        SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &idCliente, 0, NULL);

    resultado = SQLExecute(comando);

    if (!SQL_SUCCEEDED(resultado) || !SQL_SUCCEEDED(SQLFetch(comando))) {
        printf("\nErro ao registrar venda.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        finalizarTransacao(0);
        return;
    }

    SQLGetData(comando, 1, SQL_C_SLONG, &idVenda, 0, NULL);
    SQLFreeHandle(SQL_HANDLE_STMT, comando);

    /* Itens da venda */
    while (1) {
        char nomeProduto[101];
        double preco = 0.0;
        int estoque = 0;

        if (!lerInteiro("\nID do produto: ", &idProduto) || idProduto <= 0) {
            printf("ID de produto invalido!\n");
            if (!confirmar("Tentar outro produto?")) break;
            continue;
        }

        if (!buscarProdutoVenda(idProduto, nomeProduto, sizeof(nomeProduto), &preco, &estoque)) {
            printf("Produto nao encontrado.\n");
            if (!confirmar("Tentar outro produto?")) break;
            continue;
        }

        printf("Produto: %s | Preco: R$ %.2f | Em estoque: %d\n",
               nomeProduto, preco, estoque);

        if (estoque <= 0) {
            printf("Produto sem estoque!\n");
            if (!confirmar("Tentar outro produto?")) break;
            continue;
        }

        if (!lerInteiro("Quantidade: ", &quantidade) || quantidade <= 0) {
            printf("Quantidade invalida!\n");
            if (!confirmar("Tentar outro produto?")) break;
            continue;
        }

        if (quantidade > estoque) {
            printf("Estoque insuficiente! Disponivel: %d\n", estoque);
            if (!confirmar("Tentar outro produto?")) break;
            continue;
        }

        /* Insere o item */
        SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

        SQLPrepare(comando,
            (SQLCHAR*)"INSERT INTO ITEM_VENDA (id_venda, id_produto, quantidade, preco_unitario) VALUES (?, ?, ?, ?)",
            SQL_NTS);

        SQLBindParameter(comando, 1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &idVenda, 0, NULL);
        SQLBindParameter(comando, 2, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &idProduto, 0, NULL);
        SQLBindParameter(comando, 3, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &quantidade, 0, NULL);
        SQLBindParameter(comando, 4, SQL_PARAM_INPUT, SQL_C_DOUBLE, SQL_DOUBLE, 0, 0, &preco, 0, NULL);

        resultado = SQLExecute(comando);

        if (!SQL_SUCCEEDED(resultado)) {
            printf("\nErro ao adicionar produto na venda.\n");
            mostrarErro(SQL_HANDLE_STMT, comando);
            SQLFreeHandle(SQL_HANDLE_STMT, comando);
            falha = 1;
            break;
        }

        SQLFreeHandle(SQL_HANDLE_STMT, comando);

        /* Baixa o estoque (so baixa se ainda houver quantidade suficiente) */
        SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

        SQLPrepare(comando,
            (SQLCHAR*)"UPDATE PRODUTO SET quantidade_estoque = quantidade_estoque - ? "
            "WHERE id_produto = ? AND quantidade_estoque >= ?",
            SQL_NTS);

        SQLBindParameter(comando, 1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &quantidade, 0, NULL);
        SQLBindParameter(comando, 2, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &idProduto, 0, NULL);
        SQLBindParameter(comando, 3, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &quantidade, 0, NULL);

        resultado = SQLExecute(comando);
        linhas = 0;
        if (SQL_SUCCEEDED(resultado)) SQLRowCount(comando, &linhas);

        if (!SQL_SUCCEEDED(resultado) || linhas == 0) {
            printf("\nNao foi possivel baixar o estoque do produto.\n");
            if (!SQL_SUCCEEDED(resultado)) mostrarErro(SQL_HANDLE_STMT, comando);
            SQLFreeHandle(SQL_HANDLE_STMT, comando);
            falha = 1;
            break;
        }

        SQLFreeHandle(SQL_HANDLE_STMT, comando);

        total += preco * quantidade;
        itens++;

        printf("Item adicionado. Subtotal da venda: R$ %.2f\n", total);

        if (!confirmar("Adicionar outro produto?")) break;
    }

    if (falha || itens == 0) {
        finalizarTransacao(0);
        printf("\nVenda cancelada. Nada foi gravado.\n");
        return;
    }

    /* Atualiza o valor total */
    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"UPDATE VENDA SET valor_total = ? WHERE id_venda = ?",
        SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT, SQL_C_DOUBLE, SQL_DOUBLE, 0, 0, &total, 0, NULL);
    SQLBindParameter(comando, 2, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &idVenda, 0, NULL);

    resultado = SQLExecute(comando);

    if (SQL_SUCCEEDED(resultado)) {
        finalizarTransacao(1);
        printf("\nVenda registrada com sucesso!\n");
        printf("Numero da venda: %d\n", idVenda);
        printf("Itens: %d\n", itens);
        printf("Valor total: R$ %.2f\n", total);
    } else {
        mostrarErro(SQL_HANDLE_STMT, comando);
        finalizarTransacao(0);
        printf("\nErro ao atualizar o valor total. Venda cancelada.\n");
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}

void listarVendas() {
    SQLHSTMT comando;
    SQLRETURN resultado;

    SQLINTEGER idVenda, idCliente;
    char nomeCliente[101], dataHora[30];
    double valorTotal;
    int exibidos = 0;

    printf("\n===== LISTA DE VENDAS =====\n");

    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    resultado = SQLExecDirect(comando,
        (SQLCHAR*)"SELECT V.id_venda, V.id_cliente, C.nome, "
        "CONVERT(VARCHAR(19), V.data_hora, 120), V.valor_total "
        "FROM VENDA V LEFT JOIN CLIENTE C ON V.id_cliente = C.id_cliente "
        "ORDER BY V.id_venda",
        SQL_NTS);

    if (!SQL_SUCCEEDED(resultado)) {
        printf("\nErro ao consultar vendas.\n");
        mostrarErro(SQL_HANDLE_STMT, comando);
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return;
    }

    while (SQL_SUCCEEDED(SQLFetch(comando))) {
        SQLGetData(comando, 1, SQL_C_SLONG, &idVenda, 0, NULL);
        SQLGetData(comando, 2, SQL_C_SLONG, &idCliente, 0, NULL);
        pegarTexto(comando, 3, nomeCliente, sizeof(nomeCliente));
        pegarTexto(comando, 4, dataHora, sizeof(dataHora));
        SQLGetData(comando, 5, SQL_C_DOUBLE, &valorTotal, 0, NULL);

        printf("\nVenda: %d\n", (int)idVenda);
        printf("Cliente: %s (ID %d)\n", nomeCliente, (int)idCliente);
        printf("Data: %s\n", dataHora);
        printf("Valor total: R$ %.2f\n", valorTotal);
        printf("----------------------------------------\n");
        exibidos++;
    }

    if (exibidos == 0) {
        printf("\nNenhuma venda registrada.\n");
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);
}

void consultarVenda() {
    SQLHSTMT comando;
    int id;
    SQLINTEGER idVenda;
    char nomeCliente[101], dataHora[30];
    double valorTotal;

    printf("\n===== CONSULTAR VENDA =====\n");
    if (!lerInteiro("ID da venda: ", &id) || id <= 0) {
        printf("\nID invalido!\n");
        return;
    }

    /* Cabecalho da venda */
    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"SELECT V.id_venda, C.nome, "
        "CONVERT(VARCHAR(19), V.data_hora, 120), V.valor_total "
        "FROM VENDA V LEFT JOIN CLIENTE C ON V.id_cliente = C.id_cliente "
        "WHERE V.id_venda = ?", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    if (!SQL_SUCCEEDED(SQLExecute(comando)) ||
        !SQL_SUCCEEDED(SQLFetch(comando))) {
        printf("\nVenda nao encontrada.\n");
        SQLFreeHandle(SQL_HANDLE_STMT, comando);
        return;
    }

    SQLGetData(comando, 1, SQL_C_SLONG, &idVenda, 0, NULL);
    pegarTexto(comando, 2, nomeCliente, sizeof(nomeCliente));
    pegarTexto(comando, 3, dataHora, sizeof(dataHora));
    SQLGetData(comando, 4, SQL_C_DOUBLE, &valorTotal, 0, NULL);
    SQLFreeHandle(SQL_HANDLE_STMT, comando);

    printf("\nVenda: %d\n", (int)idVenda);
    printf("Cliente: %s\n", nomeCliente);
    printf("Data: %s\n", dataHora);
    printf("\nItens:\n");
    printf("----------------------------------------\n");

    /* Itens da venda */
    SQLAllocHandle(SQL_HANDLE_STMT, conexao, &comando);

    SQLPrepare(comando,
        (SQLCHAR*)"SELECT P.nome, IV.quantidade, IV.preco_unitario, "
        "IV.quantidade * IV.preco_unitario "
        "FROM ITEM_VENDA IV "
        "LEFT JOIN PRODUTO P ON IV.id_produto = P.id_produto "
        "WHERE IV.id_venda = ?", SQL_NTS);

    SQLBindParameter(comando, 1, SQL_PARAM_INPUT,
        SQL_C_SLONG, SQL_INTEGER, 0, 0, &id, 0, NULL);

    if (SQL_SUCCEEDED(SQLExecute(comando))) {
        char nomeProduto[101];
        SQLINTEGER quantidade;
        double precoUnit, subtotal;

        while (SQL_SUCCEEDED(SQLFetch(comando))) {
            pegarTexto(comando, 1, nomeProduto, sizeof(nomeProduto));
            SQLGetData(comando, 2, SQL_C_SLONG, &quantidade, 0, NULL);
            SQLGetData(comando, 3, SQL_C_DOUBLE, &precoUnit, 0, NULL);
            SQLGetData(comando, 4, SQL_C_DOUBLE, &subtotal, 0, NULL);

            printf("%s | Qtd: %d | Unit: R$ %.2f | Subtotal: R$ %.2f\n",
                   nomeProduto, (int)quantidade, precoUnit, subtotal);
        }
    } else {
        mostrarErro(SQL_HANDLE_STMT, comando);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, comando);

    printf("----------------------------------------\n");
    printf("VALOR TOTAL: R$ %.2f\n", valorTotal);
}

void menuVendas() {
    int opcao;

    do {
        printf("\n===== VENDAS =====\n");
        printf("1 - Registrar venda\n");
        printf("2 - Listar vendas\n");
        printf("3 - Consultar venda por ID\n");
        printf("0 - Voltar ao menu principal\n");
        printf("Escolha: ");

        opcao = lerOpcao();

        switch (opcao) {
            case 1: cadastrarVenda();  break;
            case 2: listarVendas();    break;
            case 3: consultarVenda();  break;
            case 0: break;
            default: printf("\nOpcao invalida!\n");
        }

        if (opcao != 0) pausar();

    } while (opcao != 0);
}

/* ============================================================
   RELATORIOS
   ============================================================ */

void relatorioProdutosMaisVendidos() {
    SQLHSTMT comando;
    SQLRETURN resultado;

    int idProduto;
    int quantidadeVendida;
    double totalVendido;
    char nome[101];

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

    while (SQL_SUCCEEDED(SQLFetch(comando))) {
        SQLGetData(comando, 1, SQL_C_SLONG, &idProduto, 0, NULL);
        pegarTexto(comando, 2, nome, sizeof(nome));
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
    char nome[101];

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

    while (SQL_SUCCEEDED(SQLFetch(comando))) {
        SQLGetData(comando, 1, SQL_C_SLONG, &idProduto, 0, NULL);
        pegarTexto(comando, 2, nome, sizeof(nome));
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

void menuRelatorios() {
    int opcao;

    do {
        printf("\n===== RELATORIOS =====\n");
        printf("1 - Produtos mais vendidos\n");
        printf("2 - Produtos com estoque baixo\n");
        printf("0 - Voltar ao menu principal\n");
        printf("Escolha: ");

        opcao = lerOpcao();

        switch (opcao) {
            case 1: relatorioProdutosMaisVendidos(); break;
            case 2: relatorioEstoqueBaixo();         break;
            case 0: break;
            default: printf("\nOpcao invalida!\n");
        }

        if (opcao != 0) pausar();

    } while (opcao != 0);
}

/* ============================================================
   PROGRAMA PRINCIPAL
   ============================================================ */

int main() {
    int opcao;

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
            case 1: menuClientes();      break;
            case 2: menuAnimais();       break;
            case 3: menuProdutos();      break;
            case 4: menuServicos();      break;
            case 5: menuAgendamentos();  break;
            case 6: menuVendas();        break;
            case 7: consultarEstoque(); pausar(); break;
            case 8: menuRelatorios();    break;
            case 0: break;
            default:
                printf("\nOpcao invalida!\n");
                pausar();
                break;
        }

    } while (opcao != 0);

    printf("\nEncerrando o sistema PetVida...\n");

    SQLDisconnect(conexao);
    SQLFreeHandle(SQL_HANDLE_DBC, conexao);
    SQLFreeHandle(SQL_HANDLE_ENV, ambiente);

    return 0;
}