#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QLabel>
#include <QTabWidget>
#include <QProcess>
#include <QProgressBar>
#include <QTimer>
#include "LexicalAnalyzer.h"
#include "SyntaxAnalyzer.h"
#include "ErrorManager.h"
#include "ReportGenerator.h"
#include "NodoAST.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void cargarArchivo();
    void analizarCodigo();
    void mostrarReporteKanban();
    void mostrarReporteCarga();
    void mostrarReporteTokens();
    void mostrarReporteErrores();
    void mostrarArbolDerivacion();
    void limpiarTodo();
    void acercaDe();

private:
    // Widgets del editor y tablas
    QTextEdit*    editorCodigo;
    QTableWidget* tablaTokens;
    QTableWidget* tablaErrores;

    // Botones de acción
    QPushButton* btnCargar;
    QPushButton* btnAnalizar;
    QPushButton* btnLimpiar;

    // Botones de reportes
    QPushButton* btnReporteKanban;
    QPushButton* btnReporteCarga;
    QPushButton* btnReporteTokens;
    QPushButton* btnReporteErrores;
    QPushButton* btnVerArbol;

    // Estado
    QLabel*       etiquetaEstado;
    QProgressBar* barraProgreso;

    // Motor de análisis
    ErrorManager    gestorErrores;
    ReportGenerator generadorReportes;
    QVector<Token>  tokensActuales;
    SyntaxAnalyzer* parserActual;
    NodoAST*        arbolActual;

    void configurarUI();
    void configurarMenu();
    void actualizarTablaTokens(const QVector<Token>& tokens);
    void actualizarTablaErrores();
    void habilitarBotonesReportes(bool habilitar);
    void generarReportesHTML();
};
#endif // MAINWINDOW_H
