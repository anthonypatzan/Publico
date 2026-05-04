#include "ErrorManager.h"

ErrorManager::ErrorManager() : contadorErrores(0) {}

void ErrorManager::agregarErrorLexico(const QString& lexema, int linea, int columna, const QString& descripcion) {
    contadorErrores++;
    RegistroError error;
    error.numero = contadorErrores;
    error.lexemaToken = lexema;
    error.tipo = TipoError::LEXICO;
    error.descripcion = descripcion;
    error.linea = linea;
    error.columna = columna;
    error.gravedad = "ERROR";
    listaErrores.append(error);
}

void ErrorManager::agregarErrorSintactico(const Token& tokenEncontrado, const QString& tokenEsperado) {
    contadorErrores++;
    RegistroError error;
    error.numero = contadorErrores;
    error.lexemaToken = tokenEncontrado.lexema;
    error.tipo = TipoError::SINTACTICO;
    error.descripcion = QString("Se esperaba '%1', se encontró '%2'")
                            .arg(tokenEsperado, tokenEncontrado.lexema);
    error.linea = tokenEncontrado.linea;
    error.columna = tokenEncontrado.columna;
    error.gravedad = "ERROR";
    listaErrores.append(error);
}

void ErrorManager::agregarErrorSintacticoPersonalizado(const Token& token, const QString& mensaje) {
    contadorErrores++;
    RegistroError error;
    error.numero = contadorErrores;
    error.lexemaToken = token.lexema;
    error.tipo = TipoError::SINTACTICO;
    error.descripcion = mensaje;
    error.linea = token.linea;
    error.columna = token.columna;
    error.gravedad = "CRITICO";
    listaErrores.append(error);
}

bool ErrorManager::hayErrores() const {
    return !listaErrores.isEmpty();
}

void ErrorManager::limpiarErrores() {
    listaErrores.clear();
    contadorErrores = 0;
}

QVector<RegistroError> ErrorManager::obtenerErrores() const {
    return listaErrores;
}

QString ErrorManager::generarTablaErroresHTML() const {
    QString html;
    html += "<!DOCTYPE html><html><head><meta charset='UTF-8'><title>Reporte de Errores</title>";
    html += "<style>body{font-family:Arial;margin:20px;} table{border-collapse:collapse;width:100%;}";
    html += "th{background:#2E75B6;color:white;padding:10px;} td{border:1px solid #ddd;padding:8px;}";
    html += "tr:nth-child(even){background:#f2f2f2;}</style></head><body>";
    html += "<h1>Tabla de Errores Léxicos y Sintácticos</h1>";
    html += "<table><tr><th>No.</th><th>Lexema</th><th>Tipo</th><th>Descripción</th><th>Línea</th><th>Col</th><th>Gravedad</th></tr>";

    for (const auto& err : listaErrores) {
        html += QString("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4</td><td>%5</td><td>%6</td><td>%7</td></tr>")
        .arg(err.numero)
            .arg(err.lexemaToken)
            .arg(err.tipo == TipoError::LEXICO ? "Léxico" : "Sintáctico")
            .arg(err.descripcion)
            .arg(err.linea)
            .arg(err.columna)
            .arg(err.gravedad);
    }

    html += "</table></body></html>";
    return html;
}