/* Same Sky UJC-H-G-SMT-2-P6-TR, drawing pages 2-3 (2024-09-12).
   Millimetres; footprint origin at contact row center; +Y toward mating edge.
   PCB seating plane Z=0. Four shell stakes extend 2 mm below the plane.
   Shell cavity, plastic interior and plating details are visual simplifications. */
$fa = 5;
$fs = 0.2;
render_part = "all";
projection_view = "3d";
body_width = 8.94;
body_depth = 6.90;
body_height = 3.16;
front_y = 6.4;
rear_y = front_y - body_depth;
shell_thickness = 0.30; // visual approximation, not a fit claim
stake_depth = 2.0; // page 2 side view
contact_x = [-2.75, -1.52, -0.50, 0.50, 1.52, 2.75];
contact_width = [0.80, 0.76, 0.70, 0.70, 0.76, 0.80];

module housing() {
    // Molded insert remains within the documented outer shell envelope.
    translate([-3.9, rear_y + 0.25, 0.40])
        cube([7.8, 5.8, 2.20]);
}
module shell() {
    union() {
        translate([-body_width/2, rear_y, 2.86])
            cube([body_width, body_depth, shell_thickness]);
        for (sx = [-1, 1]) {
            translate([sx < 0 ? -body_width/2 : body_width/2-shell_thickness,
                       rear_y, 0.05])
                cube([shell_thickness, body_depth, 3.00]);
            // The two stakes on each side are integral with the side wall.
            for (sy = [0, 3.8])
                translate([sx*4.32-0.15, sy-0.30, -stake_depth])
                    cube([0.30, 0.60, stake_depth+0.40]);
        }
    }
}
module contacts() {
    for (i = [0:5])
        translate([contact_x[i]-contact_width[i]/2, -0.55, 0.02])
            cube([contact_width[i], 1.20, 0.18]);
}
module selected_model() {
    if (render_part == "housing" || render_part == "all")
        color([0.08, 0.08, 0.09]) housing();
    if (render_part == "shell" || render_part == "all")
        color([0.70, 0.72, 0.73]) shell();
    if (render_part == "contacts" || render_part == "all")
        color([0.82, 0.67, 0.24]) contacts();
}
if (projection_view == "top") projection(cut=false) selected_model();
else if (projection_view == "front") projection(cut=false) rotate([90,0,0]) selected_model();
else if (projection_view == "side") projection(cut=false) rotate([90,0,90]) selected_model();
else selected_model();
