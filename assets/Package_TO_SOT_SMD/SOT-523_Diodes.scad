/* Diodes DMG1012T, DS31783 Rev. 8-2, page 6, SOT523 outline.
   Millimetres. Origin is package center in XY, Z=0 is PCB seating plane.
   Footprint pad 1 and 2 are at negative X, pad 3 at positive X.
   A rectangular body and simplified bent leads form a package envelope. */
$fa = 5;
$fs = 0.05;
render_part = "all";
projection_view = "3d";

body_x = 0.8;       // E1 typical
body_y = 1.6;       // D typical
body_z0 = 0.10;     // within documented A1 range
body_z1 = 0.80;     // A2 maximum, conservative fit envelope
lead_span_x = 1.6;  // E typical
lead_width = 0.22;  // b typical
lead_pitch = 1.0;   // e1 typical
metal_t = 0.12;     // c typical
lead_inner_x = 0.36; // derived overlap into 0.8-mm molded body

module housing() {
    translate([-body_x/2, -body_y/2, body_z0])
        cube([body_x, body_y, body_z1-body_z0]);
}

module one_lead(side, y) {
    // Simplified continuous terminal: horizontal foot plus body-side rise.
    x0 = side < 0 ? -lead_span_x/2 : lead_inner_x;
    x1 = side < 0 ? -lead_inner_x : lead_span_x/2;
    union() {
        translate([x0, y-lead_width/2, 0])
            cube([x1-x0, lead_width, metal_t]);
        translate([side < 0 ? -lead_inner_x-0.02 : lead_inner_x,
                   y-lead_width/2, metal_t-0.02])
            cube([0.04, lead_width, body_z0+0.04]);
    }
}

module terminals() {
    one_lead(-1, -lead_pitch/2);
    one_lead(-1,  lead_pitch/2);
    one_lead( 1,  0);
}

module selected_model() {
    if (render_part == "housing" || render_part == "all")
        color([0.10, 0.10, 0.11]) housing();
    if (render_part == "terminals" || render_part == "all")
        color([0.73, 0.73, 0.72]) terminals();
}

if (projection_view == "top") projection(cut=false) selected_model();
else if (projection_view == "front") projection(cut=false) rotate([90,0,0]) selected_model();
else if (projection_view == "side") projection(cut=false) rotate([90,0,90]) selected_model();
else selected_model();
