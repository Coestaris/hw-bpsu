/* TI TVS2200DRVR, DRV0006A WSON-6, datasheet pages 18-19.
   Millimetres; package center at footprint origin; Z=0 seating plane.
   Body 2x2x0.75 mm (drawing 0.7-0.8); six perimeter contacts,
   exposed grounded pad. Metal thickness and mark are simplified. */
$fa = 5;
$fs = 0.15;
render_part = "all";
projection_view = "3d";
body_size = 2.0;
body_height = 0.75;
metal_thickness = 0.05;
module housing() {
    translate([-1,-1,metal_thickness])
        cube([body_size,body_size,body_height-metal_thickness]);
}
module terminals() {
    for (side=[-1,1])
        for (y=[-0.65,0,0.65])
            translate([side < 0 ? -1 : 0.75,y-0.15,0])
                cube([0.25,0.30,metal_thickness]);
    translate([-0.5,-0.8,0]) cube([1.0,1.6,metal_thickness]);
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
