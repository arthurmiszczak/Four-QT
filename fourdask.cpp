#include "fourdask.h"
#include "config_carte.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QSettings>
#include <algorithm>

#define NOMINMAX
#include <windows.h>
#if defined(_WIN64)
#include "Dask64.h"   // SDK PCIS-DASK 64 bits (lib PCI-Dask64.lib)
#else
#include "Dask.h"     // SDK PCIS-DASK 32 bits (lib PCI-Dask.lib)
#endif

FourDask::~FourDask()
{
    fermer();
}

// Lit four.ini (à côté de l'exe). Le crée avec les valeurs par défaut s'il n'existe pas.
void FourDask::chargerConfig()
{
    const QString chemin = QCoreApplication::applicationDirPath() + "/four.ini";
    const bool existait = QFileInfo::exists(chemin);
    QSettings ini(chemin, QSettings::IniFormat);

    ini.beginGroup("carte");
    m_carteHR         = ini.value("carte_hr",         ConfigCarte::CARTE_HR).toBool();
    m_numeroCarte     = ini.value("numero_carte",     ConfigCarte::NUMERO_CARTE).toInt();
    m_voieChauffe     = ini.value("voie_chauffe",     ConfigCarte::VOIE_CHAUFFE).toInt();
    m_tensionMax      = ini.value("tension_max",      ConfigCarte::TENSION_MAX).toDouble();
    m_voieTemperature = ini.value("voie_temperature", ConfigCarte::VOIE_TEMPERATURE).toInt();
    m_pente           = ini.value("pente_c_par_v",    ConfigCarte::PENTE_C_PAR_V).toDouble();
    m_offset          = ini.value("offset_c",         ConfigCarte::OFFSET_C).toDouble();

    if (!existait) {
        // Écrit un modèle à compléter sur le PC du four
        ini.setValue("carte_hr", m_carteHR);
        ini.setValue("numero_carte", m_numeroCarte);
        ini.setValue("voie_chauffe", m_voieChauffe);
        ini.setValue("tension_max", m_tensionMax);
        ini.setValue("voie_temperature", m_voieTemperature);
        ini.setValue("pente_c_par_v", m_pente);
        ini.setValue("offset_c", m_offset);
    }
    ini.endGroup();
    ini.sync();
}

QString FourDask::texteErreur(int code)
{
    switch (code) {
    case ErrorUnknownCardType:       return "type de carte inconnu";
    case ErrorInvalidCardNumber:     return "numéro de carte invalide";
    case ErrorTooManyCardRegistered: return "trop de cartes ouvertes";
    case ErrorCardNotRegistered:     return "carte non ouverte";
    case ErrorOpenDriverFailed:      return "pilote introuvable : carte absente de ce PC ou pilote non installé";
    default:                         return "voir les codes d'erreur dans Dask64.h";
    }
}

bool FourDask::ouvrir()
{
    chargerConfig();

    const U16 type = m_carteHR ? PCI_9111HR : PCI_9111DG;
    const I16 id = Register_Card(type, static_cast<U16>(m_numeroCarte));
    if (id < 0) {
        m_erreur = QString("Register_Card a échoué (code %1 : %2)").arg(id).arg(texteErreur(id));
        return false;
    }
    m_carte = id;

    // Obligatoire avant toute écriture analogique sur la 9111 : sortie 0..+10 V.
    // La polarité réelle est fixée par cavalier sur la carte, elle doit correspondre.
    const I16 err = AO_9111_Config(static_cast<U16>(m_carte), P9111_AO_UNIPOLAR);
    if (err != NoError) {
        m_erreur = QString("AO_9111_Config a échoué (code %1 : %2)").arg(err).arg(texteErreur(err));
        Release_Card(static_cast<U16>(m_carte));
        m_carte = -1;
        return false;
    }

    // La lecture one-shot (AI_VReadChannel) ne demande pas de configuration sur la 9111.
    return appliquerPuissance(0.0);
}

void FourDask::fermer()
{
    if (m_carte < 0)
        return;
    AO_VWriteChannel(static_cast<U16>(m_carte), static_cast<U16>(m_voieChauffe), 0.0); // sécurité : chauffe coupée
    Release_Card(static_cast<U16>(m_carte));
    m_carte = -1;
}

bool FourDask::appliquerPuissance(double pourcent)
{
    if (m_carte < 0) {
        m_erreur = "Carte non ouverte";
        return false;
    }
    pourcent = std::clamp(pourcent, 0.0, 100.0);
    const F64 volts = pourcent / 100.0 * m_tensionMax;

    const I16 err = AO_VWriteChannel(static_cast<U16>(m_carte), static_cast<U16>(m_voieChauffe), volts);
    if (err != NoError) {
        m_erreur = QString("AO_VWriteChannel a échoué (code %1 : %2)").arg(err).arg(texteErreur(err));
        return false;
    }
    return true;
}

bool FourDask::lireTemperature(double &celsius)
{
    if (m_carte < 0) {
        m_erreur = "Carte non ouverte";
        return false;
    }
    F64 volts = 0.0;
    // Gamme ±10 V : le convertisseur PT100 sort 0..10 V, une gamme plus petite saturerait.
    // Résolution 9111DG (12 bits) : 20 V / 4096 = 4,88 mV, soit 0,073 °C à 15 °C/V.
    const I16 err = AI_VReadChannel(static_cast<U16>(m_carte), static_cast<U16>(m_voieTemperature),
                                    AD_B_10_V, &volts);
    if (err != NoError) {
        m_erreur = QString("AI_VReadChannel a échoué (code %1 : %2)").arg(err).arg(texteErreur(err));
        return false;
    }
    m_derniereTension = volts;
    celsius = m_pente * volts + m_offset;
    return true;
}
