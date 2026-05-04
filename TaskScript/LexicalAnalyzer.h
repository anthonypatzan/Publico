#ifndef LEXICALANALYZER_H
#define LEXICALANALYZER_H

#include <QString>
#include <QVector>
#include <QMap>
#include "Token.h"
#include "ErrorManager.h"

class LexicalAnalyzer {
private:
    QString entrada;
    int posicion;
    int lineaActual;
    int columnaActual;
    ErrorManager* gestorErrores;

    // Helpers del AFD
    QChar caracterActual();
    void  avanzar();
    void  saltarEspaciosBlancos();
    bool  esLetra(QChar c);
    bool  esDigito(QChar c);
    bool  esAlfanumerico(QChar c);

    // Validación manual de fecha AAAA-MM-DD
    bool  esFechaValida(const QString& texto);

    // Subestados del AFD
    Token analizarIdentificadorOPalabraReservada();
    Token analizarFechaONumero();   // decide entre FECHA y ENTERO
    Token analizarNumero();
    Token analizarCadena();

public:
    LexicalAnalyzer(const QString& fuente, ErrorManager* errManager);

    Token           siguienteToken();
    QVector<Token>  analizarTodo();
};

#endif // LEXICALANALYZER_H
