// ============================================================================
// Self-Balancing Robot — Parametric 3D Printable Chassis v2 (FDM 0-Support)
// ============================================================================
// Hardware Target (v2 — Terverifikasi Uji Rakit Riil):
//   - 2x Motor DC Gear Kuning TT (di DALAM sasis, pocket 2 mm + jendela motor-can -> 0 miring!)
//   - 2x Roda Karet TT Ø67.4 x 26.5 mm + 2x Wheel Thrust Spacer Ring (1.4 mm)
//   - 1x GY-521 MPU-6050 (20.0 x 15.7 mm, jarak lubang 15.0 mm, pin lurus ke atas) di Deck 1
//   - 1x PCB Dot Matriks Hijau 70x90 mm (jarak lubang 84 x 64 mm) di Deck 2 (Z_PCB = 14.5 mm)
//   - 1x LM2596 Voltmeter (terpisah, tempel di bawah Deck 3) + Holder 2x 18650 di atas Deck 3
//   - 1x Mini Rocker Switch (15.4 x 10.4 mm cutout) di Side Frame kiri
//   - Baut Seragam: 18x M3x15mm (+ Hex Nut Trap di Deck 1 & 2) + 4x M3x30mm (Motor TT)
//
// Dimensi Total Rakitan:
//   - Lebar (Roda-ke-Roda): ~165.8 mm (16.6 cm <= 20 cm Guidebook)
//   - Ketebalan (Depan-Belakang): 78.0 mm (7.8 cm)
//   - Tinggi (Lantai ke Roll Guard): ~195.7 mm (19.6 cm <= 30 cm Guidebook)
//   - Part Terpanjang: 176 mm (muat di bed 180x180 mm tanpa support!)
// ============================================================================

$fn = 48;

// --- Parameter Utama ---
INNER_SPAN       = 102.0; // Jarak dalam antar Side Frame (mm)
SIDE_THICK       = 4.0;   // Tebal dinding utama Side Frame (mm)
SIDE_POCKET_Z    = 2.0;   // Tebal dinding tipis di kantong motor TT (mm)
SIDE_DEPTH       = 78.0;  // Lebar depan-belakang Side Frame (mm)
SIDE_HEIGHT      = 176.0; // Tinggi Side Frame (mm)

DECK_CLEARANCE   = 0.3;
DECK_WIDTH       = INNER_SPAN - 2 * DECK_CLEARANCE; // 101.4 mm
DECK_THICK       = 3.0;
FLANGE_THICK     = 4.0;
FLANGE_HEIGHT    = 10.0;  // Z = 3..13 mm (1.5 mm di bawah dasar PCB Deck 2!)
FLANGE_SCREW_Z   = DECK_THICK + 5.5; // 8.5 mm

M3_HOLE_D        = 3.4;
M3_NUT_AF        = 5.75;  // Lebar flat-to-flat Hex Nut Trap M3 (mur 5.5 + 0.25 toleransi FDM)

// --- Posisi Vertikal ---
V_AXLE           = 14.0;  // Poros roda TT (Z_lantai = 33.7 mm untuk roda Ø67.4)
V_DECK1_BOT      = 8.0;   // Deck 1 (GY-521 MPU-6050)
V_DECK2_BOT      = 84.0;  // Deck 2 (PCB 70x90 mm, Z_PCB = 98.5 mm)
V_DECK3_BOT      = 144.0; // Deck 3 (Baterai 2x 18650 + LM2596 di bawahnya)

DECK1_DEPTH      = 56.0;
DECK1_SCREW_U    = 21.0;
DECK2_DEPTH      = 76.0;
DECK2_SCREW_U    = 24.0;
DECK3_DEPTH      = 54.0;
DECK3_SCREW_U    = 18.0;

// --- Motor TT Kuning ---
TT_SHAFT_D       = 9.5;   // Clears Ø8.5 gearbox collar, prevents Ø11 wheel hub sinking in
TT_NUB_V         = V_AXLE + 11.5;
TT_NUB_D         = 4.6;
TT_BOLT_V        = V_AXLE + 20.0;
TT_BOLT_SPACING  = 17.5;
TT_BOLT_SLOT_H   = 3.0;

// --- Saklar Rocker Mini ---
SWITCH_W         = 15.4;
SWITCH_H         = 10.4;
SWITCH_V         = 120.0;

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

module hex_nut_2d(af) {
    rotate([0, 0, 30]) circle(r = af / sqrt(3), $fn = 6);
}

// ============================================================================
// PART 1 & 2: Side Frame v2 (Plain & Switch) — Outer Face Flat on Bed (Z=0)
// ============================================================================
module side_frame(with_switch = false) {
    difference() {
        linear_extrude(height = SIDE_THICK)
        difference() {
            translate([0, SIDE_HEIGHT / 2])
                rounded_rect_2d(SIDE_DEPTH, SIDE_HEIGHT, 6.0);

            // Lubang Motor TT
            translate([0, V_AXLE]) circle(d = TT_SHAFT_D);
            translate([0, TT_NUB_V]) circle(d = TT_NUB_D);
            for (sx = [-1, 1]) {
                translate([sx * TT_BOLT_SPACING / 2, TT_BOLT_V])
                    slot_2d(M3_HOLE_D, 0, TT_BOLT_SLOT_H);
            }
            // Jendela terbuka untuk bodi logam motor & klip pengikat putih (0 miring!)
            translate([0, 59.25]) rounded_rect_2d(21.0, 23.5, 3.0);

            // Lubang Baut M3 untuk Deck 1, 2, 3
            for (sx = [-1, 1]) {
                translate([sx * DECK1_SCREW_U, V_DECK1_BOT + FLANGE_SCREW_Z]) circle(d = M3_HOLE_D);
                translate([sx * DECK2_SCREW_U, V_DECK2_BOT + FLANGE_SCREW_Z]) circle(d = M3_HOLE_D);
                translate([sx * DECK3_SCREW_U, V_DECK3_BOT + FLANGE_SCREW_Z]) circle(d = M3_HOLE_D);
            }
            if (with_switch) {
                translate([0, SWITCH_V]) square([SWITCH_W, SWITCH_H], center = true);
            }
            // Jendela Truss
            for (sx = [-1, 1]) {
                translate([sx * 25.0, 53.0])  rounded_rect_2d(13.0, 38.0, 3.0);
                translate([sx * 22.0, 120.0]) rounded_rect_2d(16.0, 26.0, 3.0);
            }
            translate([0, 162.5]) rounded_rect_2d(34.0, 11.0, 4.0);
        }

        // Kantong cekung motor TT (sisi dalam Z = 2..4 mm -> dinding 2 mm!)
        translate([0, 37.5, SIDE_POCKET_Z])
            linear_extrude(height = SIDE_THICK)
            rounded_rect_2d(25.0, 71.0, 3.0);
    }
}

// ============================================================================
// PART 3: Deck 1 v2 — GY-521 MPU-6050 (15.0 mm pitch) + Hex Nut Traps + Coakan 29 mm
// ============================================================================
module deck1_imu() {
    difference() {
        union() {
            linear_extrude(height = DECK_THICK)
            difference() {
                square([DECK_WIDTH, DECK1_DEPTH], center = true);
                for (sx = [-1, 1]) {
                    translate([sx * (DECK_WIDTH/2 - 14.5), 0])
                        square([29.0, 25.0], center = true);
                }
            }
            // 4x Flange L
            for (sx = [-1, 1], sy = [-1, 1]) {
                translate([sx * (DECK_WIDTH/2 - FLANGE_THICK/2), sy * DECK1_SCREW_U, DECK_THICK + FLANGE_HEIGHT/2])
                    cube([FLANGE_THICK, 12.0, FLANGE_HEIGHT], center = true);
            }
            // 2x Standoff GY-521 MPU-6050 (X=±7.5, Y=-5.0, tinggi 11 mm -> Z=14 mm)
            for (sx = [-1, 1]) {
                translate([sx * 7.5, -5.0, DECK_THICK])
                    linear_extrude(height = 11.0)
                    rounded_rect_2d(9.2, 9.2, 2.2);
            }
            // Bantalan penyeimbang belakang (Y=+2.25, bebas dari pin header lurus di Y=+5.7)
            translate([0, 2.25, DECK_THICK + 5.5])
                cube([18.0, 2.5, 11.0], center = true);
        }

        // Lubang M3 pas (Ø3.3) + Hex Nut Trap bawah (sedalam 5.5 mm untuk M3x15mm!)
        for (sx = [-1, 1]) {
            translate([sx * 7.5, -5.0, -1])
                cylinder(d = 3.3, h = DECK_THICK + 14.0);
            translate([sx * 7.5, -5.0, -0.5])
                linear_extrude(height = 6.0)
                hex_nut_2d(M3_NUT_AF);
        }

        // Lubang baut M3 horizontal pada flange
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * (DECK_WIDTH/2 - FLANGE_THICK/2), sy * DECK1_SCREW_U, FLANGE_SCREW_Z])
                rotate([0, 90, 0]) cylinder(d = M3_HOLE_D, h = FLANGE_THICK + 2, center = true);
        }
    }
}

// ============================================================================
// PART 4: Deck 2 v2 — PCB 70x90 mm (84x64 mm) di Z=14.5 mm + Hex Nut Traps
// ============================================================================
module deck2_pcb() {
    difference() {
        union() {
            linear_extrude(height = DECK_THICK)
            difference() {
                square([DECK_WIDTH, DECK2_DEPTH], center = true);
                translate([-24.0, 0]) rounded_rect_2d(22.0, 12.0, 3.0);
                translate([ 14.0, 0]) rounded_rect_2d(26.0, 14.0, 3.0);
            }
            // 2x Flange L (tinggi 10 mm -> Z=13 mm, 1.5 mm di bawah PCB!)
            for (sx = [-1, 1]) {
                translate([sx * (DECK_WIDTH/2 - FLANGE_THICK/2), 0, DECK_THICK + FLANGE_HEIGHT/2])
                    cube([FLANGE_THICK, 59.0, FLANGE_HEIGHT], center = true);
            }
            // 4x Standoff PCB 84x64 mm (tinggi 11.5 mm -> Z_PCB = 14.5 mm!)
            for (sx = [-1, 1], sy = [-1, 1]) {
                translate([sx * 42.0, sy * 32.0, DECK_THICK])
                    linear_extrude(height = 11.5)
                    rounded_rect_2d(9.0, 9.0, 2.2);
            }
        }

        // Lubang M3 pas (Ø3.4) + Hex Nut Trap bawah (sedalam 6.5 mm untuk M3x15mm!)
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * 42.0, sy * 32.0, -1])
                cylinder(d = M3_HOLE_D, h = DECK_THICK + 14.0);
            translate([sx * 42.0, sy * 32.0, -0.5])
                linear_extrude(height = 7.0)
                hex_nut_2d(M3_NUT_AF);
        }

        // Lubang baut M3 horizontal pada flange
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * (DECK_WIDTH/2 - FLANGE_THICK/2), sy * DECK2_SCREW_U, FLANGE_SCREW_Z])
                rotate([0, 90, 0]) cylinder(d = M3_HOLE_D, h = FLANGE_THICK + 2, center = true);
        }
    }
}

// ============================================================================
// PART 5: Deck 3 v2 — Baterai 2x 18650 (Area Baut M3x15mm 100% Terbuka!)
// ============================================================================
module deck3_battery() {
    wall_h = 8.0;

    difference() {
        union() {
            linear_extrude(height = DECK_THICK)
            difference() {
                square([DECK_WIDTH, DECK3_DEPTH], center = true);
                for (sx = [-1, 1], sy = [-1, 1]) {
                    translate([sx * 20.0, sy * 23.0]) square([12.0, 3.4], center = true);
                }
                translate([-44.0, 0]) rounded_rect_2d(4.2, 11.0, 1.8);
            }
            for (sx = [-1, 1]) {
                translate([sx * (DECK_WIDTH/2 - FLANGE_THICK/2), 0, DECK_THICK + FLANGE_HEIGHT/2])
                    cube([FLANGE_THICK, 48.0, FLANGE_HEIGHT], center = true);
            }
            // Dinding depan & belakang (sudut dipendekkan ke X=±36.5 mm agar baut lega!)
            for (sy = [-1, 1]) {
                translate([0, sy * 23.0, DECK_THICK + wall_h/2])
                    cube([24.0, 3.0, wall_h], center = true);
                for (sx = [-1, 1]) {
                    translate([sx * 32.0, sy * 23.0, DECK_THICK + wall_h/2])
                        cube([9.0, 3.0, wall_h], center = true);
                }
            }
            // Penahan ujung kanan di tengah (bebas dari baut Y=±18)
            translate([41.25, 0, DECK_THICK + wall_h/2])
                cube([2.5, 16.0, wall_h], center = true);
            // Penahan ujung kiri mengapit slot kabel (Y=±9.5, bebas dari baut Y=±18)
            for (sy = [-1, 1]) {
                translate([-41.25, sy * 9.5, DECK_THICK + wall_h/2])
                    cube([2.5, 4.0, wall_h], center = true);
            }
        }

        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * (DECK_WIDTH/2 - FLANGE_THICK/2), sy * DECK3_SCREW_U, FLANGE_SCREW_Z])
                rotate([0, 90, 0]) cylinder(d = M3_HOLE_D, h = FLANGE_THICK + 2, center = true);
        }
    }
}

// ============================================================================
// PART 6: 2x Wheel Thrust Spacer Ring (1.4 mm)
// ============================================================================
module wheel_spacers_x2() {
    for (cx = [-8.0, 8.0]) {
        translate([cx, 0, 0])
        linear_extrude(height = 1.4)
        difference() {
            circle(d = 12.0);
            circle(d = 5.9);
        }
    }
}

if (PART == "side_plain") {
    side_frame(false);
} else if (PART == "side_switch") {
    side_frame(true);
} else if (PART == "deck1") {
    deck1_imu();
} else if (PART == "deck2") {
    deck2_pcb();
} else if (PART == "deck3") {
    deck3_battery();
} else if (PART == "spacers") {
    wheel_spacers_x2();
} else {
    color("#1e293b") translate([-INNER_SPAN/2 - SIDE_THICK, 0, 0]) rotate([90, 0, 90]) side_frame(true);
    color("#1e293b") translate([ INNER_SPAN/2 + SIDE_THICK, 0, 0]) rotate([90, 0, -90]) side_frame(false);
    color("#0284c7") translate([0, 0, V_DECK1_BOT]) deck1_imu();
    color("#16a34a") translate([0, 0, V_DECK2_BOT]) deck2_pcb();
    color("#ea580c") translate([0, 0, V_DECK3_BOT]) deck3_battery();
}
