#ifndef TOKEN_H
#define TOKEN_H

#include <QString>

enum class TokenType {

    TABLERO, COLUMNA, TAREA, PRIORIDAD, RESPONSABLE, FECHA_LIMITE,
    // Valores de prioridad
    ALTA, MEDIA, BAJA,
    // Literales
    CADENA, FECHA, ENTERO,
    // Delimitadores
    LLAVE_IZQ, LLAVE_DER, DOS_PUNTOS, COMA, PUNTO_COMA, CORCHETE_IZQ, CORCHETE_DER,
    // Especiales
    END_OF_FILE, DESCONOCIDO
};

class Token {
public:
    TokenType type;
    QString lexema;
    int linea;
    int columna;

    Token(TokenType t, const QString& lex, int lin, int col);

    QString tipoToString() const;
    QString toString() const;
};

#endif // TOKEN_H
