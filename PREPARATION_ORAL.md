# TP 3 Four : préparation de l'oral

Oral individuel d'environ 10 minutes : **colle de physique** et/ou **revue de code**. Les enseignants peuvent tirer au sort, donc il faut préparer les deux.

À apporter : les mesures saisies dans le Test « TP 3 - Physique : guide de manipulation », le protocole, et le graphe Excel.

---

## 1. Colle de physique

### Le système
- Enceinte chauffante électrique de **1000 W** (lampes halogènes).
- **Chauffage** : PC → sortie analogique (AO) de la carte → consigne 0-10 V DC → **gradateur** 220 V AC → lampes (0-100 %).
- **Mesure** : sonde **PT100** → **convertisseur** PT100/tension (0-10 V pour 0-150 °C) → entrée analogique (AI) de la carte → PC.
- Carte **ADLink PCI-9111** : CNA (numérique → analogique) pour la consigne, CAN (analogique → numérique) pour la température.

### La sonde PT100 (technologie du capteur)
- C'est une **thermistance métallique en platine** (RTD : *Resistance Temperature Detector*). Sa résistance augmente avec la température (coefficient positif).
- « PT » = platine, « 100 » = **R₀ = 100 Ω à 0 °C**.
- Loi approchée (norme IEC 60751) : **R(T) = R₀ (1 + α T)**, avec **α = 3,85·10⁻³ /°C**, soit environ **0,385 Ω/°C**.
  - 20 °C → environ 107,7 Ω ; 65 °C → environ 125,0 Ω ; 150 °C → environ 157,3 Ω.
  - Loi exacte : Callendar-Van Dusen, R = R₀(1 + A·T + B·T²) pour T ≥ 0 °C.
- Pourquoi le platine : il est stable, la loi est presque linéaire, il est interchangeable (normalisé) et précis. En revanche, il est plus cher et plus lent qu'un thermocouple.
- Classes de précision : classe B ±(0,3 + 0,005·|T|) °C, classe A ±(0,15 + 0,002·|T|) °C.
- Montage 2, 3 ou 4 fils : en 2 fils, la résistance des câbles s'ajoute à la mesure. Les montages 3 et 4 fils compensent cette erreur.
- Mesure : on fait passer un **faible courant** (environ 1 mA) et on mesure la tension (U = R·I). Un courant trop fort provoque un **auto-échauffement** de la sonde, ce qui fausse la mesure.

### Le convertisseur PT100 → tension
- Il transforme R(T) en une tension **linéaire** : 0 V = 0 °C, 10 V = 150 °C.
- Sensibilité : **10 V / 150 °C = 66,7 mV/°C**, soit **T = 15 × U** (c'est la conversion utilisée dans le code, `PENTE_C_PAR_V = 15`).
- Exemples : 1,333 V → 20 °C ; 4,333 V → 65 °C.
- Intérêt : un signal 0-10 V est beaucoup moins sensible aux parasites et aux câbles que quelques ohms de variation.

### Le gradateur et la puissance
- Le gradateur est fait de deux **thyristors tête-bêche ou d'un triac**. Il règle la puissance envoyée aux lampes à partir de la consigne 0-10 V.
- Deux modes de commande :
  - **Angle de phase** : on retarde l'amorçage dans chaque alternance. La puissance n'est pas proportionnelle à l'angle, mais l'électronique du gradateur linéarise.
  - **Train d'ondes** : on laisse passer N périodes entières sur M. P = Pmax × N/M.
- 10 V → 100 % → environ 1000 W ; 5 V → 50 % → environ 500 W.
- En tout-ou-rien, l'appli envoie soit 0 V, soit 10 V.

### La résolution de la carte PCI-9111
| | Version DG | Version HR |
|---|---|---|
| Entrées AI | 12 bits | 16 bits |
| Gamme utilisée | ±10 V (20 V) | ±10 V (20 V) |
| Quantum | 20 / 4096 = **4,88 mV** | 20 / 65536 = **0,305 mV** |
| En température (×15 °C/V) | **0,073 °C** | **0,0046 °C** |

- Sortie AO : 12 bits sur 0-10 V, soit **2,44 mV**, ce qui fait 0,024 % de puissance par pas.
- On reste en ±10 V parce que le signal monte jusqu'à 10 V : une gamme plus petite saturerait. Pour 0-65 °C, on n'utilise que 0 à 4,33 V, donc une partie seulement des codes.
- La résolution est le plus petit écart détectable. Ce n'est pas la précision, qui est surtout limitée par la sonde et le convertisseur.

### La réponse du four
- Pour un échelon de puissance, la réponse ressemble à un **1er ordre**, souvent avec un petit retard : T(t) = T_amb + ΔT_∞ (1 − e^(−t/τ)).
- **Gain statique** K = ΔT_∞ / ΔP (°C/%).
- **Constante de temps τ** : c'est le temps pour atteindre **63 %** de la variation finale. On atteint environ 95 % à 3τ.
- Méthode : on lit ΔT_∞ sur le palier, puis on cherche le temps où T = T_amb + 0,63·ΔT_∞. On peut aussi tracer la tangente à l'origine, qui coupe l'asymptote à t = τ.
- Régulation tout-ou-rien (période 3 s) : la température **oscille autour de la consigne**. À cause de l'inertie thermique, elle dépasse la consigne après la coupure, puis redescend en dessous avant de remonter. Plus le four est lent et la période longue, plus l'oscillation est grande.

### Protocole de mesure (montée en température, pas d'une minute)
1. Noter la température ambiante (bouton « Lire la température »).
2. Effacer la courbe, cliquer sur **Enregistrer**, puis appliquer une puissance fixe (ou lancer la régulation).
3. **Surveiller sans arrêt** : il ne faut jamais dépasser 65 °C. Le bouton rouge coupe la chauffe.
4. Arrêter la chauffe, puis cliquer sur **Exporter CSV** (pas de 60 s) et ouvrir le fichier dans Excel.
5. Dans Excel : sélectionner les colonnes `t (min)` et `T (°C)`, puis Insertion → **Nuage de points avec lignes**. Ajouter un titre et des axes avec leurs unités.
6. Sur le graphe, relever T_amb, ΔT_∞ (ou la tendance) et τ.

---

## 2. Revue de code

### Architecture
- `Four` (`four.h`) est une **interface** (classe abstraite, méthodes virtuelles pures) : `ouvrir`, `fermer`, `appliquerPuissance`, `lireTemperature`.
- Elle a deux implémentations :
  - `FourSimule` : un modèle du 1er ordre pour développer sans la carte.
  - `FourDask` : la vraie carte, via PCIS-DASK.
- `main.cpp` choisit l'une ou l'autre, et `MainWindow` ne connaît que `Four`. C'est du **polymorphisme** : on change de matériel sans toucher à l'IHM.
- `std::unique_ptr<Four>` : la fenêtre possède le four, qui est libéré automatiquement (RAII).

### Appels PCIS-DASK
| Fonction | Rôle |
|---|---|
| `Register_Card(PCI_9111DG, 0)` | ouvre la carte et renvoie un ID (une valeur < 0 indique une erreur) |
| `AO_9111_Config(id, P9111_AO_UNIPOLAR)` | met la sortie en 0..+10 V |
| `AO_VWriteChannel(id, voie, volts)` | envoie la consigne au gradateur |
| `AI_VReadChannel(id, voie, AD_B_10_V, &volts)` | lit la tension du convertisseur |
| `Release_Card(id)` | libère la carte (après avoir mis la chauffe à 0) |

### Régulation tout-ou-rien (`onEchantillon`, toutes les 3 s via `QTimer`)
```
mesurer T
si échec de lecture : couper tout, prévenir
si régulation active :
    si T < consigne : puissance = 100 %
    sinon           : puissance = 0 %
ajouter le point à la courbe
```
- On utilise un `QTimer` plutôt qu'une boucle avec `sleep` : l'IHM reste réactive grâce à la boucle d'événements Qt et au mécanisme signal/slot.
- La consigne est bornée entre l'ambiante et 65 °C, à la fois dans le `QDoubleSpinBox` et par une vérification au démarrage de la régulation.

### Sécurités
- Si la lecture échoue → la chauffe est coupée et le timer arrêté.
- Si T > 65 °C en chauffe manuelle → la chauffe est coupée.
- À la fermeture de la fenêtre (`closeEvent`) et dans le destructeur de `FourDask` → chauffe à 0 et carte libérée.
- Le bouton ARRÊT est hors du groupe « Chauffe manuelle » : il reste actif pendant la régulation.

### Questions probables
- *Pourquoi une interface ?* Pour tester sans matériel et changer d'implémentation sans modifier l'IHM.
- *Que se passe-t-il si la carte est absente ?* `Register_Card` échoue, un message s'affiche et l'appli quitte. L'option `--simu` permet de lancer en simulation.
- *Comment passer des volts aux °C ?* T = 15 × U (convertisseur 0-10 V / 0-150 °C). La valeur est réglable dans `four.ini` sans recompiler.
- *Limite du tout-ou-rien ?* Il oscille autour de la consigne et dépasse à cause de l'inertie. Une amélioration possible : un hystérésis, ou un correcteur PI/PID avec une puissance proportionnelle à l'écart.
