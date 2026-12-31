#pragma once

#include "menu/common.h"

namespace menu_ui
{
	void draw_sun(Graphics &graphics, REAL x, REAL y, const Color &disc, const Color &rays);
	void draw_rain(Graphics &graphics, REAL x, REAL y, const Color &cloud, const Color &drops);
	void draw_snow(Graphics &graphics, REAL x, REAL y, const Color &cloud, const Color &flakes);
	void draw_fuel_pump(Graphics &graphics, REAL x, REAL y, const Color &pump, const Color &hose_color);
	// Has the same size as the fuel pump.
	void draw_battery(Graphics &graphics, REAL x, REAL y, const Color &battery, const Color &bolt_color);
	void draw_fuel_nozzle(Graphics &graphics, REAL x, REAL y, const Color &color);
	// The bolt has the color of the background.
	void draw_charging_plug(Graphics &graphics, REAL x, REAL y, const Color &color, const Color &background);
	void draw_wrench(Graphics &graphics, REAL x, REAL y, const Color &color, const Color &handle_color);
	void draw_gear(Graphics &graphics, REAL x, REAL y, const Color &color);
	void draw_keyboard(Graphics &graphics, const Color &color, const Color &space_color);
	// Three sliders in different positions.
	void draw_sliders(Graphics &graphics, const Color &color, const Color &handle_color);
	// The second color is used for the part behind the cabin.
	void draw_truck(Graphics &graphics, const Color &color, const Color &rear_color);
	// Has the same size as the truck. The second color is used for the side windows.
	void draw_bus(Graphics &graphics, const Color &color, const Color &window_color);
	// Has the same width as the truck. The second color is used for the windows.
	void draw_car(Graphics &graphics, const Color &color, const Color &window_color);
	// The symbol for the class. The second color is the one of the part that is highlighted.
	void draw_vehicle_symbol(Graphics &graphics, vehicle_class type, const Color &color, const Color &second_color);
	// For the tabs about lights, about 20 units wide.
	void draw_headlight(Graphics &graphics, const Color &color, const Color &beam_color);
	void draw_toolbox(Graphics &graphics, const Color &color);
	void draw_suspension_icon(Graphics &graphics, int id, const Color &color);
	void draw_trailer_suspension_icon(Graphics &graphics, bool up, const Color &color);
	void draw_axle_icon(Graphics &graphics, bool trailer, bool lower, const Color &color);
	void draw_differential_icon(Graphics &graphics, const Color &color);
	// A side window, its front edge is on the right for the left window.
	void draw_window_icon(Graphics &graphics, bool left, bool open, const Color &color);
	// The windshield as seen by the driver, with the sunblind on one side.
	void draw_blind_icon(Graphics &graphics, bool left, bool down, const Color &color);
	void draw_doors_icon(Graphics &graphics, const Color &color);
	// A door with an arrow that leads out of it or into it.
	void draw_get_out_icon(Graphics &graphics, bool out, const Color &color);
	// A person that stands or sits on a seat.
	void draw_person_icon(Graphics &graphics, bool standing, const Color &color);
	// The controls of the lights, similar to the symbols in a vehicle. About 20 units high.
	void draw_light_icon(Graphics &graphics, int id, const Color &color);
	// The lamps of accessories: a cabin from the front with lamps on its roof or in front of its grille.
	void draw_auxiliary_icon(Graphics &graphics, bool roof, const Color &color);
	// The controls of the displays in the vehicle, with the same height.
	void draw_display_icon(Graphics &graphics, int id, const Color &color);
	// The logo of GitHub, 16 units wide and high.
	void draw_github_logo(Graphics &graphics, const Color &color);
}
