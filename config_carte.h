#pragma once

// =====================================================================
//  PHASE 2 (partie réelle) : paramètres du vrai four.
//  Utilisé uniquement par fourdask.cpp, compilé avec CONFIG += dask.
//  Les valeurs marquées "A VERIFIER" dépendent du câblage du banc :
//  la doc Adlink ne les donne pas.
// =====================================================================
namespace ConfigCarte {

// --- Carte Adlink PCI-9111 -------------------------------------------
constexpr bool   CARTE_HR          = false; // false = PCI-9111DG, true = PCI-9111HR   (A VERIFIER)
constexpr int    NUMERO_CARTE      = 0;     // 0 = première carte de ce type dans le PC

// --- Chauffe (sortie analogique -> gradateur) -------------------------
// Fiche du TP : consigne gradateur 0..10 V DC = puissance 0..100 %.
constexpr int    VOIE_CHAUFFE      = 0;     // AO0 ou AO1                              (A VERIFIER)
constexpr double TENSION_MAX       = 10.0;  // tension (V) correspondant à 100 %

// --- Mesure (convertisseur PT100 -> entrée analogique) ----------------
constexpr int    VOIE_TEMPERATURE  = 0;     // AI0 .. AI15                             (A VERIFIER)
// Conversion capteur : T(°C) = PENTE * U(V) + OFFSET
// Fiche du TP : convertisseur PT100, 0..10 V pour 0..150 °C => 15 °C/V, offset 0.
constexpr double PENTE_C_PAR_V     = 15.0;
constexpr double OFFSET_C          = 0.0;

} // namespace ConfigCarte
