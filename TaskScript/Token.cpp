#include "Token.h"
#include <QMap>

Token::Token(TokenType t, const QString& lex, int lin, int col)
    : type(t), lexema(lex), linea(lin), columna(col) {}

QString Token::tipoToString() const {
    static QMap<TokenType, QString> mapaTipos = {
        {TokenType::TABLERO, "TABLERO"},
        {TokenType::COLUMNA, "COLUMNA"},
        {TokenType::TAREA, "tarea"},
        {TokenType::PRIORIDAD, "prioridad"},
        {TokenType::RESPONSABLE, "responsable"},
        {TokenType::FECHA_LIMITE, "fecha_limite"},
        {TokenType::ALTA, "ALTA"},
        {TokenType::MEDIA, "MEDIA"},
        {TokenType::BAJA, "BAJA"},
        {TokenType::CADENA, "CADENA"},
        {TokenType::FECHA, "FECHA"},
        {TokenType::ENTERO, "ENTERO"},
        {TokenType::LLAVE_IZQ, "{"},
        {TokenType::LLAVE_DER, "}"},
        {TokenType::DOS_PUNTOS, ":"},
        {TokenType::COMA, ","},
        {TokenType::PUNTO_COMA, ";"},
        {TokenType::CORCHETE_IZQ, "["},
        {TokenType::CORCHETE_DER, "]"},
        {TokenType::END_OF_FILE, "EOF"},
        {TokenType::DESCONOCIDO, "DESCONOCIDO"}
    };
    return mapaTipos.value(type, "INDEFINIDO");
}

QString Token::toString() const {
    return QString("Token(%1, '%2', Ln %3, Col %4)")
    .arg(tipoToString(), lexema, QString::number(linea), QString::number(columna));
}
