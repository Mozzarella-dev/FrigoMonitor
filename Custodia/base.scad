// Base rialzata per termometro da frigorifero (ESP32 + modulino DS18B20).
// Modificata da "ESP32 Case DevKit V1 (Elegoo) - Snap Fit Enclosure" di Slayzzor
// https://makerworld.com/en/models/2975057 - licenza CC BY-NC-SA 4.0 (stessa licenza per questa versione)
// Modifiche: vano chiuso sotto la scheda, mensole inclinate stampabili senza supporti, foro per il cavo.

$fn = 48;

// ---- Aggiunte ----
vano_h       = 21.0;  // spazio libero dal bordo inferiore della scheda al fondo interno
cavo_d       = 5.0;   // diametro del cavo della sonda
cavo_gioco   = 0.6;   // gioco sul diametro del foro
cavo_z       = 7.0;   // altezza del centro del foro dal fondo interno

// ---- Misure originali ----
inner_x      = 52.0;
inner_y      = 28.6;
inner_height = 10.0;
wall         = 1.8;
floor_h      = 1.8;
usb_w        = 9.2;
usb_h        = 3.2;
usb_z        = 2.0;
corner_r     = 3.0;
usb_radius   = 1.1;
front_ledge  = 7.0;
rear_ledge   = 3.0;

outer_x = inner_x + 2*wall;
outer_y = inner_y + 2*wall;
board_z = floor_h + vano_h;          // piano d'appoggio della scheda
total_h = board_z + inner_height;

module rounded_rect(w, l, r) {
    hull()
        for (x = [r, w-r], y = [r, l-r])
            translate([x, y]) circle(r, $fn=64);
}

module rounded_box(w, l, h, r) {
    linear_extrude(height = h) rounded_rect(w, l, r);
}

module rounded_usb_cutout(depth, width, height, radius) {
    hull()
        for (y = [radius, width - radius], z = [radius, height - radius])
            translate([0, y, z]) rotate([0, 90, 0])
                cylinder(h = depth, r = radius, $fn = 24);
}

// Mensola con la faccia inferiore a 45 gradi: si stampa senza supporti.
module mensola(d) {
    translate([0, outer_y - wall/2, 0]) rotate([90, 0, 0])
        linear_extrude(height = outer_y - wall)
            polygon([[-wall/2, 0], [d, 0], [d, -floor_h], [0, -floor_h - d], [-wall/2, -floor_h - d]]);
}

module case_bottom() {
    difference() {
        rounded_box(outer_x, outer_y, total_h, corner_r);

        translate([wall, wall, floor_h])
            rounded_box(inner_x, inner_y, total_h, corner_r * 0.8);

        // USB-C, stessa posizione dell'originale rispetto alla scheda
        translate([-0.1, outer_y/2 - usb_w/2, board_z + usb_z + 0.5])
            rounded_usb_cutout(wall + 0.3, usb_w, usb_h, usb_radius);

        // Cavo della sonda, sul lato opposto all'USB-C
        translate([outer_x - wall - 0.1, outer_y/2, floor_h + cavo_z])
            rotate([0, 90, 0]) cylinder(h = wall + 0.2, d = cavo_d + cavo_gioco);
    }
    translate([wall, 0, board_z]) mensola(front_ledge);
    translate([outer_x - wall, 0, board_z]) mirror([1, 0, 0]) mensola(rear_ledge);
}

case_bottom();
