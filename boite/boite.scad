// Boîte pour Can I Wake Up — anneau 86 / 72
//
// Palet bas. Dedans, chacun a son logement (un point de colle suffit) :
//   esp      NodeMCU ESP8266-12F, 34 × 25 mm, à droite. Paroi fermée.
//   charge   Adafruit bq25185, 32 × 25 mm, USB-C vers l'arrière, JST vers le centre
//   3v3      Mini560, 30 × 18 mm, à gauche
//   bp       poussoir 18 × 12 × 6 mm, languettes 7 × 5, à l'avant
//   accu     18650, à l'avant. Le + est à droite. 65 à 68 mm de long.
//   vitre    au-dessus des LED, à imprimer en PETG ou PLA transparent
//
// Le triangle, à l'avant, est le cran 0. Le câble de charge sort à l'arrière.
// Fermer : poser le couvercle, tourner dans le sens horaire jusqu'à l'encoche.
// Ouvrir : sens antihoraire, puis soulever.
//
// Impression, buse 0,4 mm, couche 0,2 mm, 3 périmètres, 12 % de remplissage.
// Pas de supports. Socle : ouverture vers le haut. Couvercle : jupe vers le bas.
// Vitre : transparente, 100 % de remplissage, face lisse du plateau vers le haut.
// Le socle et le couvercle peuvent être de n'importe quelle couleur.
//
// La résistance 330 Ω et le condensateur 1000 µF se glissent dans la rigole
// du milieu. Fils souples fins.
//
// Export :
//   openscad -o socle.stl     -D 'partie="socle"'     boite.scad
//   openscad -o couvercle.stl -D 'partie="couvercle"' boite.scad
//   openscad -o vitre.stl     -D 'partie="vitre"'     boite.scad

/* [Pièces] */
partie = "plaques"; // [plaques,ensemble,socle,couvercle,vitre,coupe,collision]

/* [Anneau] */
diametre_anneau = 86;
diametre_interieur = 72;
epaisseur_anneau = 1.6;
hauteur_led = 1.8;
jeu_anneau = 0.65;

/* [Fermeture] */
jeu = 0.40;
cran = true;
gravure = true;
qualite = 96;

module __fin_des_reglages() {}

eps = 0.02;
paroi = 3.2;
floor_t = 2.0;
plancher = 2.2;
gouttiere = 1.4;
diff_t = 1.0;
gap_led = 0.40;
retrait_vitre = 0.20;
chanfrein_marche = 0.8;
marche = 1.7;
skirt_t = 2.0;
skirt_h = 6.2;
jeu_vitre = 0.30;
mur = 1.25;
mur_h = 2.0;

// +Y arrière (charge), +X droite (ESP), -Y avant (cran 0).
// L'accu est une corde à l'avant. L'ESP est à droite, le chargeur
// au fond, le buck à gauche, le poussoir devant l'accu.
// Le milieu reste libre.
accu_x0 = -34.0;
accu_x1 = 34.0;
accu_y0 = -31.8;
accu_y1 = -13.2;
esp_x0 = 11.4;
esp_x1 = 45.4; // 34 mm
esp_y0 = -10.3;
esp_y1 = 14.7; // 25 mm
chg_x0 = -16.0;
chg_x1 = 16.0; // 32 mm
chg_y0 = 21.4;
chg_y1 = 46.4; // 25 mm, rentré pour que les coins tiennent dans le palet
buck_x0 = -46.4;
buck_x1 = -16.4; // 30 mm
buck_y0 = -10.2;
buck_y1 = 7.8; // 18 mm

function r2(x, y) = sqrt(x * x + y * y);
r_accu = max(r2(accu_x1, accu_y0), r2(accu_x1, accu_y1));
r_court = max(r2(esp_x1, esp_y0), r2(esp_x1, esp_y1),
              r2(chg_x1, chg_y1), r2(buck_x0, buck_y1));

// L'accu est le plus haut : il doit passer sous la jupe.
// 50,045 mm garde le diamètre du couvercle déjà prévu.
R_in = max(r_accu + 0.45 + jeu + skirt_t, r_court + 0.9, 50.045);
R_out = max(R_in + paroi, diametre_anneau / 2 + marche + 3.4);

diam_accu = 18.6;
air_accu = 1.5;
rim_z = floor_t + diam_accu + air_accu;
ring_z = rim_z + plancher;
ledge_z = ring_z + epaisseur_anneau + hauteur_led + gap_led;
lid_top = ledge_z + diff_t + retrait_vitre;
skirt_bottom = rim_z - skirt_h;
skirt_outer = R_in - jeu;
skirt_inner = skirt_outer - skirt_t;

// Poussoir 18 × 12 × 6, languettes 7 × 5. Face capuchon vers l'avant.
// bp_peau est l'épaisseur qui reste au coin du logement ; au centre,
// la paroi est un peu plus épaisse à cause du rond.
bp_l = 18;
bp_h = 12;
bp_e = 6;
bp_jeu = 0.35;
bp_peau = 1.05;
bp_trou = 8.6;
bp_demi = bp_l / 2 + bp_jeu;
bp_y_face = -(sqrt(R_out * R_out - bp_demi * bp_demi) - bp_peau);
usb_debord = 0.9;

boss_r = diametre_interieur / 2 - jeu_anneau;
pocket_or = diametre_anneau / 2 + jeu_anneau;
cb_or = pocket_or + marche;

twist = 18;
lug_arc = 14;
entry_arc = 20;
lug_angles = [48, 168, 288];
lug_r0 = skirt_outer - 0.15;
lug_r1 = R_in + 1.30;
lug_z0 = skirt_bottom;
lug_z1 = lug_z0 + 2.2;
slot_r0 = R_in - 0.25;
slot_r1 = lug_r1 + 0.50;
slot_z0 = lug_z0 - 0.1;
slot_z1 = lug_z1 + 0.65;

echo(str("Diamètre ", rnd(2 * R_out), " mm, hauteur ", rnd(lid_top), " mm"));
echo(str("Accu r ", rnd(r_accu), " / jupe ", rnd(skirt_inner),
          r_accu < skirt_inner - 0.4 ? " OK" : " TROP LARGE"));
echo(str("Peau baïonnette ", rnd(R_out - slot_r1), " mm"));
echo(str("Peau poussoir au centre ", rnd(R_out + bp_y_face), " mm"));
echo(str("USB, prise à l'extérieur ", rnd(R_out - (chg_y1 + usb_debord)), " mm"));

function rnd(v) = round(v * 10) / 10;

module disque(r, h) {
  cylinder(r = r, h = h, $fn = qualite);
}

module anneau(r0, r1, h) {
  difference() {
    disque(r1, h);
    translate([0, 0, -eps]) disque(r0, h + 2 * eps);
  }
}

module arc(r0, r1, z0, z1, a0, a1) {
  d = a1 - a0;
  rotate([0, 0, a0])
    rotate_extrude(angle = d, convexity = 4, $fn = max(20, round(qualite * d / 360)))
      translate([r0, z0])
        square([r1 - r0, z1 - z0]);
}

module cadre(x0, y0, x1, y1, ouvert = "") {
  t = mur;
  h = mur_h;
  difference() {
    translate([x0 - t, y0 - t, floor_t])
      cube([x1 - x0 + 2 * t, y1 - y0 + 2 * t, h]);
    translate([x0, y0, floor_t - 0.3])
      cube([x1 - x0, y1 - y0, h + 0.6]);
    if (ouvert == "x+")
      translate([x1 - 0.1, y0 - t - 0.2, floor_t - 0.3])
        cube([t + 0.4, y1 - y0 + 2 * t + 0.4, h + 0.6]);
    if (ouvert == "y+")
      translate([x0 - t - 0.2, y1 - 0.1, floor_t - 0.3])
        cube([x1 - x0 + 2 * t + 0.4, t + 0.4, h + 0.6]);
    if (ouvert == "y-")
      translate([x0 - t - 0.2, y0 - t - 0.2, floor_t - 0.3])
        cube([x1 - x0 + 2 * t + 0.4, t + 0.4, h + 0.6]);
  }
}

module selle(x) {
  yc = (accu_y0 + accu_y1) / 2;
  translate([x, yc, floor_t])
    difference() {
      translate([-7, -diam_accu / 2, 0])
        cube([14, diam_accu, 7.4]);
      translate([0, 0, diam_accu / 2 + 0.25])
        rotate([0, 90, 0])
          cylinder(r = diam_accu / 2 + 0.30, h = 16, center = true, $fn = 48);
    }
}

module logements() {
  difference() {
    union() {
      selle(accu_x0 + 14);
      selle(accu_x1 - 14);
      // Butées d'extrémité. Le + est à droite.
      translate([accu_x0 - 1.6, (accu_y0 + accu_y1) / 2 - 5, floor_t])
        cube([1.6, 10, 3.2]);
      translate([accu_x1, (accu_y0 + accu_y1) / 2 - 5, floor_t])
        cube([1.6, 10, 3.2]);
      cadre(esp_x0, esp_y0, esp_x1, esp_y1, "x+");
      berceau_poussoir();
      // Côté JST ouvert vers le centre : les connecteurs dépassent.
      difference() {
        cadre(chg_x0, chg_y0, chg_x1, chg_y1, "y+");
        translate([chg_x0 + 3, chg_y0 - mur - 0.2, floor_t - 0.2])
          cube([chg_x1 - chg_x0 - 6, mur + 0.4, mur_h + 0.4]);
      }
      cadre(buck_x0, buck_y0, buck_x1, buck_y1);
    }
    // Rien ne rentre dans la paroi.
    difference() {
      translate([0, 0, -1]) disque(R_out + 2, 20);
      translate([0, 0, -2]) disque(R_in - 0.7, 22);
    }
  }
}

module rigoles() {
  // Du chargeur vers l'accu, puis vers les deux cartes.
  translate([-2.4, accu_y1 - 1, floor_t - 1.05])
    cube([4.8, chg_y0 - accu_y1 + 2, 1.05]);
  translate([buck_x1 - 1, -2.2, floor_t - 1.05])
    cube([esp_x0 - buck_x1 + 2, 4.4, 1.05]);
  translate([-2.2, -2.2, floor_t - 1.05])
    cube([4.4, 8, 1.05]);
}

module passage_usbc() {
  // Seul le trou USB-C traverse. Le renfoncement s'arrête dans la paroi :
  // le boîtier du câble s'y loge, la langue atteint la prise.
  port_y = chg_y1 + usb_debord;
  peau = 0.9;
  translate([-4.8, port_y - 0.2, floor_t + 1.7])
    cube([9.6, R_out - port_y + 2.2, 3.6]);
  translate([-6.3, R_in + peau, floor_t + 0.6])
    cube([12.6, R_out - R_in - peau + 1.5, 6.6]);
}

module poussoir_vide() {
  translate([-bp_demi, bp_y_face, floor_t])
    cube([2 * bp_demi, bp_e + bp_jeu, bp_h + bp_jeu]);
  // Languettes vers l'intérieur. Le logement reste sous la baïonnette.
  tab_l = 7.6;
  tab_z = floor_t + (bp_h - 5.4) / 2;
  for (s = [-1, 1])
    translate([s * (bp_l / 2) - (s < 0 ? tab_l : 0), bp_y_face + 2.4, tab_z])
      cube([tab_l, 12, 5.4]);
  translate([0, -(R_out + 2), floor_t + bp_h / 2])
    rotate([-90, 0, 0])
      cylinder(d = bp_trou, h = R_out + 2 + bp_y_face + 0.6, $fn = 48);
  // Cuve du doigt, pour que le capuchon affleure.
  translate([0, -(R_out + 1), floor_t + bp_h / 2])
    rotate([-90, 0, 0])
      cylinder(d = 13, h = 1.95, $fn = 48);
}

module berceau_poussoir() {
  // Deux joues basses : le poussoir se glisse depuis le centre, un point de colle.
  t = 1.2;
  y0 = bp_y_face + 1.6;
  y1 = bp_y_face + bp_e + bp_jeu;
  for (s = [-1, 1])
    translate([s * bp_demi - (s < 0 ? t : 0), y0, floor_t])
      cube([t, y1 - y0, 2.4]);
}

module baionnette_vide() {
  for (L = lug_angles) {
    arc(slot_r0, slot_r1, slot_z0, rim_z + 1,
        L + twist - entry_arc / 2, L + twist + entry_arc / 2);
    arc(slot_r0, slot_r1, slot_z0, slot_z1,
        L - lug_arc / 2 - 0.8, L + twist + entry_arc / 2);
  }
}

module crans() {
  if (cran)
    for (L = lug_angles) {
      a = L - lug_arc / 2 + 5;
      rotate([0, 0, a])
        translate([slot_r0, -1.1, slot_z0])
          cube([slot_r1 - slot_r0 - 0.35, 2.2, 0.4]);
    }
}

module encoche_avant() {
  // Repère tactile à l'avant, 1 mm de profond, aligné couvercle fermé.
  translate([0, -(R_out + 1.5), rim_z])
    rotate([90, 0, 0])
      cylinder(r = 2.5, h = 8, center = true, $fn = 32);
}

module chanfrein_bas(r, c) {
  rotate_extrude($fn = qualite)
    polygon([[r - c, 0], [r + eps, 0], [r + eps, c]]);
}

module chanfrein_haut_interieur(r, z, c) {
  rotate_extrude($fn = qualite)
    polygon([[r - eps, z - c], [r + c, z + eps], [r - eps, z + eps]]);
}

module etiquette(txt, x, y) {
  translate([x, y, floor_t - 0.5])
    linear_extrude(0.55)
      text(txt, size = 3.6, font = "Liberation Sans:style=Bold",
           halign = "center", valign = "center");
}

module socle() {
  difference() {
    disque(R_out, rim_z);
    translate([0, 0, floor_t]) disque(R_in, rim_z);
    passage_usbc();
    poussoir_vide();
    baionnette_vide();
    chanfrein_bas(R_out, 0.8);
    chanfrein_haut_interieur(R_in, rim_z, 0.6);
    translate([0, 0, -1]) disque(R_out - 4.5, 1.35);
    encoche_avant();
    rigoles();
    // Un peu d'air sous le chargeur.
    for (x = [-8, 0, 8])
      translate([x, 32, -0.2])
        cube([2.2, 8, 1.3], center = true);
    etiquette("esp", (esp_x0 + esp_x1) / 2, (esp_y0 + esp_y1) / 2);
    etiquette("charge", 0, (chg_y0 + chg_y1) / 2);
    etiquette("3V3", (buck_x0 + buck_x1) / 2, (buck_y0 + buck_y1) / 2);
    translate([accu_x1 - 5.5, (accu_y0 + accu_y1) / 2, floor_t - 0.4])
      linear_extrude(0.5)
        text("+", size = 5.5, font = "Liberation Sans:style=Bold",
             halign = "center", valign = "center");
    translate([accu_x0 + 5.5, (accu_y0 + accu_y1) / 2, floor_t - 0.4])
      linear_extrude(0.5)
        text("–", size = 5, font = "Liberation Sans:style=Bold",
             halign = "center", valign = "center");
  }
  logements();
  crans();
}

module vide_optique() {
  rotate_extrude(convexity = 6, $fn = qualite)
    polygon([
      [boss_r, ring_z - eps],
      [pocket_or, ring_z - eps],
      [pocket_or, ledge_z - chanfrein_marche],
      [pocket_or + chanfrein_marche, ledge_z],
      [cb_or, ledge_z],
      [cb_or, lid_top + 1],
      [boss_r, lid_top + 1]
    ]);
}

module passage_fils() {
  // Rainure ouverte vers le bas, du puits central à la gouttière.
  // Les fils remontent à l'arrière, au-dessus du chargeur.
  translate([-2.1, 5, rim_z - 0.15])
    cube([4.2, boss_r + 3.0 - 5, 1.75]);
}

module jupe() {
  difference() {
    anneau(skirt_inner, skirt_outer, skirt_h + eps);
    rotate_extrude($fn = qualite)
      polygon([
        [skirt_outer - 0.45, 0],
        [skirt_outer + eps, 0],
        [skirt_outer + eps, 0.45]
      ]);
  }
}

module ergots() {
  for (L = lug_angles)
    arc(lug_r0, lug_r1, lug_z0, lug_z1,
        L - lug_arc / 2, L + lug_arc / 2);
}

module triangle() {
  // Posé dans le creux du médaillon, la pointe vers le cran 0.
  translate([0, -(boss_r - 8.2), lid_top - 0.55])
    linear_extrude(2.05)
      polygon([[0, -5.2], [-3.1, 2.4], [3.1, 2.4]]);
}

module couvercle() {
  difference() {
    union() {
      translate([0, 0, rim_z]) disque(R_out, lid_top - rim_z);
      translate([0, 0, skirt_bottom]) jupe();
    }
    vide_optique();
    translate([0, 0, ring_z - gouttiere])
      difference() {
        disque(boss_r + 3.6, gouttiere + eps);
        translate([0, 0, -eps]) disque(boss_r - eps, gouttiere + 3 * eps);
      }
    passage_fils();
    translate([0, 0, lid_top - 1.05])
      rotate_extrude($fn = qualite)
        polygon([[R_out - 1.15, 0], [R_out + eps, 1.2], [R_out + eps, 0]]);
    encoche_avant();
    // Le centre est un peu en creux : l'anneau reste le motif.
    translate([0, 0, lid_top - 0.55])
      disque(boss_r - 0.6, 0.8);
    if (gravure)
      translate([0, 1.2, lid_top - 1.05])
        linear_extrude(0.55)
          text("can I wake up", size = 4.1,
               font = "Liberation Sans:style=Bold",
               halign = "center", valign = "center");
  }
  ergots();
  triangle();
}

module vitre() {
  difference() {
    disque(cb_or - jeu_vitre, diff_t);
    translate([0, 0, -eps]) disque(boss_r + jeu_vitre, diff_t + 2 * eps);
  }
}

module fantomes() {
  color([0.25, 0.55, 0.85, 0.55])
    translate([esp_x0, esp_y0, floor_t + 1.2])
      cube([esp_x1 - esp_x0, esp_y1 - esp_y0, 5]);
  color([0.15, 0.15, 0.16, 0.7])
    translate([chg_x0, chg_y0, floor_t])
      cube([chg_x1 - chg_x0, chg_y1 - chg_y0, 7.2]);
  color([0.12, 0.12, 0.13, 0.92])
    translate([-bp_l / 2, bp_y_face, floor_t])
      cube([bp_l, bp_e, bp_h]);
  color([0.45, 0.45, 0.48])
    translate([0, bp_y_face - 1.8, floor_t + bp_h / 2])
      rotate([-90, 0, 0])
        cylinder(d = 6.6, h = 2.4, $fn = 32);
  color([0.15, 0.35, 0.75, 0.65])
    translate([buck_x0, buck_y0, floor_t])
      cube([buck_x1 - buck_x0, buck_y1 - buck_y0, 5.4]);
  color([0.45, 0.55, 0.4, 0.65])
    translate([(accu_x0 + accu_x1) / 2, (accu_y0 + accu_y1) / 2, floor_t + diam_accu / 2])
      rotate([0, 90, 0])
        cylinder(r = diam_accu / 2, h = accu_x1 - accu_x0, center = true, $fn = 48);
  color([0.9, 0.75, 0.3])
    for (i = [0 : 23]) {
      a = 270 - i * 15;
      translate([(diametre_anneau + diametre_interieur) / 4 * cos(a),
                  (diametre_anneau + diametre_interieur) / 4 * sin(a),
                  ring_z + epaisseur_anneau])
        cylinder(r = 2.1, h = hauteur_led, $fn = 16);
    }
}

module ensemble() {
  color([0.22, 0.23, 0.25]) socle();
  color([0.90, 0.86, 0.78]) couvercle();
  color([0.75, 0.88, 0.92, 0.38])
    translate([0, 0, ledge_z]) vitre();
  fantomes();
}

module plaques() {
  pas = 2 * R_out + 16;
  socle();
  translate([pas, 0, -skirt_bottom]) couvercle();
  translate([0, -pas, 0]) vitre();
}

if (partie == "ensemble") ensemble();
else if (partie == "socle") socle();
else if (partie == "couvercle") translate([0, 0, -skirt_bottom]) couvercle();
else if (partie == "vitre") vitre();
else if (partie == "coupe") difference() {
  ensemble();
  translate([-200, -2, -20]) cube([400, 200, 80]);
} else if (partie == "collision") intersection() {
  socle();
  couvercle();
} else plaques();
