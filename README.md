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

## Câblage

La donnée sort de **D5** (GPIO14), à travers 330 Ω, vers DIN (pas DOUT). Sur un NodeMCU alimenté par l'USB, le 5 V des LED se prend sur **VU**. Sur un D1 mini, c'est la broche **5V**. Avec une alimentation dédiée, c'est **VIN**, et on ne branche pas l'USB en même temps.

Sur le NodeMCU, D5 est de l'autre côté de VU et de VIN. Ce côté-là ne porte que la masse, l'alimentation, et les broches de la mémoire flash (CLK, SD0, SD1, SD2, SD3, CMD). Les brancher sur l'anneau empêche la carte de démarrer. Sur un D1 mini, D2 est du même côté que 5V et GND.

![Schéma : 5 V en haut, masse en bas, GPIO14 vers DIN à travers 330 Ω, 1000 µF au pied de l'anneau](docs/cablage.svg)

Masse commune obligatoire. Le 5 V des LED ne sort pas de la broche 3,3 V. Une seule source 5 V à la fois : le port USB, ou l'alimentation dédiée sur VIN, pas les deux en même temps. Le condensateur est en parallèle, pas en série. Le + du chimique est vers le 5 V.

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

## Première mise en route

1. Alimenter la carte. Elle cherche un Wi-Fi connu pendant une vingtaine de secondes.
2. Sinon elle ouvre un réseau `CanIWakeUp-XXXX`. S'y connecter : le téléphone propose une page, sinon aller sur http://192.168.4.1.
3. Choisir le Wi-Fi de la maison, le fuseau (Paris par défaut) et un nom.
4. La lampe redémarre. Rejoindre le Wi-Fi de la maison, puis ouvrir l'adresse IP indiquée, ou `http://can-i-wake-up.local` si le nom n'a pas changé.

Le réseau d'installation est ouvert, le temps du réglage seulement.

Dans Réglages : fuseau, sens de rotation, inversion, clignotement pour reconnaître la lampe, retour à l'exemple, changement de Wi-Fi, effacement.

Pour aligner l'anneau, ouvrir Réglages : une seule LED s'allume. Les boutons − et + la déplacent. La mettre en haut de l'objet. Le cran 0 est le sommet, le remplissage part de là dans le sens horaire.

## Effacer

Depuis l'interface : Effacer la lampe, puis confirmer.

Ou, **une fois le programme démarré**, maintenir le bouton FLASH 5 secondes. Les LED passent au rouge, de proche en proche. Relâcher avant la fin annule.

Ne pas maintenir FLASH pendant le branchement USB : GPIO0 au niveau bas au démarrage passe la carte en mode téléchargement, et le portail ne s'ouvre pas.

Mot de passe des mises à jour OTA (ArduinoOTA, port 8266) : `caniwakeup`, dans `include/config.h`.

## Limites de cette version

Une seule journée, répétée tous les jours. Douze plages maximum. Pas de compte, l'interface est ouverte à quiconque est sur le même Wi-Fi. Pas d'horloge conservée sans courant.
