# Can I Wake Up

Lampe de réveil en anneau : un ESP8266 et 24 LED WS2812. On décrit la journée en plages (couleur, intensité, horaires). Pendant une plage, la roue se remplit du début jusqu'à la fin, puis la plage suivante recommence à vide.

Réglage d'usine :

| Plage | Horaire | Couleur | Intensité |
| --- | --- | --- | --- |
| Nuit | 20:00 – 06:00 | violet | 10 % |
| Réveil | 06:00 – 07:00 | rouge | 100 % |
| Lever | 07:00 – 07:30 | orange | 100 % |
| Debout | 07:30 – 08:00 | vert | 100 % |

Entre 08:00 et 20:00 la roue est éteinte. Deux plages ne peuvent pas se chevaucher. Une plage qui traverse minuit (20:00–06:00) est une seule plage.

L'interface est servie par la lampe, sur le réseau de la maison. Pas de compte, pas de cloud. Après la première synchro d'heure, une coupure d'internet n'éteint pas la roue. Un redémarrage sans Wi-Fi la laisse en attente : il n'y a pas d'horloge à pile.

## Matériel

La lampe tient dans le palet de `boite/`.

| Pièce | Détail |
| --- | --- |
| NodeMCU ESP8266-12F | 35 × 25 × 5 mm, USB-C |
| Adafruit bq25185 | chargeur 1S, USB-C, JST accu et JST sortie |
| Mini560 | 5–20 V vers 3,3 V, 30 × 18 mm |
| Accu 18650 | 65 à 68 mm de long |
| Anneau 24 × WS2812 | extérieur 86 mm, intérieur 72 mm |
| 330 Ω | en série sur DIN |
| 1000 µF | aux bornes de l'anneau |

## Câblage

La donnée sort de **D5** (GPIO14), à travers 330 Ω, vers DIN (pas DOUT). Masse commune. Le condensateur est en parallèle sur l'alimentation de l'anneau, pas en série. Le + du chimique est vers le positif.

L'accu va sur le JST BATT du bq25185, + vers +. L'USB-C du chargeur est le câble de charge. Le JST LOAD, au plus 4,5 V, alimente l'entrée du Mini560 et le + de l'anneau. Le Mini560 envoie du 3,3 V sur la broche 3V3 de l'ESP. L'USB-C de l'ESP sert à flasher : on ne l'utilise pas en même temps que le 3,3 V du buck.

Le Mini560 est prévu pour une entrée de 5 à 20 V, et l'anneau pour du 5 V. Ici les deux voient la sortie du chargeur, qui reste sous 4,5 V. L'accu seul est entre 3 et 4,2 V.

Ne pas utiliser les broches de la mémoire flash (CLK, SD0, SD1, SD2, SD3, CMD). Les brancher sur l'anneau empêche la carte de démarrer.

![Accu sur le bq25185, LOAD vers le Mini560 et l'anneau, 3,3 V vers l'ESP, D5 vers DIN à travers 330 Ω](docs/cablage.svg)

Le plafond logiciel est à 600 mA (`MAX_MILLIAMPS` dans `include/config.h`) pour tenir sur le port USB d'un ordinateur. Avec une alimentation 5V 2A dédiée, monter cette valeur à 1500. L'orange à 100 % sur 24 LED est le cas le plus gourmand du réglage d'usine. Si la carte redémarre quand une plage s'allume, c'est l'alimentation.

La donnée est en 3,3V. Sur un fil court, le WS2812 l'accepte en général. Si les couleurs partent en vrille, ajouter un décaleur de niveau vers 5V.

## Compiler et flasher

[PlatformIO](https://platformio.org/), carte NodeMCU ESP8266. Pour un D1 mini, ajouter `-e d1_mini` aux deux commandes. D5 est la même broche sur les deux.

```bash
pio run -t upload
pio run -t uploadfs
pio device monitor
```

`upload` envoie le programme. `uploadfs` envoie l'interface (obligatoire, sinon une page de secours s'affiche). Le moniteur série est à 115200 et affiche l'adresse dès que le Wi-Fi est là.

Les tests du calcul de roue, sans carte :

```bash
make test
```

Ouvrir `data/index.html` dans un navigateur montre l'interface avec l'heure de l'ordinateur. Les LED physiques ne bougent pas.

## Boîte

Palet de 106,5 mm de diamètre et 29,3 mm de haut. L'anneau de 86 mm est sous une vitre transparente. Chaque pièce a un logement : un point de colle suffit.

- Avant, sous le triangle : l'accu. Le + est à droite.
- Droite : l'ESP, USB-C vers l'extérieur.
- Arrière : le bq25185, USB-C vers l'extérieur, JST vers le centre.
- Gauche : le Mini560.
- Au milieu : la résistance, le condensateur et les fils.

Le triangle est le cran 0. Il est à l'avant, à l'opposé du câble de charge. Fermer : poser le couvercle et le tourner dans le sens horaire jusqu'à l'encoche. Ouvrir : sens antihoraire, puis soulever.

Impression, buse 0,4 mm, couche 0,2 mm, 3 périmètres, 12 % de remplissage, sans supports. Le socle s'imprime ouvert vers le haut. Le couvercle, jupe vers le bas : le STL est déjà orienté. La vitre en PETG ou PLA transparent, face lisse du plateau vers le haut. Le socle et le couvercle, n'importe quelle couleur.

Les STL sont `boite/stl/socle.stl`, `boite/stl/couvercle.stl` et `boite/stl/vitre.stl`. Le modèle est `boite/boite.scad`. Pour le voir : `partie` sur `ensemble`, puis F5.

## Première mise en route

1. Alimenter la carte. Elle cherche un Wi-Fi connu pendant une vingtaine de secondes.
2. Sinon elle ouvre un réseau `CanIWakeUp-XXXX`. S'y connecter : le téléphone propose une page, sinon aller sur http://192.168.4.1.
3. Choisir le Wi-Fi de la maison, le fuseau (Paris par défaut) et un nom.
4. La lampe redémarre. Rejoindre le Wi-Fi de la maison, puis ouvrir l'adresse IP indiquée, ou `http://can-i-wake-up.local` si le nom n'a pas changé.

Le réseau d'installation est ouvert, le temps du réglage seulement.

Dans Réglages : fuseau, sens de rotation, inversion, clignotement pour reconnaître la lampe, retour à l'exemple, changement de Wi-Fi, effacement.

Pour aligner l'anneau, ouvrir Réglages : une seule LED s'allume. Les boutons − et + la déplacent. La mettre sous le triangle, à l'avant du palet. Le remplissage part de là dans le sens horaire.

## Effacer

Depuis l'interface : Effacer la lampe, puis confirmer.

Ou, **une fois le programme démarré**, maintenir le bouton FLASH 5 secondes. Les LED passent au rouge, de proche en proche. Relâcher avant la fin annule.

Ne pas maintenir FLASH pendant le branchement USB : GPIO0 au niveau bas au démarrage passe la carte en mode téléchargement, et le portail ne s'ouvre pas.

Mot de passe des mises à jour OTA (ArduinoOTA, port 8266) : `caniwakeup`, dans `include/config.h`.

## Limites de cette version

Une seule journée, répétée tous les jours. Douze plages maximum. Pas de compte, l'interface est ouverte à quiconque est sur le même Wi-Fi. Pas d'horloge conservée sans courant.
