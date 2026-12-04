#include "mainwindow.h"
#include "ui_mainwindow.h"   // généré automatiquement à partir de mainwindow.ui
#include "config.h"

#include <QtWidgets>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <cmath>

MainWindow::MainWindow(std::unique_ptr<Four> four, const QString &nomMode, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_four(std::move(four))
{
    ui->setupUi(this);                                   // construit le visuel du .ui
    setWindowTitle(windowTitle() + " — " + nomMode);     // titre du .ui + mode

    // Éléments facultatifs : présents seulement s'ils existent dans le .ui
    m_btnLire        = findChild<QPushButton *>("btnLire");
    m_btnAcquisition = findChild<QPushButton *>("btnAcquisition");
    m_btnEffacer     = findChild<QPushButton *>("btnEffacer");
    m_btnExporter    = findChild<QPushButton *>("btnExporter");

    // Tension brute à droite de la barre d'état (utile pour vérifier la conversion en °C)
    m_lblTension = new QLabel(this);
    statusBar()->addPermanentWidget(m_lblTension);

    m_chrono.start();
    creerCourbe();
    connecterIhm();

    m_timerEchantillon.setInterval(Config::PERIODE_ECHANT_MS);
    connect(&m_timerEchantillon, &QTimer::timeout, this, &MainWindow::onEchantillon);

    // Température ambiante = première mesure au démarrage.
    double t = 0.0;
    if (mesurer(t))
        m_tAmbiante = t;

    // Consigne autorisée : entre l'ambiante et 65 °C (cahier de recette).
    const double consigneMin = std::ceil(m_tAmbiante * 10.0) / 10.0;
    ui->spinConsigne->setRange(consigneMin, Config::CONSIGNE_MAX);
    ui->spinConsigne->setValue(std::min(40.0, Config::CONSIGNE_MAX));
    ui->spinConsigne->setToolTip(tr("Entre %1 °C (ambiante) et %2 °C")
                                     .arg(consigneMin, 0, 'f', 1)
                                     .arg(Config::CONSIGNE_MAX, 0, 'f', 1));

    statusBar()->showMessage(tr("Prêt — %1. Température ambiante : %2 °C")
                                 .arg(nomMode).arg(m_tAmbiante, 0, 'f', 1));

    // La température est mesurée et affichée en continu toutes les 3 s.
    m_timerEchantillon.start();
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ---------------------------------------------------------------------
//  Liens entre le visuel (.ui) et le code
//  Les noms ui->xxx sont les "objectName" donnés dans Qt Designer.
// ---------------------------------------------------------------------
void MainWindow::connecterIhm()
{
    // Le slider et le spinbox de puissance restent synchronisés
    connect(ui->sliderPuissance, &QSlider::valueChanged, ui->spinPuissance, &QSpinBox::setValue);
    connect(ui->spinPuissance, QOverload<int>::of(&QSpinBox::valueChanged),
            ui->sliderPuissance, &QSlider::setValue);

    connect(ui->btnChauffer,   &QPushButton::clicked, this, &MainWindow::onChauffer);
    connect(ui->btnArreter,    &QPushButton::clicked, this, &MainWindow::onArreter);
    connect(ui->btnRegulation, &QPushButton::toggled, this, &MainWindow::onRegulationBasculee);

    // Facultatifs
    if (m_btnLire)
        connect(m_btnLire, &QPushButton::clicked, this, &MainWindow::onLireTemperature);
    if (m_btnEffacer)
        connect(m_btnEffacer, &QPushButton::clicked, this, &MainWindow::onEffacerCourbe);
    if (m_btnExporter)
        connect(m_btnExporter, &QPushButton::clicked, this, &MainWindow::onExporterCsv);
    if (m_btnAcquisition)
        m_btnAcquisition->setCheckable(true);
}

// Le graphique est créé ici et placé dans le widget "zoneCourbe" du .ui.
// Si "zoneCourbe" n'existe pas dans le .ui, il n'y a pas de courbe.
void MainWindow::creerCourbe()
{
    QWidget *zone = findChild<QWidget *>("zoneCourbe");
    if (!zone)
        return;

    m_serieTemp = new QLineSeries;
    m_serieTemp->setName(tr("Température"));
    m_serieConsigne = new QLineSeries;
    m_serieConsigne->setName(tr("Consigne"));
    QPen penConsigne(Qt::red);
    penConsigne.setStyle(Qt::DashLine);
    m_serieConsigne->setPen(penConsigne);

    auto *chart = new QChart;
    chart->setTitle(tr("Température du four"));
    chart->addSeries(m_serieTemp);
    chart->addSeries(m_serieConsigne);

    m_axeX = new QValueAxis;
    m_axeX->setTitleText(tr("t (s)"));
    m_axeX->setLabelFormat("%d");
    m_axeY = new QValueAxis;
    m_axeY->setTitleText(tr("T (°C)"));
    chart->addAxis(m_axeX, Qt::AlignBottom);
    chart->addAxis(m_axeY, Qt::AlignLeft);
    for (QLineSeries *s : {m_serieTemp, m_serieConsigne}) {
        s->attachAxis(m_axeX);
        s->attachAxis(m_axeY);
    }
    onEffacerCourbe(); // fixe les plages initiales des axes

    auto *vue = new QChartView(chart);
    vue->setRenderHint(QPainter::Antialiasing);

    QLayout *layout = zone->layout();
    if (!layout) {
        layout = new QVBoxLayout(zone);
        layout->setContentsMargins(0, 0, 0, 0);
    }
    layout->addWidget(vue);
}

// ---------------------------------------------------------------------
//  F1 / F2 : chauffe manuelle et arrêt
// ---------------------------------------------------------------------
void MainWindow::onChauffer()
{
    appliquerPuissance(ui->spinPuissance->value());
    if (!m_timerEchantillon.isActive()) // relance la mesure si elle avait été stoppée par une erreur
        m_timerEchantillon.start();
}

void MainWindow::onArreter()
{
    arreterRegulation();
    appliquerPuissance(0.0);
    statusBar()->showMessage(tr("Chauffe arrêtée"));
}

// ---------------------------------------------------------------------
//  F3 : mesure one-shot
// ---------------------------------------------------------------------
void MainWindow::onLireTemperature()
{
    double t = 0.0;
    if (!mesurer(t)) // affiche la température tout de suite
        return;
    const double u = m_four->derniereTension();
    if (!std::isnan(u)) // vrai four : on montre aussi la tension brute, utile pour étalonner
        statusBar()->showMessage(tr("Mesure : %1 °C  (tension lue : %2 V)")
                                     .arg(t, 0, 'f', 1).arg(u, 0, 'f', 3));
}

// ---------------------------------------------------------------------
//  F4 / F5 : régulation tout-ou-rien
// ---------------------------------------------------------------------
void MainWindow::onRegulationBasculee(bool active)
{
    if (!active) {
        arreterRegulation();
        appliquerPuissance(0.0);
        return;
    }

    const double consigne = ui->spinConsigne->value();
    if (consigne < m_tAmbiante || consigne > Config::CONSIGNE_MAX) {
        erreur(tr("Consigne invalide : elle doit être entre %1 °C et %2 °C")
                   .arg(m_tAmbiante, 0, 'f', 1).arg(Config::CONSIGNE_MAX, 0, 'f', 1));
        arreterRegulation();
        return;
    }

    m_regulationActive = true;
    ui->btnRegulation->setText(tr("Arrêter la régulation"));
    ui->spinConsigne->setEnabled(false);
    ui->grpChauffe->setEnabled(false);

    // (Re)démarre l'échantillonnage à 3 s et prend une première décision tout de suite.
    m_timerEchantillon.start();
    onEchantillon();
}

void MainWindow::onEchantillon()
{
    double t = 0.0;
    if (!mesurer(t))
        return;

    if (m_regulationActive) {
        const double consigne = ui->spinConsigne->value();
        const bool chauffer = t < consigne;
        appliquerPuissance(chauffer ? Config::PUISSANCE_REGUL : 0.0);
        ui->lblEtatRegul->setText(tr("T = %1 °C / consigne %2 °C → chauffe %3")
                                      .arg(t, 0, 'f', 1)
                                      .arg(consigne, 0, 'f', 1)
                                      .arg(chauffer ? QStringLiteral("ON") : QStringLiteral("OFF")));
    }
    ajouterPoint(t);
}

void MainWindow::arreterRegulation()
{
    m_regulationActive = false;
    {
        const QSignalBlocker blocage(ui->btnRegulation);
        ui->btnRegulation->setChecked(false);
    }
    ui->btnRegulation->setText(tr("Démarrer la régulation"));
    ui->spinConsigne->setEnabled(true);
    ui->grpChauffe->setEnabled(true);
    ui->lblEtatRegul->setText(tr("Régulation arrêtée"));
}

// ---------------------------------------------------------------------
//  F6 : courbe T = f(t)  (seulement si "zoneCourbe" existe dans le .ui)
// ---------------------------------------------------------------------
bool MainWindow::enregistrementActif() const
{
    // Pas de courbe => rien à enregistrer.
    // Pas de bouton "Enregistrer" => on enregistre en permanence.
    return m_serieTemp && (!m_btnAcquisition || m_btnAcquisition->isChecked());
}

void MainWindow::onEffacerCourbe()
{
    if (!m_serieTemp)
        return;
    m_serieTemp->clear();
    m_serieConsigne->clear();
    m_mesures.clear();
    m_axeX->setRange(0, 300);
    m_axeY->setRange(15, 70);
    m_chrono.restart();
}

void MainWindow::ajouterPoint(double t)
{
    if (!enregistrementActif())
        return;
    if (m_serieTemp->count() == 0) {
        m_chrono.restart(); // la courbe démarre à t = 0
        m_serieConsigne->clear();
        m_mesures.clear();
    }
    const double x = tempsEcoule();
    const double consigne = m_regulationActive ? ui->spinConsigne->value()
                                               : std::numeric_limits<double>::quiet_NaN();
    m_serieTemp->append(x, t);
    if (m_regulationActive)
        m_serieConsigne->append(x, consigne);
    m_mesures.append(Mesure{x, t, m_puissance, consigne});

    if (x > m_axeX->max())
        m_axeX->setMax(std::ceil(x / 60.0) * 60.0 + 60.0);
    if (t < m_axeY->min())
        m_axeY->setMin(std::floor(t) - 2.0);
    if (t > m_axeY->max())
        m_axeY->setMax(std::ceil(t) + 2.0);
}

// Export CSV pour Excel (partie physique : une mesure par minute, puis graphe dans Excel).
// Format Excel français : séparateur ";" et virgule décimale.
void MainWindow::onExporterCsv()
{
    if (m_mesures.isEmpty()) {
        erreur(tr("Aucune mesure à exporter : active « Enregistrer » d'abord"));
        return;
    }

    bool ok = false;
    const int pas = QInputDialog::getInt(this, tr("Exporter les mesures"),
                                         tr("Pas entre deux mesures (s) :"),
                                         60, Config::PERIODE_ECHANT_MS / 1000, 3600, 1, &ok);
    if (!ok)
        return;

    const QString chemin = QFileDialog::getSaveFileName(this, tr("Exporter les mesures"),
                                                        "mesures_four.csv", tr("CSV (*.csv)"));
    if (chemin.isEmpty())
        return;

    QFile fichier(chemin);
    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Text)) {
        erreur(tr("Impossible d'écrire %1 : %2").arg(chemin, fichier.errorString()));
        return;
    }
    QTextStream out(&fichier);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    out.setCodec("UTF-8");
#endif
    out.setGenerateByteOrderMark(true); // pour qu'Excel lise les accents

    const QLocale fr(QLocale::French);
    out << "t (s);t (min);T (°C);Puissance (%);Consigne (°C)\n";
    int lignes = 0;
    double prochain = 0.0;
    for (const Mesure &m : m_mesures) {
        if (m.t + 0.5 < prochain) // tolérance : l'échantillonnage n'est pas pile sur la minute
            continue;
        prochain = (std::floor((m.t + 0.5) / pas) + 1.0) * pas; // reste calé sur 0, pas, 2*pas...
        out << fr.toString(m.t, 'f', 0) << ';'
            << fr.toString(m.t / 60.0, 'f', 2) << ';'
            << fr.toString(m.temperature, 'f', 1) << ';'
            << fr.toString(m.puissance, 'f', 0) << ';'
            << (std::isnan(m.consigne) ? QString() : fr.toString(m.consigne, 'f', 1)) << '\n';
        ++lignes;
    }
    statusBar()->showMessage(tr("%1 mesures exportées dans %2").arg(lignes).arg(chemin));
}

double MainWindow::tempsEcoule() const
{
    return m_chrono.elapsed() / 1000.0;
}

// ---------------------------------------------------------------------
//  Outils
// ---------------------------------------------------------------------
bool MainWindow::mesurer(double &t)
{
    if (!m_four->lireTemperature(t)) {
        const QString cause = m_four->derniereErreur();
        arreterTout(); // d'abord couper (et stopper le timer), ensuite prévenir
        erreur(tr("Lecture de température impossible : %1 — chauffe coupée").arg(cause));
        return false;
    }

    ui->lblTemperature->setText(QString("%1 °C").arg(t, 0, 'f', 1));
    const double u = m_four->derniereTension();
    if (!std::isnan(u)) // NaN en simulation : rien à afficher
        m_lblTension->setText(tr("U = %1 V").arg(u, 0, 'f', 3));

    // En régulation, la consigne est <= T_SECURITE : le tout-ou-rien coupe déjà la chauffe
    // au-dessus. Le dépassement inertiel n'arrête donc pas la régulation, seule la chauffe
    // manuelle est coupée par la sécurité.
    if (t > Config::T_SECURITE && m_puissance > 0.0 && !m_regulationActive) {
        arreterRegulation();
        appliquerPuissance(0.0);
        erreur(tr("SÉCURITÉ : %1 °C dépasse %2 °C — chauffe coupée")
                   .arg(t, 0, 'f', 1).arg(Config::T_SECURITE, 0, 'f', 1));
    }
    return true;
}

void MainWindow::appliquerPuissance(double pourcent)
{
    if (!m_four->appliquerPuissance(pourcent)) {
        erreur(tr("Commande de chauffe impossible : %1").arg(m_four->derniereErreur()));
        return;
    }
    m_puissance = pourcent;
    ui->lblPuissance->setText(tr("Puissance appliquée : %1 %").arg(pourcent, 0, 'f', 0));
}

void MainWindow::arreterTout()
{
    arreterRegulation();
    if (m_btnAcquisition)
        m_btnAcquisition->setChecked(false);
    m_timerEchantillon.stop();
    appliquerPuissance(0.0);
}

void MainWindow::erreur(const QString &message)
{
    qWarning().noquote() << message;
    statusBar()->showMessage(message);

    // La boîte est modale mais le timer continue : on évite d'empiler les fenêtres.
    if (m_boiteErreurOuverte)
        return;
    m_boiteErreurOuverte = true;
    QMessageBox::warning(this, tr("Four"), message);
    m_boiteErreurOuverte = false;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    arreterTout();
    m_four->fermer();
    event->accept();
}
