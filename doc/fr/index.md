---
title: Manuel de Sailcut CAD
author:
- Robert Lainé
- Jeremy Lainé
date: Sailcut CAD 1.6.0 - 14 décembre 2026
lang: fr
toc-title: Table des matières
---

# Introduction

## À propos de Sailcut CAD

Sailcut est un logiciel de tracé de voiles et de développement à plat
des laizes. Les voiles peuvent être à 3 côtés ou à 4 côtés pour les
gréements anciens par exemple.

La première version de Sailcut a été développée en 1978 et utilisée par
Robert Lainé sur son 1/4 ton IOR "Flying Sheep III". Sailcut est
disponible sur la toile Internet depuis 1994 et est utilisé par beaucoup
de professionnels et amateurs maîtres voiliers, pour des bateaux de
course, de croisière ou maquettes navigantes.

Sailcut utilise une définition mathématique de la surface des voiles qui
garantit que le profil de la voile sera lisse et aérodynamique.

## Où obtenir Sailcut CAD?

Vous pouvez télécharger la dernière version de Sailcut CAD depuis la
page du projet à <https://www.sailcut.org/>.

## Informations techniques sur le code

Sailcut CAD est écrit dans le but d'être portable. Le code est donc du
C++ qui utilise la librairie Qt pour l'interface graphique. Sailcut CAD
utilise OpenGL pour tous les affichages 3D. Sailcut se compile et tourne
sur GNU/Linux, Microsoft Windows et macOS.

# Utilisation de Sailcut CAD

## Notes sur l'utilisation de fichier de versions précédentes

À partir de la version 0.6.5 Sailcut CAD utilise des extensions de nom
de fichier distinctes au lieu de l'extension générique ".xml". Si vous
souhaitez réutiliser des fichiers de données de voile de ce type vous
devez les renommer avec l'extension ".saildef". Vous pourrez alors
récupérer les données dimensionnelles de la voile mais pas le moule que
vous devrez redéfinir avant de sauvegarder les données.

## Préférences utilisateur

### Fichier des préférences

Vos préférences sont enregistrées dans le fichier `.sailcutrc`. Ce
fichier est placé dans votre répertoire personnel, qui est
`C:\Users\UTILISATEUR` sous Windows.

### Internationalisation

À partir de la version 0.5.5, Sailcut CAD est internationalisé. La
traduction des interfaces utilisateur est disponible dans plusieurs
langues. Sailcut CAD est en anglais tant que vous n'avez pas choisi une
autre langue dans le sous-menu **Langue** du menu **Vue**. Votre choix est
enregistré dans vos préférences.

# Créer une voile

Au lancement Sailcut CAD vous présente une voile par défaut. En haut de
la fenêtre vous trouverez une série de menus déroulants. Le menu **Fichier**
est utilisé pour le chargement d'une voile existante, la sauvegarde des
données et paramètres de la voile et l'export des panneaux développés.

Vous pouvez changer les dimensions de la voile à partir de l'entrée
**Dimensions** du menu déroulant **Vue**.

Vous pouvez modifier le profil de la voile à partir de l'entrée **Moule**
du menu déroulant **Vue**.

Vous pouvez visualiser plusieurs voiles sur le même gréement en
[créant un bateau](#créer-un-bateau).

## Définition de la voile

Dans cette fenêtre vous définissez toutes les dimensions de la voile.
Vous pouvez y accéder avec l'entrée **Dimensions** du menu **Vue**.

Le programme est conçu pour traiter les voiles triangulaires et
quadrangulaires. Une voile triangulaire peut être vue comme une voile
quadrangulaire dont le côté haut est très petit.

La surface de la voile est générée à partir d'un jeu d'équations qui
définit le profil de la voile à toutes les hauteurs. Ces profils reposent
sur les bords de la voile qui sont eux-mêmes définis par leur longueur et
le rond de ces bords, ainsi que par le vrillage de la voile. La fenêtre
**Définition de la voile** est constituée de boites regroupant les divers
paramètres de la voile.

Utilisez le bouton **Calculer** pour calculer et afficher des données
auxiliaires et en particulier la largeur de la voile aux points spécifiés
par la règle IRC. Cette opération peut aussi changer la couleur de
certaines zones de saisie. La couleur est rouge si la valeur est
trop forte et mauve si elle est trop faible. La valeur elle-même sera
changée pour être à la limite acceptable.

Lorsque vous avez fini d'entrer les données pressez le bouton **OK** pour
afficher la voile en 3D.

### Géométrie du gréement

La première étape est de choisir le type de voile sur laquelle vous
voulez travailler et d'entrer les dimensions du gréement et du pont du
bateau.

Choisissez le type de voile en appuyant sur le bouton radio
correspondant:

- **Grand-voile** pour toute voile montée sur un mât.

- **Foc** pour toute voile montée sur un étai fixe ou mobile.

- **Aile** pour toute voile cerf-volant ou planeur symétrique par rapport
  à la bordure.

Les dimensions du gréement sont utilisées pour que les voiles
s'affichent à la bonne position dans la vue d'un bateau.

Un foc est monté sur l'étai qui va de l'étrave au sommet du triangle
avant. La distance entre son point d'amure et l'étrave et la quête de son
guindant sont donc calculées.

![Définition du plan des voiles dans Sailcut](sailplan.svg){#fig.sailplan}

### Identifiant de la voile

Vous pouvez attacher un nom explicite aux données de la voile (maximum
40 caractères espaces compris).

### Dimensions de la voile

C'est ici que vous entrez les dimensions de la voile.

Pour une grand-voile la longueur minimum de la vergue est de 5 mm. Cette
vergue peut aussi être la têtière. Une longueur inférieure à 5 mm sera
corrigée automatiquement par Sailcut. L'angle de la vergue est mesuré par
rapport à la direction du guindant.

Une valeur positive du rond de guindant, bordure, chute ou vergue fait
que le bord de la voile est à l'extérieur de la ligne droite joignant
les coins correspondants.

Un rond négatif revient à creuser le bord de la voile.

La position du rond est exprimée en pourcentage de la longueur du bord
correspondant, mesurée en partant du coin gauche ou bas de ce bord.

![Définition des bords des laizes dans Sailcut](sail_edges.svg){#fig.sail_edges}

Les dimensions et les angles sont exprimés en millimètres et degrés.

La longueur des bords ou de la diagonale d'une voile est la distance en
ligne droite dans l'espace 3D entre les coins correspondants.

Selon la forme de la voile, la longueur réelle d'un bord de la voile
finie telle que mesurée sur le plancher, peut être légèrement plus
grande que celle entrée. Par exemple, pour une longueur de bordure
entrée de 3600 mm, si le creux de la bordure est nul, ce sera aussi la
distance à plat entre point d'amure et d'écoute. Si le creux de la
voile au niveau de la bordure est de 10%, alors la distance à plat entre
point d'amure et d'écoute sera 2.7% plus grande que la longueur
entrée.

Après avoir entré les dimensions de la voile, vous pouvez cliquer sur le
bouton **Calculer** pour obtenir des informations supplémentaires, telles que
les coordonnées des coins de la voile, la distance perpendiculaire LP
mesurée du point d'écoute au guindant ainsi que les largeurs de la
voile selon la règle de jauge IRC.

Les coordonnées X-Y des coins de la voile sont utiles pour ajuster
rapidement le plan de la voile. Si par exemple vous voyez que le point
d'écoute est trop haut ou trop bas par rapport au point d'amure
(valeur de Y), vous pouvez corriger cela en ajoutant ou retranchant la
différence à la longueur de la chute.

### Coupe

Cliquez sur le bouton radio correspondant à la coupe de voile désirée.
L'arrangement des laizes n'affecte pas la forme de la voile qui est
définie par ses dimensions et son moule.

Sauf pour la coupe radiale, le nombre de panneaux est déterminé
automatiquement par la largeur du tissu et la largeur de couture entrées
dans la boite **Tissu**.

- La coupe la plus courante est la **Coupe transversale**. Les laizes sont
  positionnées perpendiculairement à la ligne droite joignant le point
  d'écoute au pic de la voile.

- La **Coupe twist** est similaire à la coupe transversale sauf que les
  laizes du bas sont réorientées pour ne pas couper la bordure de la
  voile.

- La **Coupe horizontale** positionne les laizes horizontalement. Cette
  option peut être utilisée pour visualiser la forme de la voile et
  pour sortir des fichiers de points 3D positionnés dans des plans
  horizontaux pour être utilisés par des outils de calcul
  d'écoulement de l'air.

- La **Coupe verticale** positionne les laizes parallèlement à la chute.
  C'est la coupe classique des grand-voiles de vieux gréements.

- La **Coupe mitre** est classiquement utilisée pour les génois de vieux
  gréements. La voile est divisée en deux par une ligne joignant le
  point d'écoute au milieu du guindant. Les laizes sont placées
  perpendiculairement à la bordure dans la moitié inférieure et
  perpendiculairement à la chute dans la moitié supérieure.

- La **Coupe radiale** est surtout utilisée en compétition avec les laizes
  orientées selon les directions de contrainte maximum. Avant
  d'utiliser cette coupe radiale il est important de bien comprendre
  la définition du nombre de sections, du nombre de fuseaux radiaux et
  du guindant (voir
  [Définition des fuseaux radiaux dans Sailcut](#fig.head_gores_definition)).

![Définition des fuseaux radiaux dans Sailcut](head_gores_definition.svg){#fig.head_gores_definition}

### Forme

Vous entrez ici le creux de la voile à trois hauteurs dans la voile: à
la bordure, au milieu (la position exacte est définie dans le moule de
la voile) et en haut de la voile. Ces valeurs se retrouvent dans la
fenêtre **Moule de voile**.

L'angle de vrillage exprimé en degrés est l'ouverture du haut de la
voile par rapport à la bordure. Le vrillage est essentiel pour tenir
compte de la différence de direction du vent apparent entre le bas de la
voile et le haut. Quelquefois le vrillage des focs ou génois est
déterminé par le besoin de passer la chute en dehors des barres de
flèche. Pour une grand-voile à vergue, le vrillage est aussi déterminé
par la capacité du gréement à tenir la tension de la chute. Ceci fait
que le vrillage de ces gréements est plus important que pour un gréement
bermudien. Dans tous les cas il est important d'entrer un angle de
vrillage qui reflète la réalité de la forme de la voile sur le bateau
dans les conditions de vent attendues.

L'angle d'**Ouverture** est l'angle que fait la ligne joignant le point
d'amure au point d'écoute par rapport à l'axe du bateau. Il peut être de
0 à 45 degrés. Il est important de donner la bonne valeur de façon à ce
que l'ensemble grand-voile + foc soit bien positionné dans la vue d'un
bateau. Ceci vous permettra de bien visualiser la fente entre le foc et la
grand-voile, comme sur le bateau. Notez que cet angle d'ouverture s'ajoute
au vrillage pour donner l'angle du profil de la voile à toutes les
hauteurs dans la voile.

### Tissu

Entrez ici la largeur du tissu utilisé, la largeur de couture
nécessaire pour assembler les laizes et les réservations de tissu pour
faire les ourlets de la chute, de la bordure et des autres bords de la
voile.

La figure [Définition des coutures et ourlets dans Sailcut](#fig.sail_seams)
donne la position des réservations pour couture et ourlets. Sailcut CAD va
calculer la position des coutures pour que les laizes utilisent au maximum
la largeur du tissu, sauf dans la coupe radiale où la largeur des laizes
dépend du nombre de fuseaux.

Notez que dans la coupe radiale, la largeur des coutures entre sections
horizontales est le double de la largeur des coutures entre panneaux
adjacents d'une section.

![Définition des coutures et ourlets dans Sailcut](sail_seams.svg){#fig.sail_seams}

## Moule de la voile

Vous pouvez accéder au moule de la voile avec l'entrée **Moule** du menu
**Vue**.

La profondeur et la forme de la voile sont définies par trois profils
situés au niveau de la bordure, au milieu et en haut de la voile. Ces
profils peuvent être ajustés avec les 3 curseurs placés en dessous de
chaque profil.

La position du creux maximum de chaque profil est indiquée en dessous de
la valeur du creux. Cette position dépend des coefficients de forme du
guindant et de la chute, elle est exprimée par rapport à la corde de ce
profil. Par exemple: 0.34 veut dire que le creux maximum du profil est
situé à 34% de la corde en partant du guindant.

La forme du profil côté guindant et côté chute peut être modifiée
avec les curseurs correspondants. Dans le cas d'une voile à bordure
libre, il est recommandé de mettre les coefficients de forme du guindant
et de la chute du profil bas à 0 pour avoir un arc de cercle.

Sous les coefficients de forme du guindant et de la chute, les valeurs
correspondantes de l'angle d'entrée et de sortie du profil sont
affichées en degrés. Ces angles sont rapportés à la corde du profil.
Pour obtenir l'angle d'entrée ou de sortie du profil par rapport à
l'axe du bateau il faut y ajouter l'angle de vrillage du profil et
l'angle d'ouverture de la voile. En particulier pour un foc il est
utile de vérifier que l'angle de sortie des profils ajouté à l'angle
d'ouverture de la voile ne donne pas une valeur trop négative (risque
de renvoi dans la grand-voile).

La position verticale du creux maximum de la voile peut être ajustée par
le curseur vertical situé à la droite du panneau vertical de gauche.

Afin d'éviter que le haut de la voile ne se referme trop quand le vent
augmente, il est recommandé de donner un coefficient de forme du
guindant qui augmente avec la hauteur du profil et que par contre, le
coefficient de forme de la chute diminue avec la hauteur du profil.

## Contrôle des vues

Il est possible de faire un zoom, déplacer (pan) ou tourner les voiles
dans une zone d'affichage graphique:

- **Rotation** : Vous pouvez tourner la voile en azimut et élévation avec
  les curseurs situés au bord du panneau d'affichage.

- **Déplacement** : Cliquez sur un point de la voile pour le placer au
  centre de la zone d'affichage graphique.

- **Zoom** : Utilisez les touches CTRL + pour agrandir la vue et CTRL -
  pour la réduire. Vous pouvez aussi utiliser les boutons **Zoom avant**
  et **Zoom arrière** ou la molette de la souris.

## Développement des laizes

Le développement de la voile s'affiche en cliquant sur l'onglet
**Développement** de la fenêtre principale de Sailcut CAD. Les fonctions de
contrôle de la vue sont les mêmes que pour la vue 3D. Les lignes bleues
représentent les lignes de tracé des laizes et les lignes rouges les
lignes de découpe prenant en compte les marges de couture.

Vous pouvez exporter les points qui définissent les lignes de tracé et
de découpe des laizes aux formats suivants à l'aide du sous-menu
**Export développement** du menu déroulant **Fichier**:

- Fichier pour table traçante Carlson Design (.sp4) avec l'entrée
  **table traçante Carlson**.

- Fichier AutoCAD DXF avec l'entrée **DXF**. Tous les panneaux sont dans
  un seul fichier avec un panneau par calque.

- Plusieurs fichiers AutoCAD DXF avec l'entrée **DXF (divisé)**. Chaque
  panneau est enregistré dans un fichier distinct sur le calque 1. Le
  nom des fichiers est le nom saisi complété avec le numéro du panneau
  (0,1,2,...).

- Fichier pouvant être lu avec un éditeur de texte pour le traçage à
  la main avec l'entrée **pour traçage manuel**.

- Fichier XML de toutes les laizes avec l'entrée **voile XML** (voir
  [Représentation XML d'une voile](#s.format_xml_sail) pour les détails
  du format du fichier).

- Fichier texte ASCII ordinaire de toutes les laizes avec l'entrée
  **voile TXT** (voir
  [Représentation textuelle d'une voile développée](#s.format_text_flat)
  pour les détails du format du fichier).

- Fichier SVG (Scalable Vector Graphics) avec l'entrée **SVG**.

## Enregistrer et ouvrir les voiles

Dès que vous avez créé une voile, vous pouvez enregistrer ses données
dans un fichier avec les entrées **Enregistrer** ou **Enregistrer sous**
du menu déroulant **Fichier**. Vous pouvez ensuite la recharger avec l'entrée
**Ouvrir** la prochaine fois que vous voulez y retravailler.

Les dimensions de la voile et la forme du moule sont sauvegardées
simultanément. Ceci permet de recharger une voile et réutiliser son
moule même si les dimensions de la voile sont changées par la suite.

Sailcut CAD crée des fichiers XML pour sauvegarder les données des
voiles. Ces fichiers peuvent être lus avec n'importe quel éditeur de
texte.

## Exporter les voiles 3D

En plus d'enregistrer les caractéristiques des voiles comme ci-dessus,
il est possible d'exporter les points 3D situés sur les bords et les
coutures de la voile. Ceci peut être fait dans les formats suivants à
l'aide du sous-menu **Export voile 3D** du menu déroulant **Fichier**:

- Fichier 3MF avec l'entrée **3MF**. Chaque panneau est un objet distinct,
  composé de triangles. Ce format peut être ouvert par de nombreux
  logiciels de CAO. La voile n'a pas d'épaisseur, elle ne peut donc pas
  être imprimée en 3D telle quelle.

- Fichier AutoCAD DXF avec l'entrée **DXF**. Tous les panneaux sont dans
  un seul fichier avec un panneau par calque.

- Plusieurs fichiers AutoCAD DXF avec l'entrée **DXF (divisé)**. Chaque
  panneau est enregistré dans un fichier distinct sur le calque 1. Le
  nom des fichiers est le nom saisi complété avec le numéro du
  panneau.

- Fichier XML avec l'entrée **voile XML** (voir
  [Représentation XML d'une voile](#s.format_xml_sail) pour les détails
  du format du fichier).

- Fichier texte ASCII ordinaire avec l'entrée **voile TXT** (voir
  [Représentation textuelle d'une voile 3D](#s.format_text_sail) pour
  les détails du format du fichier).

- Fichier SVG (Scalable Vector Graphics) avec l'entrée **SVG**.

## Imprimer les données et dessins

Le sous-menu **Imprimer** du menu **Fichier** offre plusieurs possibilités
d'impression:

- L'entrée **données** permet d'imprimer les caractéristiques de la
  voile.

- L'entrée **dessin** permet d'imprimer un dessin de la voile complète.
  Une fenêtre permet de prévisualiser l'impression et un spinbox permet de
  changer le facteur d'échelle. Le facteur d'échelle est le nombre
  par lequel on multiplie la dimension de la voile pour avoir sa
  taille sur le dessin imprimé. Le facteur d'échelle peut être aussi
  petit que 0.001 (une voile de 1000 mm sera imprimée dans 1 mm), la
  valeur par défaut est telle que la voile tient dans 80% de la taille
  du papier.

- L'entrée **développement** permet d'imprimer le dessin d'une laize
  développée par page avec les coordonnées des points clés sur les
  bords. Une fenêtre permet de prévisualiser l'impression et un spinbox
  permet de changer le facteur d'échelle comme pour la voile entière.
  L'impression est en mode paysage. La définition des coordonnées des
  points clés est donnée dans
  [Dessin des laizes développées](#fig.develop_panel_drawing).
  Les coordonnées X,Y sont référencées au coin en bas à gauche du
  rectangle qui enveloppe la ligne de coupe
  de la laize. Les coordonnées dX,dY sont référencées à la ligne
  droite qui joint les extrémités du bord concerné. Le point dX = 0
  (origine) est à l'extrémité gauche du bord et les points avec des
  valeurs dY positives sont situés à gauche de la ligne droite
  joignant l'origine (dX = 0) à l'autre extrémité du bord concerné
  en partant de l'origine du bord.

Le facteur d'échelle d'impression est tel que le dessin de la voile et
de la laize la plus grande logent sur une page. Pour imprimer les laizes
à l'échelle 1 ou autre, il est préférable d'exporter la voile au format
DXF et d'utiliser un logiciel de CAO pour piloter l'impression.

![Dessin des laizes développées](develop_panel_drawing.svg){#fig.develop_panel_drawing}

# Créer un gréement

Ce module permet de dessiner un mât avec jusqu'à 3 niveaux de barres de
flèche. On y accède avec l'entrée **Gréement** du menu principal
**Fichier** **Nouveau**.

L'entrée **Dimensions** du menu **Vue** affiche l'écran à partir duquel vous
pouvez saisir et modifier les dimensions du gréement.

La définition des diverses dimensions est donnée dans la figure
[Définitions du gréement Sailcut](#fig.rigplan). Veuillez noter que pour
assurer que l'on puisse définir des voiles indépendamment du gréement,
la définition de la quête et de la courbure du mât se réfère à la
hauteur complète du mât alors que dans la grand-voile, la courbe du
guindant et son inclinaison sont rapportées à la longueur du guindant. Le
module du gréement permet de calculer ces dernières données en partant
de la hauteur du point d'amure et de la hauteur de la têtière.

![Définitions du gréement Sailcut](rigplan.svg){#fig.rigplan}

## Sauvegarder et charger un fichier de gréement

L'entrée **Enregistrer** du menu **Fichier** est utilisée pour sauvegarder les
données d'un gréement.

Tout gréement qui est sauvegardé peut ensuite être chargé en utilisant
l'entrée **Ouvrir** du menu **Fichier** et peut être utilisé comme élément
constitutif d'un bateau.

## Contrôle des vues

Le contrôle des vues est identique à celui de l'écran graphique des
voiles. Vous pouvez faire tourner le gréement avec les curseurs situés au
bord de la fenêtre graphique, faire un zoom avec la roulette de la
souris, recentrer la vue avec un clic gauche sur un point, afficher le
gréement en surfaces colorées ou vue fil de fer.

## Dimensions d'un gréement

L'entrée **Dimensions** du menu **Vue** affiche l'écran avec les dimensions du
gréement. Cet écran est divisé en cadres correspondant aux entités
listées ci-dessous.

Veuillez noter que les angles sont exprimés en degrés et les dimensions
linéaires en millimètres.

### Gréement ID

Un texte libre identifiant ou décrivant le gréement. Le nombre de
caractères est limité à 40.

### Triangle avant

La hauteur *= I* et la base *= J* du triangle avant sont entrées dans
les champs correspondants. Notez que ces dimensions sont prises selon
la verticale et l'horizontale. Soyez attentifs à la mesure de *J* quand
le mât est incliné.

### Mât

Le mât a une section constante de haut en bas. Les hauteurs sont
référencées au plan horizontal passant par la ferrure d'étrave.

*Hauteur du mât = MH* hauteur du sommet du mât, elle ne doit pas être
inférieure à la hauteur I du triangle avant.

*Rond du mât = MRnd* déviation maximum par rapport à la ligne droite
joignant le sommet du mât à son pied.

*Position du rond du mât = MRndPos* spin box permettant d'entrer la
hauteur relative du point de rond maximum, exprimée en pourcentage de la
hauteur du mât.

*Quête du mât = MRkM* distance horizontale entre le sommet du mât et son
pied. Sailcut CAD calcule en degrés l'inclinaison correspondante du mât =
MRkD.

*Corde du mât = MC* dimension avant-arrière du profil de mât.

*Largeur du mât = MW* dimension transverse du profil du mât.

### Grand-voile

Voir plus loin le paragraphe à propos de la courbe du guindant de la
grand-voile.

### Haubans

*Hauteur hauban de tête = CSH* hauteur du point de fixation de ce hauban
sur le mât.

*Base hauban de tête = CSB* distance de la cadène du hauban de tête à la
ligne centrale du pont.

*Base bas hauban = LSB* distance de la cadène du bas hauban à la ligne
centrale du pont. Doit être inférieure ou égale à la base du hauban de
tête.

### Barres de flèche

*Nombre de barres de flèche = SPNB* peut être de 0 (pas de barre de
flèche) à 3. S'il n'y a pas de barre de flèche alors la base du hauban
de tête est égale à celle du bas hauban.

*Hauteur barre de flèche SPH* mesurées depuis le plan horizontal de
référence, elles doivent être entrées dans l'ordre ascendant, 1 étant
la barre la plus basse.

*Longueur barre de flèche SPW* mesurée depuis la ligne centrale du mât.

### Vérifier et valider les données

Utilisez le bouton **Vérifier** pour afficher les données auxiliaires et
vérifier que les données entrées sont cohérentes avec une géométrie
raisonnable du gréement. En cas d'anomalie dans les données, la couleur
des caractères douteux vous indique le type d'anomalie. Rouge indique
une valeur trop forte et mauve une valeur trop faible. La valeur
elle-même sera changée pour être à la limite acceptable.

Une fois que vous avez entré les données, cliquez sur le bouton **OK** pour
fermer l'écran dimensions et afficher le dessin. L'écran dimensions ne
se fermera qu'une fois toutes les anomalies de dimensions corrigées.

## Courbe de guindant de la grand-voile

Dans certains cas, vous aurez dessiné des voiles indépendamment du
gréement et défini la courbe du guindant à partir d'observations de
celle-ci sur un bateau. Il se peut aussi que vous vouliez définir une
grand-voile qui se monte sur un gréement dont les dimensions sont
entrées dans le module gréement de Sailcut. Le cadre **Grand-voile** permet
de calculer la position exacte du point d'amure de la grand-voile, de la
têtière, la quête du guindant et sa courbe correspondant au mât. Ces
données sont à entrer dans le module voile ou peuvent être utilisées
pour vérifier si une voile correspond à un mât.

Les seules données à entrer sont *hauteur amure = BAD* et *hauteur
têtière = HAD*. Sailcut CAD calcule les autres valeurs.

# Créer une coque

*Veuillez noter que ce module n'est pas complètement opérationnel, seul
un bouchain apparaitra pour toutes les coques.*

Ce module permet de dessiner une coque à bouchains vifs. On y accède avec
l'entrée **Coque** du menu principal **Fichier** **Nouveau**.

## Contrôle des vues

Le contrôle des vues est identique à celui de l'écran graphique des
voiles. Vous pouvez faire tourner la coque avec les curseurs situés au
bord de la fenêtre graphique, faire un zoom avec la roulette de la
souris, recentrer la vue avec un clic gauche sur un point, afficher la
coque en surfaces colorées ou vue fil de fer.

## Sauvegarder et charger un fichier de coque

L'entrée **Enregistrer** du menu **Fichier** est utilisée pour sauvegarder les
données d'une coque.

Toute coque qui est sauvegardée peut ensuite être chargée en utilisant
l'entrée **Ouvrir** du menu **Fichier** et peut être utilisée comme élément
constitutif d'un bateau.

## Dimensions d'une coque

Vous pouvez accéder aux dimensions de la coque avec l'onglet
**Pont et fond** (entrée **Dimensions** du menu **Vue**).

L'écran est divisé en cadres correspondant aux diverses dimensions de la
coque.

La coque est construite en partant du fond et en montant vers le pont.
La ligne la plus importante est le bouchain qui définit le bord extérieur
du fond.

Les hauteurs sont prises par rapport à un plan horizontal arbitraire
souvent placé au point le plus bas du fond. Les angles sont mesurés en
degrés par rapport à ce plan horizontal.

### Coque ID

Un texte identifiant ou décrivant la coque est entré dans ce cadre.

### Pont

*Hauteur avant*

*Hauteur arrière*

### Fond

*Longueur*

*Inclinaison de l'étrave*

*Inclinaison du tableau*

*Hauteur avant*

*Angle du bouchain*

*Hauteur arrière*

*Bau maximum*

*Position du bau max*

*Largeur arrière*

*Forme avant*

*Forme arrière*

*Inclinaison du fond*

*Angulation longitudinale du fond*

### Bordé

*Nombre de bordés*

*Bordage automatique*

*Inclinaison du bordé haut*

*Inclinaison du bordé bas*

### Vérifier et valider les données

Utilisez le bouton **Vérifier** pour afficher les données auxiliaires et
vérifier que les données entrées sont cohérentes avec une géométrie
raisonnable de la coque. En cas d'anomalie dans les données, la couleur
des caractères douteux vous indique le type d'anomalie. Rouge indique
une valeur trop forte et mauve une valeur trop faible. La valeur
elle-même sera changée pour être à la limite acceptable.

Une fois que vous avez entré les données, cliquez sur le bouton **OK** pour
fermer l'écran dimensions et afficher le dessin. L'écran dimensions ne
se fermera qu'une fois toutes les anomalies de dimensions corrigées.

## Ajustement des bordés

Les bordés peuvent être ajustés individuellement en cliquant sur l'onglet
**Bordés** de l'écran **Dimensions** du menu **Vue**.

L'écran *bordés* est divisé en zones dans lesquelles les diverses
dimensions sont entrées.

### Hauteur avant

### Hauteur arrière

### Inclinaison du bordé

### Angulation longitudinale

### Angle du bouchain

### Vérifier et valider les données

Utilisez le bouton **Vérifier** pour afficher les données auxiliaires et
vérifier que les données entrées sont cohérentes avec une géométrie
raisonnable de la coque. En cas d'anomalie dans les données, la couleur
des caractères douteux vous indique le type d'anomalie. Rouge indique
une valeur trop forte et mauve une valeur trop faible. La valeur
elle-même sera changée pour être à la limite acceptable.

Une fois que vous avez entré les données, cliquez sur le bouton **OK** pour
fermer l'écran dimensions et afficher le dessin. L'écran dimensions ne
se fermera qu'une fois toutes les anomalies de dimensions corrigées.

# Créer un bateau

Ce module permet d'assembler un bateau virtuel à partir de fichiers de
coque, mât et voiles. On y accède avec l'entrée **Bateau** du menu
principal **Fichier** **Nouveau**.

## Contrôle des vues

Le contrôle des vues est identique à celui de l'écran graphique des
voiles. Vous pouvez faire tourner le bateau avec les curseurs situés au
bord de la fenêtre graphique, faire un zoom avec la roulette de la
souris, recentrer la vue avec un clic gauche sur un point, afficher le
bateau en surfaces colorées ou vue fil de fer.

## Ajouter et enlever les éléments d'un bateau

L'affichage graphique est initialement noir et on ajoute les fichiers
des éléments avec l'entrée **Ajouter** du menu principal **Fichier**. Un nouvel
onglet apparaitra pour chaque élément ajouté avec les détails du fichier
chargé et le texte d'identification donné au moment de la création du
fichier (Voile ID, Gréement ID, Coque ID).

Un élément de bateau peut être enlevé en choisissant l'onglet
correspondant et ensuite en cliquant sur le bouton **Retirer**.

## Sauvegarder et charger un bateau

L'entrée **Enregistrer** du menu principal **Fichier** est utilisée pour
sauvegarder les données d'un bateau constitué de n'importe quelle
combinaison de coque, mât et voiles.

Un bateau sauvegardé peut ensuite être chargé avec l'entrée **Ouvrir** du
menu principal **Fichier**.

## Déplacer un élément du bateau

Chaque élément constitutif sera affiché initialement à la position
donnée au moment de la création du fichier correspondant. Veuillez vous
souvenir que le point origine des coordonnées X=0, Y=0, Z=0 est placé à
l'extrémité avant du pont de la coque (étrave).

Les éléments peuvent être individuellement déplacés en X, Y ou Z en
ajustant les spinbox des onglets correspondants, puis en cliquant sur le
bouton **Mettre à jour**.

À tout instant, un clic sur le bouton **Recharger** replacera l'élément
correspondant à sa position initiale.

# Modélisation de la surface des voiles dans Sailcut

Cette section est basée sur le papier présenté par Robert Lainé, l'auteur
de Sailcut, au 2e Workshop Science Voile IRENAV à Brest, France, le 21
mai 2004.

## Historique

Le logiciel de coupe de voile Sailcut a été développé initialement en
1978 en Basic sur un calculateur disposant d'un écran avec une ligne de
texte, une petite imprimante à 32 colonnes et seulement 1.6 ko de
mémoire vive. D'où la nécessité de faire simple pour modéliser la
surface des voiles que Robert Lainé fabriquait et utilisait sur un ¼ ton
IOR.

Ce cycle court "conception=>fabrication=>utilisation=>correction"
sans contrainte commerciale d'adaptation aux habitudes de travail des
voileries a permis de converger rapidement sur une modélisation
compacte et robuste de la surface des voiles. La méthode est valable pour
les voiles triangulaires classiques, et aussi pour les voiles
quadrangulaires des vieux gréements et des gréements modernes à très
grande têtière. Plus tard l'utilisation de Sailcut par des voileries a
contribué à l'ajout d'interfaces graphiques au noyau Sailcut mais ceci
est une autre histoire. Une version Visual Basic de Sailcut a été publiée
en 1993, et depuis 2003, le code source de Sailcut récrit en C++ est
disponible à <https://www.sailcut.org/>.

## Problématique de la définition de la surface d'une voile

Une voile est une surface complexe que les voileries définissaient
historiquement par des notions telles que le creux à différentes
hauteurs et la position du creux maximum sur la corde locale. Cette
manière de définir la voile par des points de contrôle permet de faire
facilement une corrélation visuelle entre le modèle et la voile réelle
sur le bateau. Malheureusement par quelques points peuvent passer un
grand nombre de surfaces plus ou moins bosselées. Ensuite des notions
telles que la pente au bord d'attaque et au bord de fuite furent
introduites pour améliorer le contrôle du maître voilier sur la forme du
profil de la voile. Ces méthodes menaient à des calculs d'interpolation
assez lourds pour trouver le creux en tous points d'une voile, calculs
dépassant la capacité des calculateurs personnels d'antan.

Dès le début de ses activités sportives en voile, Robert Lainé
s'intéressait à l'aérodynamique de la voile. La lecture des livres
*Theory of wing sections* de Ira H. Abbott et Albert E. von Doenhoff, et
*Sailing Theory and Practice* de C.A. Marchaj a mené à la conviction que
ce qui comptait le plus dans la qualité d'un profil était la répartition
de la courbure le long du profil. La définition d'un profil par son creux
maximum, la position du creux et des segments de fonctions quadratiques
ou cubiques semblait suspecte. Plutôt que de chercher à reproduire des
voiles existantes, le but était de trouver une loi de courbure
raisonnablement aérodynamique sur toute la surface de la voile.

La première approche a été de modéliser directement la courbure mais cela
nécessitait de traiter simultanément les dérivées premières et secondes
en tous points et donc trop de calculs pour un petit ordinateur. Robert
Lainé naviguait à l'époque en mer du Nord, dans des conditions assez
musclées pour un ¼ ton, et voulait obtenir une forme de profil ayant un
pic de pression avancé pour combattre la tendance du creux à reculer
quand le vent augmente. L'équation finalement choisie est simple : elle
définit uniquement la dérivée seconde du profil et donne une évolution
continue de celle-ci le long de la corde.

L'expérience a montré qu'avec les tissus de l'époque, la chute tombait
parfois sous le vent dans le haut de la voile. Un deuxième terme a alors
été introduit dans l'équation pour pouvoir contrôler la valeur minimale
de la dérivée seconde à la chute. Cette équation est donc contrôlée par
seulement deux paramètres.

## Un peu de mathématiques

Le système de coordonnées choisi est tel que le plan X-Y contient le
point d'amure, le point d'écoute et la tête du guindant. L'axe X est
horizontal du point d'amure vers le point d'écoute, l'axe Y est
vertical vers le haut et l'axe Z transverse au plan X-Y. Les profils
sont définis comme l'intersection de la surface de la voile avec un
plan horizontal parallèle au plan Z-X. Le Z d'un point d'un profil donné
est donc une fonction de l'abscisse X normalisée par rapport à la
longueur de la corde locale comme montré dans
[Système de coordonnées de Sailcut](#fig.coordinates_system).

![Système de coordonnées de Sailcut](coordinates_system.svg){#fig.coordinates_system}

L'équation retenue pour décrire la dérivée seconde du profil est:

    Z'' = K * ( -A * (1 - X)^AV - AR * X)

Ce qui donne par intégration la pente du profil :

    Z' = K * ( A * (1 - X)^(AV + 1) / (AV +1) - AR/2 * X^2 + C )

Et enfin le profil après une seconde intégration :

    Z = K * ( -A * (1 - X)^(AV + 2) / (( AV + 2) * (AV +1)) - AR/6 * X^3 + C * X + B )

Pour satisfaire les conditions (X=0, Z=0) et (X=1, Z=0) on prend :

    B = A / ((AV + 2) * (AV + 1))
    C = AR / 6 - B

Le maximum de Z est trouvé quand Z' = 0, ce qui permet ensuite de
calculer K pour que ce Z maximum soit celui souhaité (creux du profil).

Les coefficients AV et AR donnent une mesure de la courbure au bord
d'attaque et au bord de fuite. Avec le creux maximum, ces deux
coefficients suffisent pour décrire le profil de la voile à toutes les
hauteurs.

Le coefficient A définit différentes familles de profils avec un bord
d'attaque plus ou moins rond. En pratique A = 1 donne de bons profils
pour toutes les voiles navigant dans des conditions de vent moyen ou
faible. Sailcut utilise le coefficient A = 1 + AV / 4 pour obtenir un
bord d'attaque plus plein et une chute plus plate, ce qui donne des
voiles polyvalentes.

Le tableau ci-dessous donne un exemple de profil obtenu avec la
formulation ci-dessus.

    AV = 5.00
    AR = 0.02
    K = 2.94
    A = 2.25
    B = 0.054
    C =-0.050
    curvature = z" / (1+ z'*z')^3/2

| x   | z"     | z'     | z      | curvature |
|-----|--------|--------|--------|-----------|
| 0.0 | -6.615 | 0.955  | 0.00   | -2.503    |
| 0.1 | -3.912 | 0.438  | 0.0674 | -3.007    |
| 0.2 | -2.179 | 0.140  | 0.0949 | -2.117    |
| 0.3 | -1.129 | -0.021 | 0.1000 | -1.129    |
| 0.4 | -0.538 | -0.101 | 0.0934 | -0.530    |
| 0.5 | -0.236 | -0.138 | 0.0812 | -0.230    |
| 0.6 | -0.103 | -0.154 | 0.0665 | -0.099    |
| 0.7 | -0.057 | -0.161 | 0.0507 | -0.055    |
| 0.8 | -0.049 | -0.166 | 0.0343 | -0.047    |
| 0.9 | -0.053 | -0.172 | 0.0174 | -0.051    |
| 1.0 | -0.059 | -0.177 | 0.00   | -0.056    |

Ayant défini une formulation simple pour les profils, il suffit de faire
varier les valeurs du creux et des coefficients AV et AR en fonction de
la hauteur du profil dans la voile. Pour la bordure qui est un arc de
cercle, les coefficients AV et AR sont nuls et seul le creux est défini
par l'utilisateur. Un profil dit de creux maximum est positionné autour
de la ½ hauteur de la voile et les valeurs de AV et AR sont ajustées par
l'utilisateur pour obtenir la forme désirée. Le profil haut de la voile
est défini de la même manière. Pour tout autre profil intermédiaire la
valeur du creux est interpolée par une fonction parabolique et la valeur
des coefficients AV et AR est interpolée linéairement entre celles des
profils de référence.

Au total on utilise 3 valeurs de creux, la position verticale du creux
maximum, et 2 paires de coefficients (AV,AR) pour définir le moule de la
voile.

Notez que dans le logiciel Sailcut, la valeur affichée pour le
coefficient de forme du guindant est directement le coefficient AV alors
que pour la chute la valeur affichée est 50 fois le coefficient AR des
équations ci-dessus, ceci afin que les utilisateurs travaillent avec des
chiffres plus simples que des valeurs à la deuxième ou troisième
décimale.

## Autres aspects de la modélisation

Le moule ci-dessus ne suffit pas pour faire une vraie voile. En effet
les bords d'une voile sont rarement droits et de plus la voile présente
un certain vrillage des profils entre le haut et le bas. Pour définir la
forme des bords, Sailcut utilise une formulation avec un point
représentant le rond maximum du bord, c'est-à-dire l'écart maximum du
bord réel par rapport à la ligne droite joignant les coins adjacents, et
deux arcs de parabole qui joignent le point de rond maximum aux coins de
la voile. Les profils s'appuient sur ces bords de la voile. Le vrillage
de la voile est obtenu par une rotation des profils autour de leur
extrémité côté guindant. L'angle de rotation est proportionnel à la
hauteur du profil.

Il est à noter que cette méthode de modélisation de la surface des
voiles permet de construire une voile ayant une forme sans bosses ou
méplats, ni possibilité d'inversion de cambrure des profils, ceci avec
peu de paramètres et des calculs simples. La méthode est applicable
aussi bien aux voiles triangulaires qu'aux voiles à quatre côtés et
Sailcut est utilisé régulièrement pour des vieux gréements.

# Où trouver plus d'informations sur Sailcut CAD?

Le site du projet Sailcut CAD est <https://www.sailcut.org/>. Vous y
trouverez des liens vers tout ce qui concerne Sailcut CAD!

Vous pouvez poser des questions et partager votre expérience avec
d'autres utilisateurs à <https://github.com/sailcut/sailcut/discussions>.

## Je pense avoir trouvé un bug, que dois-je faire?

Sailcut CAD est en développement constant et les retours des utilisateurs
sont les bienvenus! Si vous pensez avoir trouvé un bug, merci de le
signaler à <https://github.com/sailcut/sailcut/issues>.

## Je voudrais participer au développement de Sailcut CAD, que dois-je faire?

Vous pouvez nous aider à améliorer Sailcut même si vous n'êtes pas
programmeur! Le simple fait d'utiliser Sailcut et de signaler les bugs
que vous trouvez nous aide considérablement. Nous cherchons aussi des
personnes pour tenir les traductions à jour et pour en produire de
nouvelles. Si vous souhaitez traduire Sailcut dans votre langue
maternelle, visitez la page du projet Sailcut CAD!

Si vous avez des connaissances en C++ et souhaitez contribuer à améliorer
Sailcut CAD, vous trouverez son code et la manière d'y contribuer à
<https://github.com/sailcut/sailcut>.

# Formats de fichiers de Sailcut CAD

## Représentation textuelle d'une voile développée {#s.format_text_flat}

Cette section décrit la structure du fichier généré par Sailcut CAD avec
l'entrée **voile TXT** du sous-menu **Export développement** du menu
**Fichier**. L'extension d'un fichier texte de voile est ".txt".

Une voile est constituée de plusieurs panneaux, chaque panneau a 4 côtés
de base : gauche, haut, droit et bas, qui sont joints par une ligne de
tracé. L'origine est au coin en bas à gauche d'un rectangle qui entoure
le panneau. Ces quatre côtés de base définissent la surface nette du
panneau après son assemblage dans la voile.

Autour du panneau de base, une réserve est prévue pour les coutures entre
panneaux et les ourlets des bords de la voile. L'extérieur du panneau est
défini par quatre côtés nommés *cutLeft*, *cutTop*, *cutRight* et
*cutBottom*, et le tissu est découpé le long de ces côtés.

Selon que vous avez ajouté ou non du tissu pour les ourlets autour de la
voile, certains de ces côtés peuvent être identiques aux côtés de base du
panneau.

    Test main sail cross cut (flat)   // nom de la voile
    ===== CPanel : 0 ====           // début du panneau 0
    == CPanelLabel : name ==        // repère du nom de l'étiquette du panneau
    0
    == CPanelLabel : height ==      // repère de la hauteur de l'étiquette
    5
    == CPanelLabel : color ==       // repère de la couleur de l'étiquette
    1
    == CPanelLabel : origin ==      // repère des coordonnées de l'origine de l'étiquette
    427.717 764.064 0               // coordonnées X Y Z (Z est toujours = 0)
    == CPanelLabel : direction ==   // repère de l'orientation de l'étiquette
    168.204 -57.8975        0
    == CSide : left ==              // début du côté gauche du panneau
    #0      92.5718 886.006 0       // coordonnées X Y Z du point 0
    #1      92.5718 886.006 0       // coordonnées X Y Z du point 1
    ...
    == CSide : top ==               // début du côté haut
    #0      92.5718 886.006 0       // coordonnées X Y Z du point 0
    #1      262.77  886.006 0
    ...
    == CSide : right ==             // début du côté droit
    #0      3533.09 25.5986 0
    #1      3526.2  169.113 0
    ...
    == CSide : bottom ==            // début du côté bas
    #0      92.5718 886.006 0
    #1      259.921 823.943 0
    ...
    == CSide : cutLeft ==           // début de la ligne de découpe gauche
    #0      0       899.006 0       // coordonnées X Y Z du point 0
        de la ligne de découpe gauche
    #1      0       899.006 0
    ...
    == CSide : cutTop ==            // début de la ligne de découpe haute
    #0      1150.25 899.006 0
    #1      262.77  899.006 0
    ...
    == CSide : cutRight ==          // début de la ligne de découpe droite
    #0      3574.36 0       0
    #1      3566.15 171.031 0
    ...
    == CSide : cutBottom ==         // début de la ligne de découpe basse
    #0      0       899.006 0
    #1      252.966 805.191 0
    ...
    ===== CPanel : 1 ====           // début du panneau 1
    == CPanelLabel : name ==        // repère du nom de l'étiquette du panneau
    1
    == CPanelLabel : height ==
    5
    == CPanelLabel : color ==
    1
    == CPanelLabel : origin ==
    889.341 2.64113 0
    == CPanelLabel : direction ==
    170.396 0.562482        0
    == CSide : left ==
    #0      548.746 0.388633        0
    #1      367.439 68.706  0
    ...
    == CSide : top ==
    #0      203.679 871.331 0
    #1      393.052 872.078 0
    ...

## Représentation textuelle d'une voile 3D {#s.format_text_sail}

Cette section décrit la structure du fichier généré par Sailcut CAD avec
l'entrée **voile TXT** du sous-menu **Export voile 3D** du menu
**Fichier**. L'extension d'un fichier texte de voile est ".txt".

Une voile 3D est constituée de plusieurs panneaux, chaque panneau a 4
côtés de base : gauche, haut, droit et bas, qui sont joints par une ligne
de tracé.

    Test main sail cross cut (3D)   // nom de la voile
    ===== CPanel : 0 ====           // début du panneau 0
    == CPanelLabel : name ==        // repère du nom de l'étiquette du panneau
    0
    == CPanelLabel : height ==      // repère de la hauteur de l'étiquette
    5
    == CPanelLabel : color ==       // repère de la couleur de l'étiquette
    1
    == CPanelLabel : origin ==      // repère des coordonnées de l'origine de l'étiquette
    427.717 764.064 0               // coordonnées X Y Z (Z est toujours = 0)
    == CPanelLabel : direction ==   // repère de l'orientation de l'étiquette
    168.204 -57.8975        0
    == CSide : left ==              // début du côté gauche du panneau
    #0      92.5718 886.006 0       // coordonnées X Y Z du point 0
    #1      92.5718 886.006 0       // coordonnées X Y Z du point 1
    ...
    == CSide : top ==               // début du côté haut
    #0      92.5718 886.006 0       // coordonnées X Y Z du point 0
    #1      262.77  886.006 0
    ...
    == CSide : right ==             // début du côté droit
    #0      3533.09 25.5986 0
    #1      3526.2  169.113 0
    ...
    == CSide : bottom ==            // début du côté bas
    #0      92.5718 886.006 0
    #1      259.921 823.943 0
    ...
    ===== CPanel : 1 ====           // début du panneau 1
    == CPanelLabel : name ==        // repère du nom de l'étiquette du panneau
    1
    == CPanelLabel : height ==
    5
    == CPanelLabel : color ==
    1
    == CPanelLabel : origin ==
    889.341 2.64113 0
    == CPanelLabel : direction ==
    170.396 0.562482        0
    == CSide : left ==
    #0      548.746 0.388633        0
    #1      367.439 68.706  0
    ...
    == CSide : top ==
    #0      203.679 871.331 0
    #1      393.052 872.078 0
    ...

## Représentation XML d'une voile {#s.format_xml_sail}

Cette section décrit la structure du fichier généré par Sailcut CAD avec
l'entrée **voile XML** des sous-menus **Export développement** ou
**Export voile 3D** du menu **Fichier**. L'extension d'un fichier XML de
voile est ".panel3d".

Une voile est constituée de plusieurs panneaux, chaque panneau a 4 côtés
de base : gauche, haut, droit et bas, qui sont joints par une ligne de
tracé. L'origine est au coin en bas à gauche d'un rectangle qui entoure
le panneau. Ces quatre côtés de base définissent la surface nette du
panneau après son assemblage dans la voile. Autour du panneau de base,
une réserve est prévue pour les coutures entre panneaux et les ourlets
des bords de la voile. L'extérieur du panneau est défini par quatre côtés
nommés cutLeft, cutTop, cutRight et cutBottom, et le tissu est découpé le
long de ces côtés. Selon que vous avez ajouté ou non du tissu pour les
ourlets autour de la voile, certains de ces côtés peuvent être identiques
aux côtés de base du panneau.

    <!DOCTYPE Sailcut >
    <CSailDoc>                          // en-tête, début du fichier
    <CPanelGroup name="panelgroup" >    // début de la voile
    <vector size="10" name="panel" >    // indique que la voile est constituée
                                           de 10 panneaux
    <CPanel name="0" >                  // début du panneau 0
    <CSide name="left" >                // début du côté gauche du panneau
    <vector size="7" name="point" >     // le côté gauche a 7 points
    <CPoint3d name="0" >                // premier point = 0
    <real value="92.5718" name="x" />   // coordonnée X du premier point
    <real value="886.006" name="y" />   // coordonnée Y du premier point
    <real value="0" name="z" />         // la coordonnée Z est toujours 0
                                        // pour un panneau développé
    </CPoint3d>                         // fin du premier point
    <CPoint3d name="1" >                // deuxième point = 1
    <real value="92.5718" name="x" />
    <real value="886.006" name="y" />
    <real value="0" name="z" />
    </CPoint3d>                         // fin du deuxième point
     ...
    </vector>                           // fin de la liste des points du côté gauche
    </CSide>                            // fin du côté gauche
    <CSide name="top" >                 // début du côté haut
    <vector size="21" name="point" >    // le côté haut a 21 points
    <CPoint3d name="0" >                // premier point = 0
    <real value="92.5718" name="x" />
    <real value="886.006" name="y" />
    <real value="0" name="z" />
    </CPoint3d>
    <CPoint3d name="1" >                // deuxième point = 1
    <real value="262.77" name="x" />
    <real value="886.006" name="y" />
    <real value="0" name="z" />
    </CPoint3d>
     ...
    </vector>                           // fin de la liste des points du côté haut
    </CSide>                            // fin du côté haut
    <CSide name="right" >               // début du côté droit
     ...
    </CSide>                            // fin du côté droit

    <CSide name="bottom" >              // début du côté bas
     ...
    </CSide>                            // fin du côté bas

    <int value="1" name="hasHems" />    // en-tête indiquant que le panneau a
                                           du tissu pour les ourlets sur ses bords
    <CSide name="cutLeft" >             // début de la ligne de découpe gauche
    <vector size="7" name="point" >     // le côté gauche a 7 points
    <CPoint3d name="0" >                // premier point = 0
    <real value="0" name="x" />
    <real value="899.006" name="y" />
    <real value="0" name="z" />
    </CPoint3d>                         // fin du premier point
     ...
    </vector>                           // fin de la liste des points du côté gauche
    </CSide>                            // fin de la ligne de découpe gauche
    <CSide name="cutTop" >              // début de la ligne de découpe haute
     ...
    </CSide>                            // fin de la ligne de découpe haute
    <CSide name="cutRight" >            // début de la ligne de découpe droite
     ...
    </CSide>                            // fin de la ligne de découpe droite
    <CSide name="cutBottom" >           // début de la ligne de découpe basse
     ...
    </CSide>                            // fin de la ligne de découpe basse
    </CPanel>                           // fin du premier panneau
    <CPanel name="1" >                  // début du deuxième panneau = 1
    <CSide name="left" >                // début du côté gauche
    <vector size="7" name="point" >
    <CPoint3d name="0" >
    <real value="548.746" name="x" />
    <real value="0.388633" name="y" />
    <real value="0" name="z" />
    </CPoint3d>
     ...
    </vector>
    </CSide>                            // fin du côté gauche
     ...
     ...
    </CPanelGroup>                      // fin de la voile
    </CSailDoc>                         // fin du fichier

# Copyright

Copyright (C) Robert Lainé & Jeremy Lainé.

*Les auteurs apprécieraient que les publications sur des voiles conçues
avec Sailcut comportent une reconnaissance de leur travail. Merci par
avance.*
