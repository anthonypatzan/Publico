#include "MainWindow.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QDesktopServices>
#include <QHeaderView>
#include <QUrl>
#include <QMenuBar>
#include <QMenu>
#include <QStatusBar>
#include <QElapsedTimer>
#include <QDir>
#include <QFileInfo>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), generadorReportes(&gestorErrores),
    parserActual(nullptr), arbolActual(nullptr) {
    configurarUI();
    configurarMenu();
}

MainWindow::~MainWindow() {
    if (parserActual) delete parserActual;
    if (arbolActual)  delete arbolActual;
}

void MainWindow::configurarUI() {
    setWindowTitle("TaskScript - Analizador Lexico y Sintactico | LFP USAC");
    resize(1400, 900);

    QWidget* widgetCentral = new QWidget(this);
    setCentralWidget(widgetCentral);

    QVBoxLayout* layoutPrincipal = new QVBoxLayout(widgetCentral);

    // ---- Barra de botones ----
    QHBoxLayout* layoutBotones = new QHBoxLayout();

    btnCargar        = new QPushButton("Cargar Archivo",  this);
    btnAnalizar      = new QPushButton("Analizar",        this);
    btnLimpiar       = new QPushButton("Limpiar",         this);
    btnReporteKanban = new QPushButton("R1 Kanban",       this);
    btnReporteCarga  = new QPushButton("R2 Carga",        this);
    btnReporteTokens = new QPushButton("R3 Tokens",       this);
    btnReporteErrores= new QPushButton("Errores",         this);
    btnVerArbol      = new QPushButton("Arbol DOT",       this);

    QString base = "QPushButton { padding: 8px 14px; border-radius: 5px; font-weight: bold; }";
    btnCargar->setStyleSheet(base        + "QPushButton { background:#3498DB; color:white; }");
    btnAnalizar->setStyleSheet(base      + "QPushButton { background:#27AE60; color:white; }");
    btnLimpiar->setStyleSheet(base       + "QPushButton { background:#95A5A6; color:white; }");
    btnReporteKanban->setStyleSheet(base + "QPushButton { background:#E67E22; color:white; }");
    btnReporteCarga->setStyleSheet(base  + "QPushButton { background:#9B59B6; color:white; }");
    btnReporteTokens->setStyleSheet(base + "QPushButton { background:#16A085; color:white; }");
    btnReporteErrores->setStyleSheet(base+ "QPushButton { background:#E74C3C; color:white; }");
    btnVerArbol->setStyleSheet(base      + "QPushButton { background:#1ABC9C; color:white; }");

    btnAnalizar->setEnabled(false);
    btnReporteKanban->setEnabled(false);
    btnReporteCarga->setEnabled(false);
    btnReporteTokens->setEnabled(false);
    btnReporteErrores->setEnabled(false);
    btnVerArbol->setEnabled(false);

    layoutBotones->addWidget(btnCargar);
    layoutBotones->addWidget(btnAnalizar);
    layoutBotones->addWidget(btnLimpiar);
    layoutBotones->addSpacing(16);
    layoutBotones->addWidget(btnReporteKanban);
    layoutBotones->addWidget(btnReporteCarga);
    layoutBotones->addWidget(btnReporteTokens);
    layoutBotones->addWidget(btnReporteErrores);
    layoutBotones->addWidget(btnVerArbol);
    layoutBotones->addStretch();

    // ---- Splitters ----
    QSplitter* splitterPrincipal = new QSplitter(Qt::Vertical, this);
    QSplitter* splitterSuperior  = new QSplitter(Qt::Horizontal);

    // Panel editor
    QWidget*     panelEditor = new QWidget();
    QVBoxLayout* layoutEditor = new QVBoxLayout(panelEditor);
    QLabel*      lblEditor = new QLabel("Editor de Codigo TaskScript");
    lblEditor->setStyleSheet("font-weight:bold; color:#2C3E50; padding:5px;");
    layoutEditor->addWidget(lblEditor);

    editorCodigo = new QTextEdit();
    editorCodigo->setFont(QFont("Courier New", 11));
    editorCodigo->setPlaceholderText("Escriba o cargue su codigo TaskScript aqui...");

    QString ejemplo =
        "TABLERO \"Proyecto LFP\" {\n"
        "    COLUMNA \"Por Hacer\" {\n"
        "        tarea: \"Disenar AFD\" [prioridad: ALTA, responsable: \"Jorge\",\n"
        "            fecha_limite: 2026-05-01],\n"
        "        tarea: \"Implementar Lexer\" [prioridad: ALTA, responsable: \"Maria\",\n"
        "            fecha_limite: 2026-05-08],\n"
        "        tarea: \"Escribir casos de prueba\" [prioridad: MEDIA,\n"
        "            responsable: \"Carlos\", fecha_limite: 2026-05-10]\n"
        "    };\n"
        "    COLUMNA \"En Progreso\" {\n"
        "        tarea: \"Disenar GUI\" [prioridad: MEDIA, responsable: \"Ana\",\n"
        "            fecha_limite: 2026-05-05]\n"
        "    };\n"
        "    COLUMNA \"Completado\" {\n"
        "        tarea: \"Investigar Qt\" [prioridad: BAJA, responsable: \"Pedro\",\n"
        "            fecha_limite: 2026-04-20],\n"
        "        tarea: \"Configurar GitHub\" [prioridad: BAJA, responsable: \"Jorge\",\n"
        "            fecha_limite: 2026-04-18]\n"
        "    };\n"
        "};";
    editorCodigo->setText(ejemplo);
    layoutEditor->addWidget(editorCodigo);

    // Panel tablas (tokens + errores)
    QTabWidget* pestanasTablas = new QTabWidget();
    pestanasTablas->setStyleSheet("QTabWidget::pane { border:1px solid #BDC3C7; }");

    tablaTokens = new QTableWidget();
    tablaTokens->setColumnCount(5);
    tablaTokens->setHorizontalHeaderLabels({"No.", "Lexema", "Tipo", "Linea", "Columna"});
    tablaTokens->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaTokens->setAlternatingRowColors(true);

    tablaErrores = new QTableWidget();
    tablaErrores->setColumnCount(7);
    tablaErrores->setHorizontalHeaderLabels(
        {"No.", "Lexema", "Tipo", "Descripcion", "Linea", "Col", "Gravedad"});
    tablaErrores->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaErrores->setAlternatingRowColors(true);

    pestanasTablas->addTab(tablaTokens,  "Tabla de Tokens");
    pestanasTablas->addTab(tablaErrores, "Tabla de Errores");

    splitterSuperior->addWidget(panelEditor);
    splitterSuperior->addWidget(pestanasTablas);
    splitterSuperior->setSizes({700, 700});
    splitterPrincipal->addWidget(splitterSuperior);

    // Panel inferior (estado + barra de progreso)
    QWidget*     panelInferior  = new QWidget();
    QHBoxLayout* layoutInferior = new QHBoxLayout(panelInferior);

    etiquetaEstado = new QLabel("Listo. Cargue un archivo .task o use el ejemplo precargado.");
    etiquetaEstado->setStyleSheet("padding:8px; background:#ECF0F1; border-radius:5px;");

    barraProgreso = new QProgressBar();
    barraProgreso->setVisible(false);
    barraProgreso->setMaximumWidth(200);

    layoutInferior->addWidget(etiquetaEstado);
    layoutInferior->addStretch();
    layoutInferior->addWidget(barraProgreso);

    layoutPrincipal->addLayout(layoutBotones);
    layoutPrincipal->addWidget(splitterPrincipal);
    layoutPrincipal->addWidget(panelInferior);

    // ---- Señales ----
    connect(btnCargar,         &QPushButton::clicked, this, &MainWindow::cargarArchivo);
    connect(btnAnalizar,       &QPushButton::clicked, this, &MainWindow::analizarCodigo);
    connect(btnLimpiar,        &QPushButton::clicked, this, &MainWindow::limpiarTodo);
    connect(btnReporteKanban,  &QPushButton::clicked, this, &MainWindow::mostrarReporteKanban);
    connect(btnReporteCarga,   &QPushButton::clicked, this, &MainWindow::mostrarReporteCarga);
    connect(btnReporteTokens,  &QPushButton::clicked, this, &MainWindow::mostrarReporteTokens);
    connect(btnReporteErrores, &QPushButton::clicked, this, &MainWindow::mostrarReporteErrores);
    connect(btnVerArbol,       &QPushButton::clicked, this, &MainWindow::mostrarArbolDerivacion);

    statusBar()->showMessage("USAC - Lenguajes Formales y de Programacion - Proyecto 2");
}

void MainWindow::configurarMenu() {
    QMenu* menuArchivo  = menuBar()->addMenu("&Archivo");
    QAction* acCargar   = menuArchivo->addAction("&Cargar archivo .task");
    acCargar->setShortcut(QKeySequence::Open);
    connect(acCargar, &QAction::triggered, this, &MainWindow::cargarArchivo);

    QAction* acSalir = menuArchivo->addAction("&Salir");
    acSalir->setShortcut(QKeySequence::Quit);
    connect(acSalir, &QAction::triggered, this, &QMainWindow::close);

    QMenu* menuAyuda    = menuBar()->addMenu("A&yuda");
    QAction* acAcerca   = menuAyuda->addAction("&Acerca de");
    connect(acAcerca, &QAction::triggered, this, &MainWindow::acercaDe);
}

void MainWindow::cargarArchivo() {
    QString archivo = QFileDialog::getOpenFileName(
        this, "Abrir archivo TaskScript", "",
        "TaskScript Files (*.task);;All Files (*)");

    if (!archivo.isEmpty()) {
        QFile file(archivo);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream stream(&file);
            editorCodigo->setText(stream.readAll());
            file.close();
            btnAnalizar->setEnabled(true);
            etiquetaEstado->setText("Archivo cargado: " + QFileInfo(archivo).fileName());
            statusBar()->showMessage("Archivo cargado correctamente", 3000);
        } else {
            QMessageBox::warning(this, "Error", "No se pudo abrir el archivo.");
        }
    }
}

void MainWindow::analizarCodigo() {
    // Limpiar estado anterior
    gestorErrores.limpiarErrores();
    if (parserActual) { delete parserActual; parserActual = nullptr; }
    if (arbolActual)  { delete arbolActual;  arbolActual  = nullptr; }

    barraProgreso->setVisible(true);
    barraProgreso->setValue(10);

    QElapsedTimer cronometro;
    cronometro.start();

    // --- Fase 1: análisis léxico ---
    barraProgreso->setValue(30);
    LexicalAnalyzer lexer(editorCodigo->toPlainText(), &gestorErrores);
    tokensActuales = lexer.analizarTodo();
    actualizarTablaTokens(tokensActuales);
    barraProgreso->setValue(50);

    // --- Fase 2: análisis sintáctico ---
    parserActual = new SyntaxAnalyzer(tokensActuales, &gestorErrores);
    bool exito   = parserActual->analizar();
    actualizarTablaErrores();
    barraProgreso->setValue(80);

    qint64 ms = cronometro.elapsed();

    arbolActual = parserActual->obtenerAST();
    QVector<ColumnaInfo> columnasInfo = parserActual->obtenerColumnas();
    QString nombreTab = parserActual->obtenerNombreTablero();

    // Si el parser no extrajo nombre (error muy temprano), usar uno genérico
    if (nombreTab.isEmpty()) nombreTab = "Tablero";

    generadorReportes.establecerDatos(nombreTab, columnasInfo, tokensActuales);

    // Generar SIEMPRE los 3 reportes + errores + DOT con lo que se pudo extraer
    generadorReportes.generarTodosLosReportes();

    QString codigoDOT = parserActual->generarCodigoDOT();
    if (!codigoDOT.isEmpty()) {
        generadorReportes.generarArbolDerivacionDOT(codigoDOT);
    }

    // Habilitar botones segun lo que esta disponible:
    bool hayTablero = !nombreTab.isEmpty();
    btnReporteKanban->setEnabled(hayTablero);
    btnReporteCarga->setEnabled(hayTablero);
    btnReporteTokens->setEnabled(true);
    btnVerArbol->setEnabled(!codigoDOT.isEmpty());
    btnReporteErrores->setEnabled(gestorErrores.hayErrores());

    if (exito && !gestorErrores.hayErrores()) {
        etiquetaEstado->setText(
            QString("Analisis exitoso — %1 tokens, %2 columnas en %3 ms — Reportes generados")
                .arg(tokensActuales.size())
                .arg(columnasInfo.size())
                .arg(ms));
        statusBar()->showMessage(
            QString("Analisis completado en %1 ms").arg(ms), 5000);
    } else {
        int numErrores = gestorErrores.obtenerErrores().size();
        etiquetaEstado->setText(
            QString("Analisis con %1 error(es) — %2 tokens, %3 columna(s) extraida(s) en %4 ms")
                .arg(numErrores)
                .arg(tokensActuales.size())
                .arg(columnasInfo.size())
                .arg(ms));
        statusBar()->showMessage(
            QString("Se encontraron %1 error(es) — reportes generados con datos parciales")
                .arg(numErrores), 6000);
    }

    barraProgreso->setValue(100);
    QTimer::singleShot(500, [this]() { barraProgreso->setVisible(false); });
}

void MainWindow::generarReportesHTML() {
    generadorReportes.generarTodosLosReportes();
    etiquetaEstado->setText(etiquetaEstado->text() + " — Reportes HTML generados");
}

void MainWindow::actualizarTablaTokens(const QVector<Token>& tokens) {
    tablaTokens->setRowCount(tokens.size());

    for (int i = 0; i < tokens.size(); ++i) {
        const Token& tok = tokens[i];
        tablaTokens->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
        tablaTokens->setItem(i, 1, new QTableWidgetItem(tok.lexema));
        tablaTokens->setItem(i, 2, new QTableWidgetItem(tok.tipoToString()));
        tablaTokens->setItem(i, 3, new QTableWidgetItem(QString::number(tok.linea)));
        tablaTokens->setItem(i, 4, new QTableWidgetItem(QString::number(tok.columna)));

        if (tok.type == TokenType::DESCONOCIDO) {
            for (int j = 0; j < 5; ++j) {
                tablaTokens->item(i, j)->setBackground(QColor(255, 200, 200));
            }
        }
    }
}

void MainWindow::actualizarTablaErrores() {
    QVector<RegistroError> errores = gestorErrores.obtenerErrores();
    tablaErrores->setRowCount(errores.size());

    for (int i = 0; i < errores.size(); ++i) {
        const RegistroError& err = errores[i];
        tablaErrores->setItem(i, 0, new QTableWidgetItem(QString::number(err.numero)));
        tablaErrores->setItem(i, 1, new QTableWidgetItem(err.lexemaToken));
        tablaErrores->setItem(i, 2, new QTableWidgetItem(
                                        err.tipo == TipoError::LEXICO ? "Lexico" : "Sintactico"));
        tablaErrores->setItem(i, 3, new QTableWidgetItem(err.descripcion));
        tablaErrores->setItem(i, 4, new QTableWidgetItem(QString::number(err.linea)));
        tablaErrores->setItem(i, 5, new QTableWidgetItem(QString::number(err.columna)));
        tablaErrores->setItem(i, 6, new QTableWidgetItem(err.gravedad));

        QColor colorFondo = (err.gravedad == "CRITICO")
                                ? QColor(255, 200, 200) : QColor(255, 240, 200);
        for (int j = 0; j < 7; ++j) {
            tablaErrores->item(i, j)->setBackground(colorFondo);
        }
    }
}

void MainWindow::habilitarBotonesReportes(bool habilitar) {
    bool hayDatos = habilitar && generadorReportes.hayDatosParaReportes();
    btnReporteKanban->setEnabled(hayDatos);
    btnReporteCarga->setEnabled(hayDatos);
    btnReporteTokens->setEnabled(habilitar);
    btnVerArbol->setEnabled(habilitar);
    btnReporteErrores->setEnabled(gestorErrores.hayErrores());
}

void MainWindow::limpiarTodo() {
    editorCodigo->clear();
    tablaTokens->setRowCount(0);
    tablaErrores->setRowCount(0);
    gestorErrores.limpiarErrores();
    tokensActuales.clear();
    if (parserActual) { delete parserActual; parserActual = nullptr; }
    if (arbolActual)  { delete arbolActual;  arbolActual  = nullptr; }

    btnAnalizar->setEnabled(false);
    habilitarBotonesReportes(false);
    etiquetaEstado->setText("Limpiado. Cargue un archivo .task o escriba codigo nuevo.");
    statusBar()->showMessage("Editor limpiado", 2000);
}

void MainWindow::mostrarReporteKanban() {
    QString ruta = QDir::currentPath() + "/Kanban/reporte_kanban.html";
    if (QFile::exists(ruta)) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(ruta));
    } else {
        QMessageBox::warning(this, "Error",
                             "El reporte Kanban no existe. Realice un analisis exitoso primero.");
    }
}

void MainWindow::mostrarReporteCarga() {
    QString ruta = QDir::currentPath() + "/Kanban/reporte_carga.html";
    if (QFile::exists(ruta)) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(ruta));
    } else {
        QMessageBox::warning(this, "Error",
                             "El reporte de carga no existe. Realice un analisis exitoso primero.");
    }
}

void MainWindow::mostrarReporteTokens() {
    QString ruta = QDir::currentPath() + "/salidaHTML/reporte_tokens.html";
    if (!QFile::exists(ruta)) {
        // Generar al momento si aún no existe
        generadorReportes.generarReporteTokens();
    }
    if (QFile::exists(ruta)) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(ruta));
    } else {
        QMessageBox::warning(this, "Error",
                             "No se pudo generar el reporte de tokens.");
    }
}

void MainWindow::mostrarReporteErrores() {
    QString ruta = QDir::currentPath() + "/salidaHTML/reporte_errores.html";
    if (!QFile::exists(ruta)) {
        generadorReportes.generarReporteErrores();
    }
    if (QFile::exists(ruta)) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(ruta));
    } else {
        QMessageBox::warning(this, "Error",
                             "No se pudo generar el reporte de errores.");
    }
}

void MainWindow::mostrarArbolDerivacion() {
    QString rutaDOT = QDir::currentPath() + "/salidaHTML/arbol_derivacion.dot";
    QString rutaPNG = QDir::currentPath() + "/salidaHTML/arbol_derivacion.png";

    if (!QFile::exists(rutaDOT)) {
        QMessageBox::warning(this, "Error",
                             "El archivo DOT del arbol no existe. Realice un analisis exitoso primero.");
        return;
    }

    QProcess proceso;
    proceso.execute("dot", {"-Tpng", rutaDOT, "-o", rutaPNG});

    if (QFile::exists(rutaPNG)) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(rutaPNG));
    } else {
        QMessageBox::information(this, "Graphviz no encontrado",
                                 "No se pudo generar la imagen PNG. Asegurese de tener Graphviz instalado.\n"
                                 "Se abrira el archivo .dot en su lugar.");
        QDesktopServices::openUrl(QUrl::fromLocalFile(rutaDOT));
    }
}

void MainWindow::acercaDe() {
    QMessageBox::about(this, "Acerca de TaskScript",
                       "<h2>TaskScript Analyzer</h2>"
                       "<p><b>Proyecto 2 - Lenguajes Formales y de Programacion</b></p>"
                       "<p>Universidad de San Carlos de Guatemala<br>"
                       "Facultad de Ingenieria<br>"
                       "Ingenieria en Ciencias y Sistemas</p>"
                       "<p><b>Caracteristicas:</b><br>"
                       "- Analizador Lexico (AFD Manual, sin regex)<br>"
                       "- Analizador Sintactico (Parser Descendente Recursivo)<br>"
                       "- 3 Reportes HTML: Kanban, Carga por Responsable, Tokens<br>"
                       "- Reporte de errores lexicos y sintacticos<br>"
                       "- Arbol de Derivacion en formato Graphviz DOT</p>"
                       "<p><i>Desarrollado con Qt 6 y C++17</i></p>");
}