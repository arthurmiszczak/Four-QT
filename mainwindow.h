#pragma once

#include <QMainWindow>
#include <QElapsedTimer>
#include <QTimer>
#include <QVector>
#include <memory>

#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

#include "four.h"

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
QT_CHARTS_USE_NAMESPACE // Qt 5 : les classes Qt Charts sont dans un namespace
#endif

// Le visuel est dans mainwindow.ui (à modifier avec Qt Designer).
// Ui::MainWindow est généré à partir de ce fichier à la compilation.
namespace Ui { class MainWindow; }
class QPushButton;
class QLabel;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(std::unique_ptr<Four> four, const QString &nomMode, QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onChauffer();                      // F1 : chauffe à la puissance choisie
    void onArreter();                       // F2 : arrêt de la chauffe
    void onLireTemperature();               // F3 : mesure one-shot
    void onRegulationBasculee(bool active); // F4/F5 : démarrer / arrêter la régulation
    void onEffacerCourbe();
    void onExporterCsv();                   // export des mesures pour Excel
    void onEchantillon();                  // appelé toutes les 3 s (mesure, régulation, courbe)

private:
    void connecterIhm();                    // relie les widgets du .ui au code
    void creerCourbe();                     // place le graphique dans "zoneCourbe"
    bool mesurer(double &t);                // lit, affiche, vérifie la sécurité
    void appliquerPuissance(double pourcent);
    void arreterRegulation();
    void arreterTout();
    void ajouterPoint(double t);
    bool enregistrementActif() const;       // la courbe doit-elle recevoir des points ?
    void erreur(const QString &message);
    double tempsEcoule() const;             // s depuis le début de la courbe

    Ui::MainWindow *ui;

    // Éléments FACULTATIFS du .ui : nullptr s'ils ont été retirés dans Designer.
    QPushButton *m_btnLire = nullptr;        // lecture one-shot
    QPushButton *m_btnAcquisition = nullptr; // enregistrer la courbe (checkable)
    QPushButton *m_btnEffacer = nullptr;     // effacer la courbe
    QPushButton *m_btnExporter = nullptr;    // exporter les mesures en CSV

    QLabel *m_lblTension = nullptr;          // tension brute lue (vrai four), dans la barre d'état

    std::unique_ptr<Four> m_four;
    double m_tAmbiante = 20.0;
    double m_puissance = 0.0;
    bool   m_regulationActive = false;
    bool   m_boiteErreurOuverte = false;

    QTimer        m_timerEchantillon;
    QElapsedTimer m_chrono;

    // Graphique (créé dans le code si le .ui contient un widget "zoneCourbe")
    QLineSeries *m_serieTemp = nullptr;
    QLineSeries *m_serieConsigne = nullptr;
    QValueAxis  *m_axeX = nullptr;
    QValueAxis  *m_axeY = nullptr;

    // Points enregistrés sur la courbe, pour l'export CSV
    struct Mesure {
        double t;           // s depuis le début de la courbe
        double temperature; // °C
        double puissance;   // % appliqué
        double consigne;    // °C, NaN hors régulation
    };
    QVector<Mesure> m_mesures;
};
