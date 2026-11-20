/* AOS AONR66406 DFN3x3A_8L_EP1_P, PO-00047 rev I, page 1.
   Millimetres; package center at footprint origin; Z=0 PCB seating plane.
   3x3x0.8 mm nominal molded body. Source pads 1-3 at +Y, gate 4 at
   +X/+Y, drain pads 5-8 at -Y, exposed drain pad 9 central. Metal
   thickness and top marking are simplified, not a manufacturing model. */
$fa = 5;
$fs = 0.15;
render_part = "all";
projection_view = "3d";
body_size = 3.0;
body_height = 0.8;
metal_thickness = 0.05;
lead_x = [-0.975, -0.325, 0.325, 0.975];
module housing() {
    translate([-body_size/2,-body_size/2,metal_thickness])
        cube([body_size,body_size,body_height-metal_thickness]);
}
module terminals() {
    // Separate source and gate contacts at +Y.
    for (i=[0:3])
        translate([lead_x[i]-0.15,1.15,0])
            cube([0.30,0.50,metal_thickness]);
    // Four separate drain contacts at -Y.
    for (i=[0:3])
        translate([lead_x[i]-0.15,-1.65,0])
            cube([0.30,0.30,metal_thickness]);
    // Exposed drain pad follows the rectangular core of the drawing;
    // the drawing's narrow side tabs are represented by separate leads.
    union() {
        translate([-1.175,-1.235,0]) cube([2.35,1.75,metal_thickness]);
        translate([-1.65,-0.215,0]) cube([0.50,0.43,metal_thickness]);
        translate([1.15,-0.215,0]) cube([0.50,0.43,metal_thickness]);
    }
}
module selected_model() {
    if (render_part == "housing" || render_part == "all")
        color([0.08,0.08,0.09]) housing();
    if (render_part == "terminals" || render_part == "all")
        color([0.72,0.72,0.70]) terminals();
}
if (projection_view == "top") projection(cut=false) selected_model();
else if (projection_view == "front") projection(cut=false) rotate([90,0,0]) selected_model();
else if (projection_view == "side") projection(cut=false) rotate([90,0,90]) selected_model();
else selected_model();
