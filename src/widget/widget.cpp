#include "widget/widget.h"

#include "widget/navi.h"
#include "widget/surface.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cwchar>
#include <memory>
#include <thread>

namespace
{
	using namespace widget;

	const wchar_t *const window_class_name = L"TruckerToolbox_widget";

	// The user interface of the game has this size, whatever the resolution is.
	constexpr float screen_height = 900;
	constexpr float screen_width = 1440;
	// The distance of the widgets of the game from the edge of the screen.
	constexpr float screen_margin = 15;
	// Space around the entries for the frame that is shown in the tab of the menu for the widgets.
	constexpr float frame_margin = 5;
	constexpr float frame_width = 1.5f;
	constexpr float frame_radius = 6;
	constexpr color frame_color = 0xFAB003;
	// The number of the widget is on the left side of the frame. It has to fit into the distance from the edge.
	constexpr float number_width = 9;
	constexpr float number_size = 0.85f;
	// The values change constantly, which does not have to be drawn in every frame.
	constexpr ULONGLONG draw_interval = 50;

	log_function log_message = nullptr;
	HWND game_window = nullptr;
	bool window_class_registered = false;
	data shown_values;

	std::thread loader;
	std::unique_ptr<assets> loaded;
	std::atomic<asset_state> loading_state{asset_state::none};
	bool failure_logged = false;

	// What the window shows at the moment.
	struct drawing
	{
		layout content;
		float scale = 0;
		// In percent. The frame and the distance from the edge of the screen do not depend on it.
		int size = 0;
		int background = -1;
		int brightness = -1;
		bool continuous = false;
		// The mouse can move the widget.
		bool movable = false;
		bool framed = false;
	};

	// A widget with its window.
	struct overlay
	{
		HWND window = nullptr;
		window_surface surface;
		drawing drawn;
		ULONGLONG drawn_time = 0;
		settings::widget_options drawn_options;
		settings::language drawn_language = settings::language::english;

		bool dragging = false;
		bool moved = false;
		// The point of the window that is held, in pixels.
		POINT drag_point{};
		bool position_changed = false;
		settings::widget_position new_position;
	};
	// The last one is the frame of the navi widget.
	std::array<overlay, settings::widget_count + 1> overlays;
	constexpr int navi_index = settings::widget_count;
	SIZE navi_frame_size{};
	bool navi_frame_labeled = false;
	menu_state current_menu;

	void log_warning(const char *const message)
	{
		if (log_message)
		{
			log_message(message);
		}
	}

	// --- Assets -------------------------------------------------------------

	void load()
	{
		SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
		bool success = false;
		try
		{
			auto result = std::make_unique<assets>();
			success = load_assets(game_archive::game_folder(), *result);
			loaded = std::move(result);
		}
		catch (const std::exception &)
		{
			// Not enough memory.
			success = false;
		}
		loading_state = success ? asset_state::ready : asset_state::failed;
	}

	// --- Window -------------------------------------------------------------

	bool is_own_window(const HWND candidate)
	{
		wchar_t name[64]{};
		return GetClassNameW(candidate, name, ARRAYSIZE(name)) > 0 && std::wcsncmp(name, L"TruckerToolbox", 14) == 0;
	}

	// The menu may not have been opened yet. The game has the focus while the player is driving.
	void find_game_window()
	{
		if (current_menu.game && IsWindow(current_menu.game))
		{
			game_window = current_menu.game;
		}
		if (game_window && IsWindow(game_window))
		{
			return;
		}
		game_window = nullptr;
		const HWND foreground = GetForegroundWindow();
		DWORD process = 0;
		GetWindowThreadProcessId(foreground, &process);
		if (process == GetCurrentProcessId() && !is_own_window(foreground))
		{
			game_window = foreground;
		}
	}

	// The pixels for each unit of the entries.
	float content_scale(const drawing &shown)
	{
		return shown.scale * shown.size / 100;
	}

	bool read_screen(RECT &result)
	{
		POINT origin{};
		if (!game_window || IsIconic(game_window) || !GetClientRect(game_window, &result) || IsRectEmpty(&result)
			|| !ClientToScreen(game_window, &origin))
		{
			return false;
		}
		OffsetRect(&result, origin.x, origin.y);
		return true;
	}

	// The space that the number needs on the left side of the window, in pixels.
	LONG number_space(const float scale)
	{
		return static_cast<LONG>(number_width * scale + 0.5f);
	}

	// The position and the size do not contain the space for the number, but there is always enough of it on the
	// screen. The entries therefore stay where they are when the frame appears.
	POINT limit_to_screen(POINT position, const SIZE &size, const RECT &screen, const float scale)
	{
		position.x = (std::max)(screen.left + number_space(scale), (std::min)(position.x, screen.right - size.cx));
		position.y = (std::max)(screen.top, (std::min)(position.y, screen.bottom - size.cy));
		return position;
	}

	// 0 for the left side of the screen, 1 for the right side.
	float alignment_of(const settings::widget_position &position)
	{
		switch (position.place)
		{
		case settings::widget_place::top_left:
		case settings::widget_place::bottom_left:
			return 0;
		case settings::widget_place::top_right:
		case settings::widget_place::bottom_right:
			return 1;
		default:
			return 0.5f;
		}
	}

	POINT position_for(const settings::widget_position &position, const SIZE &size, const RECT &screen, const float scale)
	{
		const LONG width = screen.right - screen.left;
		const LONG height = screen.bottom - screen.top;
		// The frame is outside of the margin.
		const auto margin = static_cast<LONG>((screen_margin - frame_margin) * scale + 0.5f);
		if (position.place != settings::widget_place::free)
		{
			const float side = alignment_of(position);
			return limit_to_screen({screen.left + margin + static_cast<LONG>((width - 2 * margin - size.cx) * side),
				position.place < settings::widget_place::bottom_left ? screen.top + margin : screen.bottom - margin - size.cy},
				size, screen, scale);
		}
		return limit_to_screen({screen.left + MulDiv(width, position.x, settings::highest_widget_position) - size.cx / 2,
			screen.top + MulDiv(height, position.y, settings::highest_widget_position) - size.cy / 2}, size, screen,
			scale);
	}

	// If the window has the frame, it also contains the space for the number.
	void drag(overlay &item)
	{
		POINT cursor{};
		RECT screen{};
		RECT current{};
		if (!GetCursorPos(&cursor) || !read_screen(screen) || !GetWindowRect(item.window, &current))
		{
			return;
		}
		const LONG space = item.drawn.framed ? number_space(item.drawn.scale) : 0;
		POINT position = limit_to_screen({cursor.x - item.drag_point.x + space, cursor.y - item.drag_point.y},
			{current.right - current.left - space, current.bottom - current.top}, screen, item.drawn.scale);
		position.x -= space;
		if (position.x != current.left || position.y != current.top)
		{
			item.moved = true;
			SetWindowPos(item.window, nullptr, position.x, position.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
		}
	}

	void finish_drag(overlay &item)
	{
		if (!item.dragging)
		{
			return;
		}
		item.dragging = false;
		RECT screen{};
		RECT current{};
		if (item.moved && read_screen(screen) && GetWindowRect(item.window, &current))
		{
			current.left += item.drawn.framed ? number_space(item.drawn.scale) : 0;
			item.new_position = settings::widget_position();
			item.new_position.place = settings::widget_place::free;
			item.new_position.x = MulDiv((current.left + current.right) / 2 - screen.left, settings::highest_widget_position,
				screen.right - screen.left);
			item.new_position.y = MulDiv((current.top + current.bottom) / 2 - screen.top, settings::highest_widget_position,
				screen.bottom - screen.top);
			item.position_changed = true;
		}
	}

	LRESULT CALLBACK window_proc(const HWND target, const UINT message, const WPARAM wparam, const LPARAM lparam)
	{
		const auto found = std::find_if(overlays.begin(), overlays.end(),
			[target](const overlay &candidate) { return candidate.window == target; });
		if (found == overlays.end())
		{
			// The window is being created.
			return DefWindowProcW(target, message, wparam, lparam);
		}
		overlay &item = *found;
		switch (message)
		{
		case WM_MOUSEACTIVATE:
			if (current_menu.open && current_menu.focus)
			{
				SetForegroundWindow(current_menu.focus);
			}
			return MA_NOACTIVATE;
		case WM_SETCURSOR:
			SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)));
			return TRUE;
		case WM_LBUTTONDOWN:
			if (current_menu.open)
			{
				item.dragging = true;
				item.moved = false;
				item.drag_point = {static_cast<short>(LOWORD(lparam)), static_cast<short>(HIWORD(lparam))};
				SetCapture(target);
			}
			return 0;
		case WM_MOUSEMOVE:
			if (item.dragging)
			{
				drag(item);
			}
			return 0;
		case WM_LBUTTONUP:
			finish_drag(item);
			ReleaseCapture();
			return 0;
		case WM_CAPTURECHANGED:
			finish_drag(item);
			return 0;
		case WM_CLOSE:
			return 0;
		case WM_DESTROY:
			// Also happens together with the window of the game.
			item.dragging = false;
			item.window = nullptr;
			return 0;
		default:
			return DefWindowProcW(target, message, wparam, lparam);
		}
	}

	bool create_window(overlay &item)
	{
		if (item.window && GetWindow(item.window, GW_OWNER) == game_window)
		{
			return true;
		}
		if (item.window)
		{
			DestroyWindow(item.window);
		}
		const HINSTANCE instance = GetModuleHandleW(nullptr);
		if (!window_class_registered)
		{
			WNDCLASSW window_class{};
			window_class.lpfnWndProc = window_proc;
			window_class.hInstance = instance;
			window_class.lpszClassName = window_class_name;
			window_class_registered = RegisterClassW(&window_class) != 0;
		}
		// The transparent style lets the mouse through.
		const std::wstring title = L"TruckerToolbox widget " + std::to_wstring(&item - overlays.data() + 1);
		item.window = window_class_registered ? CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
			window_class_name, title.c_str(), WS_POPUP, 0, 0, 1, 1, game_window, nullptr, instance, nullptr) : nullptr;
		item.drawn = drawing();
		return item.window != nullptr;
	}

	void hide(overlay &item)
	{
		if (item.window && IsWindowVisible(item.window))
		{
			if (GetCapture() == item.window)
			{
				ReleaseCapture();
			}
			finish_drag(item);
			ShowWindow(item.window, SW_HIDE);
		}
	}

	// The mouse only reaches the widget while the menu is open.
	void accept_mouse(overlay &item, const bool accept)
	{
		const LONG_PTR style = GetWindowLongPtrW(item.window, GWL_EXSTYLE);
		const LONG_PTR wanted = accept ? style & ~static_cast<LONG_PTR>(WS_EX_TRANSPARENT) : style | WS_EX_TRANSPARENT;
		if (style == wanted)
		{
			return;
		}
		SetWindowLongPtrW(item.window, GWL_EXSTYLE, wanted);
		if (!accept)
		{
			if (GetCapture() == item.window)
			{
				ReleaseCapture();
			}
			finish_drag(item);
		}
		else if (current_menu.window)
		{
			// The widget must not cover the menu.
			SetWindowPos(item.window, current_menu.window, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
		}
	}

	std::wstring label_of(const overlay &item)
	{
		const auto index = static_cast<int>(&item - overlays.data());
		return index == navi_index ? L"N" : std::to_wstring(index + 1);
	}

	// The frame of the widget with its number, which is left out as long as the font is not available.
	void render_frame(const overlay &item, const float scale)
	{
		const widget::canvas target = item.surface.pixels();
		draw_frame(target, {0, 0, static_cast<float>(target.width), static_cast<float>(target.height)}, frame_radius * scale,
			frame_width * scale, frame_color);
		if (const assets *const source = loaded_assets())
		{
			const std::wstring number = label_of(item);
			const float size = number_size * scale;
			// In the middle between the line and the entries.
			const float width = text_width(*source, number, true) * size;
			const auto space = static_cast<float>(number_space(scale));
			draw_text(target, *source, number, (space + (frame_margin + frame_width) * scale - width) / 2, target.height / 2.0f,
				size, frame_color, true);
		}
	}

	void render(overlay &item)
	{
		const widget::canvas target = item.surface.pixels();
		const float scale = item.drawn.scale;
		// Windows gives the mouse to the game where a window is fully transparent.
		item.surface.clear(item.drawn.movable ? 0x01000000 : 0);
		const float space = item.drawn.framed ? static_cast<float>(number_space(scale)) : 0;
		draw(target, item.drawn.content, *loaded, space + frame_margin * scale, frame_margin * scale, content_scale(item.drawn),
			item.drawn.background / 100.0f, item.drawn.brightness / 100.0f, item.drawn.continuous);
		if (item.drawn.framed)
		{
			render_frame(item, scale);
		}
	}

	// The longer side of the map with 100 %, in units of the user interface. Indexed by settings::navi_length.
	constexpr LONG navi_long_sides[settings::navi_length_count] = {220, 270, 320};

	// The size of the map with 100 %, in units of the user interface.
	SIZE navi_shape(const settings::navi_options &options)
	{
		const LONG long_side = navi_long_sides[static_cast<int>(options.length)];
		constexpr LONG short_side = 180;
		constexpr LONG square_side = 240;
		return options.format == settings::navi_format::landscape ? SIZE{long_side, short_side}
			: options.format == settings::navi_format::portrait ? SIZE{short_side, long_side} : SIZE{square_side, square_side};
	}

	// The game shows the content of a map smaller if it is narrower than 4:3. With this distance of the camera, the content has
	// the same size in every shape.
	float navi_distance(const SIZE &shape)
	{
		// 4:3 with the height of the landscape format.
		constexpr float full_width = 240;
		return (std::min)(shape.cx / full_width, 1.0f);
	}

	// Provides the window for the mouse while the menu is open, with or without the frame. Returns its position without the space for the number, which the user may
	// currently change with the mouse.
	POINT update_navi_frame(overlay &item, POINT position, const SIZE &size, const float scale)
	{
		if (!current_menu.open || !create_window(item))
		{
			hide(item);
			return position;
		}
		accept_mouse(item, true);
		const bool framed = current_menu.framed;
		const LONG space = framed ? number_space(scale) : 0;
		const SIZE window_size{size.cx + space, size.cy};
		const bool visible = IsWindowVisible(item.window) != FALSE;
		RECT current{};
		GetWindowRect(item.window, &current);
		if (item.dragging)
		{
			position = {current.left + (item.drawn.framed ? number_space(item.drawn.scale) : 0), current.top};
		}
		POINT origin{position.x - space, position.y};
		const bool labeled = loaded_assets() != nullptr;
		if (!visible || scale != item.drawn.scale || size.cx != navi_frame_size.cx || size.cy != navi_frame_size.cy
			|| labeled != navi_frame_labeled || framed != item.drawn.framed)
		{
			if (!item.surface.resize(window_size))
			{
				hide(item);
				return position;
			}
			item.drawn.scale = scale;
			item.drawn.framed = framed;
			navi_frame_size = size;
			navi_frame_labeled = labeled;
			// Windows gives the mouse to the game where a window is fully transparent.
			item.surface.clear(0x01000000);
			if (framed)
			{
				render_frame(item, scale);
			}
			item.surface.show(item.window, &origin);
		}
		else if (origin.x != current.left || origin.y != current.top)
		{
			SetWindowPos(item.window, nullptr, origin.x, origin.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
		}
		if (!visible)
		{
			ShowWindow(item.window, SW_SHOWNOACTIVATE);
		}
		return position;
	}

	// The distance of the navi widget from its usual place, so that the widgets at the same edge are not covered.
	LONG space_for_widgets(const std::array<settings::widget_options, settings::widget_count> &widgets,
		const settings::widget_place place, const float scale)
	{
		// There is always enough space for one row, so that the map does not move when a widget is switched on.
		constexpr float single_row = 26;
		constexpr float gap = 10;
		const auto is_lower = [](const settings::widget_place value) { return value >= settings::widget_place::bottom_left; };
		float height = single_row;
		for (int index = 0; index < settings::widget_count; ++index)
		{
			const settings::widget_position &position = widgets[index].position;
			const overlay &item = overlays[index];
			if (position.place != settings::widget_place::free && is_lower(position.place) == is_lower(place)
				&& item.window && IsWindowVisible(item.window))
			{
				height = (std::max)(height, item.drawn.content.height * item.drawn.size / 100);
			}
		}
		return static_cast<LONG>(std::lround((height + gap) * scale));
	}

	bool is_shown_in(const settings::widget_visibility visibility, const camera_view view)
	{
		switch (visibility)
		{
		case settings::widget_visibility::off:
			return false;
		case settings::widget_visibility::inside:
			return view != camera_view::outside;
		case settings::widget_visibility::outside:
			return view != camera_view::inside;
		default:
			return true;
		}
	}

	void update_navi(const settings::navi_options &options,
		const std::array<settings::widget_options, settings::widget_count> &widgets, const bool shown)
	{
		overlay &item = overlays[navi_index];
		RECT screen{};
		if (shown && navi::is_supported())
		{
			find_game_window();
		}
		if (!shown || !navi::is_supported() || !read_screen(screen))
		{
			hide(item);
			navi::update(nullptr);
			return;
		}
		const SIZE screen_size{screen.right - screen.left, screen.bottom - screen.top};
		const float scale = scale_for(screen_size);
		const SIZE shape = navi_shape(options);
		const SIZE map{MulDiv(shape.cx, options.size, 100), MulDiv(shape.cy, options.size, 100)};
		const SIZE size{static_cast<LONG>(std::ceil((map.cx + 2 * frame_margin) * scale)),
			static_cast<LONG>(std::ceil((map.cy + 2 * frame_margin) * scale))};
		POINT place = position_for(options.position, size, screen, scale);
		if (options.position.place != settings::widget_place::free && options.position.behind)
		{
			const LONG space = space_for_widgets(widgets, options.position.place, scale);
			place.y += options.position.place < settings::widget_place::bottom_left ? space : -space;
			place = limit_to_screen(place, size, screen, scale);
		}
		const POINT position = update_navi_frame(item, place, size, scale);
		const float margin = frame_margin * scale;
		const auto width = static_cast<float>(screen_size.cx);
		const auto height = static_cast<float>(screen_size.cy);
		game_memory::navi_view view;
		view.background = options.background / 100.0f;
		view.distance = navi_distance(shape);
		if (options.format == settings::navi_format::portrait)
		{
			const auto length = static_cast<float>(shape.cy);
			view.longest = navi_long_sides[settings::navi_length_count - 1] / length;
			view.shortest = navi_long_sides[0] / length;
		}
		view.improved = options.improved;
		game_memory::widget_area &area = view.area;
		area.left = (position.x - screen.left + margin) / width;
		area.right = (position.x - screen.left + size.cx - margin) / width;
		area.top = 1 - (position.y - screen.top + margin) / height;
		area.bottom = 1 - (position.y - screen.top + size.cy - margin) / height;
		navi::update(&view);
	}

	void update_overlay(overlay &item, const settings::widget_options &options, const data &values, const settings::language language,
		const bool shown)
	{
		if (!shown || !loaded_assets())
		{
			hide(item);
			return;
		}
		find_game_window();
		RECT screen{};
		if (!read_screen(screen) || !create_window(item))
		{
			hide(item);
			return;
		}
		const SIZE screen_size{screen.right - screen.left, screen.bottom - screen.top};
		const float scale = scale_for(screen_size);
		const bool visible = IsWindowVisible(item.window) != FALSE;
		const ULONGLONG now = GetTickCount64();
		const bool changed = options != item.drawn_options || language != item.drawn_language || scale != item.drawn.scale
			|| current_menu.open != item.drawn.movable || current_menu.framed != item.drawn.framed;
		accept_mouse(item, current_menu.open);
		if (visible && !changed && now - item.drawn_time < draw_interval)
		{
			return;
		}
		item.drawn_time = now;
		item.drawn_options = options;
		item.drawn_language = language;

		drawing next;
		next.content = arrange(options.items, values, *loaded, language, available_width(screen_size, options.size),
			alignment_of(options.position));
		next.scale = scale;
		next.size = options.size;
		next.background = options.background;
		next.brightness = options.brightness;
		next.continuous = options.continuous;
		next.movable = current_menu.open;
		next.framed = current_menu.framed;
		if (next.content.boxes.empty())
		{
			hide(item);
			item.drawn = drawing();
			return;
		}
		const SIZE size{static_cast<LONG>(std::ceil(next.content.width * content_scale(next) + 2 * frame_margin * scale)),
			static_cast<LONG>(std::ceil(next.content.height * content_scale(next) + 2 * frame_margin * scale))};
		const bool redraw = !visible || !(next.content == item.drawn.content) || next.scale != item.drawn.scale
			|| next.size != item.drawn.size || next.background != item.drawn.background || next.brightness != item.drawn.brightness
			|| next.continuous != item.drawn.continuous || next.movable != item.drawn.movable
			|| next.framed != item.drawn.framed;
		RECT current{};
		GetWindowRect(item.window, &current);
		// The space for the number is added to the left side.
		const LONG space = next.framed ? number_space(scale) : 0;
		const SIZE window_size{size.cx + space, size.cy};
		POINT position = position_for(options.position, size, screen, scale);
		position.x -= space;
		if (item.dragging)
		{
			position = {current.left, current.top};
		}
		if (redraw)
		{
			item.drawn = std::move(next);
			if (!item.surface.resize(window_size))
			{
				hide(item);
				return;
			}
			render(item);
			item.surface.show(item.window, &position);
		}
		else if (position.x != current.left || position.y != current.top)
		{
			SetWindowPos(item.window, nullptr, position.x, position.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
		}
		if (!visible)
		{
			ShowWindow(item.window, SW_SHOWNOACTIVATE);
		}
	}
}

namespace widget
{
	void initialize(const log_function log)
	{
		log_message = log;
		shown_values = data();
		failure_logged = false;
		for (overlay &item : overlays)
		{
			item.position_changed = false;
		}
	}

	void shutdown()
	{
		for (overlay &item : overlays)
		{
			if (item.window)
			{
				DestroyWindow(item.window);
			}
			item.surface.release();
			item.drawn = drawing();
		}
		if (window_class_registered && UnregisterClassW(window_class_name, GetModuleHandleW(nullptr)))
		{
			window_class_registered = false;
		}
		if (loader.joinable())
		{
			loader.join();
		}
		loaded.reset();
		loading_state = asset_state::none;
		game_window = nullptr;
		current_menu = menu_state();
		log_message = nullptr;
	}

	void request_assets()
	{
		if (loading_state != asset_state::none)
		{
			return;
		}
		loading_state = asset_state::loading;
		try
		{
			loader = std::thread(load);
		}
		catch (const std::exception &)
		{
			loading_state = asset_state::failed;
		}
	}

	asset_state current_asset_state()
	{
		return loading_state;
	}

	const assets *loaded_assets()
	{
		return loading_state == asset_state::ready ? loaded.get() : nullptr;
	}

	const data &last_values()
	{
		return shown_values;
	}

	float scale_for(const SIZE &screen)
	{
		return (std::min)(screen.cy / screen_height, screen.cx / screen_width);
	}

	float available_width(const SIZE &screen, const int size)
	{
		return (screen.cx / scale_for(screen) - 2 * screen_margin) * 100 / size;
	}

	bool take_positions(std::array<settings::widget_options, settings::widget_count> &options, settings::navi_options &navi)
	{
		bool changed = false;
		for (int index = 0; index < static_cast<int>(overlays.size()); ++index)
		{
			if (overlays[index].position_changed)
			{
				overlays[index].position_changed = false;
				(index == navi_index ? navi.position : options[index].position) = overlays[index].new_position;
				changed = true;
			}
		}
		return changed;
	}

	void update(const std::array<settings::widget_options, settings::widget_count> &options, const settings::navi_options &navi,
		const data &values, const settings::language language, const bool driving, const camera_view view, const menu_state &menu)
	{
		current_menu = menu;
		shown_values = values;
		if (std::any_of(options.begin(), options.end(), [](const settings::widget_options &item) { return item.visibility != settings::widget_visibility::off; })
			|| (navi.visibility != settings::widget_visibility::off && menu.open))
		{
			request_assets();
		}
		if (loading_state == asset_state::failed && !failure_logged)
		{
			failure_logged = true;
			log_warning("TruckerToolbox: the font and the symbols of the game could not be read, the widgets are not available.");
		}
		for (std::size_t index = 0; index < options.size(); ++index)
		{
			update_overlay(overlays[index], options[index], values, language, driving && is_shown_in(options[index].visibility, view));
		}
		update_navi(navi, options, driving && is_shown_in(navi.visibility, view));
	}
}
