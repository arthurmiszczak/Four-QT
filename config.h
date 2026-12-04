#pragma once

// =====================================================================
//  Paramètres de l'application (phase 1 : partie informatique).
//  Les paramètres du vrai four (carte Adlink) sont dans config_carte.h,
//  qui ne sert qu'en phase 2.
// =====================================================================
namespace Config {

// --- Régulation (cahier de recette) ----------------------------------
constexpr double CONSIGNE_MAX      = 65.0;  // °C, imposé par le cahier de recette
constexpr int    PERIODE_ECHANT_MS = 3000;  // période d'échantillonnage : 3 s
constexpr double PUISSANCE_REGUL   = 100.0; // % appliqué quand T < consigne (tout-ou-rien)
constexpr double T_SECURITE        = 65.0;  // °C : fiche du TP, "ne doit pas dépasser 65 °C"

// --- Four simulé -----------------------------------------------------
// Modèle du 1er ordre : la température tend vers
//   SIMU_T_AMBIANTE + SIMU_GAIN * puissance/100   avec une constante de temps SIMU_TAU.
constexpr double SIMU_T_AMBIANTE   = 21.0;  // °C
constexpr double SIMU_GAIN         = 60.0;  // °C gagnés à 100 % en régime permanent (=> 81 °C max)
constexpr double SIMU_TAU          = 90.0;  // s
constexpr double SIMU_BRUIT        = 0.1;   // °C, bruit de mesure ± (0 = aucun)
// Accélère le temps du four simulé pour tester plus vite (1 = temps réel).
// L'échantillonnage de l'appli reste à 3 s.
constexpr double SIMU_ACCELERATION = 1.0;

} // namespace Config
