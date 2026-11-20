/*
Texas Instruments TPD2S300YFFR, YFF0009 DSBGA-9 package envelope.
Evidence: TPD2S300 data sheet, PDF page 34, YFF0009 package outline.

Coordinates: millimetres, centered on the package; +X follows ball columns
1 to 3, +Y follows rows C to A, and Z=0 is the PCB seating plane. This is
the bottom-view ball layout in right-handed model coordinates. A1 is at
(-0.4, +0.4). The footprint comparison determines placement compatibility.
*/

$fn = 48;
render_part = "all";
projection_view = "3d";

body_width = 1.36;           // midpoint of documented 1.33 to 1.39 mm limits
package_height = 0.625;      // documented maximum, used as envelope
ball_pitch = 0.4;            // documented typical pitch
ball_diameter = 0.25;        // midpoint of documented 0.2 to 0.3 mm limits
ball_height = 0.25;          // within documented 0.12 to 0.30 mm range
body_base_z = 0.21;         // modeled overlap into balls; not dimensioned

module housing() {
    translate([-body_width / 2, -body_width / 2, body_base_z])
        cube([body_width, body_width, package_height - body_base_z]);
}

module balls() {
    for (row = [-1:1], col = [-1:1])
        translate([col * ball_pitch, row * ball_pitch, ball_height / 2])
            sphere(d = ball_diameter);
}

module selected_part() {
    if (render_part == "housing" || render_part == "all") housing();
    if (render_part == "balls" || render_part == "all") balls();
}

if (projection_view == "top")
    projection(cut = false) selected_part();
else if (projection_view == "front")
    projection(cut = false) rotate([90, 0, 0]) selected_part();
else if (projection_view == "side")
    projection(cut = false) rotate([90, 0, 90]) selected_part();
else
    selected_part();
