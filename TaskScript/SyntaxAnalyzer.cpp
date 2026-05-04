#include "SyntaxAnalyzer.h"

SyntaxAnalyzer::SyntaxAnalyzer(const QVector<Token>& listaTokens, ErrorManager* errManager)
    : tokens(listaTokens), indiceActual(0), gestorErrores(errManager), raizAST(nullptr) {}

SyntaxAnalyzer::~SyntaxAnalyzer() {
    if (raizAST) delete raizAST;
}


Token SyntaxAnalyzer::tokenActual() {
    if (indiceActual < tokens.size())
        return tokens[indiceActual];
    return Token(TokenType::END_OF_FILE, "$", -1, -1);
}

Token SyntaxAnalyzer::tokenAnterior() {
    if (indiceActual > 0 && indiceActual <= tokens.size())
        return tokens[indiceActual - 1];
    return Token(TokenType::DESCONOCIDO, "", -1, -1);
}

void SyntaxAnalyzer::avanzar() {
    if (indiceActual < tokens.size())
        indiceActual++;
}

bool SyntaxAnalyzer::verificarTipo(TokenType tipo) {
    return tokenActual().type == tipo;
}

bool SyntaxAnalyzer::esFin() {
    return tokenActual().type == TokenType::END_OF_FILE;
}

// ---------------------------------------------------------------------------
// coincidir()
bool SyntaxAnalyzer::coincidir(TokenType tipo, const QString& mensajeError) {
    if (verificarTipo(tipo)) {
        avanzar();
        return true;
    }
    gestorErrores->agregarErrorSintacticoPersonalizado(
        tokenActual(),
        mensajeError.isEmpty()
            ? QString("Se esperaba '%1', se encontro '%2'")
                  .arg(tokenTipoANombre(tipo), tokenActual().lexema)
            : mensajeError
        );
    return false;
}

// ---------------------------------------------------------------------------
// sincronizar() — modo panico
void SyntaxAnalyzer::sincronizar(const QVector<TokenType>& puntosSeguros) {
    while (!esFin()) {
        if (puntosSeguros.contains(tokenActual().type))
            break;
        avanzar();
    }
}

QString SyntaxAnalyzer::tokenTipoANombre(TokenType tipo) const {
    switch (tipo) {
    case TokenType::TABLERO:       return "TABLERO";
    case TokenType::COLUMNA:       return "COLUMNA";
    case TokenType::TAREA:         return "tarea";
    case TokenType::PRIORIDAD:     return "prioridad";
    case TokenType::RESPONSABLE:   return "responsable";
    case TokenType::FECHA_LIMITE:  return "fecha_limite";
    case TokenType::ALTA:          return "ALTA";
    case TokenType::MEDIA:         return "MEDIA";
    case TokenType::BAJA:          return "BAJA";
    case TokenType::CADENA:        return "CADENA";
    case TokenType::FECHA:         return "FECHA";
    case TokenType::ENTERO:        return "ENTERO";
    case TokenType::LLAVE_IZQ:     return "{";
    case TokenType::LLAVE_DER:     return "}";
    case TokenType::DOS_PUNTOS:    return ":";
    case TokenType::COMA:          return ",";
    case TokenType::PUNTO_COMA:    return ";";
    case TokenType::CORCHETE_IZQ:  return "[";
    case TokenType::CORCHETE_DER:  return "]";
    case TokenType::END_OF_FILE:   return "fin de archivo";
    default:                       return "token desconocido";
    }
}

NodoAST* SyntaxAnalyzer::analizarPrograma() {
    NodoAST* nodo = new NodoAST("<programa>", false);

    // TABLERO
    if (!verificarTipo(TokenType::TABLERO)) {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            "Se esperaba 'TABLERO' al inicio del archivo. "
            "Formato correcto: TABLERO \"nombre\" { ... };"
            );
        return nodo;
    }
    nodo->agregarHijo(new NodoAST(tokenActual()));
    avanzar();

    // Nombre del tablero (CADENA)
    if (verificarTipo(TokenType::CADENA)) {
        nombreTablero = tokenActual().lexema;
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();
    } else {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            "Se esperaba el nombre del tablero entre comillas despues de 'TABLERO'"
            );
        sincronizar({TokenType::LLAVE_IZQ, TokenType::END_OF_FILE});
        if (esFin()) return nodo;
    }

    // "{" apertura del tablero
    if (!verificarTipo(TokenType::LLAVE_IZQ)) {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            QString("Se esperaba '{' para abrir el tablero, se encontro '%1'")
                .arg(tokenActual().lexema)
            );
        sincronizar({TokenType::COLUMNA, TokenType::END_OF_FILE});
        if (esFin()) return nodo;
    } else {
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();
    }

    // <columnas>
    NodoAST* columnasNodo = analizarColumnas();
    if (columnasNodo)
        nodo->agregarHijo(columnasNodo);

    // "}" cierre del tablero
    if (!verificarTipo(TokenType::LLAVE_DER)) {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            QString("Se esperaba '}' para cerrar el tablero '%1', se encontro '%2'")
                .arg(nombreTablero, tokenActual().lexema)
            );
        sincronizar({TokenType::PUNTO_COMA, TokenType::END_OF_FILE});
    } else {
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();
    }

    // ";" final del tablero
    if (!verificarTipo(TokenType::PUNTO_COMA)) {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            "Se esperaba ';' al final de la declaracion del tablero"
            );
    } else {
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();
    }

    return nodo;
}

// PRODUCCION: <columnas> ::= <columna> <columnas> | <columna>
NodoAST* SyntaxAnalyzer::analizarColumnas() {
    NodoAST* nodo = new NodoAST("<columnas>", false);

    while (!esFin() && !verificarTipo(TokenType::LLAVE_DER)) {
        if (verificarTipo(TokenType::COLUMNA)) {
            NodoAST* col = analizarColumna();
            if (col) nodo->agregarHijo(col);
        } else {
            gestorErrores->agregarErrorSintacticoPersonalizado(
                tokenActual(),
                QString("Se esperaba 'COLUMNA' o '}', se encontro '%1'")
                    .arg(tokenActual().lexema)
                );
            sincronizar({TokenType::COLUMNA, TokenType::LLAVE_DER, TokenType::END_OF_FILE});
            if (esFin()) break;
        }
    }

    if (nodo->hijos.isEmpty()) {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            "El tablero debe contener al menos una COLUMNA"
            );
    }

    return nodo;
}


NodoAST* SyntaxAnalyzer::analizarColumna() {
    NodoAST* nodo = new NodoAST("<columna>", false);
    bool columnaAgregada = false;

    // COLUMNA (ya verificado por analizarColumnas)
    nodo->agregarHijo(new NodoAST(tokenActual()));
    avanzar();

    // Nombre de la columna (CADENA)
    if (verificarTipo(TokenType::CADENA)) {
        ColumnaInfo nueva;
        nueva.nombre = tokenActual().lexema;
        columnas.append(nueva);
        columnaAgregada = true;
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();
    } else {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            "Se esperaba el nombre de la columna entre comillas despues de 'COLUMNA'"
            );
        ColumnaInfo nueva;
        nueva.nombre = QString("Columna_%1").arg(columnas.size() + 1);
        columnas.append(nueva);
        columnaAgregada = true;

        sincronizar({TokenType::LLAVE_IZQ, TokenType::COLUMNA,
                     TokenType::LLAVE_DER, TokenType::END_OF_FILE});
        if (esFin() || verificarTipo(TokenType::COLUMNA) ||
            verificarTipo(TokenType::LLAVE_DER))
            return nodo;
    }

    // "{" apertura
    if (!verificarTipo(TokenType::LLAVE_IZQ)) {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            QString("Se esperaba '{' para abrir la columna '%1', se encontro '%2'")
                .arg(columnas.last().nombre, tokenActual().lexema)
            );
        sincronizar({TokenType::TAREA, TokenType::LLAVE_DER,
                     TokenType::COLUMNA, TokenType::END_OF_FILE});
        if (esFin() || verificarTipo(TokenType::COLUMNA)) return nodo;
    } else {
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();
    }

    // <tareas>
    NodoAST* tareas = analizarTareas();
    if (tareas) nodo->agregarHijo(tareas);

    if (!verificarTipo(TokenType::LLAVE_DER)) {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            QString("Se esperaba '}' para cerrar la columna '%1', se encontro '%2'")
                .arg(columnaAgregada ? columnas.last().nombre : "?",
                     tokenActual().lexema)
            );
        // FIX: COLUMNA agregado al set — punto clave para test05
        sincronizar({TokenType::PUNTO_COMA, TokenType::COLUMNA,
                     TokenType::LLAVE_DER,  TokenType::END_OF_FILE});
    } else {
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();
    }

    // ";" al final de la columna
    if (verificarTipo(TokenType::COLUMNA) || verificarTipo(TokenType::LLAVE_DER) || esFin()) {
        // No hay ";" — reportar error pero no sincronizar, el ciclo externo reencuadra
        if (!esFin() && !verificarTipo(TokenType::LLAVE_DER)) {
            gestorErrores->agregarErrorSintacticoPersonalizado(
                tokenActual(),
                QString("Se esperaba ';' despues de cerrar la columna '%1'")
                    .arg(columnaAgregada ? columnas.last().nombre : "?")
                );
        }
    } else if (!verificarTipo(TokenType::PUNTO_COMA)) {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            QString("Se esperaba ';' despues de cerrar la columna '%1'")
                .arg(columnaAgregada ? columnas.last().nombre : "?")
            );
    } else {
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();
    }

    return nodo;
}

// ===========================================================================
// PRODUCCION: <tareas> ::= <tarea> "," <tareas> | <tarea>
NodoAST* SyntaxAnalyzer::analizarTareas() {
    NodoAST* nodo = new NodoAST("<tareas>", false);

    while (!esFin() && !verificarTipo(TokenType::LLAVE_DER)) {

        if (verificarTipo(TokenType::TAREA)) {
            NodoAST* tarea = analizarTarea();
            if (tarea) nodo->agregarHijo(tarea);

            if (verificarTipo(TokenType::COMA)) {
                nodo->agregarHijo(new NodoAST(tokenActual()));
                avanzar();
                // Coma final antes de "}" — tolerante (comun en muchos archivos)
                if (verificarTipo(TokenType::LLAVE_DER)) break;
            } else {
                if (!verificarTipo(TokenType::LLAVE_DER) && !esFin()) {
                    gestorErrores->agregarErrorSintacticoPersonalizado(
                        tokenActual(),
                        QString("Se esperaba ',' o '}' despues de la tarea, se encontro '%1'")
                            .arg(tokenActual().lexema)
                        );
                    // FIX: COLUMNA agregado — permite salir del bloque si falta "}"
                    sincronizar({TokenType::TAREA,    TokenType::LLAVE_DER,
                                 TokenType::COLUMNA,  TokenType::COMA,
                                 TokenType::END_OF_FILE});
                    if (verificarTipo(TokenType::COMA)) avanzar();
                    // Si encontramos COLUMNA, salir del bucle de tareas
                    if (verificarTipo(TokenType::COLUMNA)) break;
                } else {
                    break;
                }
            }
        } else {
            gestorErrores->agregarErrorSintacticoPersonalizado(
                tokenActual(),
                QString("Se esperaba 'tarea' o '}', se encontro '%1'")
                    .arg(tokenActual().lexema)
                );
            // FIX: COLUMNA agregado — punto de recuperacion critico para test05
            sincronizar({TokenType::TAREA,   TokenType::LLAVE_DER,
                         TokenType::COLUMNA, TokenType::END_OF_FILE});
            // Si encontramos COLUMNA, salir del bucle — la columna la maneja el nivel superior
            if (esFin() || verificarTipo(TokenType::LLAVE_DER) ||
                verificarTipo(TokenType::COLUMNA)) break;
        }
    }

    return nodo;
}

// ===========================================================================
// PRODUCCION: <tarea> ::= tarea ":" CADENA "[" <atributos> "]"
NodoAST* SyntaxAnalyzer::analizarTarea() {
    NodoAST* nodo = new NodoAST("<tarea>", false);
    TareaInfo tareaActual;

    // tarea (ya verificado)
    nodo->agregarHijo(new NodoAST(tokenActual()));
    avanzar();

    // ":"
    if (!verificarTipo(TokenType::DOS_PUNTOS)) {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            QString("Se esperaba ':' despues de 'tarea', se encontro '%1'")
                .arg(tokenActual().lexema)
            );
        sincronizar({TokenType::CADENA,      TokenType::CORCHETE_IZQ,
                     TokenType::COMA,        TokenType::LLAVE_DER,
                     TokenType::COLUMNA,     TokenType::END_OF_FILE});
        if (esFin() || verificarTipo(TokenType::COMA)   ||
            verificarTipo(TokenType::LLAVE_DER) ||
            verificarTipo(TokenType::COLUMNA)) {
            guardarTarea(tareaActual);
            return nodo;
        }
    } else {
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();
    }

    // Nombre de la tarea (CADENA)
    if (verificarTipo(TokenType::CADENA)) {
        tareaActual.nombre = tokenActual().lexema;
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();
    } else {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            QString("Se esperaba el nombre de la tarea entre comillas, se encontro '%1'")
                .arg(tokenActual().lexema)
            );
        tareaActual.nombre = QString("tarea_%1").arg(
            columnas.isEmpty() ? 0 : columnas.last().tareas.size() + 1);

        sincronizar({TokenType::CORCHETE_IZQ, TokenType::LLAVE_IZQ,
                     TokenType::COMA,         TokenType::LLAVE_DER,
                     TokenType::COLUMNA,      TokenType::END_OF_FILE});
        if (esFin() || verificarTipo(TokenType::COMA)   ||
            verificarTipo(TokenType::LLAVE_DER) ||
            verificarTipo(TokenType::COLUMNA)) {
            guardarTarea(tareaActual);
            return nodo;
        }
    }

    // "[" apertura de atributos
    bool usaLlave = verificarTipo(TokenType::LLAVE_IZQ);
    if (usaLlave) {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            "Se esperaba '[' para los atributos de la tarea, no '{'. Use corchetes [ ]"
            );
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();
    } else if (!verificarTipo(TokenType::CORCHETE_IZQ)) {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            QString("Se esperaba '[' para abrir los atributos de '%1', se encontro '%2'")
                .arg(tareaActual.nombre, tokenActual().lexema)
            );
        sincronizar({TokenType::PRIORIDAD,    TokenType::RESPONSABLE,
                     TokenType::FECHA_LIMITE, TokenType::CORCHETE_DER,
                     TokenType::COMA,         TokenType::LLAVE_DER,
                     TokenType::COLUMNA,      TokenType::END_OF_FILE});
        if (esFin() || verificarTipo(TokenType::COMA)   ||
            verificarTipo(TokenType::LLAVE_DER) ||
            verificarTipo(TokenType::COLUMNA)) {
            guardarTarea(tareaActual);
            return nodo;
        }
    } else {
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();
    }

    // <atributos>
    NodoAST* atributos = analizarAtributos(tareaActual);
    if (atributos) nodo->agregarHijo(atributos);

    // "]" o "}" cierre
    TokenType cierreEsperado = usaLlave ? TokenType::LLAVE_DER : TokenType::CORCHETE_DER;
    QString   cierreLexema   = usaLlave ? "}" : "]";

    if (!verificarTipo(cierreEsperado)) {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            QString("Se esperaba '%1' para cerrar los atributos de '%2', se encontro '%3'")
                .arg(cierreLexema, tareaActual.nombre, tokenActual().lexema)
            );
        sincronizar({TokenType::COMA,    TokenType::LLAVE_DER,
                     TokenType::COLUMNA, TokenType::END_OF_FILE});
    } else {
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();
    }

    guardarTarea(tareaActual);
    return nodo;
}

void SyntaxAnalyzer::guardarTarea(const TareaInfo& tarea) {
    if (!columnas.isEmpty() && !tarea.nombre.isEmpty())
        columnas.last().tareas.append(tarea);
}

// PRODUCCION: <atributos> ::= <atributo> "," <atributos> | <atributo>
NodoAST* SyntaxAnalyzer::analizarAtributos(TareaInfo& tareaActual) {
    NodoAST* nodo = new NodoAST("<atributos>", false);

    while (!esFin() &&
           !verificarTipo(TokenType::CORCHETE_DER) &&
           !verificarTipo(TokenType::LLAVE_DER)) {

        if (verificarTipo(TokenType::PRIORIDAD) ||
            verificarTipo(TokenType::RESPONSABLE) ||
            verificarTipo(TokenType::FECHA_LIMITE)) {

            NodoAST* atrib = analizarAtributo(tareaActual);
            if (atrib) nodo->agregarHijo(atrib);

            if (verificarTipo(TokenType::COMA)) {
                nodo->agregarHijo(new NodoAST(tokenActual()));
                avanzar();
                // Coma final tolerante
                if (verificarTipo(TokenType::CORCHETE_DER) ||
                    verificarTipo(TokenType::LLAVE_DER))
                    break;
            } else {
                if (!verificarTipo(TokenType::CORCHETE_DER) &&
                    !verificarTipo(TokenType::LLAVE_DER) && !esFin()) {
                    gestorErrores->agregarErrorSintacticoPersonalizado(
                        tokenActual(),
                        QString("Se esperaba ',' o ']' entre atributos, se encontro '%1'")
                            .arg(tokenActual().lexema)
                        );
                    sincronizar({TokenType::PRIORIDAD,    TokenType::RESPONSABLE,
                                 TokenType::FECHA_LIMITE, TokenType::CORCHETE_DER,
                                 TokenType::LLAVE_DER,    TokenType::COMA,
                                 TokenType::END_OF_FILE});
                    if (verificarTipo(TokenType::COMA)) avanzar();
                } else {
                    break;
                }
            }
        } else {
            gestorErrores->agregarErrorSintacticoPersonalizado(
                tokenActual(),
                QString("Atributo no reconocido '%1'. "
                        "Los atributos validos son: prioridad, responsable, fecha_limite")
                    .arg(tokenActual().lexema)
                );
            sincronizar({TokenType::PRIORIDAD,    TokenType::RESPONSABLE,
                         TokenType::FECHA_LIMITE, TokenType::CORCHETE_DER,
                         TokenType::LLAVE_DER,    TokenType::COMA,
                         TokenType::END_OF_FILE});
            if (verificarTipo(TokenType::COMA)) avanzar();
            if (esFin() || verificarTipo(TokenType::CORCHETE_DER) ||
                verificarTipo(TokenType::LLAVE_DER)) break;
        }
    }

    return nodo;
}


NodoAST* SyntaxAnalyzer::analizarAtributo(TareaInfo& tareaActual) {
    NodoAST* nodo = new NodoAST("<atributo>", false);

    if (verificarTipo(TokenType::PRIORIDAD)) {
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();

        if (!verificarTipo(TokenType::DOS_PUNTOS)) {
            gestorErrores->agregarErrorSintacticoPersonalizado(
                tokenActual(),
                QString("Se esperaba ':' despues de 'prioridad', se encontro '%1'")
                    .arg(tokenActual().lexema)
                );
            sincronizar({TokenType::ALTA,  TokenType::MEDIA, TokenType::BAJA,
                         TokenType::COMA,  TokenType::CORCHETE_DER,
                         TokenType::LLAVE_DER, TokenType::END_OF_FILE});
        } else {
            nodo->agregarHijo(new NodoAST(tokenActual()));
            avanzar();
        }

        NodoAST* p = analizarPrioridad();
        if (p) {
            nodo->agregarHijo(p);
            if (!p->hijos.isEmpty())
                tareaActual.prioridad = p->hijos.first()->valorLexema;
        }
    }
    else if (verificarTipo(TokenType::RESPONSABLE)) {
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();

        if (!verificarTipo(TokenType::DOS_PUNTOS)) {
            gestorErrores->agregarErrorSintacticoPersonalizado(
                tokenActual(),
                QString("Se esperaba ':' despues de 'responsable', se encontro '%1'")
                    .arg(tokenActual().lexema)
                );
            sincronizar({TokenType::CADENA, TokenType::COMA,
                         TokenType::CORCHETE_DER, TokenType::LLAVE_DER,
                         TokenType::END_OF_FILE});
        } else {
            nodo->agregarHijo(new NodoAST(tokenActual()));
            avanzar();
        }

        if (verificarTipo(TokenType::CADENA)) {
            tareaActual.responsable = tokenActual().lexema;
            nodo->agregarHijo(new NodoAST(tokenActual()));
            avanzar();
        } else {
            gestorErrores->agregarErrorSintacticoPersonalizado(
                tokenActual(),
                QString("Se esperaba el nombre del responsable entre comillas, "
                        "se encontro '%1'").arg(tokenActual().lexema)
                );
            sincronizar({TokenType::COMA, TokenType::CORCHETE_DER,
                         TokenType::LLAVE_DER, TokenType::END_OF_FILE});
        }
    }
    else if (verificarTipo(TokenType::FECHA_LIMITE)) {
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();

        if (!verificarTipo(TokenType::DOS_PUNTOS)) {
            gestorErrores->agregarErrorSintacticoPersonalizado(
                tokenActual(),
                QString("Se esperaba ':' despues de 'fecha_limite', se encontro '%1'")
                    .arg(tokenActual().lexema)
                );
            sincronizar({TokenType::FECHA, TokenType::COMA,
                         TokenType::CORCHETE_DER, TokenType::LLAVE_DER,
                         TokenType::END_OF_FILE});
        } else {
            nodo->agregarHijo(new NodoAST(tokenActual()));
            avanzar();
        }

        if (verificarTipo(TokenType::FECHA)) {
            tareaActual.fechaLimite = tokenActual().lexema;
            nodo->agregarHijo(new NodoAST(tokenActual()));
            avanzar();
        } else {
            gestorErrores->agregarErrorSintacticoPersonalizado(
                tokenActual(),
                QString("Se esperaba una fecha en formato AAAA-MM-DD, "
                        "se encontro '%1'").arg(tokenActual().lexema)
                );
            sincronizar({TokenType::COMA, TokenType::CORCHETE_DER,
                         TokenType::LLAVE_DER, TokenType::END_OF_FILE});
        }
    }

    return nodo;
}

// PRODUCCION: <prioridad> ::= ALTA | MEDIA | BAJA
NodoAST* SyntaxAnalyzer::analizarPrioridad() {
    NodoAST* nodo = new NodoAST("<prioridad>", false);

    if (verificarTipo(TokenType::ALTA) ||
        verificarTipo(TokenType::MEDIA) ||
        verificarTipo(TokenType::BAJA)) {
        nodo->agregarHijo(new NodoAST(tokenActual()));
        avanzar();
    } else {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            QString("Se esperaba ALTA, MEDIA o BAJA como valor de prioridad, "
                    "se encontro '%1'").arg(tokenActual().lexema)
            );
        sincronizar({TokenType::COMA, TokenType::CORCHETE_DER,
                     TokenType::LLAVE_DER, TokenType::END_OF_FILE});
    }

    return nodo;
}

// Punto de entrada publico
bool SyntaxAnalyzer::analizar() {
    columnas.clear();
    nombreTablero.clear();

    if (tokens.isEmpty()) {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            Token(TokenType::END_OF_FILE, "$", 1, 1),
            "El archivo esta vacio. No hay nada que analizar."
            );
        return false;
    }

    raizAST = analizarPrograma();

    if (!esFin()) {
        gestorErrores->agregarErrorSintacticoPersonalizado(
            tokenActual(),
            QString("Tokens inesperados despues del fin del programa: '%1'")
                .arg(tokenActual().lexema)
            );
    }
    return !gestorErrores->hayErrores();
}

NodoAST* SyntaxAnalyzer::obtenerAST() { return raizAST; }
QString SyntaxAnalyzer::obtenerNombreTablero() const { return nombreTablero; }
QVector<ColumnaInfo> SyntaxAnalyzer::obtenerColumnas() const  { return columnas; }

QString SyntaxAnalyzer::generarCodigoDOT() {
    if (raizAST) return raizAST->generarCodigoDOT();
    return "";
}
