QT       += core gui widgets charts
CONFIG   += c++17
TARGET    = FourQt
TEMPLATE  = app

msvc: QMAKE_CXXFLAGS += /utf-8

# ---------------------------------------------------------------------
#  PHASE 1 : partie informatique (four simulé). Compile n'importe où.
# ---------------------------------------------------------------------
SOURCES += \
    main.cpp \
    mainwindow.cpp \
    foursimule.cpp

HEADERS += \
    config.h \
    four.h \
    mainwindow.h \
    foursimule.h

FORMS += mainwindow.ui

# ---------------------------------------------------------------------
#  PHASE 2 : partie réelle (carte Adlink PCI-9111, bibliothèque PCIS-DASK).
#  Ne pas activer tant qu'on travaille sans la carte.
#  Pour l'activer : décommenter la ligne ci-dessous, ou ajouter
#  CONFIG+=dask dans Qt Creator > Projets > Étapes de compilation > qmake.
# ---------------------------------------------------------------------
# CONFIG += dask

dask {
    DEFINES += USE_DASK
    SOURCES += fourdask.cpp
    HEADERS += fourdask.h config_carte.h

    # Dossier d'installation du SDK (installé par Pilotes 9111/Windows/setup.exe)
    DASK_DIR = C:/ADLINK/PCIS-DASK
    INCLUDEPATH += $$DASK_DIR/Include

    # La lib doit correspondre à l'architecture du kit Qt (MSVC 32 ou 64 bits).
    # Vérifier le nom exact du fichier présent dans $$DASK_DIR/Lib.
    contains(QT_ARCH, x86_64) {
        LIBS += -L$$DASK_DIR/Lib -lPCI-Dask64
    } else {
        LIBS += -L$$DASK_DIR/Lib -lPCI-Dask
    }
}

# fourdask.* et config_carte.h restent visibles dans Qt Creator même en phase 1
!dask: OTHER_FILES += fourdask.h fourdask.cpp config_carte.h
