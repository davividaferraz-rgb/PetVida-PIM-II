#include <stdio.h>
#include <windows.h>
#include <sql.h>
#include <sqlext.h>

int main() {
    SQLHENV ambiente;
    SQLHDBC conexao;
    SQLRETURN resultado;

    SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &ambiente);

    SQLSetEnvAttr(
        ambiente,
        SQL_ATTR_ODBC_VERSION,
        (SQLPOINTER)SQL_OV_ODBC3,
        0
    );

    SQLAllocHandle(SQL_HANDLE_DBC, ambiente, &conexao);

    SQLCHAR stringConexao[] =
        "DRIVER={ODBC Driver 18 for SQL Server};"
        "SERVER=localhost\\SQLEXPRESS;"
        "DATABASE=PetVida;"
        "Trusted_Connection=yes;"
        "TrustServerCertificate=yes;";

    resultado = SQLDriverConnect(
        conexao,
        NULL,
        stringConexao,
        SQL_NTS,
        NULL,
        0,
        NULL,
        SQL_DRIVER_COMPLETE
    );

    if (SQL_SUCCEEDED(resultado)) {
        printf("\nConexao com o banco PetVida realizada com sucesso!\n");
        SQLDisconnect(conexao);
    } else {
        printf("\nErro ao conectar com o banco PetVida.\n");

        SQLCHAR mensagem[1024];
        SQLSMALLINT tamanho;

        SQLGetDiagRec(
            SQL_HANDLE_DBC,
            conexao,
            1,
            NULL,
            NULL,
            mensagem,
            sizeof(mensagem),
            &tamanho
        );

        printf("Detalhes: %s\n", mensagem);
    }

    SQLFreeHandle(SQL_HANDLE_DBC, conexao);
    SQLFreeHandle(SQL_HANDLE_ENV, ambiente);

    return 0;
}