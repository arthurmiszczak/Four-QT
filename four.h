#pragma once

#include <QString>
#include <limits>

// Interface d'accès au four.
// Deux implémentations :
//   - FourDask   : le vrai four, via la carte Adlink PCI-9111 (bibliothèque PCIS-DASK)
//   - FourSimule : un modèle thermique pour développer / tester sans la carte
class Four
{
public:
    virtual ~Four() = default;

    virtual bool ouvrir() = 0;                          // initialise le matériel, chauffe à 0
    virtual void fermer() = 0;                          // chauffe à 0 puis libère le matériel
    virtual bool appliquerPuissance(double pourcent) = 0; // 0..100 %
    virtual bool lireTemperature(double &celsius) = 0;  // mesure instantanée

    QString derniereErreur() const { return m_erreur; }

    // Tension brute lue sur l'entrée analogique (V), pour l'étalonnage du capteur.
    // NaN si non disponible (four simulé).
    virtual double derniereTension() const { return std::numeric_limits<double>::quiet_NaN(); }

protected:
    QString m_erreur;
};
