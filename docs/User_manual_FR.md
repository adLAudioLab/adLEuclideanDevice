# adLEuclideanDevice — Manuel utilisateur

adLAudioLab · V0.4.64

Séquenceur euclidien MIDI à quatre pistes

Rythmes · Mélodies · Accords · Arpèges

adLEuclideanDevice est un séquenceur MIDI euclidien à quatre pistes. Chaque piste peut produire des événements de percussion (**DRUM**), une séquence de notes (**NOTE**) ou une progression d’accords (**CHORD**). Les pistes NOTE peuvent suivre l’harmonie théorique d’une piste CHORD.

## 1. Comprendre le principe musical du plugin

Le moteur associe deux séquences distinctes :

- Le cycle euclidien fixe les positions des déclenchements MIDI (TRIGS) selon STEPS, TRIGS, ROTATE et DIVISION.
- La séquence musicale détermine ce que déclenche chaque déclenchement : une note fixe en DRUM, un degré de gamme en NOTE ou une position d’accord en CHORD.

Les longueurs des cycles rythmiques et des séquences musicales sont indépendantes.

### 1.1 Quatre pistes, trois rôles

Les quatre pistes (**TRACK 01** à **TRACK 04**) se configurent indépendamment en DRUM, NOTE ou CHORD. Une piste NOTE choisit librement la piste CHORD qu’elle suit grâce au paramètre SOURCE.

### 1.2 Ce qui est audible et ce qui reste théorique

Chaque déclenchement théorique fait avancer l’index de la séquence NOTE ou CHORD, même lorsque PROB supprime l’émission MIDI ou lorsque MUTE est actif. Les fonctions TONES et PASSING suivent l’accord théorique de la piste source, même si cet accord n’est pas entendu.

## 2. Installation et utilisation dans un DAW

adLEuclideanDevice se compile aux formats VST3, CLAP et LV2. Il génère des messages MIDI destinés à un instrument logiciel ou matériel ; il ne possède pas de moteur sonore interne.

Installer le fichier .clap ou les dossiers complets .vst3 et .lv2 dans les chemins de recherche correspondants du DAW, puis relancer son analyse des plugins. Le support de la sortie MIDI dépend de l’hôte. Le Standalone expérimental ouvre l’interface. Il ne dispose ni d’une horloge interne ni d’un transport autonome.

Sous Windows x64, le LV2 V0.4.53 a été testé dans REAPER : lecture en 4/4 et 6/8, démarrage à la mesure 5, arrêt et reprise, boucle, changement de tempo et transition 4/4 vers 6/8. Ces essais fonctionnels ne certifient pas l’identité temporelle des événements MIDI entre formats ni la compatibilité avec tous les hôtes.

### 2.1 Chaîne de travail de base

1.  Charger **adLEuclideanDevice** dans une piste du DAW.
2.  Acheminer sa sortie MIDI vers un instrument, en insérant celui-ci après le séquenceur dans la chaîne d’effets ou en utilisant le routage MIDI de l’hôte.
3.  Configurer les canaux MIDI de réception de l’instrument selon les réglages CH du plugin.
4.  Démarrer le transport. Le séquenceur suit le tempo, la position musicale PPQ et l’état de lecture transmis par le DAW.

Le plugin transmet l’audio stéréo entrant sans le modifier, mais **remplace les événements MIDI entrants** par les événements qu’il génère.

### 2.2 Indicateur de synchronisation

L’indicateur de synchronisation renseigne sur les informations reçues du DAW.

|                      |                                                                 |
|----------------------|-----------------------------------------------------------------|
| HOST SYNC / PLAYING  | Position PPQ et tempo disponibles ; transport en lecture.       |
| HOST SYNC / STOP     | Informations de synchronisation disponibles ; transport arrêté. |
| WAITING FOR HOST | Position musicale indisponible ou non valide.                   |

### 2.3 Canaux MIDI

Chaque piste possède un réglage **CH (1 à 16)**. Il définit le canal des messages MIDI émis pour acheminer les parties vers des instruments ou canaux de réception distincts.

## 3. Repérer les éléments de l’interface

La façade regroupe quatre pistes sur une même platine. Un clic droit sur le fond permet de choisir White ou Black. La fenêtre CHORD reprend ce choix. Le trait sous le numéro de piste s’allume au départ des notes MIDI. La version apparaît sous l’état de synchronisation.

Les commandes communes restent fixes quand le mode change. Les commandes indisponibles sont masquées. La fenêtre conserve les proportions de la façade de référence (1280 × 926). L’échelle initiale de 90 % est réglable de 70 à 150 %. La fenêtre CHORD suit la même échelle. Le plugin mémorise la taille et le thème par instance. Chaque piste comporte les éléments suivants.

1.  **Paramètres de mode** : sélection DRUM / NOTE / CHORD, tonalité, gamme, longueur de séquence et fonctions d’harmonisation selon le mode choisi.
2.  Séquence rythmique : grille euclidienne et commandes STEPS, TRIGS, ROTATE, DIVISION, VEL, GATE et CH, ainsi que le réglage de note ou d’octave applicable.
3.  **Séquence musicale** : jusqu’à 16 degrés en NOTE ou 16 positions d’accords en CHORD.

La grille rythmique comporte au maximum 32 steps ; la séquence NOTE ou CHORD comporte au maximum 16 positions. Le step courant est indiqué pendant la lecture. En mode NOTE, les degrés peuvent être modifiés depuis leurs éditeurs ; en CHORD, chaque position ouvre ses paramètres d’accord et de jeu.

## 4. Les réglages communs aux quatre pistes

### 4.1 STEPS, TRIGS et ROTATE

|        |               |                                                                                   |
|--------|---------------|-----------------------------------------------------------------------------------|
| STEPS  | 1 à 32        | Nombre de positions qui constituent le cycle euclidien d’une piste.               |
| TRIGS  | 0 à STEPS     | Nombre de déclenchements répartis aussi régulièrement que possible dans ce cycle. |
| ROTATE | 0 à STEPS − 1 | Fait tourner le motif à l’intérieur du cycle, sans changer le nombre de TRIGS.    |

TRIGS = 0 ne produit aucun déclenchement ; TRIGS = STEPS active tous les steps. La grille résulte du calcul euclidien et ne permet pas l’édition libre de chaque case.

### 4.2 DIVISION : la durée d’un step

**DIVISION** fixe la durée musicale d’un step, pour chaque piste indépendamment. Valeurs : **1/4, 1/8, 1/16, 1/32** et leurs versions en triolet **1/4T, 1/8T, 1/16T, 1/32T**. Le suffixe **T** désigne un triolet. La durée du cycle euclidien est égale à **STEPS × durée de DIVISION** et suit le tempo de l’hôte.

### 4.3 VEL et GATE

**VEL (1 à 127)** fixe la vélocité MIDI de base.

**GATE (5 à 95 %)** fixe la durée des notes en proportion de la durée d’un step de la piste. Il s’applique à DRUM, NOTE, BLOCK et STRUM. Le mode ARP utilise un réglage **ARP GATE** distinct.

### 4.4 CH, PROB, VEL VAR et MUTE

**CH (1 à 16)** définit le canal MIDI d’émission. **MUTE** suspend la sortie MIDI de la piste sans interrompre la progression théorique des positions NOTE ou CHORD.

PROB (0 à 100 %) définit la probabilité d’émission de chaque déclenchement. Chaque déclenchement éligible fait l’objet d’un nouveau tirage, y compris après un retour de boucle du DAW. L’index NOTE ou CHORD progresse indépendamment du résultat de PROB.

**VEL VAR (0 à 63)** fait varier la vélocité des notes jouées dans un écart borné autour de VEL, avec respect des limites MIDI 1–127. Cette variation dépend également de la position musicale : une position PPQ identique peut retrouver la même valeur.

## 5. Mode DRUM : créer un rythme de percussion

En mode DRUM, chaque déclenchement émis déclenche une seule hauteur MIDI fixe.

- **MIDI NOTE (0 à 127)** définit le numéro de note envoyé. Son affectation sonore dépend de l’instrument récepteur.
- STEPS, TRIGS, ROTATE et DIVISION déterminent les déclenchements.
- **VEL, VEL VAR, GATE, PROB, CH et MUTE** déterminent la vélocité, la durée, la probabilité et l’acheminement des messages MIDI.

## 6. Mode NOTE : construire une mélodie

NOTE utilise les TRIGS du rythme euclidien pour parcourir une liste de degrés mélodiques.

### 6.1 KEY, SCALE et OCTAVE

**KEY** choisit la fondamentale de la mélodie parmi les douze classes de notes (C, C#, D, Eb, E, F, F#, G, Ab, A, Bb, B). **SCALE** choisit l’organisation des intervalles. **OCTAVE (-1 à 8)** détermine le registre de départ ; **C4 correspond au MIDI 60** dans le plugin.

Les dix gammes disponibles sont :

|                  |                                                    |
|------------------|----------------------------------------------------|
| Chromatic        | Les douze demi-tons ; aucune sélection diatonique. |
| Major            | Gamme majeure à sept notes.                        |
| Natural minor    | Mineur naturel.                                    |
| Harmonic minor   | Mineur harmonique, avec septième degré relevé.     |
| Dorian           | Mode dorien.                                       |
| Phrygian         | Mode phrygien.                                     |
| Mixolydian       | Mode mixolydien.                                   |
| Major pentatonic | Pentatonique majeure, cinq notes.                  |
| Minor pentatonic | Pentatonique mineure, cinq notes.                  |
| Blues            | Gamme blues à six notes.                           |

La KEY d’une piste NOTE est indépendante de la KEY de sa source CHORD. Les fonctions TONES et PASSING peuvent ensuite ajuster les hauteurs de la mélodie aux accords théoriques.

### 6.2 MELODY LENGTH et les seize cases

**MELODY LENGTH (1 à 16)** définit le nombre de positions utilisées dans la séquence mélodique. Chaque position contient un **degré de 1 à 15** associé à la gamme sélectionnée. Les degrés qui dépassent le nombre de notes de la gamme poursuivent celle-ci dans les octaves supérieures.

À chaque déclenchement théorique, la séquence passe au degré suivant, indépendamment de la longueur du cycle euclidien. Les cases situées au-delà de MELODY LENGTH ne sont pas parcourues.

### 6.3 Infobulles au survol

Les infobulles des degrés NOTE peuvent afficher la note programmée, son aperçu après harmonisation et, lorsqu’elles sont disponibles, la source CHORD et l’harmonie théorique utilisée.

En mode PASSING, la note effectivement jouée peut dépendre du placement rythmique du déclenchement et de l’accord actif au déclenchement ; l’aperçu n’est donc pas nécessairement fixe au cours de la lecture.

## 7. Harmonisation NOTE : OFF, TONES et PASSING

Le paramètre HARMONY, disponible sur les pistes NOTE, comporte trois modes. SOURCE choisit la piste T1, T2, T3 ou T4 à suivre. Si SOURCE ne désigne pas une piste CHORD comportant au moins un TRIGS, ou si aucun accord théorique n’est encore disponible, la mélodie conserve ses hauteurs propres. MUTE et PROB de la source ne suppriment pas son harmonie théorique.

### 7.1 OFF : respecter exactement la mélodie programmée

**OFF** joue les degrés mélodiques selon KEY, SCALE et OCTAVE, sans harmonisation à partir d’une piste CHORD.

### 7.2 TONES : rester sur les notes de l’accord

**TONES** remplace chaque hauteur mélodique par la hauteur la plus proche appartenant aux notes de l’accord théorique courant. En cas d’égalité de distance, la note la plus grave est choisie. Les renversements du voicing n’affectent pas les classes de notes utilisées pour cette harmonisation.

### 7.3 PASSING : notes de passage mélodiques

**PASSING** part du même ensemble de notes que TONES, mais peut conserver une note étrangère à l’accord lorsqu’elle fonctionne comme une note de passage.

Une note étrangère est conservée seulement si la séquence comporte au moins trois positions et si ses deux voisines programmées sont des notes de l’accord, avec un mouvement continu ascendant ou descendant de un ou deux demi-tons de chaque côté. En lecture, le déclenchement doit aussi se trouver entre deux déclenchements NOTE théoriques, hors des multiples de deux noires PPQ et hors d’un nouveau déclenchement CHORD. La durée ne doit pas dépasser une croche, le déclenchement suivant doit être à une noire au maximum et la note doit finir avant celui-ci. Aucun déclenchement CHORD ne doit intervenir après le déclenchement NOTE précédent et jusqu’au suivant inclus. Sinon, TONES s’applique. Cette règle métrique est fixe, indépendamment de la signature rythmique.

## 8. Mode CHORD : programmer une progression

En mode CHORD, chaque déclenchement théorique fait avancer la progression ; seuls les déclenchements autorisés par PROB et MUTE émettent des notes. Chaque position possède son propre accord et ses propres paramètres de jeu.

### 8.1 KEY, SCALE, OCTAVE

**KEY** transpose l’ensemble des fondamentales de la progression, y compris en mode FREE, en conservant les qualités et les rapports entre les accords.

En mode CHORD, SCALE est masquée en FREE. Elle définit le contexte de gamme employé par les aides TONAL et HARMONIC. Elle ne modifie pas automatiquement les accords déjà programmés.

**OCTAVE (−1 à 8)** définit le registre général de la piste. Chaque accord dispose en outre de son propre réglage OCT.

### 8.2 CHORD LENGTH et la progression indépendante

CHORD LENGTH (1 à 16) fixe le nombre de positions d’accord utilisées. Chaque déclenchement théorique passe à la position suivante, même lorsque PROB ou MUTE empêche son émission.

Lors d’un retour de boucle reconnu par le DAW, la progression NOTE/CHORD peut continuer sans repartir de la première position. Un redémarrage du transport ou un déplacement manuel de la position de lecture peut réancrer la séquence sur la position musicale.

### 8.3 VOICE VAR

**VOICE VAR (0 à 100 %)** contrôle la probabilité de déplacer une seule voix d’un accord joué d’une octave vers le haut ou vers le bas. La qualité et les notes constitutives de l’accord ne changent pas.

La sélection de voix dépend de la position musicale et peut se reproduire à une position PPQ identique, contrairement au nouveau tirage de PROB à chaque déclenchement.

## 9. Les 23 qualités d’accords disponibles

Le moteur contient 23 structures d’accords. Toutes sont accessibles dans le popup via QUALITY et évaluées par HARMONIC. Voici les 23 qualités du catalogue, avec leurs intervalles par rapport à la fondamentale.

|       |                                      |                   |
|-------|--------------------------------------|-------------------|
| maj   | Triade majeure                       | 1–3–5             |
| m     | Triade mineure                       | 1–♭3–5            |
| dim   | Triade diminuée                      | 1–♭3–♭5           |
| aug   | Triade augmentée                     | 1–3–♯5            |
| 7     | Septième de dominante                | 1–3–5–♭7          |
| maj7  | Septième majeure                     | 1–3–5–7           |
| m7    | Septième mineure                     | 1–♭3–5–♭7         |
| m7b5  | Demi-diminué                         | 1–♭3–♭5–♭7        |
| dim7  | Septième diminuée                    | 1–♭3–♭5–♭♭7       |
| mMaj7 | Mineur avec septième majeure         | 1–♭3–5–7          |
| 9     | Dominante avec neuvième              | 1–3–5–♭7–9        |
| maj9  | Septième majeure et neuvième         | 1–3–5–7–9         |
| m9    | Mineur neuvième                      | 1–♭3–5–♭7–9       |
| 7b9   | Dominante avec neuvième bémol        | 1–3–5–♭7–♭9       |
| 7#9   | Dominante avec neuvième dièse        | 1–3–5–♭7–♯9       |
| 11    | Dominante avec neuvième et onzième   | 1–3–5–♭7–9–11     |
| m11   | Mineur avec neuvième et onzième      | 1–♭3–5–♭7–9–11    |
| 13    | Dominante jusqu’à la treizième       | 1–3–5–♭7–9–11–13  |
| m13   | Mineur jusqu’à la treizième          | 1–♭3–5–♭7–9–11–13 |
| sus2  | Seconde suspendue, sans tierce       | 1–2–5             |
| sus4  | Quarte suspendue, sans tierce        | 1–4–5             |
| 7sus4 | Septième suspendue avec quarte       | 1–4–5–♭7          |
| add9  | Triade majeure avec neuvième ajoutée | 1–3–5–9           |

Les accords 13 et m13 comprennent les sept notes du catalogue. Si le voicing de base dépasse les limites MIDI 0–127, il est transposé intégralement par octaves afin de conserver ses classes de notes.

## 10. Le popup CHORD : HARMONIE et JEU

Chaque position CHORD possède deux groupes de réglages dans son popup : **HARMONIE** (fondamentale, qualité, renversement et octave) et **JEU** (BLOCK, STRUM ou ARP, avec leurs paramètres). Les modifications peuvent être préécoutées avant validation.

### 10.1 Les quatre contrôles harmoniques

|         |                                                           |                               |
|---------|-----------------------------------------------------------|-------------------------------|
| ROOT    | Fondamentale audible de cette case                        | Les 12 notes chromatiques     |
| QUALITY | Structure de l’accord                                     | Les 23 qualités du chapitre 9 |
| INV.    | Renversement : remonte certaines voix graves d’une octave | 0 à 6                         |
| OCT.    | Décalage de registre propre à l’accord                    | −2 à +3                       |

INV. = 0 conserve la disposition de base. Le nombre de voix remontées d’une octave est le reste de la division de INV. par le nombre de notes de la structure. Pour une triade, les valeurs 0, 3 et 6 donnent donc la même disposition. OCT. est différent de OCT LOW / OCT HIGH de l’arpégiateur : OCT. transpose l’accord entier, tandis que LOW/HIGH étendent les notes parcourues par ARP.

### 10.2 Préécoute et validation

**ORIGINAL** rétablit la fondamentale, la qualité, le renversement et l’octave mémorisés de l’accord, sans annuler les réglages JEU en cours d’édition.

**APPLY** enregistre ensemble l’accord et les paramètres JEU de cette position. **CANCEL** ou la fermeture sans APPLY abandonne les modifications.

La sélection d’une suggestion harmonique modifie la préécoute ; changer d’intention ou de page de propositions ne valide pas à lui seul l’accord.

## 11. Modes HARMONY CHORD

Le paramètre HARMONY des pistes CHORD distingue trois modes de choix des accords : FREE, TONAL et HARMONIC. Les aides à l’harmonisation proposent des accords pendant l’édition ; elles ne réécrivent pas automatiquement les positions de la progression pendant la lecture.

### 11.1 FREE

**FREE** permet de choisir directement ROOT et QUALITY sans recourir à des propositions harmoniques. KEY continue de transposer la progression.

### 11.2 TONAL

TONAL propose les accords des sept degrés de la gamme harmonique de référence, en privilégiant les accords de septième lorsqu’ils existent dans le catalogue, sinon les triades. La première proposition dépend de la position éditée ; les autres suivent l’ordre des degrés, sans doublon de fondamentale. Les sept propositions sont réparties sur deux pages. Chromatic et Major pentatonic utilisent Major ; Minor pentatonic et Blues utilisent Natural minor. Les gammes à sept notes sont utilisées directement. Les propositions peuvent donc contenir des notes étrangères à la gamme pentatonique ou blues sélectionnée. La sélection et la validation restent manuelles.

### 11.3 HARMONIC : cinq intentions

HARMONIC évalue les 23 qualités sur les douze fondamentales, puis classe des propositions en fonction des accords voisins, de l’ensemble de la progression cyclique, de KEY et de SCALE.

|            |                                                                                                                            |
|------------|----------------------------------------------------------------------------------------------------------------------------|
| COULEUR    | Une identité harmonique ou une texture, sans imposer une fonction tonale.                                                  |
| TENSION    | Un accord qui crée une attente, souvent dirigée vers l’accord suivant.                                                     |
| RÉSOLUTION | Une réponse ou un point de repos après ce qui précède.                                                                     |
| TRANSITION | Une liaison naturelle avec les accords précédent et suivant, notamment par les notes communes et les déplacements de voix. |
| SURPRISE   | Une proposition moins attendue mais qui conserve des liens harmoniques identifiables.                                      |

L’intention sélectionnée initialement est **COULEUR** sur la première position et **TENSION** sur les autres. Chacune des cinq intentions reste disponible sur toute position CHORD.

### 11.4 Les quatre familles de COULEUR

|             |                                                                                   |
|-------------|-----------------------------------------------------------------------------------|
| ÉPURÉ       | Structures simples, accords peu chargés, sonorités suspendues ou directes.        |
| ENVELOPPANT | Septièmes, neuvièmes et enrichissements donnant davantage de matière harmonique.  |
| FLOTTANT    | Accords suspendus, ouverts ou ambigus, sans résolution évidente.                  |
| TROUBLE     | Frictions, altérations, accords diminués ou augmentés et rapports plus instables. |

Une même qualité d’accord peut apparaître dans plusieurs familles. Ces noms expriment des **préférences souples**, pas des restrictions. La couleur choisie oriente le classement : elle ne retire pas arbitrairement des accords du catalogue.

### 11.5 Présentation des propositions

HARMONIC affiche six accords par page, sur deux rangées et trois colonnes : CLASSIQUE, CRÉATIF et AUDACIEUX. Ces catégories évaluent chaque proposition par rapport au contexte harmonique, sans attribuer un niveau fixe à une qualité d’accord.

Le guide propose **deux à quatre pages**, accessibles par leur numéro. Le contexte harmonique, l’intention et la famille COULEUR influencent le classement. Un accord suggéré n’est enregistré qu’après sélection et validation par APPLY.

## 12. Modes BLOCK et STRUM

Chaque position CHORD dispose de son propre mode de jeu : **BLOCK**, **STRUM** ou **ARP**.

### 12.1 BLOCK

**BLOCK** émet simultanément les notes de l’accord. Leur durée MIDI dépend du GATE de la piste.

### 12.2 STRUM

STRUM UP joue les notes du grave vers l’aigu ; STRUM DOWN les joue de l’aigu vers le grave. Chaque déclenchement déclenche un seul balayage, dont les notes peuvent se superposer.

Les intervalles entre les attaques diminuent progressivement au cours du geste ; de légères variations temporelles et de vélocité sont appliquées.

Le réglage GESTE ORGANIQUE (0 à 100) définit la durée du balayage, de BREF à LONG, avec NATUREL au centre. Pour quatre notes, les durées de référence sont 23 ms, 50 ms et 120 ms. Pour un accord de N notes, ces durées sont multipliées par (N − 1)/3.

Lorsqu’un nouveau déclenchement CHORD théorique survient avant la fin du balayage, les attaques restantes sont annulées et les notes en cours sont arrêtées par Note Off.

## 13. Les huit parcours ARP

En mode ARP, les hauteurs de l’accord, éventuellement étendues par OCT LOW/HIGH, sont parcourues à la cadence RATE. Le parcours se répète jusqu’au prochain déclenchement CHORD théorique.

|             |                                                                                                               |
|-------------|---------------------------------------------------------------------------------------------------------------|
| UP          | Parcourt les hauteurs disponibles du grave vers l’aigu, puis recommence.                                      |
| DOWN        | Parcourt les hauteurs disponibles de l’aigu vers le grave, puis recommence.                                   |
| UP/DOWN     | Monte puis redescend, sans répéter les extrémités au demi-tour.                                               |
| RANDOM      | Choisit les notes dans un ordre aléatoire, en évitant une répétition immédiate lorsqu’il y a plusieurs notes. |
| DUAL        | Joue deux notes simultanément à chaque subdivision ; la paire progresse d’une position à la suivante.         |
| BASS+UP     | Une note d’ancrage grave accompagne un parcours ascendant des autres notes.                                   |
| BASS+RANDOM | Une note d’ancrage grave accompagne un parcours aléatoire des autres notes.                                   |
| TOP+UP      | Une note d’ancrage aiguë accompagne un parcours ascendant des autres notes.                                   |

En **DUAL**, chaque subdivision joue la note de la position courante et sa voisine dans le cycle. En **BASS+UP**, **BASS+RANDOM** et **TOP+UP**, une note distincte est réservée à l’ancrage, tandis que les autres notes suivent le parcours choisi.

Les attaques commencent au déclenchement puis suivent les subdivisions de RATE. Un nouveau déclenchement CHORD théorique interrompt le parcours en cours.

## 14. Les réglages de l’arpégiateur

### 14.1 RATE

RATE fixe la cadence des attaques ARP à partir du tempo et de la position musicale PPQ fournis par le DAW. Valeurs : 1/8, 1/16, 1/32, 1/8T, 1/16T, 1/32T. Le parcours démarre au déclenchement CHORD puis suit ces subdivisions jusqu’au prochain déclenchement.

### 14.2 ARP GATE : articulation propre à l’arpège

**ARP GATE (10 à 100 %)** détermine la durée MIDI de chaque attaque en proportion de l’intervalle RATE. Une valeur basse produit des notes détachées ; une valeur élevée les maintient davantage.

### 14.3 OCT LOW et OCT HIGH : ouvrir le registre

Ces deux réglages sont indépendants, et propres à chaque accord :

- **OCT LOW : −2, −1 ou 0** : permet d’ajouter des notes une ou deux octaves en dessous du voicing.
- **OCT HIGH : 0, +1 ou +2** : permet d’ajouter des notes une ou deux octaves au-dessus du voicing.

**0 / 0** signifie : seulement les hauteurs d’origine. **−1 / +1** ouvre le registre des deux côtés. Les notes créées hors de la plage MIDI 0–127 sont ignorées ; les éventuels doublons de hauteur sont supprimés.

Le réglage OCT de l’accord et OCT LOW/HIGH n’ont pas le même rôle : le premier **déplace tout l’accord** ; les seconds **agrandissent la collection de notes parcourues par ARP**.

### 14.4 NOTE D’ANCRAGE — HOLD vers PULSE

Dans les parcours BASS+UP, BASS+RANDOM et TOP+UP, une note de l’accord est isolée des autres pour servir de point d’appui indépendant. La note la plus grave est utilisée pour les parcours BASS ; la plus aiguë pour TOP, après VOICE VAR et l’extension OCT LOW/HIGH. Les autres hauteurs constituent le parcours principal de l’arpège.

La note d’ancrage peut rester tenue ou être réattaquée selon le réglage **NOTE D’ANCRAGE**. Les cinq positions déterminent la cadence de cette voix sans modifier le parcours des autres notes.

Il possède cinq positions :

|       |                                                                           |
|-------|---------------------------------------------------------------------------|
| HOLD  | Déclenchée au début puis tenue jusqu’au prochain déclenchement théorique. |
| 8     | Réattaque toutes les 8 subdivisions ARP.                                  |
| 4     | Réattaque toutes les 4 subdivisions.                                      |
| 2     | Réattaque toutes les 2 subdivisions.                                      |
| PULSE | Réattaque à chaque subdivision ARP.                                       |

Aux positions 8, 4 et 2, un Note Off intervient avant chaque réattaque, à environ 90 % de l’intervalle correspondant. Le réglage est conservé lors d’un passage à un parcours sans ancrage ; la commande est alors masquée. Les silences GROOVE ne suppriment pas les attaques de la note d’ancrage.

### 14.5 Fin et relance d’un arpège

Chaque nouveau déclenchement CHORD théorique, qu’il soit émis ou supprimé par PROB, interrompt l’arpège précédent. Les notes actives reçoivent leur Note Off et les attaques restantes sont annulées.

Si le nouveau déclenchement est joué, un nouvel arpège démarre ; sinon, la piste CHORD reste silencieuse jusqu’au prochain déclenchement effectivement joué.

## 15. GROOVE ARP

**GROOVE ARP** module les vélocités, les durées et, selon le mode choisi, la présence de certaines attaques à l’intérieur de l’arpège.

|          |                                                                                          |
|----------|------------------------------------------------------------------------------------------|
| DROIT    | Débit régulier, sans variation supplémentaire de GROOVE.                                 |
| ACCENTS  | Motif de vélocités et de durées différenciées sur huit subdivisions.                     |
| AÉRÉ     | Variations d’accents et de durées, avec suppression possible de certaines attaques.      |
| ÉVOLUTIF | Variation des accents, des durées et des silences au fil des répétitions et des phrases. |

INTENSITÉ (0 à 100) détermine l’amplitude des variations de vélocité et de durée ; à 0, aucune variation n’est appliquée. La commande est masquée en mode DROIT. AÉRÉ ajoute deux silences par cycle de huit subdivisions à partir de 40, puis un troisième à partir de 85. ÉVOLUTIF ajoute un silence mobile à partir de 45, puis un second à partir de 85. Sa phase évolue avec les répétitions de la position CHORD et les groupes de huit subdivisions. GROOVE ne modifie ni RATE ni l’ordre du parcours.

GROOVE ARP se combine avec PROB (émission du déclenchement), VEL VAR (variation de vélocité), VOICE VAR (déplacement d’une voix de l’accord) et les réglages de note d’ancrage (articulation de la voix indépendante).

## 16. Probabilités, variations et cycles indépendants

### 16.1 Progression sur les déclenchements théoriques

La séquence NOTE ou CHORD avance à chaque déclenchement théorique, indépendamment du résultat de PROB. Un événement supprimé ne sera pas rejoué au déclenchement suivant : ce déclenchement déclenchera la position suivante.

### 16.2 Trois formes de variation différentes

|           |                                                                |                                                             |
|-----------|----------------------------------------------------------------|-------------------------------------------------------------|
| PROB      | À chaque déclenchement éligible, avec nouveau tirage aléatoire | Joue ou supprime l’événement entier.                        |
| VEL VAR   | Sur la vélocité des événements joués                           | Change l’intensité MIDI, dans un écart borné autour de VEL. |
| VOICE VAR | En CHORD, au déclenchement joué                                | Déplace éventuellement une seule voix de ±1 octave.         |

La distinction importante est que **PROB est aléatoire à chaque passage réel**, alors que les variations VEL VAR et VOICE VAR gardent actuellement une composante liée à la position PPQ. Il ne faut pas confondre non plus **VOICE VAR**, qui change le voicing de l’accord, avec **GROOVE ARP**, qui change l’articulation de ses notes.

### 16.3 Les trois horloges de la composition

Trois cadences peuvent se superposer :

1.  **Cycle euclidien** : STEPS × DIVISION.
2.  **Séquence NOTE ou CHORD** : longueur de la liste de degrés ou d’accords.
3.  **ARP** : cadence interne RATE.

### 16.4 Boucles, arrêt et changements de réglages

Lors d’un retour de boucle reconnu comme tel par le DAW, l’index NOTE ou CHORD peut continuer sa progression. Un STOP / PLAY, un déplacement manuel du curseur ou une modification de STEPS, TRIGS, ROTATE ou DIVISION peut réancrer la séquence sur la position musicale fournie par l’hôte.

Les notes MIDI actives sont interrompues par des messages Note Off lorsque le transport ou une phrase ARP est interrompu.

## 17. Préécoute, validation et sauvegarde

### 17.1 Préécoute non destructive dans le popup CHORD

Les modifications apportées dans le popup CHORD peuvent être préécoutées en MIDI avant leur enregistrement.

- **APPLY** enregistre l’accord et les réglages JEU de la position.
- **CANCEL** abandonne les modifications.
- **ORIGINAL** restaure la fondamentale, la qualité, le renversement et l’octave initialement mémorisés, sans réinitialiser les réglages JEU en cours.

Un choix de suggestion peut être entendu au prochain déclenchement de la position concernée ; le changement de page ne modifie pas à lui seul l’accord.

### 17.2 Sauvegarde et restauration

L’état du plugin enregistre les réglages des pistes, les positions de séquences NOTE et CHORD et les paramètres de jeu propres à chaque position d’accord. La sauvegarde du projet ou d’un preset dans le DAW permet de restaurer ces paramètres ainsi que la largeur mémorisée de l’interface. La compatibilité des presets entre formats n’est pas garantie.

Le plugin ne dispose pas d’un navigateur de presets interne distinct ni d’une commande dédiée à l’export MIDI. La capture des événements MIDI dépend des fonctions de l’hôte.

## 18. Dépannage et situations particulières

|                                                    |                                                                                                                                                                       |
|----------------------------------------------------|-----------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| Aucun son                                          | Vérifier le routage MIDI vers l’instrument, les canaux de réception et l’état du transport du DAW.                                                                    |
| WAITING FOR HOST                               | Vérifier que le DAW transmet un tempo et une position musicale PPQ valides.                                                                                           |
| déclenchement non audible                          | Vérifier TRIGS, MUTE et PROB ; PROB à 0 % supprime les événements.                                                                                                    |
| NOTE ne suit pas CHORD                             | Vérifier HARMONY (TONES ou PASSING), SOURCE (T1 à T4) et le mode CHORD de la piste source.                                                                            |
| Résultat inattendu en PASSING                      | Vérifier la position rythmique du déclenchement, la durée MIDI, l’accord source et l’aperçu harmonisé.                                                                |
| La progression change de position après une boucle | Comparer CHORD LENGTH au nombre de TRIGS ; l’index harmonique progresse au fil des retours de boucle.                                                                 |
| ARP s’arrête sur un déclenchement supprimé         | Un déclenchement CHORD théorique termine l’arpège même lorsque PROB supprime le nouvel accord.                                                                        |
| NOTE D’ANCRAGE indisponible                        | Choisir BASS+UP, BASS+RANDOM ou TOP+UP.                                                                                                                               |
| Notes MIDI qui se coupent entre pistes             | Examiner les canaux MIDI et les notes identiques émises simultanément : plusieurs pistes partageant le même couple canal/hauteur peuvent interagir lors des Note Off. |

## 19. Glossaire et fiche de référence

### 19.1 Glossaire

**Accord théorique** : accord correspondant à la position CHORD courante, même en l’absence d’émission MIDI.

TRIG : événement actif dans le motif euclidien. STEP : unité de durée définie par DIVISION. PPQ : position musicale exprimée par rapport aux noires. Voicing : disposition des hauteurs d’un accord. INV. : renversement d’accord. RATE : cadence de l’arpège. GATE : durée MIDI de la note avant Note Off. SOURCE : piste CHORD de référence pour l’harmonisation d’une piste NOTE. PROB : probabilité d’émettre un déclenchement. NOTE D’ANCRAGE : voix grave ou aiguë indépendante du parcours principal d’un arpège.

### 19.2 Référence des paramètres

|                              |                                                                   |
|------------------------------|-------------------------------------------------------------------|
| Pistes                       | 4, chacune DRUM / NOTE / CHORD                                    |
| STEPS                        | 1–32                                                              |
| TRIGS                        | 0–STEPS                                                           |
| ROTATE                       | 0–STEPS − 1                                                       |
| DIVISION                     | 1/4, 1/8, 1/16, 1/32 et leurs quatre variantes T                  |
| VEL                          | 1–127                                                             |
| GATE                         | 5–95 %                                                            |
| CH                           | 1–16                                                              |
| PROB                         | 0–100 %                                                           |
| VEL VAR                      | 0–63 unités MIDI                                                  |
| VOICE VAR                    | 0–100 % (CHORD)                                                   |
| DRUM MIDI NOTE               | 0–127                                                             |
| NOTE / CHORD OCTAVE de piste | −1 à 8                                                            |
| SCALE                        | 10 gammes                                                         |
| MELODY LENGTH                | 1–16                                                              |
| Degré mélodique              | 1–15                                                              |
| HARMONY NOTE                 | OFF / TONES / PASSING                                             |
| SOURCE NOTE                  | T1 / T2 / T3 / T4                                                 |
| CHORD LENGTH                 | 1–16                                                              |
| HARMONY CHORD                | FREE / TONAL / HARMONIC                                           |
| Qualités CHORD               | 23                                                                |
| INV. par accord              | 0–6                                                               |
| OCT. par accord              | −2 à +3                                                           |
| PLAY par accord              | BLOCK, STRUM UP/DOWN, 8 parcours ARP                              |
| GESTE STRUM                  | 0–100 : BREF / NATUREL / LONG                                     |
| RATE ARP                     | 1/8, 1/16, 1/32, 1/8T, 1/16T, 1/32T                               |
| OCT LOW / HIGH               | −2 à 0 / 0 à +2                                                   |
| ARP GATE                     | 10–100 %                                                          |
| NOTE D’ANCRAGE               | HOLD, 8, 4, 2, PULSE (3 parcours concernés)                       |
| GROOVE ARP                   | DROIT / ACCENTS / AÉRÉ / ÉVOLUTIF                                 |
| INTENSITÉ GROOVE             | 0–100                                                             |
| Intention HARMONIC           | COULEUR / TENSION / RÉSOLUTION / TRANSITION / SURPRISE            |
| Famille COULEUR              | ÉPURÉ / ENVELOPPANT / FLOTTANT / TROUBLE                          |
| Suggestions HARMONIC         | 6 par page, 2 à 4 pages, colonnes CLASSIQUE / CRÉATIF / AUDACIEUX |
