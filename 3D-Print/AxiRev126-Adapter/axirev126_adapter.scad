// ============================================================================
// VentoSync – Adapter ebm-papst AxiRev 126  ->  VentoMaxx V-WRG (statt 4412 F)
// Version 5.1 – Grundteil 3 mm schmaler, Verdrehschutz, ohne Dichtringe
//               (5.1: kein schmaler Ringrest mehr zwischen Fenster und Kabelschlitz)
// ----------------------------------------------------------------------------
// Ersetzt den 119x119x25 mm Lüfter (ebm-papst VarioPro 4412 FGMPR), der mit
// 4 Schrauben (Lochabstand 104,8 mm) hinten auf die Schale des Keramikkerns
// geschraubt ist. Er sitzt in einer quadratischen Vertiefung mit 130 mm
// Innenmaß und 12 mm Tiefe.
//
// Änderungen gegenüber Version 4:
//   - Grundteil (und die Platte darunter) je Richtung 3 mm schmaler
//     (128 -> 125 mm). Die Lüfteraufnahme (Ø127) bleibt unverändert.
//   - Aufnahmehöhe 26,2 mm (Lüfter 26,4 mm): der Klemmring presst den Lüfter
//     direkt um 0,2 mm, keine TPU-Dichtringe mehr. Die Entkopplung übernimmt
//     der Schaumgummi, auf dem Grundteil und Klemmring sitzen.
//   - Verdrehschutz: gerade Wände an den Abflachungen des Lüfters (123 mm,
//     oben/unten) und zwei Nasen (Breite 5 mm) in den seitlichen Kerben.
//   - Zwei Kabelschlitze passend zu den beiden Kabelaustritten des AxiRev.
//
// Einbaulage des Lüfters (Zeichnung 8315100253, linke Ansicht):
//   Rotorseite (Magnetring mit den Ziffern 1–22) zeigt nach OBEN zum Klemmring,
//   Strebenseite liegt auf der Bodenplatte. Abflachungen oben/unten (±Y),
//   Kerben links/rechts (±X). Die Kabel treten dann bei ca. -26° und -52°
//   (zwischen 3 und 5 Uhr) aus dem Ring – dort liegen die Kabelschlitze.
//   Lüfter andersherum einbauen (Strebenseite oben)?  ->  fan_flipped = true.
//
// Aufbau (von der Schale aus):
//   1. TPU-Entkopplungsplatte  (pad, optional – entfällt bei Schaumgummi)
//   2. Grundteil: Bodenplatte + Aufnahmering + Schraubdome + Verdrehschutz
//   3. AxiRev 126 (liegt direkt auf der Bodenplatte)
//   4. Klemmring
// Alle Teile werden von denselben 4 Schrauben gehalten.
//
// Teile:  part = "base"      Grundteil                       (ASA / PETG)
//         part = "retainer"  Klemmring                       (ASA / PETG)
//         part = "pad"       Entkopplungsplatte, optional    (TPU 95A)
//         part = "assembly"  Vorschau, nicht drucken
//
// Druckorientierung: alle Teile flach, Grundteil mit der Bodenplatte nach unten.
// Alle Maße in mm. Vor dem Druck die mit (!) markierten Werte nachmessen.
// ============================================================================

part = "assembly";

// --- Anschlussmaße VentoMaxx-Schale ------------------------------------------
frame        = 119;    // Außenmaß alter Lüfterrahmen (nur Referenz)
recess_w     = 130;    // Innenmaß Vertiefung (gemessen)
recess_depth = 12;     // Tiefe der Vertiefung (gemessen)
recess_r     = 4;      // (!) Eckenradius der Vertiefung
side_buffer  = 1.0;    // Luft je Seite zur Wand der Vertiefung (Klemmring)
base_shrink  = 3.0;    // Grundteil je Richtung so viel schmaler als der Klemmring
hole_pitch   = 104.8;  // (!) Lochabstand Schrauben (4400er Serie)
hole_d       = 4.5;    // Durchgangsloch für M4 × 75 mm, Innensechskant (ISO 4762)
shaft_w      = 160;    // Innenmaß Lüftungsschacht (quadratisch)

// --- AxiRev 126 ---------------------------------------------------------------
fan_d        = 126;    // Ø126 ±0,5
fan_h        = 26.4;   // 26,4 ±0,3
fan_flat     = 123;    // Maß über die Abflachungen (oben/unten) 123 ±0,3
fan_ring_id  = 118;    // (!) Innenkante des Lüfter-Außenrings (aus Zeichnung ~117,5)
notch_w      = 5.0;    // Breite der seitlichen Kerben (am Lüfter gemessen)
notch_depth  = 1.4;    // (!) Tiefe der Kerben (aus Zeichnung ~1,4)
fit_clear    = 1.0;    // Durchmesserspiel in der Aufnahme
flat_clear   = 0.4;    // Spiel über die Abflachungen (gesamt)
key_clear    = 0.4;    // Spiel der Nasen in den Kerben (Breite, gesamt)
key_gap      = 0.2;    // Abstand Nase -> Kerbengrund
key_h        = 12;     // Höhe der Nasen über der Bodenplatte (max. pocket_h)
clamp        = 0.2;    // Aufnahme so viel niedriger als der Lüfter (Klemmung)

// --- Kabel --------------------------------------------------------------------
// Kabelaustritte des AxiRev (Blick auf die Rotorseite, 0° = 3 Uhr, -90° = 6 Uhr)
cable_angles = [-26, -52];
fan_flipped  = false;  // true = Strebenseite oben -> Schlitze an der X-Achse gespiegelt
cable_w      = 7;      // Breite Kabelschlitz
slot_merge   = 35;     // Schlitze näher als so viel Grad an der Kerbe: Ring bis
                       // zum Fenster entfernen (kein schmaler Ringrest)

// --- Entkopplung -------------------------------------------------------------
decouple_t   = 1.5;    // TPU-Entkopplungsplatte unter dem Grundteil (0 = ohne)

// --- Druckteil-Geometrie ----------------------------------------------------
floor_t      = 3.0;    // Bodenplatte unter dem Lüfter
retainer_t   = 3.0;    // Dicke Klemmring
wall         = 2.4;    // Wandstärke Aufnahmering
min_wall     = 1.5;    // dünner wird der Ring nicht – dort entsteht ein Fenster
boss_d       = 10;     // Durchmesser Schraubdome
bore_d       = 116;    // Luftöffnung in der Bodenplatte
airflow_d    = 118;    // Öffnung im Klemmring

$fn = 180;

// --- abgeleitet ---------------------------------------------------------------
foot       = recess_w - 2*side_buffer;               // Außenmaß Klemmring (128)
foot_r     = max(recess_r - side_buffer, 1);
base_w     = foot - base_shrink;                     // Außenmaß Grundteil (125)
base_r     = max(foot_r - base_shrink/2, 1);
pocket_d   = fan_d + fit_clear;                      // Innen-Ø Aufnahme
flat_y     = (fan_flat + flat_clear) / 2;            // Lage der Flachwände
ring_od    = pocket_d + 2*wall;                      // Außen-Ø Aufnahme (vor Beschnitt)
pocket_h   = fan_h - clamp;                          // Höhe Bodenplatte -> Klemmring
hp         = hole_pitch/2;
z_ledge    = floor_t;                                // Oberkante Bodenplatte
base_h     = z_ledge + pocket_h;                     // Höhe Grundteil
total_h    = base_h + retainer_t;                    // Grundteil + Klemmring
stack_h    = decouple_t + total_h;                   // inkl. Entkopplungsplatte
protrude   = stack_h - recess_depth;                 // Höhe über der Schale
key_x0     = fan_d/2 - notch_depth + key_gap;        // Innenkante Nase
key_x1     = base_w/2;                               // Außenkante Nase
key_y      = notch_w - key_clear;                    // Breite Nase
flat_wall  = base_w/2 - flat_y;                      // Wandstärke an den Abflachungen
win_half   = acos(min(1, (base_w/2) / (pocket_d/2 + min_wall)));  // Fenster an den Kerben
cables     = [for (a = cable_angles) fan_flipped ? -a : a];

assert(fan_flat + flat_clear < base_w, "Abflachungen passen nicht in das Grundteil");
assert(flat_wall >= 0.6, "Wand an den Abflachungen zu dünn (< 0,6 mm)");
assert(key_x1 - key_x0 >= 0.5, "Nasen zu kurz – notch_depth / base_shrink prüfen");
assert(key_h <= pocket_h, "key_h größer als die Aufnahme");
assert(hp + boss_d/2 < base_w/2, "Schraubdome ragen über das Grundteil hinaus");
assert(foot <= shaft_w - 6, "Adapter zu breit für den Lüftungsschacht");

echo(str("Grundteil außen: ", base_w, " x ", base_w, " mm, Klemmring ", foot, " x ", foot, " mm"));
echo(str("Aufnahme: Ø", pocket_d, ", Höhe ", pocket_h, " mm (Lüfter ", fan_h,
         " -> ", clamp, " mm Klemmung)"));
echo(str("Grundteil gesamt ", base_h, " mm, Stack inkl. Klemmring/Platte ", stack_h, " mm"));
echo(str("Steht ", protrude, " mm über die Schale (alt: ", 25 - recess_depth, " mm)"));
echo(str("Schrauben ca. ", round(stack_h - 25 + 0.5), " mm länger als die alten"));
echo(str("Wand an den Abflachungen: ", flat_wall, " mm"));
echo(str("Nasen: ", key_x1 - key_x0, " x ", key_y, " x ", key_h, " mm (radial x tangential x hoch)"));
echo(str("Lüfter steht seitlich ", fan_d/2 - base_w/2, " mm über das Grundteil (Kerbenseite)"));
echo(str("Kabelschlitze bei ", cables, "°"));

module rounded_square(s, r) {
    offset(r) square(s - 2*r, center = true);
}

module hole_pattern() {
    for (x = [-hp, hp], y = [-hp, hp]) translate([x, y]) children();
}

// Lüfterkontur + Spiel: Kreis mit den Abflachungen oben/unten
module pocket_2d() {
    intersection() {
        circle(d = pocket_d);
        square([pocket_d + 2, 2*flat_y], center = true);
    }
}

// Aufnahmering: auf das Grundteil beschnitten. An den Abflachungen (±Y) wird er
// zur geraden Anlagewand, an den Kerbenseiten (±X) ist er offen (Fenster).
module ring_2d() {
    difference() {
        intersection() {
            circle(d = ring_od);
            rounded_square(base_w, base_r);
        }
        pocket_2d();
        for (a = [0, 180]) rotate(a)
            polygon([[0, 0],
                     [ring_od, -ring_od*tan(win_half)],
                     [ring_od,  ring_od*tan(win_half)]]);
        // Ring zwischen Fenster und nahem Kabelschlitz entfernen
        for (a = cables) {
            k = round(a / 180) * 180;            // nächstgelegene Kerbe (0° / ±180°)
            d = a - k;                           // Abstand Schlitz -> Kerbe
            if (abs(d) <= slot_merge && abs(d) > win_half)
                wedge_2d(k + sign(d)*win_half, a);
        }
    }
}

module wedge_2d(a0, a1) {
    R = ring_od;
    polygon([[0, 0], [R*cos(a0), R*sin(a0)], [R*cos(a1), R*sin(a1)]]);
}

// Nasen für die seitlichen Kerben (±X)
module keys() {
    for (s = [-1, 1])
        translate([s > 0 ? key_x0 : -key_x1, -key_y/2, 0])
            cube([key_x1 - key_x0, key_y, key_h]);
}

module base() {
    difference() {
        union() {
            // Bodenplatte
            linear_extrude(floor_t) rounded_square(base_w, base_r);
            translate([0, 0, z_ledge]) {
                // Aufnahmering mit Flachwänden
                linear_extrude(pocket_h) ring_2d();
                // Schraubdome
                hole_pattern() cylinder(d = boss_d, h = pocket_h);
                // Rippen Dom -> Ring
                for (a = [45, 135, 225, 315]) rotate(a)
                    translate([pocket_d/2, -wall/2, 0])
                        cube([hp*sqrt(2) - pocket_d/2, wall, pocket_h]);
                // Verdrehschutz-Nasen
                keys();
            }
        }
        // Luftöffnung
        translate([0, 0, -1]) cylinder(d = bore_d, h = floor_t + 2);
        // Schraublöcher
        translate([0, 0, -1]) hole_pattern() cylinder(d = hole_d, h = total_h + 2);
        // Kabelschlitze: volle Höhe ab Oberkante Bodenplatte, oben offen
        for (a = cables) rotate(a)
            translate([pocket_d/2 - 1, -cable_w/2, z_ledge])
                cube([wall + 6, cable_w, pocket_h + 1]);
    }
}

module retainer() {
    difference() {
        linear_extrude(retainer_t) rounded_square(foot, foot_r);
        translate([0, 0, -1]) cylinder(d = airflow_d, h = retainer_t + 2);
        translate([0, 0, -1]) hole_pattern() cylinder(d = hole_d, h = retainer_t + 2);
    }
}

module pad() {
    linear_extrude(decouple_t) difference() {
        rounded_square(base_w, base_r);
        circle(d = bore_d + 1);
        hole_pattern() circle(d = hole_d);
    }
}

// Lüfter-Attrappe mit Abflachungen und Kerben
module fan_dummy() {
    color("DimGray", 0.6)
        linear_extrude(fan_h) difference() {
            intersection() {
                circle(d = fan_d);
                square([fan_d + 2, fan_flat], center = true);
            }
            circle(d = fan_ring_id);
            for (s = [-1, 1])
                translate([s*(fan_d/2 - notch_depth/2 + 0.5), 0])
                    square([notch_depth + 1, notch_w], center = true);
        }
}

if (part == "base")          base();
else if (part == "retainer") retainer();
else if (part == "pad")      pad();
else if (part == "assembly") {
    if (decouple_t > 0) color("Orange") pad();
    translate([0, 0, decouple_t]) {
        color("SteelBlue") base();
        translate([0, 0, z_ledge]) fan_dummy();
        color("SteelBlue", 0.5) translate([0, 0, base_h + 15]) retainer();
    }
}
