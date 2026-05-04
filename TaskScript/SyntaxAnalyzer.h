#ifndef SYNTAXANALYZER_H
#define SYNTAXANALYZER_H

#include <QVector>
#include <QString>
#include "Token.h"
#include "ErrorManager.h"
#include "NodoAST.h"

struct TareaInfo {
    QString nombre;
    QString prioridad;
    QString responsable;
    QString fechaLimite;
};

struct ColumnaInfo {
    QString nombre;
    QVector<TareaInfo> tareas;
};

class SyntaxAnalyzer {
public:
    SyntaxAnalyzer(const QVector<Token>& listaTokens, ErrorManager* errManager);
    ~SyntaxAnalyzer();

    bool                  analizar();
    NodoAST*              obtenerAST();
    QString               obtenerNombreTablero() const;
    QVector<ColumnaInfo>  obtenerColumnas() const;
    QString               generarCodigoDOT();

private:
    QVector<Token>       tokens;
    int                  indiceActual;
    ErrorManager*        gestorErrores;
    NodoAST*             raizAST;
    QString              nombreTablero;
    QVector<ColumnaInfo> columnas;

    Token   tokenActual();
    Token   tokenAnterior();
    void    avanzar();
    bool    verificarTipo(TokenType tipo);
    bool    esFin();
    bool    coincidir(TokenType tipo, const QString& mensajeError = "");
    void    sincronizar(const QVector<TokenType>& puntosSeguros);
    QString tokenTipoANombre(TokenType tipo) const;

    void guardarTarea(const TareaInfo& tarea);

    // Una funcion por produccion de la gramatica
    NodoAST* analizarPrograma();
    NodoAST* analizarColumnas();
    NodoAST* analizarColumna();
    NodoAST* analizarTareas();
    NodoAST* analizarTarea();
    NodoAST* analizarAtributos(TareaInfo& tareaActual);
    NodoAST* analizarAtributo(TareaInfo& tareaActual);
    NodoAST* analizarPrioridad();
};

#endif // SYNTAXANALYZER_H
