QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    ErrorManager.cpp \
    LexicalAnalyzer.cpp \
    MainWindow.cpp \
    NodoAST.cpp \
    ReportGenerator.cpp \
    SyntaxAnalyzer.cpp \
    Token.cpp \
    main.cpp

HEADERS += \
    ErrorManager.h \
    LexicalAnalyzer.h \
    MainWindow.h \
    NodoAST.h \
    ReportGenerator.h \
    SyntaxAnalyzer.h \
    Token.h

TRANSLATIONS += \
    TaskScript_es_GT.ts
CONFIG += lrelease
CONFIG += embed_translations

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
