#include "LexicalAnalyzer.h"

LexicalAnalyzer::LexicalAnalyzer(const QString& fuente, ErrorManager* errManager)
    : entrada(fuente), posicion(0), lineaActual(1), columnaActual(1), gestorErrores(errManager) {}

QChar LexicalAnalyzer::caracterActual() {
    if (posicion < entrada.length()) return entrada[posicion];
    return '\0';
}

void LexicalAnalyzer::avanzar() {
    if (posicion < entrada.length()) {
        if (entrada[posicion] == '\n') {
            lineaActual++;
            columnaActual = 1;
        } else {
            columnaActual++;
        }
        posicion++;
    }
}

void LexicalAnalyzer::saltarEspaciosBlancos() {
    while (!caracterActual().isNull() && caracterActual().isSpace()) {
        avanzar();
    }
}

// ---------------------------------------------------------------------------
bool LexicalAnalyzer::esLetra(QChar c) {
    return c.isLetter();
}

bool LexicalAnalyzer::esDigito(QChar c) {
    return c >= '0' && c <= '9';
}

bool LexicalAnalyzer::esAlfanumerico(QChar c) {
    return esLetra(c) || esDigito(c) || c == '_';
}


bool LexicalAnalyzer::esFechaValida(const QString& texto) {
    if (texto.length() != 10) return false;
    if (texto[4] != '-' || texto[7] != '-') return false;

    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (!esDigito(texto[i])) return false;
    }

    int anio = texto.mid(0, 4).toInt();
    int mes  = texto.mid(5, 2).toInt();
    int dia  = texto.mid(8, 2).toInt();

    if (anio < 1)            return false;
    if (mes  < 1 || mes > 12) return false;
    if (dia  < 1 || dia > 31) return false;

    return true;
}

// Estado inicial: decide el camino segun el primer caracter
// ---------------------------------------------------------------------------
Token LexicalAnalyzer::siguienteToken() {
    saltarEspaciosBlancos();

    if (caracterActual().isNull()) {
        return Token(TokenType::END_OF_FILE, "$", lineaActual, columnaActual);
    }

    int lineaInicio   = lineaActual;
    int columnaInicio = columnaActual;
    QChar c = caracterActual();

    // Estado: letra (incluyendo acentos via isLetter) --identificador o palabra reservada
    if (esLetra(c)) {
        return analizarIdentificadorOPalabraReservada();
    }

    // Estado: digito → intentar fecha AAAA-MM-DD primero
    if (esDigito(c)) {
        return analizarFechaONumero();
    }

    // Estado: comilla doble → cadena literal
    if (c == '"') {
        return analizarCadena();
    }

    // Estado: delimitadores de un solo caracter
    QString lexema(1, c);
    TokenType tipo;

    switch (c.toLatin1()) {
    case '{': tipo = TokenType::LLAVE_IZQ;    break;
    case '}': tipo = TokenType::LLAVE_DER;    break;
    case ':': tipo = TokenType::DOS_PUNTOS;   break;
    case ',': tipo = TokenType::COMA;         break;
    case ';': tipo = TokenType::PUNTO_COMA;   break;
    case '[': tipo = TokenType::CORCHETE_IZQ; break;
    case ']': tipo = TokenType::CORCHETE_DER; break;
    default:
        gestorErrores->agregarErrorLexico(
            lexema, lineaInicio, columnaInicio,
            QString("Caracter no reconocido '%1' (codigo Unicode: %2)")
                .arg(c).arg(c.unicode())
            );
        avanzar();
        return Token(TokenType::DESCONOCIDO, lexema, lineaInicio, columnaInicio);
    }

    avanzar();
    return Token(tipo, lexema, lineaInicio, columnaInicio);
}

Token LexicalAnalyzer::analizarIdentificadorOPalabraReservada() {
    int lineaInicio   = lineaActual;
    int columnaInicio = columnaActual;
    QString lexema;

    while (!caracterActual().isNull() && esAlfanumerico(caracterActual())) {
        lexema += caracterActual();
        avanzar();
    }

    // Tabla de palabras reservadas del lenguaje TaskScript
    static QMap<QString, TokenType> palabrasReservadas = {
        {"TABLERO",      TokenType::TABLERO},
        {"COLUMNA",      TokenType::COLUMNA},
        {"tarea",        TokenType::TAREA},
        {"prioridad",    TokenType::PRIORIDAD},
        {"responsable",  TokenType::RESPONSABLE},
        {"fecha_limite", TokenType::FECHA_LIMITE},
        {"ALTA",         TokenType::ALTA},
        {"MEDIA",        TokenType::MEDIA},
        {"BAJA",         TokenType::BAJA}
    };

    if (palabrasReservadas.contains(lexema)) {
        return Token(palabrasReservadas[lexema], lexema, lineaInicio, columnaInicio);
    }

    // Cualquier identificador que no sea palabra reservada se trata como CADENA
    return Token(TokenType::CADENA, lexema, lineaInicio, columnaInicio);
}

// ---------------------------------------------------------------------------
// Subestado: fecha AAAA-MM-DD o numero entero
Token LexicalAnalyzer::analizarFechaONumero() {
    int lineaInicio   = lineaActual;
    int columnaInicio = columnaActual;

    int posTemp = posicion;
    QString buffer;

    while (posTemp < entrada.length() &&
           (esDigito(entrada[posTemp]) || entrada[posTemp] == '-')) {
        buffer += entrada[posTemp];
        posTemp++;
    }

    if (esFechaValida(buffer)) {
        for (int i = 0; i < 10; i++) avanzar();
        return Token(TokenType::FECHA, buffer, lineaInicio, columnaInicio);
    }

    return analizarNumero();
}

// Subestado: numero entero positivo
// ---------------------------------------------------------------------------
Token LexicalAnalyzer::analizarNumero() {
    int lineaInicio   = lineaActual;
    int columnaInicio = columnaActual;
    QString lexema;

    while (!caracterActual().isNull() && esDigito(caracterActual())) {
        lexema += caracterActual();
        avanzar();
    }

    return Token(TokenType::ENTERO, lexema, lineaInicio, columnaInicio);
}

// ---------------------------------------------------------------------------
// Subestado: cadena literal entre comillas dobles
Token LexicalAnalyzer::analizarCadena() {
    int lineaInicio   = lineaActual;
    int columnaInicio = columnaActual;
    QString lexema;

    avanzar(); // consumir '"' de apertura

    while (!caracterActual().isNull() && caracterActual() != '"') {
        if (caracterActual() == '\n') {
            gestorErrores->agregarErrorLexico(
                "\"" + lexema, lineaInicio, columnaInicio,
                "Cadena no cerrada antes del fin de linea"
                );
            return Token(TokenType::DESCONOCIDO, lexema, lineaInicio, columnaInicio);
        }
        lexema += caracterActual();
        avanzar();
    }

    if (caracterActual() == '"') {
        avanzar(); // consumir '"' de cierre
        return Token(TokenType::CADENA, lexema, lineaInicio, columnaInicio);
    }

    // Fin de archivo sin cerrar la cadena
    gestorErrores->agregarErrorLexico(
        "\"" + lexema, lineaInicio, columnaInicio,
        "Cadena no cerrada al llegar al fin del archivo"
        );
    return Token(TokenType::DESCONOCIDO, lexema, lineaInicio, columnaInicio);
}

// Tokenizar todo el archivo y devolver el vector de tokens
// ---------------------------------------------------------------------------
QVector<Token> LexicalAnalyzer::analizarTodo() {
    QVector<Token> tokens;
    Token tok = siguienteToken();

    while (tok.type != TokenType::END_OF_FILE) {
        tokens.append(tok);
        tok = siguienteToken();
    }

    return tokens;
}