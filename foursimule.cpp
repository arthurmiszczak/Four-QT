#include "foursimule.h"
#include "config.h"

#include <QRandomGenerator>
#include <algorithm>
#include <cmath>

FourSimule::FourSimule()
    : m_temperature(Config::SIMU_T_AMBIANTE)
{
    m_horloge.start();
}

bool FourSimule::ouvrir()
{
    m_horloge.restart();
    m_puissance = 0.0;
    return true;
}

void FourSimule::fermer()
{
    m_puissance = 0.0;
}

bool FourSimule::appliquerPuissance(double pourcent)
{
    avancer(); // l'ancienne puissance s'applique jusqu'à maintenant
    m_puissance = std::clamp(pourcent, 0.0, 100.0);
    return true;
}

bool FourSimule::lireTemperature(double &celsius)
{
    avancer();
    const double bruit = (QRandomGenerator::global()->generateDouble() * 2.0 - 1.0) * Config::SIMU_BRUIT;
    celsius = m_temperature + bruit;
    return true;
}

void FourSimule::avancer()
{
    const double dt = m_horloge.restart() / 1000.0 * Config::SIMU_ACCELERATION; // s simulées
    const double cible = Config::SIMU_T_AMBIANTE + Config::SIMU_GAIN * m_puissance / 100.0;
    m_temperature += (cible - m_temperature) * (1.0 - std::exp(-dt / Config::SIMU_TAU));
}
