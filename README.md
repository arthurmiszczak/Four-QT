# FourQt : pilotage du four (Qt / C++)

Le projet se fait en deux phases :

1. **Phase 1, partie informatique (maintenant)** : l'application complète tourne avec un **four simulé**. On n'a besoin ni de la carte ni du pilote Adlink.
2. **Phase 2, partie réelle (plus tard)** : on remplace le four simulé par la carte Adlink PCI-9111, sans toucher à l'IHM ni à la régulation.

Les deux phases sont interchangeables grâce à l'interface `Four` (`four.h`). L'IHM ne sait pas si elle parle au vrai four ou au simulé.

## Phase 1 : ce qu'on fait maintenant

### Fichiers utilisés
| Fichier | Rôle |
|---|---|
| `config.h` | Paramètres de l'appli (65 °C, 3 s, sécurité) et du four simulé |
| `four.h` | Interface `Four` : `ouvrir`, `fermer`, `appliquerPuissance`, `lireTemperature` |
| `foursimule.cpp/.h` | Four simulé : modèle thermique du 1er ordre, avec un bruit de mesure |
| `mainwindow.cpp/.h` | IHM, régulation tout-ou-rien, courbe QtCharts |
| `main.cpp` | Crée le four (simulé en phase 1) et la fenêtre |

### Correspondance avec le cahier de recette
| Fonctionnalité | Où |
|---|---|
| Chauffe à une puissance 0-100 % | Groupe « Chauffe manuelle » → `onChauffer()` |
| Arrêt de la chauffe | Bouton rouge « ARRÊT CHAUFFE » → `onArreter()` |
| Lecture one-shot | Bouton « Lire la température » → `onLireTemperature()` |
| Consigne entre l'ambiante et 65 °C | `QDoubleSpinBox` borné dans le constructeur, et vérifié dans `onRegulationBasculee()` |
| Régulation brute, période 3 s | `QTimer` de 3000 ms → `onEchantillon()` : si T < consigne, 100 %, sinon 0 % |
| Courbe T = f(t) | Bouton « Enregistrer » + QtCharts (la consigne est en pointillés pendant la régulation) |
| Mesures pour Excel (partie physique) | Bouton « Exporter CSV » → `onExporterCsv()` : une ligne par minute par défaut, format Excel français (`;` et virgule) |

Sécurités : la chauffe est coupée si la lecture échoue, si T dépasse `T_SECURITE` (65 °C, fiche du TP) en chauffe manuelle, et à la fermeture de l'appli. En régulation, la consigne ne dépasse pas 65 °C, donc le tout-ou-rien coupe déjà la chauffe au-dessus.

Préparation de l'oral (colle de physique + revue de code) : voir `PREPARATION_ORAL.md`.

### Compiler et lancer
1. Installer Qt 5 ou 6 avec le module **Qt Charts** (à cocher dans le Maintenance Tool).
2. Ouvrir `FourQt.pro` dans Qt Creator, compiler, lancer. Le titre de la fenêtre affiche « SIMULATION ».

### Régler le four simulé (`config.h`)
- `SIMU_T_AMBIANTE`, `SIMU_GAIN`, `SIMU_TAU` : le comportement thermique. Par défaut, le four atteint 81 °C au maximum, avec une constante de temps de 90 s.
- `SIMU_BRUIT` : le bruit de mesure (0 pour une courbe lisse).
- `SIMU_ACCELERATION` : mettre par exemple 10 pour voir une régulation complète en quelques dizaines de secondes. Remettre 1 pour la démo.

## Phase 2 : plus tard, avec le vrai four
Ces fichiers sont déjà écrits mais **ne sont pas compilés en phase 1** :

| Fichier | Rôle |
|---|---|
| `config_carte.h` | Câblage : voies AO/AI (`A VERIFIER`), 10 V = 100 %, conversion 15 °C/V (0-10 V = 0-150 °C, fiche du TP) |
| `fourdask.cpp/.h` | Accès à la carte via PCIS-DASK (`Register_Card`, `AO_9111_Config`, `AO_VWriteChannel`, `AI_VReadChannel`, `Release_Card`) |

Étapes :
1. Sur le PC du four, installer le pilote et le SDK (`Pilotes 9111/Windows/setup.exe`).
2. Compléter `config_carte.h` avec le câblage réel (à demander au prof ou à relever sur le banc).
3. Activer `CONFIG += dask` dans `FourQt.pro`. Vérifier `DASK_DIR` et le nom de la `.lib` (32 ou 64 bits, à faire correspondre au kit Qt MSVC).
4. Premier essai : une puissance faible et une lecture one-shot, pour valider la conversion en °C.

Le lancement avec `--simu` repasse en simulation même quand la carte est compilée.

## Ouvrir dans Visual Studio (CMake)
Prérequis : le kit **MSVC 2022 64-bit** de Qt 6.12.0, installé avec le Qt Maintenance Tool (dans `C:\Qt\6.12.0\msvc2022_64`).

1. Visual Studio → **Ouvrir un dossier local** → `C:\Projets\FourQt`.
2. En haut, choisir le preset **Debug (simulation)**, puis la cible de démarrage **FourQt.exe**.
3. **F5**. Les DLL Qt sont copiées automatiquement à côté de l'exe (windeployqt).

Le preset **Carte PCI-9111 (phase 2)** active la carte (`FOUR_DASK=ON`). Les fichiers compilés vont dans `out/`.
Qt Creator peut ouvrir au choix `FourQt.pro` ou `CMakeLists.txt`.

## Modifier le visuel (Qt Designer)
Le visuel est dans **`mainwindow.ui`**. Pour l'ouvrir dans Qt Designer : double-clic dans Visual Studio (avec Qt VS Tools configuré), ou `C:\Qt\6.12.0\msvc2022_64\bin\designer.exe`.
Tu peux tout changer : disposition, couleurs, polices, textes, ajout d'images ou de widgets décoratifs.

**Règle à respecter** : le code retrouve les widgets par leur **objectName** (propriété en haut à droite dans Designer).
Ces widgets doivent exister, avec ce nom et ce type :

| objectName | Type | Rôle |
|---|---|---|
| `grpChauffe` | QGroupBox (ou QWidget) | Contient la chauffe manuelle (désactivé pendant la régulation) |
| `sliderPuissance` | QSlider | Puissance 0-100 |
| `spinPuissance` | QSpinBox | Puissance 0-100 |
| `btnChauffer` | QPushButton | Lancer la chauffe |
| `btnArreter` | QPushButton | Arrêt chauffe (ne pas le mettre dans `grpChauffe`) |
| `lblPuissance` | QLabel | Puissance appliquée |
| `btnLire` | QPushButton | Lecture one-shot |
| `lblTemperature` | QLabel | Température affichée |
| `spinConsigne` | QDoubleSpinBox | Consigne |
| `btnRegulation` | QPushButton, **checkable** | Démarrer / arrêter la régulation |
| `lblEtatRegul` | QLabel | État de la régulation |
| `btnAcquisition` | QPushButton, **checkable** | Enregistrer la courbe |
| `btnEffacer` | QPushButton | Effacer la courbe |
| `zoneCourbe` | QWidget **vide** | Le graphique est inséré dedans par le code |

Si un nom manque ou est mal écrit, la compilation échoue avec `'class Ui::MainWindow' has no member named 'xxx'`.

### Mise à jour : éléments facultatifs
`btnLire`, `btnAcquisition`, `btnEffacer`, `btnExporter` et `zoneCourbe` sont **facultatifs** : s'ils sont retirés du `.ui`, la fonction correspondante disparaît simplement.
La température est mesurée et affichée automatiquement toutes les 3 s.
⚠️ Le cahier de recette demande une lecture one-shot par bouton et une courbe T = f(t) : sans ces éléments, ces deux lignes seront NOK.

## Phase 2 : connexion au vrai four (mise à jour)
- Le SDK 64 bits utilise `Dask64.h` / `PCI-Dask64.lib` (installés dans `C:\ADLINK\PCIS-DASK`).
- Le câblage est lu dans **`four.ini`**, à côté de `FourQt.exe`. Il est créé automatiquement avec les valeurs de `config_carte.h` : on peut changer les voies ou la conversion sur le PC du four sans recompiler.
- « Lire la température » affiche aussi la **tension brute** dans la barre d'état, pour l'étalonnage.
- Dans Visual Studio, le preset **Carte PCI-9111 (phase 2)** compile cette version (dans `out\build\carte`).
- Le dossier `C:\Projets\FourQt_PC_four` est une version prête à copier sur le PC du four (voir son LISEZMOI.txt).
