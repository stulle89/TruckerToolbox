#include "menu/symbols.h"

#include "menu/drawing.h"

#include <cmath>

using namespace menu_ui;

namespace
{
	void draw_cloud(Graphics &graphics, const REAL x, const REAL y, const Color &cloud)
	{
		const Gdiplus::SolidBrush brush(cloud);
		graphics.FillEllipse(&brush, x - 14, y - 7, 14.0f, 14.0f);
		graphics.FillEllipse(&brush, x - 8, y - 14, 18.0f, 18.0f);
		graphics.FillEllipse(&brush, x + 2, y - 6, 13.0f, 13.0f);
		graphics.FillRectangle(&brush, x - 7, y - 3, 15.0f, 10.0f);
	}

	// The tip is at the given height, a negative length points upwards.
	void draw_arrow(Graphics &graphics, const REAL x, const REAL tip, const REAL length, const Color &color)
	{
		const REAL direction = length < 0 ? -1.0f : 1.0f;
		const Gdiplus::SolidBrush brush(color);
		const Gdiplus::PointF head[] = {{x, tip}, {x - 2.8f, tip - direction * 3.4f}, {x + 2.8f, tip - direction * 3.4f}};
		graphics.FillPolygon(&brush, head, 3);
		const Gdiplus::Pen pen(color, 2);
		graphics.DrawLine(&pen, x, tip - direction * 3, x, tip - length);
	}

	void draw_wheel(Graphics &graphics, const REAL x, const REAL y, const Color &color)
	{
		const Gdiplus::Pen pen(color, 1.7f);
		graphics.DrawEllipse(&pen, x - 2.9f, y - 2.9f, 5.8f, 5.8f);
	}
}

namespace menu_ui
{
	void draw_sun(Graphics &graphics, const REAL x, const REAL y, const Color &disc, const Color &rays)
	{
		const Gdiplus::SolidBrush brush(disc);
		Gdiplus::Pen pen(rays, 2.4f);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		graphics.FillEllipse(&brush, x - 7, y - 7, 14.0f, 14.0f);
		static constexpr REAL directions[8][2] = {
			{1, 0}, {0.707f, 0.707f}, {0, 1}, {-0.707f, 0.707f}, {-1, 0}, {-0.707f, -0.707f}, {0, -1}, {0.707f, -0.707f}};
		for (const auto &direction : directions)
		{
			graphics.DrawLine(&pen, x + direction[0] * 11, y + direction[1] * 11,
				x + direction[0] * 14.5f, y + direction[1] * 14.5f);
		}
	}

	void draw_rain(Graphics &graphics, const REAL x, const REAL y, const Color &cloud, const Color &drops)
	{
		draw_cloud(graphics, x, y, cloud);
		Gdiplus::Pen pen(drops, 2.4f);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		for (int index = -1; index <= 1; ++index)
		{
			graphics.DrawLine(&pen, x + index * 7 + 1, y + 11, x + index * 7 - 1, y + 15.5f);
		}
	}

	void draw_snow(Graphics &graphics, const REAL x, const REAL y, const Color &cloud, const Color &flakes)
	{
		draw_cloud(graphics, x, y, cloud);
		const Gdiplus::Pen pen(flakes, 1.3f);
		static constexpr REAL directions[3][2] = {{0, 3.2f}, {2.8f, 1.6f}, {2.8f, -1.6f}};
		for (int index = -1; index <= 1; ++index)
		{
			const REAL center_x = x + index * 9;
			const REAL center_y = y + (index == 0 ? 15.0f : 12.5f);
			for (const auto &direction : directions)
			{
				graphics.DrawLine(&pen, center_x - direction[0], center_y - direction[1],
					center_x + direction[0], center_y + direction[1]);
			}
		}
	}

	void draw_fuel_pump(Graphics &graphics, const REAL x, const REAL y, const Color &pump, const Color &hose_color)
	{
		Gdiplus::Pen pen(pump, 2.6f);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		Gdiplus::GraphicsPath body;
		add_rounded_rectangle(body, RectF(x - 16, y - 19, 22, 38), 3);
		graphics.DrawPath(&pen, &body);
		graphics.DrawRectangle(&pen, x - 11, y - 13, 12.0f, 9.0f);
		graphics.DrawLine(&pen, x - 20, y + 19, x + 10, y + 19);
		const Gdiplus::PointF hose[] = {{x + 6, y + 1}, {x + 11, y + 1}, {x + 11, y + 11},
			{x + 17, y + 11}, {x + 17, y - 9}, {x + 11, y - 15}};
		pen.SetColor(hose_color);
		graphics.DrawLines(&pen, hose, 6);
	}

	void draw_battery(Graphics &graphics, const REAL x, const REAL y, const Color &battery, const Color &bolt_color)
	{
		Gdiplus::Pen pen(battery, 2.6f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		Gdiplus::GraphicsPath body;
		add_rounded_rectangle(body, RectF(x - 13, y - 14, 26, 33), 3);
		graphics.DrawPath(&pen, &body);
		fill_rounded(graphics, RectF(x - 6, y - 20, 12, 5), 1, battery);
		const Gdiplus::PointF bolt[] = {{x + 2.4f, y - 8.5f}, {x - 6.6f, y + 4.4f}, {x - 0.8f, y + 4.4f},
			{x - 2.4f, y + 13.5f}, {x + 6.6f, y + 0.6f}, {x + 0.8f, y + 0.6f}};
		const Gdiplus::SolidBrush brush(bolt_color);
		graphics.FillPolygon(&brush, bolt, 6);
	}

	void draw_fuel_nozzle(Graphics &graphics, const REAL x, const REAL y, const Color &color)
	{
		Gdiplus::Pen pen(color, 3.2f);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		const Gdiplus::PointF spout[] = {{x - 3, y - 6.5f}, {x - 9, y - 6.5f}, {x - 13, y + 0.5f}};
		graphics.DrawLines(&pen, spout, 3);
		const Gdiplus::PointF body[] = {{x - 5, y - 11}, {x + 6, y - 11}, {x + 11, y - 6}, {x + 13.5f, y + 12},
			{x + 7.5f, y + 12}, {x + 5.5f, y - 1.5f}, {x - 5, y - 1.5f}};
		const Gdiplus::SolidBrush brush(color);
		graphics.FillPolygon(&brush, body, 7);
		pen.SetWidth(1.8f);
		const Gdiplus::PointF guard[] = {{x - 2.5f, y - 1}, {x - 1, y + 7}, {x + 7, y + 7}};
		graphics.DrawLines(&pen, guard, 3);
	}

	void draw_charging_plug(Graphics &graphics, const REAL x, const REAL y, const Color &color, const Color &background)
	{
		Gdiplus::Pen pen(color, 3);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapFlat, Gdiplus::DashCapRound);
		graphics.DrawLine(&pen, x - 5, y - 13, x - 5, y - 7);
		graphics.DrawLine(&pen, x + 5, y - 13, x + 5, y - 7);
		graphics.DrawLine(&pen, x, y + 14, x, y + 8);
		Gdiplus::GraphicsPath body;
		body.AddLine(x - 10, y - 8, x + 10, y - 8);
		body.AddArc(x - 10, y - 10, 20.0f, 20.0f, 0, 180);
		body.CloseFigure();
		const Gdiplus::SolidBrush brush(color);
		graphics.FillPath(&brush, &body);
		const Gdiplus::PointF bolt[] = {{x + 1.6f, y - 6.5f}, {x - 4.4f, y + 1.6f}, {x - 0.5f, y + 1.6f},
			{x - 1.6f, y + 7.5f}, {x + 4.4f, y - 0.8f}, {x + 0.5f, y - 0.8f}};
		const Gdiplus::SolidBrush bolt_brush(background);
		graphics.FillPolygon(&bolt_brush, bolt, 6);
	}

	void draw_wrench(Graphics &graphics, const REAL x, const REAL y, const Color &color, const Color &handle_color)
	{
		Gdiplus::Pen head(color, 2.6f);
		graphics.DrawArc(&head, x - 0.5f, y - 7.5f, 8.0f, 8.0f, -10, 290);
		Gdiplus::Pen handle(handle_color, 3.4f);
		handle.SetLineCap(Gdiplus::LineCapFlat, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		graphics.DrawLine(&handle, x + 1.2f, y - 1.2f, x - 5.5f, y + 5.5f);
	}

	void draw_gear(Graphics &graphics, const REAL x, const REAL y, const Color &color)
	{
		constexpr int teeth = 8;
		// Angle in parts of a tooth and radius of the corners of each tooth.
		static constexpr REAL corners[4][2] = {{-0.32f, 7.2f}, {-0.2f, 10.5f}, {0.2f, 10.5f}, {0.32f, 7.2f}};
		Gdiplus::PointF points[teeth * 4];
		for (int index = 0; index < teeth * 4; ++index)
		{
			const auto &corner = corners[index % 4];
			const REAL angle = 2 * pi * (index / 4 + corner[0]) / teeth;
			points[index] = Gdiplus::PointF(x + std::sin(angle) * corner[1], y - std::cos(angle) * corner[1]);
		}
		// Overlapping shapes are left out, which makes the hole in the middle.
		Gdiplus::GraphicsPath path(Gdiplus::FillModeAlternate);
		path.AddPolygon(points, teeth * 4);
		path.AddEllipse(x - 3.6f, y - 3.6f, 7.2f, 7.2f);
		const Gdiplus::SolidBrush brush(color);
		graphics.FillPath(&brush, &path);
	}

	void draw_keyboard(Graphics &graphics, const Color &color, const Color &space_color)
	{
		const Gdiplus::Pen pen(color, 1.8f);
		Gdiplus::GraphicsPath frame;
		add_rounded_rectangle(frame, RectF(-10.5f, -7.0f, 21.0f, 14.0f), 2);
		graphics.DrawPath(&pen, &frame);
		const Gdiplus::SolidBrush keys(color);
		for (const REAL y : {-4.0f, -0.6f})
		{
			for (int index = 0; index < 4; ++index)
			{
				graphics.FillRectangle(&keys, -7.2f + index * 4.0f, y, 2.4f, 2.0f);
			}
		}
		const Gdiplus::SolidBrush space(space_color);
		graphics.FillRectangle(&space, -4.6f, 2.8f, 9.2f, 2.0f);
	}

	void draw_sliders(Graphics &graphics, const Color &color, const Color &handle_color)
	{
		constexpr REAL half_width = 14;
		constexpr REAL row_distance = 9;
		constexpr REAL radius = 3.6f;
		// Between the handle and the line on both sides.
		constexpr REAL gap = 1.8f;
		constexpr REAL handles[] = {5.5f, -5.5f, 2.0f};
		Gdiplus::Pen line(color, 2.4f);
		line.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		for (int row = 0; row < 3; ++row)
		{
			const REAL y = (row - 1) * row_distance;
			const REAL x = handles[row];
			graphics.DrawLine(&line, -half_width, y, x - radius - gap, y);
			graphics.DrawLine(&line, x + radius + gap, y, half_width, y);
			draw_dot(graphics, {x, y}, radius, handle_color);
		}
	}

	void draw_truck(Graphics &graphics, const Color &color, const Color &rear_color)
	{
		Gdiplus::Pen pen(color, 1.5f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		const Gdiplus::PointF cabin[] = {{-12.6f, 7}, {-16, 7}, {-16, -3.5f}, {-14.2f, -7.6f}, {-4.4f, -7.6f}, {-4.4f, 7}, {-5, 7}};
		graphics.DrawLines(&pen, cabin, 7);
		const Gdiplus::SolidBrush brush(color);
		const Gdiplus::PointF window[] = {{-15, -1.2f}, {-13.4f, -5.4f}, {-8, -5.4f}, {-9, -2.6f}};
		graphics.FillPolygon(&brush, window, 4);
		const Gdiplus::PointF frame[] = {{-2, -2}, {-1.6f, 0.6f}, {16.4f, 0.6f}};
		pen.SetColor(rear_color);
		graphics.DrawLines(&pen, frame, 3);
		draw_wheel(graphics, -8.8f, 6.4f, color);
		draw_wheel(graphics, 12.8f, 6.4f, rear_color);
	}

	void draw_bus(Graphics &graphics, const Color &color, const Color &window_color)
	{
		Gdiplus::Pen pen(color, 1.5f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		const Gdiplus::PointF front[] = {{-12.6f, 7}, {-16, 7}, {-16, -1}, {-14.4f, -7.6f}, {16, -7.6f}, {16, 7}, {13.2f, 7}};
		graphics.DrawLines(&pen, front, 7);
		graphics.DrawLine(&pen, -5.0f, 7.0f, 5.6f, 7.0f);
		const Gdiplus::SolidBrush brush(color);
		const Gdiplus::PointF windshield[] = {{-14.6f, -0.4f}, {-13.4f, -5.4f}, {-9.4f, -5.4f}, {-9.4f, -0.4f}};
		graphics.FillPolygon(&brush, windshield, 4);
		const Gdiplus::SolidBrush window_brush(window_color);
		for (const REAL left : {-7.8f, -0.2f, 7.4f})
		{
			graphics.FillRectangle(&window_brush, left, -5.4f, 6.2f, 5.0f);
		}
		draw_wheel(graphics, -8.8f, 6.4f, color);
		draw_wheel(graphics, 9.4f, 6.4f, color);
	}

	void draw_car(Graphics &graphics, const Color &color, const Color &window_color)
	{
		Gdiplus::Pen pen(color, 1.5f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		// The front is on the left, like the one of the other vehicles.
		const Gdiplus::PointF body[] = {{-13.2f, 7}, {-16, 7}, {-16, 2.4f}, {-14.8f, 0.6f}, {-7.4f, -0.8f}, {-2.6f, -6.4f},
			{7.0f, -6.4f}, {11.8f, -0.8f}, {15.2f, 0.2f}, {16, 2.0f}, {16, 7}, {13.2f, 7}};
		graphics.DrawLines(&pen, body, 12);
		graphics.DrawLine(&pen, -5.0f, 7.0f, 5.6f, 7.0f);
		const Gdiplus::SolidBrush brush(window_color);
		const Gdiplus::PointF front[] = {{-4.6f, -0.8f}, {-1.4f, -4.4f}, {1.4f, -4.4f}, {1.4f, -0.8f}};
		const Gdiplus::PointF rear[] = {{3.2f, -0.8f}, {3.2f, -4.4f}, {6.0f, -4.4f}, {9.2f, -0.8f}};
		graphics.FillPolygon(&brush, front, 4);
		graphics.FillPolygon(&brush, rear, 4);
		draw_wheel(graphics, -8.8f, 6.4f, color);
		draw_wheel(graphics, 9.4f, 6.4f, color);
	}

	void draw_vehicle_symbol(Graphics &graphics, const vehicle_class type, const Color &color, const Color &second_color)
	{
		switch (type)
		{
		case vehicle_class::bus:
			draw_bus(graphics, color, second_color);
			break;
		case vehicle_class::car:
			draw_car(graphics, color, second_color);
			break;
		default:
			draw_truck(graphics, color, second_color);
			break;
		}
	}

	void draw_headlight(Graphics &graphics, const Color &color, const Color &beam_color)
	{
		Gdiplus::Pen pen(color, 1.6f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		Gdiplus::GraphicsPath lamp;
		lamp.AddArc(-9.4f, -6.6f, 15.0f, 13.2f, 90, 180);
		lamp.AddBezier(-1.9f, -6.6f, 0.6f, -3.0f, 0.6f, 3.0f, -1.9f, 6.6f);
		lamp.CloseFigure();
		graphics.DrawPath(&pen, &lamp);
		Gdiplus::Pen beam(beam_color, 1.6f);
		beam.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		for (const REAL y : {-5.0f, 0.0f, 5.0f})
		{
			graphics.DrawLine(&beam, 3.4f, y, 8.8f, y);
		}
	}

	void draw_toolbox(Graphics &graphics, const Color &color)
	{
		Gdiplus::Pen pen(color, 1.8f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		const Gdiplus::PointF handle[] = {{-4.4f, -4.4f}, {-4.4f, -8}, {4.4f, -8}, {4.4f, -4.4f}};
		graphics.DrawLines(&pen, handle, 4);
		// The holes show the edge of the lid on both sides of the latch.
		Gdiplus::GraphicsPath box(Gdiplus::FillModeAlternate);
		add_rounded_rectangle(box, RectF(-11, -4.6f, 22, 13.6f), 1.6f);
		box.AddRectangle(RectF(-11, 0.6f, 8.4f, 1.6f));
		box.AddRectangle(RectF(2.6f, 0.6f, 8.4f, 1.6f));
		const Gdiplus::SolidBrush brush(color);
		graphics.FillPath(&brush, &box);
	}

	void draw_suspension_icon(Graphics &graphics, const int id, const Color &color)
	{
		draw_truck(graphics, color, color);
		if (id == vehicle::reset_suspension)
		{
			const Gdiplus::Pen pen(color, 1.5f);
			draw_arrow(graphics, 2.4f, -8.4f, -7, color);
			draw_arrow(graphics, 2.4f, 9.6f, 7, color);
			graphics.DrawLine(&pen, -1.2f, -10.2f, 6.0f, -10.2f);
			graphics.DrawLine(&pen, -1.2f, 11.4f, 6.0f, 11.4f);
			return;
		}
		const REAL x = id == vehicle::front_up || id == vehicle::front_down ? 1.6f : 12.8f;
		const bool up = id == vehicle::front_up || id == vehicle::rear_up;
		draw_arrow(graphics, x, up ? -8.6f : -1.4f, up ? -7.0f : 7.0f, color);
	}

	void draw_trailer_suspension_icon(Graphics &graphics, const bool up, const Color &color)
	{
		const Gdiplus::SolidBrush brush(color);
		graphics.FillRectangle(&brush, -14.0f, -1.6f, 28.0f, 4.0f);
		graphics.FillRectangle(&brush, -16.6f, 1.0f, 3.0f, 1.4f);
		draw_wheel(graphics, 2.6f, 6.4f, color);
		draw_wheel(graphics, 10.4f, 6.4f, color);
		draw_arrow(graphics, 6.5f, up ? -11.0f : -3.6f, up ? -7.4f : 7.4f, color);
	}

	void draw_axle_icon(Graphics &graphics, const bool trailer, const bool lower, const Color &color)
	{
		const Gdiplus::SolidBrush brush(color);
		if (trailer)
		{
			// The body leaves space for the lifted wheel.
			Gdiplus::GraphicsPath body;
			body.AddLine(-10.0f, -11.6f, 12.6f, -11.6f);
			body.AddLine(12.6f, -11.6f, 12.6f, -5.0f);
			body.AddArc(1.6f, -8.2f, 9.6f, 9.6f, -19.4f, -141.2f);
			body.AddLine(-12.6f, -5.0f, -12.6f, -6.4f);
			body.AddLine(-12.6f, -6.4f, -10.0f, -6.4f);
			body.CloseFigure();
			graphics.FillPath(&brush, &body);
		}
		else
		{
			graphics.FillRectangle(&brush, -13.0f, -11.4f, 26.0f, 2.0f);
		}
		draw_wheel(graphics, -3.6f, 0.2f, color);
		draw_wheel(graphics, 6.4f, -3.4f, color);
		draw_arrow(graphics, 6.4f, lower ? 10.8f : 3.2f, lower ? 7.6f : -7.6f, color);
	}

	void draw_differential_icon(Graphics &graphics, const Color &color)
	{
		const Gdiplus::SolidBrush brush(color);
		for (const REAL side : {-1.0f, 1.0f})
		{
			fill_rounded(graphics, RectF(side * 12.4f - 2.1f, -7, 4.2f, 14), 1, color);
			graphics.FillRectangle(&brush, side * 8.6f - 2.0f, -0.9f, 4.0f, 1.8f);
		}
		const Gdiplus::Pen pen(color, 2);
		graphics.DrawLine(&pen, -4.2f, -4.2f, 4.2f, 4.2f);
		graphics.DrawLine(&pen, -4.2f, 4.2f, 4.2f, -4.2f);
	}

	void draw_window_icon(Graphics &graphics, const bool left, const bool open, const Color &color)
	{
		const Gdiplus::GraphicsState previous = graphics.Save();
		graphics.ScaleTransform(left ? 1.0f : -1.0f, 1);
		Gdiplus::Pen pen(color, 1.8f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		const Gdiplus::PointF frame[] = {{-14, -9}, {5.5f, -9}, {14, 9}, {-14, 9}};
		graphics.DrawPolygon(&pen, frame, 4);
		const Gdiplus::PointF glass[] = {{-14, 0}, {4, 0}, {8.4f, 9}};
		graphics.DrawLines(&pen, glass, 3);
		const REAL y = open ? 4.5f : -4.5f;
		const REAL tip = open ? 1.6f : -1.6f;
		const Gdiplus::PointF arrow[] = {{-8.6f, y - tip}, {-5.4f, y + tip}, {-2.2f, y - tip}};
		graphics.DrawLines(&pen, arrow, 3);
		graphics.Restore(previous);
	}

	void draw_blind_icon(Graphics &graphics, const bool left, const bool down, const Color &color)
	{
		const Gdiplus::Pen pen(color, 1.6f);
		Gdiplus::GraphicsPath frame;
		add_rounded_rectangle(frame, RectF(-16, -10, 32, 20), 2.4f);
		graphics.DrawPath(&pen, &frame);
		graphics.DrawLine(&pen, 0.0f, -10.0f, 0.0f, 10.0f);
		const Gdiplus::SolidBrush brush(color);
		graphics.FillRectangle(&brush, left ? -16.0f : 0.0f, -10.0f, 16.0f, 7.0f);
		draw_arrow(graphics, left ? -8.0f : 8.0f, down ? 7.6f : -1.0f, down ? 8.0f : -8.0f, color);
	}

	void draw_doors_icon(Graphics &graphics, const Color &color)
	{
		const Gdiplus::Pen pen(color, 1.5f);
		const Gdiplus::SolidBrush brush(color);
		for (const REAL side : {-1.0f, 1.0f})
		{
			graphics.DrawRectangle(&pen, side * 4.2f - 3.4f, -10.0f, 6.8f, 20.0f);
			graphics.FillRectangle(&brush, side * 4.2f - 1.7f, -8.0f, 3.4f, 10.0f);
			const Gdiplus::PointF head[] = {{side * 16.4f, 0}, {side * 13, -2.8f}, {side * 13, 2.8f}};
			graphics.FillPolygon(&brush, head, 3);
			const Gdiplus::Pen shaft(color, 2);
			graphics.DrawLine(&shaft, side * 9.8f, 0.0f, side * 13.2f, 0.0f);
		}
	}

	void draw_get_out_icon(Graphics &graphics, const bool out, const Color &color)
	{
		Gdiplus::Pen pen(color, 2);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		// The frame is open on the side of the arrow.
		const REAL side = out ? 1.0f : -1.0f;
		const Gdiplus::PointF frame[] = {{side * 1, -5.5f}, {side * 1, -9}, {side * -9, -9}, {side * -9, 9}, {side * 1, 9}, {side * 1, 5.5f}};
		graphics.DrawLines(&pen, frame, 6);
		const REAL start = out ? -3.0f : -10.0f;
		const REAL tip = start + 13;
		graphics.DrawLine(&pen, start, 0.0f, tip, 0.0f);
		const Gdiplus::PointF head[] = {{tip - 4, -4}, {tip, 0}, {tip - 4, 4}};
		graphics.DrawLines(&pen, head, 3);
	}

	void draw_person_icon(Graphics &graphics, const bool standing, const Color &color)
	{
		const Gdiplus::SolidBrush brush(color);
		Gdiplus::Pen body(color, 4);
		Gdiplus::Pen limb(color, 2.2f);
		for (Gdiplus::Pen *const pen : {&body, &limb})
		{
			pen->SetLineJoin(Gdiplus::LineJoinRound);
			pen->SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		}
		const REAL head = standing ? 0.0f : -1.5f;
		graphics.FillEllipse(&brush, head - 2.4f, -10.4f, 4.8f, 4.8f);
		if (standing)
		{
			graphics.DrawLine(&body, 0.0f, -2.2f, 0.0f, 1.5f);
			for (const REAL side : {-1.0f, 1.0f})
			{
				const Gdiplus::PointF arm[] = {{side * 1.6f, -3}, {side * 4.4f, -1.6f}, {side * 4.8f, 2.4f}};
				graphics.DrawLines(&limb, arm, 3);
				graphics.DrawLine(&limb, side * 1.1f, 2.0f, side * 2.2f, 9.2f);
			}
			return;
		}
		graphics.DrawLine(&body, -1.8f, -2.2f, -1.8f, 2.2f);
		const Gdiplus::PointF leg[] = {{-1.2f, 3}, {5, 3}, {6, 9.2f}};
		graphics.DrawLines(&limb, leg, 3);
		const Gdiplus::PointF seat[] = {{-7.4f, -4.5f}, {-6, 7}, {2, 7}};
		graphics.DrawLines(&limb, seat, 3);
	}

	void draw_light_icon(Graphics &graphics, const int id, const Color &color)
	{
		Gdiplus::Pen pen(color, 1.8f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		switch (id)
		{
		case vehicle::lights_off:
			graphics.DrawEllipse(&pen, -5.6f, -8.0f, 11.2f, 16.0f);
			break;
		case vehicle::lights_parking:
			// Two lamps that shine to both sides.
			for (const REAL side : {-1.0f, 1.0f})
			{
				const Gdiplus::GraphicsState previous = graphics.Save();
				graphics.ScaleTransform(side, 1);
				Gdiplus::GraphicsPath lamp;
				lamp.AddArc(-3.0f, -6.0f, 11.0f, 12.0f, 90, -180);
				lamp.CloseFigure();
				graphics.TranslateTransform(1.0f, 0);
				graphics.DrawPath(&pen, &lamp);
				graphics.DrawLine(&pen, 11.0f, 0.0f, 15.6f, 0.0f);
				graphics.DrawLine(&pen, 10.2f, -4.6f, 14.4f, -7.0f);
				graphics.DrawLine(&pen, 10.2f, 4.6f, 14.4f, 7.0f);
				graphics.Restore(previous);
			}
			break;
		case vehicle::lights_low_beam:
		case vehicle::high_beam:
		{
			Gdiplus::GraphicsPath lamp;
			lamp.AddArc(-10.0f, -8.0f, 23.0f, 16.0f, 90, -180);
			lamp.AddBezier(1.5f, -8.0f, -1.6f, -3.6f, -1.6f, 3.6f, 1.5f, 8.0f);
			lamp.CloseFigure();
			graphics.DrawPath(&pen, &lamp);
			// The low beam points to the road.
			const REAL drop = id == vehicle::lights_low_beam ? 3.2f : 0;
			for (const REAL y : {-6.0f, -2.0f, 2.0f, 6.0f})
			{
				graphics.DrawLine(&pen, -4.4f, y - drop / 2, -13.0f, y + drop / 2);
			}
			break;
		}
		case vehicle::hazard_warning:
		{
			const Gdiplus::PointF outer[] = {{0, -9.6f}, {11.4f, 8.8f}, {-11.4f, 8.8f}};
			const Gdiplus::PointF inner[] = {{0, -2.8f}, {5.2f, 5.4f}, {-5.2f, 5.4f}};
			graphics.DrawPolygon(&pen, outer, 3);
			graphics.DrawPolygon(&pen, inner, 3);
			break;
		}
		case vehicle::beacon:
		{
			Gdiplus::GraphicsPath dome;
			dome.AddArc(-5.6f, -5.0f, 11.2f, 11.2f, 180, 180);
			dome.AddLine(5.6f, 5.4f, -5.6f, 5.4f);
			dome.CloseFigure();
			graphics.DrawPath(&pen, &dome);
			graphics.DrawLine(&pen, -8.4f, 9.0f, 8.4f, 9.0f);
			for (const REAL side : {-1.0f, 1.0f})
			{
				graphics.DrawLine(&pen, side * 9.4f, 0.0f, side * 13.6f, 0.0f);
				graphics.DrawLine(&pen, side * 8.0f, -5.4f, side * 11.6f, -8.0f);
			}
			break;
		}
		case vehicle::interior_light:
		{
			// A lamp at the ceiling that shines downwards.
			const Gdiplus::PointF lamp[] = {{-8.6f, -8.8f}, {8.6f, -8.8f}, {5.8f, -3.4f}, {-5.8f, -3.4f}};
			graphics.DrawPolygon(&pen, lamp, 4);
			graphics.DrawLine(&pen, 0.0f, 1.2f, 0.0f, 9.0f);
			graphics.DrawLine(&pen, -5.0f, 1.0f, -8.8f, 7.6f);
			graphics.DrawLine(&pen, 5.0f, 1.0f, 8.8f, 7.6f);
			break;
		}
		default:
			break;
		}
	}

	void draw_auxiliary_icon(Graphics &graphics, const bool roof, const Color &color)
	{
		Gdiplus::Pen pen(color, 1.8f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		Gdiplus::GraphicsPath cabin;
		add_rounded_rectangle(cabin, RectF(-9.0f, -5.6f, 18.0f, 15.0f), 2);
		graphics.DrawPath(&pen, &cabin);
		graphics.DrawLine(&pen, -9.0f, 1.0f, 9.0f, 1.0f);
		for (const REAL x : {-5.4f, 0.0f, 5.4f})
		{
			draw_dot(graphics, {x, roof ? -9.0f : 5.4f}, 1.9f, color);
		}
		const REAL y = roof ? -9.0f : 5.4f;
		for (const REAL side : {-1.0f, 1.0f})
		{
			graphics.DrawLine(&pen, side * 11.8f, y, side * 15.4f, y);
		}
	}

	void draw_display_icon(Graphics &graphics, const int id, const Color &color)
	{
		Gdiplus::Pen pen(color, 1.8f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		const Gdiplus::SolidBrush brush(color);
		if (id == vehicle::dashboard_display)
		{
			// Two gauges with a display between them.
			for (const REAL side : {-1.0f, 1.0f})
			{
				graphics.DrawArc(&pen, side * 10.4f - 5.6f, -5.0f, 11.2f, 11.2f, 150, 240);
				graphics.DrawLine(&pen, side * 10.4f, 0.6f, side * 10.4f + 2.0f, -1.8f);
			}
			graphics.FillRectangle(&brush, -2.4f, -4.0f, 4.8f, 9.0f);
			return;
		}
		if (id == vehicle::navigation_zoom)
		{
			// A magnifying glass.
			graphics.DrawEllipse(&pen, -9.0f, -9.4f, 14.0f, 14.0f);
			graphics.DrawLine(&pen, 3.2f, 2.8f, 9.4f, 9.0f);
			graphics.DrawLine(&pen, -5.2f, -2.4f, 1.2f, -2.4f);
			graphics.DrawLine(&pen, -2.0f, -5.6f, -2.0f, 0.8f);
			return;
		}
		Gdiplus::GraphicsPath screen;
		add_rounded_rectangle(screen, RectF(-14, -9.4f, 28, 18.8f), 2.4f);
		graphics.DrawPath(&pen, &screen);
		if (id == vehicle::infotainment_display)
		{
			// A note.
			graphics.FillEllipse(&brush, -4.8f, 1.6f, 4.6f, 3.8f);
			graphics.FillEllipse(&brush, 1.6f, 0.6f, 4.6f, 3.8f);
			const Gdiplus::PointF stems[] = {{-1.0f, 3.4f}, {-1.0f, -4.4f}, {5.4f, -5.4f}, {5.4f, 2.4f}};
			graphics.DrawLines(&pen, stems, 4);
			return;
		}
		// The guiding lines in the picture of the camera.
		graphics.DrawLine(&pen, -8.8f, 5.6f, -4.4f, -4.6f);
		graphics.DrawLine(&pen, 8.8f, 5.6f, 4.4f, -4.6f);
		graphics.DrawLine(&pen, -6.6f, 0.6f, -3.4f, 0.6f);
		graphics.DrawLine(&pen, 6.6f, 0.6f, 3.4f, 0.6f);
		graphics.DrawLine(&pen, -4.4f, -4.6f, 4.4f, -4.6f);
	}

	void draw_github_logo(Graphics &graphics, const Color &color)
	{
		// The curves of the cat from the right to the left end of the circle. Each one has two control
		// points and an end point, relative to the end of the previous one.
		static constexpr REAL curves[][6] = {
			{-0.4f, 0.08f, -0.55f, -0.17f, -0.55f, -0.38f}, {0, -0.27f, 0.01f, -1.13f, 0.01f, -2.2f},
			{0, -0.75f, -0.25f, -1.23f, -0.54f, -1.48f}, {1.78f, -0.2f, 3.65f, -0.88f, 3.65f, -3.95f},
			{0, -0.88f, -0.31f, -1.59f, -0.82f, -2.15f}, {0.08f, -0.2f, 0.36f, -1.02f, -0.08f, -2.12f},
			{0, 0, -0.67f, -0.22f, -2.2f, 0.82f}, {-0.64f, -0.18f, -1.32f, -0.27f, -2, -0.27f},
			{-0.68f, 0, -1.36f, 0.09f, -2, 0.27f}, {-1.53f, -1.03f, -2.2f, -0.82f, -2.2f, -0.82f},
			{-0.44f, 1.1f, -0.16f, 1.92f, -0.08f, 2.12f}, {-0.51f, 0.56f, -0.82f, 1.28f, -0.82f, 2.15f},
			{0, 3.06f, 1.86f, 3.75f, 3.64f, 3.95f}, {-0.23f, 0.2f, -0.44f, 0.55f, -0.51f, 1.07f},
			{-0.46f, 0.21f, -1.61f, 0.55f, -2.33f, -0.66f}, {-0.15f, -0.24f, -0.6f, -0.83f, -1.23f, -0.82f},
			{-0.67f, 0.01f, -0.27f, 0.38f, 0.01f, 0.53f}, {0.34f, 0.19f, 0.73f, 0.9f, 0.82f, 1.13f},
			{0.16f, 0.45f, 0.68f, 1.31f, 2.69f, 0.94f}, {0, 0.67f, 0.01f, 1.3f, 0.01f, 1.49f},
			{0, 0.21f, -0.15f, 0.45f, -0.55f, 0.38f}};
		Gdiplus::GraphicsPath path;
		path.AddArc(-8.0f, -8.0f, 16.0f, 16.0f, 108.4f, 323.0f);
		REAL x = 2.55f;
		REAL y = 7.59f;
		for (const auto &curve : curves)
		{
			path.AddBezier(x, y, x + curve[0], y + curve[1], x + curve[2], y + curve[3], x + curve[4], y + curve[5]);
			x += curve[4];
			y += curve[5];
		}
		path.CloseFigure();
		const Gdiplus::SolidBrush brush(color);
		graphics.FillPath(&brush, &path);
	}
}
