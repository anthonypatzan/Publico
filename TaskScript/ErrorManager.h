#ifndef ERRORMANAGER_H
#define ERRORMANAGER_H

#include <QVector>
#include <QString>
#include "Token.h"

enum class TipoError {
    LEXICO,
    SINTACTICO
};

struct RegistroError {
    int numero;
    QString lexemaToken;
    TipoError tipo;
    QString descripcion;
    int linea;
    int columna;
    QString gravedad;
};

class ErrorManager {
private:
    QVector<RegistroError> listaErrores;
    int contadorErrores;

public:
    ErrorManager();

    void agregarErrorLexico(const QString& lexema, int linea, int columna, const QString& descripcion);
    void agregarErrorSintactico(const Token& tokenEncontrado, const QString& tokenEsperado);
    void agregarErrorSintacticoPersonalizado(const Token& token, const QString& mensaje);

    bool hayErrores() const;
    void limpiarErrores();
    QVector<RegistroError> obtenerErrores() const;
    QString generarTablaErroresHTML() const;
};

#endif // ERRORMANAGER_H
