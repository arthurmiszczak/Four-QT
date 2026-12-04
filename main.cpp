#include <QApplication>
#include <QMessageBox>
#include <memory>

#include "mainwindow.h"
#include "foursimule.h"
#ifdef USE_DASK
#include "fourdask.h"
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    std::unique_ptr<Four> four;
    QString mode;

#ifdef USE_DASK
    // Compilé avec la carte : on l'utilise, sauf si on lance avec --simu
    if (!app.arguments().contains("--simu")) {
        four = std::make_unique<FourDask>();
        mode = "carte PCI-9111";
    }
#endif
    if (!four) {
        four = std::make_unique<FourSimule>();
        mode = "SIMULATION";
    }

    if (!four->ouvrir()) {
        QMessageBox::critical(nullptr, "Four",
                              "Impossible d'initialiser le four :\n" + four->derniereErreur());
        return 1;
    }

    MainWindow fenetre(std::move(four), mode);
    fenetre.show();
    return app.exec();
}
