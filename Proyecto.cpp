#include <iostream>
#include <string>
#include <vector>
#include <windows.h> // Necesario para SQL
#include <sqltypes.h>
#include <sql.h>
#include <sqlext.h>

using namespace std;

// =========================================================
// 1. CLASE HELPER PARA LA CONEXIÓN (El Puente)
// =========================================================
class ConexionBD {
private:
    SQLHENV hEnv;
    SQLHDBC hDbc;
    SQLHSTMT hStmt;
    SQLRETURN retCode;

public:
    ConexionBD() {
        // 1. Asignar entorno
        SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &hEnv);
        SQLSetEnvAttr(hEnv, SQL_ATTR_ODBC_VERSION, (void*)SQL_OV_ODBC3, 0);
        // 2. Asignar conexión
        SQLAllocHandle(SQL_HANDLE_DBC, hEnv, &hDbc);
    }

    bool conectar() {
        // CADENA DE CONEXIÓN: Ajusta 'localhost' si tu server tiene otro nombre
        // Driver={SQL Server} es el estándar.
        // Trusted_Connection=yes usa tu usuario de Windows (no pide pass).
        SQLCHAR* connStr = (SQLCHAR*)"Driver={SQL Server};Server=localhost;Database=BibliotecaVirtual_DB;Trusted_Connection=yes;";

        retCode = SQLDriverConnect(hDbc, NULL, connStr, SQL_NTS, NULL, 0, NULL, SQL_DRIVER_NOPROMPT);

        if (SQL_SUCCEEDED(retCode)) {
            cout << ">> [BD] Conectado exitosamente a SQL Server.\n";
            return true;
        }
        else {
            cout << "!! [BD] Error al conectar. Verifica que SQL Server este corriendo.\n";
            return false;
        }
    }

    // Función genérica para ejecutar INSERT, UPDATE, DELETE
    void ejecutarSQL(string query) {
        SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);
        retCode = SQLExecDirect(hStmt, (SQLCHAR*)query.c_str(), SQL_NTS);

        if (SQL_SUCCEEDED(retCode)) {
            cout << ">> [BD] Operacion registrada en base de datos.\n";
        }
        else {
            cout << "!! [BD] Error al ejecutar SQL.\n";
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    }

    // Función específica para LEER (SELECT)
    void mostrarLibros() {
        SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);
        // Seleccionamos ISBN y TITULO de tu tabla real
        SQLExecDirect(hStmt, (SQLCHAR*)"SELECT isbn, titulo FROM LIBRO_METADATA", SQL_NTS);

        char isbn[20];
        char titulo[150];
        SQLLEN indicator;

        cout << "\n--- CATALOGO DESDE SQL SERVER ---\n";
        // Ciclo while que lee fila por fila desde la BD
        while (SQLFetch(hStmt) == SQL_SUCCESS) {
            SQLGetData(hStmt, 1, SQL_C_CHAR, isbn, sizeof(isbn), &indicator);
            SQLGetData(hStmt, 2, SQL_C_CHAR, titulo, sizeof(titulo), &indicator);
            cout << "ISBN: " << isbn << " | Titulo: " << titulo << endl;
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    }

    ~ConexionBD() {
        SQLDisconnect(hDbc);
        SQLFreeHandle(SQL_HANDLE_DBC, hDbc);
        SQLFreeHandle(SQL_HANDLE_ENV, hEnv);
    }
};

// =========================================================
// 2. CLASE BIBLIOTECA (Modificada para usar ConexionBD)
// =========================================================
class Biblioteca {
private:
    ConexionBD db; // La biblioteca ahora tiene un "brazo" hacia la BD

public:
    Biblioteca() {
        if (!db.conectar()) {
            exit(1); // Si no hay base de datos, cerramos el programa
        }
    }

    // AHORA: Agrega el libro enviando un INSERT a SQL
    void agregarLibro(string titulo, string isbn, int idAutor, int idEditorial) {
        // Construimos la query SQL (Cuidado con las comillas simples)
        // INSERT INTO LIBRO_METADATA (isbn, titulo, id_autor, id_editorial) VALUES ...
        string query = "INSERT INTO LIBRO_METADATA (isbn, titulo, id_autor, id_editorial) VALUES ('"
            + isbn + "', '" + titulo + "', " + to_string(idAutor) + ", " + to_string(idEditorial) + ")";

        db.ejecutarSQL(query);
    }

    // AHORA: Lee los libros haciendo un SELECT
    void mostrarCatalogo() {
        db.mostrarLibros();
    }
};

// =========================================================
// MAIN
// =========================================================
int main() {
    cout << "INICIANDO SISTEMA BIBLIOTECA VIRTUAL...\n";
    Biblioteca miBiblio;

    int opcion;
    do {
        cout << "\n1. Agregar Libro (Guarda en SQL)\n";
        cout << "2. Ver Catalogo (Lee de SQL)\n";
        cout << "0. Salir\n";
        cout << "Opcion: ";
        cin >> opcion;

        if (opcion == 1) {
            string t, i;
            int a, e;
            cin.ignore();
            cout << "Titulo: "; getline(cin, t);
            cout << "ISBN: "; getline(cin, i);
            // Nota: Pedimos IDs porque en 3NF necesitamos que existan en las tablas maestras
            cout << "ID Autor (debe existir en BD): "; cin >> a;
            cout << "ID Editorial (debe existir en BD): "; cin >> e;

            miBiblio.agregarLibro(t, i, a, e);

        }
        else if (opcion == 2) {
            miBiblio.mostrarCatalogo();
        }

    } while (opcion != 0);

    return 0;
}