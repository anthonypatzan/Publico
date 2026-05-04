#ifndef REPORTGENERATOR_H
#define REPORTGENERATOR_H

#include <QString>
#include <QVector>
#include <QMap>
#include <QDir>
#include "Token.h"
#include "ErrorManager.h"
#include "SyntaxAnalyzer.h"

class ReportGenerator {
private:
    QVector<Token>       tokens;
    QVector<ColumnaInfo> columnas;
    QString              nombreTablero;
    ErrorManager*        gestorErrores;

    void    crearDirectorioSalida();
    void    crearDirectorioKanban();
    QString obtenerColorPrioridad(const QString& prioridad);

public:
    ReportGenerator(ErrorManager* errManager);

    void establecerDatos(const QString& nombreTab,
                         const QVector<ColumnaInfo>& cols,
                         const QVector<Token>& toks);

    // Reporte 1 — Tablero Kanban visual
    void generarReporteKanban();

    // Reporte 2 — Carga por Responsable
    void generarReporteCargaResponsable();

    // Reporte 3 — Tabla de Tokens (nuevo)
    void generarReporteTokens();

    // Reporte de errores (léxicos y sintácticos)
    void generarReporteErrores();

    // Árbol de derivación en formato Graphviz DOT
    void generarArbolDerivacionDOT(const QString& codigoDOT);

    // Genera los tres reportes HTML + errores en una sola llamada
    void generarTodosLosReportes();

    bool hayDatosParaReportes() const;
};


#endif // REPORTGENERATOR_H
