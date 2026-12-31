#include "widget/navi.h"

namespace
{
	game_memory::navi_functions functions;
	bool functions_found = false;
	navi::log_function log_message = nullptr;
	// The map may still have to be hidden.
	bool shown = false;
	// The map has the zoom for this distance.
	bool set_up = false;
	float set_up_distance = 1;
}

namespace navi
{
	void initialize(const game_memory::navi_functions &source, const bool supported, const log_function log)
	{
		functions = source;
		functions_found = supported;
		log_message = log;
		shown = false;
		set_up = false;
	}

	void shutdown()
	{
		update(nullptr);
		functions_found = false;
		log_message = nullptr;
	}

	bool is_supported()
	{
		return functions_found;
	}

	void update(const game_memory::navi_view *const view)
	{
		if (!functions_found || (!view && !shown))
		{
			return;
		}
		switch (game_memory::update_navi(functions, view, view && (!set_up || view->distance != set_up_distance)))
		{
		case game_memory::navi_result::shown:
			shown = true;
			set_up = true;
			set_up_distance = view->distance;
			break;
		case game_memory::navi_result::hidden:
			shown = false;
			break;
		case game_memory::navi_result::failed:
			functions_found = false;
			if (log_message)
			{
				log_message("TruckerToolbox memory: the map of the navi widget could not be used, it is switched off.");
			}
			break;
		default:
			break;
		}
	}
}
