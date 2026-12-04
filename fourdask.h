#pragma once

#include "four.h"

// Accès au vrai four via la carte Adlink PCI-9111 (PCIS-DASK).
// Compilé uniquement avec la carte (preset "Carte PCI-9111", FOUR_DASK=ON).
//
// Le câblage est lu dans "four.ini", à côté de FourQt.exe.
// Si le fichier n'existe pas, il est créé avec les valeurs de config_carte.h :
// on peut ainsi changer les voies ou la conversion sur le PC du four sans recompiler.
class FourDask : public Four
{
public:
    FourDask() = default;
    ~FourDask() override;

    bool ouvrir() override;
    void fermer() override;
    bool appliquerPuissance(double pourcent) override;
    bool lireTemperature(double &celsius) override;

    double derniereTension() const override { return m_derniereTension; } // V lus sur l'entrée

private:
    void chargerConfig();
    static QString texteErreur(int code);

    int m_carte = -1; // ID renvoyé par Register_Card, -1 = non ouverte

    // Câblage (chargé depuis four.ini)
    bool   m_carteHR = false;
    int    m_numeroCarte = 0;
    int    m_voieChauffe = 0;
    double m_tensionMax = 10.0;
    int    m_voieTemperature = 0;
    double m_pente = 100.0;
    double m_offset = 0.0;

    double m_derniereTension = 0.0;
};
