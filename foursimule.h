#pragma once

#include "four.h"
#include <QElapsedTimer>

// Four simulé (phase 1) : modèle thermique du 1er ordre, réglable dans config.h.
// Il remplace le vrai four tant qu'on ne travaille que sur la partie informatique.
class FourSimule : public Four
{
public:
    FourSimule();

    bool ouvrir() override;
    void fermer() override;
    bool appliquerPuissance(double pourcent) override;
    bool lireTemperature(double &celsius) override;

private:
    void avancer(); // fait évoluer le modèle depuis le dernier appel

    double        m_temperature;
    double        m_puissance = 0.0;
    QElapsedTimer m_horloge;
};
