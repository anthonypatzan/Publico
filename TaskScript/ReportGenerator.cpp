#include "ReportGenerator.h"
#include <QFile>
#include <QTextStream>
#include <QCoreApplication>

ReportGenerator::ReportGenerator(ErrorManager* errManager)
    : gestorErrores(errManager) {
    crearDirectorioSalida();
    crearDirectorioKanban();
}

void ReportGenerator::crearDirectorioSalida() {
    QDir dir;
    if (!dir.exists("salidaHTML")) {
        dir.mkpath("salidaHTML");
    }
}

void ReportGenerator::crearDirectorioKanban() {
    QDir dir;
    if (!dir.exists("Kanban")) {
        dir.mkpath("Kanban");
    }
}

bool ReportGenerator::hayDatosParaReportes() const {
    return !columnas.isEmpty() && !nombreTablero.isEmpty();
}

void ReportGenerator::establecerDatos(const QString& nombreTab,
                                      const QVector<ColumnaInfo>& cols,
                                      const QVector<Token>& toks) {
    nombreTablero = nombreTab;
    columnas      = cols;
    tokens        = toks;
}

QString ReportGenerator::obtenerColorPrioridad(const QString& prioridad) {
    if (prioridad == "ALTA")  return "#E74C3C";
    if (prioridad == "MEDIA") return "#F1C40F";
    if (prioridad == "BAJA")  return "#2ECC71";
    return "#95A5A6";
}

// =============================================================================
// REPORTE 1 — Tablero Kanban visual
void ReportGenerator::generarReporteKanban() {
    if (!hayDatosParaReportes()) return;

    QString html;
    html += "<!DOCTYPE html><html><head><meta charset='UTF-8'>";
    html += "<title>Tablero Kanban - " + nombreTablero + "</title>";
    html += "<style>";
    html += "body{font-family:'Segoe UI',Arial,sans-serif;margin:0;padding:20px;background:#F0F2F5;}";
    html += "h1{color:#2C3E50;text-align:center;margin-bottom:24px;}";
    html += ".tablero-kanban{display:flex;gap:20px;overflow-x:auto;padding:10px 0 20px;}";
    html += ".columna{background:#EBECF0;border-radius:8px;min-width:280px;max-width:280px;padding:10px;}";
    html += ".columna h3{padding:8px 10px;margin:0 0 10px 0;color:#172B4D;"
            "border-bottom:2px solid #DFE1E6;font-size:15px;}";
    html += ".tarjeta{background:white;border-radius:6px;padding:12px;margin:8px 0;"
            "box-shadow:0 1px 3px rgba(0,0,0,0.12);}";
    html += ".tarjeta h4{margin:0 0 8px 0;color:#172B4D;font-size:14px;}";
    html += ".prioridad-badge{padding:3px 10px;border-radius:12px;color:white;"
            "font-size:12px;font-weight:bold;display:inline-block;margin-bottom:6px;}";
    html += ".info-tarjeta{margin:4px 0;font-size:12px;color:#5E6C84;}";
    html += ".info-tarjeta span{font-weight:600;color:#344563;}";
    html += ".conteo{font-size:12px;color:#5E6C84;font-weight:normal;margin-left:4px;}";
    html += "</style></head><body>";

    html += "<h1>Tablero: " + nombreTablero + "</h1>";
    html += "<div class='tablero-kanban'>";

    for (const auto& col : columnas) {
        html += "<div class='columna'>";
        html += "<h3>" + col.nombre
                + " <span class='conteo'>(" + QString::number(col.tareas.size()) + ")</span></h3>";

        for (const auto& tarea : col.tareas) {
            html += "<div class='tarjeta'>";
            html += "<h4>" + tarea.nombre + "</h4>";

            QString colorPrioridad = obtenerColorPrioridad(tarea.prioridad);
            html += "<span class='prioridad-badge' style='background:" + colorPrioridad + ";'>"
                    + tarea.prioridad + "</span>";

            html += "<div class='info-tarjeta'><span>Responsable:</span> " + tarea.responsable + "</div>";
            html += "<div class='info-tarjeta'><span>Fecha límite:</span> " + tarea.fechaLimite + "</div>";
            html += "</div>";
        }

        html += "</div>";
    }

    html += "</div></body></html>";

    QFile file("Kanban/reporte_kanban.html");
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        stream << html;
        file.close();
    }
}

// =============================================================================
// REPORTE 2 — Carga por Responsable
void ReportGenerator::generarReporteCargaResponsable() {
    if (!hayDatosParaReportes()) return;

    // Acumular datos
    QMap<QString, QMap<QString, int>> cargaPorResponsable;
    int totalTareas = 0;

    for (const auto& col : columnas) {
        for (const auto& tarea : col.tareas) {
            cargaPorResponsable[tarea.responsable][tarea.prioridad]++;
            totalTareas++;
        }
    }

    QString html;
    html += "<!DOCTYPE html><html><head><meta charset='UTF-8'>";
    html += "<title>Carga por Responsable - " + nombreTablero + "</title>";
    html += "<style>";
    html += "body{font-family:'Segoe UI',Arial,sans-serif;margin:0;padding:24px;background:#F4F6F9;}";
    html += "h1{color:#2C3E50;margin-bottom:6px;}";
    html += ".subtitulo{color:#7F8C8D;margin-bottom:20px;font-size:14px;}";
    html += "table{width:100%;border-collapse:collapse;background:white;"
            "box-shadow:0 2px 6px rgba(0,0,0,0.1);border-radius:8px;overflow:hidden;}";
    html += "th{background:#2E75B6;color:white;padding:12px 14px;text-align:left;font-size:13px;}";
    html += "td{padding:11px 14px;border-bottom:1px solid #ECF0F1;font-size:13px;}";
    html += "tr:last-child td{border-bottom:none;}";
    html += "tr:hover td{background:#F8FAFC;}";
    html += ".barra-contenedor{background:#ECF0F1;border-radius:20px;height:20px;"
            "overflow:hidden;min-width:120px;}";
    html += ".barra-progreso{height:100%;background:#2E75B6;border-radius:20px;"
            "display:flex;align-items:center;justify-content:flex-end;padding-right:6px;"
            "color:white;font-size:11px;font-weight:bold;white-space:nowrap;}";
    html += ".badge{padding:2px 9px;border-radius:10px;color:white;font-size:12px;"
            "font-weight:bold;display:inline-block;}";
    html += ".alta {background:#E74C3C;}";
    html += ".media{background:#E6A817;color:#333;}";
    html += ".baja {background:#27AE60;}";
    html += ".total-row{background:#F0F4F8;font-weight:bold;}";
    html += "</style></head><body>";

    html += "<h1>Carga de Trabajo por Responsable</h1>";
    html += "<p class='subtitulo'>Tablero: " + nombreTablero
            + " &nbsp;|&nbsp; Total de tareas: <strong>" + QString::number(totalTareas) + "</strong></p>";

    html += "<table>";
    html += "<tr><th>Responsable</th><th>Total</th>"
            "<th>Alta</th><th>Media</th><th>Baja</th><th>Distribución</th></tr>";

    for (auto it = cargaPorResponsable.begin(); it != cargaPorResponsable.end(); ++it) {
        QString responsable = it.key();
        int alta   = it.value()["ALTA"];
        int media  = it.value()["MEDIA"];
        int baja   = it.value()["BAJA"];
        int total  = alta + media + baja;
        double pct = (totalTareas > 0) ? (total * 100.0 / totalTareas) : 0.0;

        html += "<tr>";
        html += "<td><strong>" + responsable + "</strong></td>";
        html += "<td>" + QString::number(total) + "</td>";
        html += "<td><span class='badge alta'>"  + QString::number(alta)  + "</span></td>";
        html += "<td><span class='badge media'>" + QString::number(media) + "</span></td>";
        html += "<td><span class='badge baja'>"  + QString::number(baja)  + "</span></td>";
        html += "<td style='width:25%;'>";
        html += "<div class='barra-contenedor'>";
        html += "<div class='barra-progreso' style='width:" + QString::number(pct, 'f', 1) + "%;'>";
        if (pct >= 10) html += QString::number(pct, 'f', 1) + "%";
        html += "</div></div></td>";
        html += "</tr>";
    }

    html += "</table></body></html>";

    QFile file("Kanban/reporte_carga.html");
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        stream << html;
        file.close();
    }
}

// =============================================================================
// REPORTE 3 — Tabla de Tokens
void ReportGenerator::generarReporteTokens() {
    QString html;
    html += "<!DOCTYPE html><html><head><meta charset='UTF-8'>";
    html += "<title>Tabla de Tokens - " + nombreTablero + "</title>";
    html += "<style>";
    html += "body{font-family:'Segoe UI',Arial,sans-serif;margin:0;padding:24px;background:#F4F6F9;}";
    html += "h1{color:#2C3E50;margin-bottom:6px;}";
    html += ".subtitulo{color:#7F8C8D;margin-bottom:20px;font-size:14px;}";
    html += "table{width:100%;border-collapse:collapse;background:white;"
            "box-shadow:0 2px 6px rgba(0,0,0,0.1);border-radius:8px;overflow:hidden;}";
    html += "th{background:#2E75B6;color:white;padding:11px 14px;text-align:left;font-size:13px;}";
    html += "td{padding:9px 14px;border-bottom:1px solid #ECF0F1;font-size:13px;"
            "font-family:'Courier New',monospace;}";
    html += "tr:last-child td{border-bottom:none;}";
    html += "tr:nth-child(even) td{background:#F8FAFC;}";
    html += "tr:hover td{background:#EBF5FB;}";
    html += ".tipo-badge{padding:2px 9px;border-radius:10px;font-size:12px;"
            "font-weight:bold;display:inline-block;font-family:'Segoe UI',Arial,sans-serif;}";
    // Colores por categoría de token
    html += ".tipo-reservada{background:#D6EAF8;color:#1A5276;}";
    html += ".tipo-prioridad{background:#FDEBD0;color:#784212;}";
    html += ".tipo-literal{background:#D5F5E3;color:#1D6A39;}";
    html += ".tipo-delimitador{background:#E8DAEF;color:#512E5F;}";
    html += ".tipo-desconocido{background:#FADBD8;color:#922B21;}";
    html += ".resumen{display:flex;gap:16px;margin-bottom:20px;flex-wrap:wrap;}";
    html += ".stat{background:white;border-radius:8px;padding:12px 18px;"
            "box-shadow:0 1px 4px rgba(0,0,0,0.1);font-size:13px;}";
    html += ".stat strong{font-size:22px;display:block;color:#2E75B6;}";
    html += "</style></head><body>";

    html += "<h1>Tabla de Tokens</h1>";
    html += "<p class='subtitulo'>Tablero: " + nombreTablero + "</p>";

    // Contar por categoría para el resumen
    int cntReservadas = 0, cntLiterales = 0, cntDelimitadores = 0, cntDesconocidos = 0;
    for (const auto& tok : tokens) {
        switch (tok.type) {
        case TokenType::TABLERO:
        case TokenType::COLUMNA:
        case TokenType::TAREA:
        case TokenType::PRIORIDAD:
        case TokenType::RESPONSABLE:
        case TokenType::FECHA_LIMITE:
        case TokenType::ALTA:
        case TokenType::MEDIA:
        case TokenType::BAJA:
            cntReservadas++; break;
        case TokenType::CADENA:
        case TokenType::FECHA:
        case TokenType::ENTERO:
            cntLiterales++; break;
        case TokenType::LLAVE_IZQ:
        case TokenType::LLAVE_DER:
        case TokenType::DOS_PUNTOS:
        case TokenType::COMA:
        case TokenType::PUNTO_COMA:
        case TokenType::CORCHETE_IZQ:
        case TokenType::CORCHETE_DER:
            cntDelimitadores++; break;
        case TokenType::DESCONOCIDO:
            cntDesconocidos++; break;
        default: break;
        }
    }

    html += "<div class='resumen'>";
    html += "<div class='stat'><strong>" + QString::number(tokens.size()) + "</strong>Total tokens</div>";
    html += "<div class='stat'><strong>" + QString::number(cntReservadas) + "</strong>Palabras reservadas</div>";
    html += "<div class='stat'><strong>" + QString::number(cntLiterales) + "</strong>Literales</div>";
    html += "<div class='stat'><strong>" + QString::number(cntDelimitadores) + "</strong>Delimitadores</div>";
    if (cntDesconocidos > 0) {
        html += "<div class='stat' style='border-left:3px solid #E74C3C;'>"
                "<strong style='color:#E74C3C;'>" + QString::number(cntDesconocidos) + "</strong>Desconocidos</div>";
    }
    html += "</div>";

    html += "<table>";
    html += "<tr><th>No.</th><th>Lexema</th><th>Tipo</th><th>Línea</th><th>Columna</th></tr>";

    for (int i = 0; i < tokens.size(); i++) {
        const Token& tok = tokens[i];

        // Determinar clase CSS según categoría
        QString claseCSS;
        switch (tok.type) {
        case TokenType::TABLERO:
        case TokenType::COLUMNA:
        case TokenType::TAREA:
        case TokenType::FECHA_LIMITE:
            claseCSS = "tipo-reservada"; break;
        case TokenType::PRIORIDAD:
        case TokenType::RESPONSABLE:
        case TokenType::ALTA:
        case TokenType::MEDIA:
        case TokenType::BAJA:
            claseCSS = "tipo-prioridad"; break;
        case TokenType::CADENA:
        case TokenType::FECHA:
        case TokenType::ENTERO:
            claseCSS = "tipo-literal"; break;
        case TokenType::LLAVE_IZQ:
        case TokenType::LLAVE_DER:
        case TokenType::DOS_PUNTOS:
        case TokenType::COMA:
        case TokenType::PUNTO_COMA:
        case TokenType::CORCHETE_IZQ:
        case TokenType::CORCHETE_DER:
            claseCSS = "tipo-delimitador"; break;
        default:
            claseCSS = "tipo-desconocido"; break;
        }

        // Escapar caracteres HTML en el lexema
        QString lexemaHtml = tok.lexema;
        lexemaHtml.replace("&", "&amp;");
        lexemaHtml.replace("<", "&lt;");
        lexemaHtml.replace(">", "&gt;");
        lexemaHtml.replace("\"", "&quot;");

        html += "<tr>";
        html += "<td>" + QString::number(i + 1) + "</td>";
        html += "<td>" + lexemaHtml + "</td>";
        html += "<td><span class='tipo-badge " + claseCSS + "'>"
                + tok.tipoToString() + "</span></td>";
        html += "<td>" + QString::number(tok.linea)    + "</td>";
        html += "<td>" + QString::number(tok.columna)  + "</td>";
        html += "</tr>";
    }

    html += "</table></body></html>";

    QFile file("salidaHTML/reporte_tokens.html");
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        stream << html;
        file.close();
    }
}

// =============================================================================
// Reporte de errores — se genera siempre (incluso si la lista está vacía)
void ReportGenerator::generarReporteErrores() {
    QString html = gestorErrores->generarTablaErroresHTML();

    QFile file("salidaHTML/reporte_errores.html");
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        stream << html;
        file.close();
    }
}

void ReportGenerator::generarArbolDerivacionDOT(const QString& codigoDOT) {
    QDir dir;
    if (!dir.exists("salidaHTML")) {
        dir.mkpath("salidaHTML");
    }

    QFile file("salidaHTML/arbol_derivacion.dot");
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        stream << codigoDOT;
        file.close();
    }
}

// Genera los 3 reportes HTML obligatorios + errores en una sola llamada
void ReportGenerator::generarTodosLosReportes() {
    generarReporteKanban();
    generarReporteCargaResponsable();
    generarReporteTokens();
    generarReporteErrores();
}