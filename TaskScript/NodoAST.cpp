#include "NodoAST.h"

#include <QMap>

NodoAST::NodoAST(const QString& etq, bool terminal)
    : etiqueta(etq), tipoToken(TokenType::DESCONOCIDO), esTerminal(terminal) {}

NodoAST::NodoAST(const Token& token)
    : etiqueta(token.lexema), tipoToken(token.type), valorLexema(token.lexema), esTerminal(true) {}

NodoAST::~NodoAST() {
    for (NodoAST* hijo : hijos) {
        delete hijo;
    }
}

void NodoAST::agregarHijo(NodoAST* hijo) {
    if (hijo) {
        hijos.append(hijo);
    }
}

QString NodoAST::generarCodigoDOT() const {
    int idInicial = 0;
    QString dot = "digraph ArbolDerivacion {\n";
    dot += "    rankdir=TB;\n";
    dot += "    node [shape=box, style=filled, fontname=\"Arial\"];\n\n";
    dot += generarDOTRecursivo(idInicial);
    dot += "}\n";
    return dot;
}

QString NodoAST::generarDOTRecursivo(int& idActual) const {
    int miId = idActual++;
    QString dot;

    QString colorFondo = esTerminal ? "#D6EAF8" : "#2E75B6";
    QString colorTexto = esTerminal ? "black" : "white";

    dot += QString("    n%1 [label=\"%2\", fillcolor=\"%3\", fontcolor=\"%4\"];\n")
               .arg(miId).arg(etiqueta).arg(colorFondo).arg(colorTexto);

    for (NodoAST* hijo : hijos) {
        int idHijo = idActual;
        dot += hijo->generarDOTRecursivo(idActual);
        dot += QString("    n%1 -> n%2;\n").arg(miId).arg(idHijo);
    }

    return dot;
}