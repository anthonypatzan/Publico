#ifndef NODOAST_H
#define NODOAST_H

#include <QString>
#include <QVector>
#include "Token.h"

class NodoAST {
public:
    QString etiqueta;
    TokenType tipoToken;
    QString valorLexema;
    QVector<NodoAST*> hijos;
    bool esTerminal;

    NodoAST(const QString& etq, bool terminal = false);
    NodoAST(const Token& token);  // Constructor para nodos hoja
    ~NodoAST();

    void agregarHijo(NodoAST* hijo);
    QString generarCodigoDOT() const;

private:
    int contadorNodos;
    QString generarDOTRecursivo(int& idActual) const;
};

#endif // NODOAST_H
