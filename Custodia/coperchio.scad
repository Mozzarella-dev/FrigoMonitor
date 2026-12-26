// Coperchio originale, non modificato: "ESP32 Case DevKit V1 (Elegoo)" di Slayzzor
// https://makerworld.com/en/models/2975057 - licenza CC BY-NC-SA 4.0

$fn = 48;

inner_x         = 52.0;
inner_y         = 28.6;

wall            = 1.8;
corner_r        = 3.0;

lid_h           = 1.6;
lid_lip_h       = 2.1;
lid_clearance   = 0.18;

extra_lip_back  = 5.5;
extra_lip_front = 2.0;

back_gap        = 4.0;
lip_wall        = 1.4;
eps             = 0.02;

snap_height     = 0.18;
snap_depth      = 0.22;
snap_width      = 10.0;
snap_attach     = 0.10;

outer_x = inner_x + 2*wall;
outer_y = inner_y + 2*wall;

lip_x = inner_x - 2*lid_clearance;
lip_y = inner_y - 2*lid_clearance;

lip_x0 = (outer_x - lip_x) / 2;
lip_y0 = (outer_y - lip_y) / 2;

mid_width = lip_y - 2*back_gap;
mid_y0    = lip_y0 + back_gap;

module rounded_rect(w, l, r) {
    hull() {
        translate([r, r]) circle(r, $fn=64);
        translate([w-r, r]) circle(r, $fn=64);
        translate([r, l-r]) circle(r, $fn=64);
        translate([w-r, l-r]) circle(r, $fn=64);
    }
}

module rounded_box(w, l, h, r) {
    linear_extrude(height = h)
        rounded_rect(w, l, r);
}

module case_lid() {
    difference() {
        union() {

            rounded_box(outer_x, outer_y, lid_h, corner_r);

            translate([lip_x0, lip_y0, -lid_lip_h + 0.1])
                rounded_box(lip_x, lip_y, lid_lip_h, corner_r * 0.7);

            translate([
                lip_x0 + lip_x - lip_wall - eps,
                mid_y0,
                -lid_lip_h - extra_lip_back + 0.1
            ])
            cube([
                lip_wall + 2*eps,
                mid_width,
                extra_lip_back + eps
            ]);

            translate([
                lip_x0 - eps,
                mid_y0,
                -lid_lip_h - extra_lip_front + 0.1
            ])
            cube([
                lip_wall + 2*eps,
                mid_width,
                extra_lip_front + eps
            ]);

            translate([
                lip_x0 + lip_x + eps - snap_attach,
                (outer_y - snap_width) / 2,
                -lid_lip_h - extra_lip_back + 0.1
            ])
            cube([
                snap_depth + snap_attach,
                snap_width,
                snap_height
            ]);
        }

        translate([lip_x0 + lip_wall, lip_y0 + lip_wall, -lid_lip_h - 0.1])
            rounded_box(
                lip_x - 2*lip_wall,
                lip_y - 2*lip_wall,
                lid_lip_h + 0.3,
                corner_r * 0.6
            );
    }
}

translate([0, outer_y, lid_h])
    rotate([180, 0, 0])
        case_lid();
