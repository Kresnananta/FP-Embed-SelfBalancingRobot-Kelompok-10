// ============================================================================
// Self-Balancing Robot — Parametric 3D Printable Chassis (FDM Support-Free)
// ============================================================================
// Hardware Target:
//   - 2x Motor DC Gear Kuning TT (lurus, dual-shaft, vertikal) + Roda Ø65x27 mm
//   - 1x L298N Dual H-Bridge (43x43 mm, mounting 37x37 mm)
//   - 1x PCB Dot Matriks 70x90 mm (ESP32 DevKitC 38-pin + MPU-9250/6500 + MP1584)
//   - 1x Battery Holder 2x 18650 Seri (78x42x21 mm)
//   - 1x Mini Rocker Switch (15x10 mm cutout)
//
// Dimensi Total Rakitan:
//   - Lebar (Roda-ke-Roda): ~168 mm (16.8 cm <= 20 cm Guidebook)
//   - Ketebalan (Depan-Belakang): 78 mm (7.8 cm)
//   - Tinggi (Lantai ke Roll Guard): 190.5 mm (19.05 cm <= 30 cm Guidebook)
//   - Part Terpanjang: 172 mm (muat di bed 180x180 mm tanpa support!)
// ============================================================================

$fn = 48;

// --- Parameter Utama (ubah di sini jika ingin menyesuaikan komponen) ---
INNER_SPAN       = 102.0; // Jarak dalam antar Side Frame (mm)
SIDE_THICK       = 4.0;   // Tebal dinding Side Frame (mm)
SIDE_DEPTH       = 78.0;  // Lebar depan-belakang Side Frame (mm)
SIDE_HEIGHT      = 172.0; // Tinggi Side Frame (mm) — poros roda di v = 14 mm

DECK_CLEARANCE   = 0.3;   // Toleransi pemasangan tiap sisi (mm)
DECK_WIDTH       = INNER_SPAN - 2 * DECK_CLEARANCE; // 101.4 mm
DECK_THICK       = 3.0;   // Tebal pelat datar tiap deck (mm)
FLANGE_THICK     = 4.0;   // Tebal flange vertikal M3 (mm)
FLANGE_HEIGHT    = 11.0;  // Tinggi flange di atas pelat deck (mm)
FLANGE_SCREW_Z   = DECK_THICK + 5.5; // Pusat lubang M3 = 8.5 mm dari dasar deck

M3_HOLE_D        = 3.4;   // Diameter lubang tembus baut M3 (kompensasi FDM)

// --- Posisi Vertikal (v = jarak dari sisi bawah Side Frame, lantai di v = -18.5) ---
V_AXLE           = 14.0;  // Poros roda TT (Z_lantai = 32.5 mm untuk roda Ø65)
V_DECK1_BOT      = 8.0;   // Deck 1 (L298N)
V_DECK2_BOT      = 84.0;  // Deck 2 (PCB 70x90 mm, clear 11 mm di atas motor TT!)
V_DECK3_BOT      = 138.0; // Deck 3 (Baterai 2x 18650, clear 51 mm di atas Deck 2!)

// --- Posisi Lubang Flange tiap Deck (u = depan/belakang) ---
DECK1_DEPTH      = 56.0;
DECK1_SCREW_U    = 21.0;  // Baut di ±21 mm (bebas dari bodi motor TT ±11.5 mm)

DECK2_DEPTH      = 76.0;
DECK2_SCREW_U    = 24.0;  // Baut di ±24 mm

DECK3_DEPTH      = 54.0;
DECK3_SCREW_U    = 18.0;  // Baut di ±18 mm

// --- Motor TT Kuning (Vertikal, poros di v = V_AXLE, u = 0) ---
TT_SHAFT_D       = 12.0;  // Lubang poros/hub roda
TT_NUB_V         = V_AXLE + 11.5; // Lubang pin pengunci anti-putar Ø4.6 mm
TT_NUB_D         = 4.6;
TT_BOLT_V        = V_AXLE + 20.0; // Pusat slot baut M3 (20 mm di atas poros)
TT_BOLT_SPACING  = 17.5;  // Jarak antar 2 baut M3 motor TT
TT_BOLT_SLOT_H   = 3.0;   // Slot ±1.5 mm vertikal untuk toleransi clone motor TT

// --- Saklar Rocker Mini (pada 1 sisi Side Frame) ---
SWITCH_W         = 15.4;
SWITCH_H         = 10.4;
SWITCH_V         = 114.0; // Tepat di ruang terbuka antara Deck 2 & Deck 3

// --- Pilih part yang akan dirender ("assembly", "side_plain", "side_switch",
//     "deck1", "deck2", "deck3") ---
PART = "assembly";

// ============================================================================
// Helper 2D
// ============================================================================
module rounded_rect_2d(w, h, r) {
    offset(r = r) offset(delta = -r) square([w, h], center = true);
}

module slot_2d(d, span_x, span_y) {
    hull() {
        translate([-span_x/2, -span_y/2]) circle(d = d);
        translate([ span_x/2,  span_y/2]) circle(d = d);
    }
}

// ============================================================================
// PART 1 & 2: Side Frame (Plain & Switch) — Cetak Datar (0 Support)
// ============================================================================
module side_frame(with_switch = false) {
    linear_extrude(height = SIDE_THICK)
    difference() {
        // Kontur luar (0..SIDE_HEIGHT pada Y, -SIDE_DEPTH/2..+SIDE_DEPTH/2 pada X)
        translate([0, SIDE_HEIGHT / 2])
            rounded_rect_2d(SIDE_DEPTH, SIDE_HEIGHT, 6.0);

        // 1. Lubang Motor TT Kuning (poros, nub anti-putar, 2x slot baut M3)
        translate([0, V_AXLE]) circle(d = TT_SHAFT_D);
        translate([0, TT_NUB_V]) circle(d = TT_NUB_D);
        for (sx = [-1, 1]) {
            translate([sx * TT_BOLT_SPACING / 2, TT_BOLT_V])
                slot_2d(M3_HOLE_D, 0, TT_BOLT_SLOT_H);
        }

        // 2. Lubang Baut M3 untuk Deck 1, Deck 2, Deck 3
        for (sx = [-1, 1]) {
            translate([sx * DECK1_SCREW_U, V_DECK1_BOT + FLANGE_SCREW_Z]) circle(d = M3_HOLE_D);
            translate([sx * DECK2_SCREW_U, V_DECK2_BOT + FLANGE_SCREW_Z]) circle(d = M3_HOLE_D);
            translate([sx * DECK3_SCREW_U, V_DECK3_BOT + FLANGE_SCREW_Z]) circle(d = M3_HOLE_D);
        }

        // 3. Cutout Saklar Rocker (khusus sisi dengan saklar)
        if (with_switch) {
            translate([0, SWITCH_V]) square([SWITCH_W, SWITCH_H], center = true);
        }

        // 4. Jendela Truss Pengurang Bobot
        for (sx = [-1, 1]) {
            // Antara Deck 1 & Deck 2 (kanan & kiri area motor TT)
            translate([sx * 24.5, 53.0]) rounded_rect_2d(14.0, 38.0, 3.0);
            // Antara Deck 2 & Deck 3
            translate([sx * 22.0, 114.0]) rounded_rect_2d(16.0, 26.0, 3.0);
        }
        // Jendela atas di bawah roll guard (untuk kabel / pegangan jari)
        translate([0, 158.0]) rounded_rect_2d(34.0, 12.0, 4.0);
    }
}

// ============================================================================
// PART 3: Deck 1 — Dudukan L298N + Coakan 2 Motor TT Vertikal
// ============================================================================
module deck1_l298n() {
    difference() {
        union() {
            // Pelat dasar
            linear_extrude(height = DECK_THICK)
            difference() {
                square([DECK_WIDTH, DECK1_DEPTH], center = true);
                // Coakan kiri & kanan untuk bodi 2 motor TT vertikal (tebal 18.8 mm + celah)
                for (sx = [-1, 1]) {
                    translate([sx * (DECK_WIDTH/2 - 10.0), 0])
                        square([20.0, 25.0], center = true);
                }
            }

            // 4x Flange L vertikal (depan & belakang coakan motor)
            for (sx = [-1, 1], sy = [-1, 1]) {
                translate([sx * (DECK_WIDTH/2 - FLANGE_THICK/2), sy * DECK1_SCREW_U, DECK_THICK + FLANGE_HEIGHT/2])
                    cube([FLANGE_THICK, 12.0, FLANGE_HEIGHT], center = true);
            }

            // 4x Standoff L298N (37 x 37 mm, tinggi 3 mm)
            for (sx = [-1, 1], sy = [-1, 1]) {
                translate([sx * 18.5, sy * 18.5, DECK_THICK])
                    cylinder(d = 7.4, h = 3.0);
            }
        }

        // Lubang baut M3 tembus untuk L298N
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * 18.5, sy * 18.5, -1])
                cylinder(d = M3_HOLE_D, h = DECK_THICK + 5.0);
        }

        // Lubang baut M3 horizontal pada flange
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * (DECK_WIDTH/2 - FLANGE_THICK/2), sy * DECK1_SCREW_U, FLANGE_SCREW_Z])
                rotate([0, 90, 0]) cylinder(d = M3_HOLE_D, h = FLANGE_THICK + 2, center = true);
        }
    }
}

// ============================================================================
// PART 4: Deck 2 — Dudukan PCB Dot Matriks 70x90 mm + Slot Kabel JST
// ============================================================================
module deck2_pcb() {
    difference() {
        union() {
            // Pelat dasar
            linear_extrude(height = DECK_THICK)
            difference() {
                square([DECK_WIDTH, DECK2_DEPTH], center = true);
                // Slot turun kabel JST daya & 6-pin L298N (sisi kiri & tengah)
                translate([-24.0, 0]) rounded_rect_2d(22.0, 12.0, 3.0);
                translate([ 14.0, 0]) rounded_rect_2d(26.0, 14.0, 3.0);
            }

            // 2x Flange L kiri & kanan (sisa lebar dalam 93.4 mm -> muat PCB 90 mm!)
            for (sx = [-1, 1]) {
                translate([sx * (DECK_WIDTH/2 - FLANGE_THICK/2), 0, DECK_THICK + FLANGE_HEIGHT/2])
                    cube([FLANGE_THICK, 62.0, FLANGE_HEIGHT], center = true);
            }

            // 4x Standoff PCB 70x90 mm (tinggi 4 mm agar solderan bawah aman)
            for (sx = [-1, 1], sy = [-1, 1]) {
                translate([sx * 41.5, sy * 31.5, DECK_THICK])
                    linear_extrude(height = 4.0)
                    rounded_rect_2d(9.0, 9.0, 2.5);
            }
        }

        // 4x Lubang M3 slotted (cocok untuk jarak lubang PCB 82-85 mm x 62-65 mm)
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * 41.5, sy * 31.5, -1])
                linear_extrude(height = DECK_THICK + 6.0)
                slot_2d(M3_HOLE_D, 2.4, 2.0);
        }

        // Lubang baut M3 horizontal pada flange
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * (DECK_WIDTH/2 - FLANGE_THICK/2), sy * DECK2_SCREW_U, FLANGE_SCREW_Z])
                rotate([0, 90, 0]) cylinder(d = M3_HOLE_D, h = FLANGE_THICK + 2, center = true);
        }
    }
}

// ============================================================================
// PART 5: Deck 3 — Dudukan Baterai 2x 18650 (78x42 mm) + Slot Velcro/Cable-Tie
// ============================================================================
module deck3_battery() {
    tray_w = 79.5; // Muat holder 2x 18650 (~77-78 mm)
    tray_d = 43.0; // Muat holder 2x 18650 (~41-42 mm)
    wall_t = 3.0;
    wall_h = 8.0;

    difference() {
        union() {
            // Pelat dasar + slot tali pengikat baterai & lubang kabel
            linear_extrude(height = DECK_THICK)
            difference() {
                square([DECK_WIDTH, DECK3_DEPTH], center = true);
                // 4x Slot strap velcro / cable-tie pengunci baterai (di celah dinding)
                for (sx = [-1, 1], sy = [-1, 1]) {
                    translate([sx * 20.0, sy * 23.0]) square([12.0, 3.4], center = true);
                }
                // Lubang turun kabel baterai ke saklar (di luar ujung kiri holder)
                translate([-43.5, 0]) rounded_rect_2d(5.0, 14.0, 2.0);
            }

            // 2x Flange L kiri & kanan
            for (sx = [-1, 1]) {
                translate([sx * (DECK_WIDTH/2 - FLANGE_THICK/2), 0, DECK_THICK + FLANGE_HEIGHT/2])
                    cube([FLANGE_THICK, 48.0, FLANGE_HEIGHT], center = true);
            }

            // Dinding penahan depan & belakang holder baterai (terbagi 3 segmen, beri celah strap di x=±20)
            for (sy = [-1, 1]) {
                // Segmen tengah
                translate([0, sy * (tray_d/2 + wall_t/2), DECK_THICK + wall_h/2])
                    cube([24.0, wall_t, wall_h], center = true);
                // Segmen sudut kiri & kanan
                for (sx = [-1, 1]) {
                    translate([sx * 33.75, sy * (tray_d/2 + wall_t/2), DECK_THICK + wall_h/2])
                        cube([12.0, wall_t, wall_h], center = true);
                }
            }
            // Penahan ujung kiri & kanan (celah tengah agar kabel keluar bebas)
            for (sx = [-1, 1], sy = [-1, 1]) {
                translate([sx * (tray_w/2 + wall_t/2), sy * 15.0, DECK_THICK + wall_h/2])
                    cube([wall_t, 13.0, wall_h], center = true);
            }
        }

        // Lubang baut M3 horizontal pada flange
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * (DECK_WIDTH/2 - FLANGE_THICK/2), sy * DECK3_SCREW_U, FLANGE_SCREW_Z])
                rotate([0, 90, 0]) cylinder(d = M3_HOLE_D, h = FLANGE_THICK + 2, center = true);
        }
    }
}

// ============================================================================
// Render Selection
// ============================================================================
if (PART == "side_plain") {
    side_frame(false);
} else if (PART == "side_switch") {
    side_frame(true);
} else if (PART == "deck1") {
    deck1_l298n();
} else if (PART == "deck2") {
    deck2_pcb();
} else if (PART == "deck3") {
    deck3_battery();
} else {
    // Full Assembly Preview
    color("#1e293b") translate([-INNER_SPAN/2 - SIDE_THICK, 0, 0]) rotate([90, 0, 90]) side_frame(true);
    color("#1e293b") translate([ INNER_SPAN/2, 0, 0]) rotate([90, 0, 90]) side_frame(false);
    color("#0284c7") translate([0, 0, V_DECK1_BOT]) deck1_l298n();
    color("#16a34a") translate([0, 0, V_DECK2_BOT]) deck2_pcb();
    color("#ea580c") translate([0, 0, V_DECK3_BOT]) deck3_battery();
}
