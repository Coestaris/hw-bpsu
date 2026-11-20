/* Texas Instruments TPS25730SRSMR, RSM0032B package, datasheet pages 68-69.
   Millimetres; package center is footprint origin; Z=0 is PCB seating plane.
   4 x 4 mm nominal body, 1 mm maximum height, 2.8 mm exposed pad,
   32 perimeter contacts at 0.4 mm pitch. The 0.95 mm molded height and
   contact thickness are generated-envelope assumptions within the drawing. */
$fa = 5;
$fs = 0.15;
render_part = "all";
projection_view = "3d";
body_width = 4.0;
body_height = 0.95;
pitch = 0.4;
terminal_length = 0.35;
terminal_width = 0.20;
terminal_thickness = 0.05;
ep_width = 2.8;
module housing() {
    translate([-body_width/2, -body_width/2, terminal_thickness])
        cube([body_width, body_width, body_height-terminal_thickness]);
}
module terminals() {
    for (i = [0:7]) {
        p = (i-3.5)*pitch;
        translate([-2.0, p-terminal_width/2, 0])
            cube([terminal_length, terminal_width, terminal_thickness]);
        translate([2.0-terminal_length, p-terminal_width/2, 0])
            cube([terminal_length, terminal_width, terminal_thickness]);
        translate([p-terminal_width/2, -2.0, 0])
            cube([terminal_width, terminal_length, terminal_thickness]);
        translate([p-terminal_width/2, 2.0-terminal_length, 0])
            cube([terminal_width, terminal_length, terminal_thickness]);
    }
    translate([-ep_width/2, -ep_width/2, 0])
        cube([ep_width, ep_width, terminal_thickness]);
}
module selected_model() {
    if (render_part == "housing" || render_part == "all")
        color([0.09,0.09,0.10]) housing();
    if (render_part == "terminals" || render_part == "all")
        color([0.72,0.72,0.70]) terminals();
}
if (projection_view == "top") projection(cut=false) selected_model();
else if (projection_view == "front") projection(cut=false) rotate([90,0,0]) selected_model();
else if (projection_view == "side") projection(cut=false) rotate([90,0,90]) selected_model();
else selected_model();
