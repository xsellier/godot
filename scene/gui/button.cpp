/*************************************************************************/
/*  button.cpp                                                           */
/*************************************************************************/
/*                       This file is part of:                           */
/*                           GODOT ENGINE                                */
/*                      https://godotengine.org                          */
/*************************************************************************/
/* Copyright (c) 2007-2020 Juan Linietsky, Ariel Manzur.                 */
/* Copyright (c) 2014-2020 Godot Engine contributors (cf. AUTHORS.md).   */
/*                                                                       */
/* Permission is hereby granted, free of charge, to any person obtaining */
/* a copy of this software and associated documentation files (the       */
/* "Software"), to deal in the Software without restriction, including   */
/* without limitation the rights to use, copy, modify, merge, publish,   */
/* distribute, sublicense, and/or sell copies of the Software, and to    */
/* permit persons to whom the Software is furnished to do so, subject to */
/* the following conditions:                                             */
/*                                                                       */
/* The above copyright notice and this permission notice shall be        */
/* included in all copies or substantial portions of the Software.       */
/*                                                                       */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,       */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF    */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.*/
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY  */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,  */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE     */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                */
/*************************************************************************/

#include "button.h"
#include "print_string.h"
#include "servers/visual_server.h"
#include "translation.h"

void Button::set_autowrap(bool p_autowrap) {

	if (autowrap != p_autowrap) {
		autowrap = p_autowrap;
		update();
		minimum_size_changed();
	}
}
bool Button::has_autowrap() const {

	return autowrap;
}

void Button::set_icon_scale(bool p_icon_scale) {

	if (icon_scale != p_icon_scale) {
		icon_scale = p_icon_scale;
		update();
		minimum_size_changed();
	}
}

void Button::set_modulate(const Color &p_tex) {

	if (modulate != p_tex) {
		modulate = p_tex;
		update();
	}
}

Color Button::get_modulate() const {

	return modulate;
}

bool Button::is_icon_scaling() const {

	return icon_scale;
}

void Button::set_icon_min_size(const Size2 &p_size) {

	Size2 size = Size2(MAX(0, p_size.width), MAX(0, p_size.height));

	if (icon_min_size != size) {
		icon_min_size = size;
		update();
		minimum_size_changed();
	}
}

Size2 Button::get_icon_min_size() const {

	return icon_min_size;
}

void Button::set_icon_max_size(const Size2 &p_size) {

	Size2 size = Size2(MAX(0, p_size.width), MAX(0, p_size.height));

	if (icon_max_size != size) {
		icon_max_size = size;
		update();
		minimum_size_changed();
	}
}

Size2 Button::get_icon_max_size() const {

	return icon_max_size;
}

float Button::_clamp_icon_scale(const Size2 &p_icon_size, float p_scale) const {

	if (p_icon_size.width <= 0 || p_icon_size.height <= 0)
		return 0.0;

	// The icon keeps its aspect ratio: it is at least icon_min_size on each bounded axis...
	float min_scale = 0.0;
	if (icon_min_size.width > 0)
		min_scale = MAX(min_scale, icon_min_size.width / p_icon_size.width);
	if (icon_min_size.height > 0)
		min_scale = MAX(min_scale, icon_min_size.height / p_icon_size.height);

	float scale = MAX(p_scale, min_scale);

	// ...and at most icon_max_size, which wins when both bounds conflict
	if (icon_max_size.width > 0)
		scale = MIN(scale, icon_max_size.width / p_icon_size.width);
	if (icon_max_size.height > 0)
		scale = MIN(scale, icon_max_size.height / p_icon_size.height);

	return scale;
}

bool Button::_has_icon_bounds() const {

	return icon_min_size != Size2() || icon_max_size != Size2();
}

Size2 Button::get_minimum_size() const {

	Size2 minsize = get_font("font")->get_string_size(text);
	if (clip_text)
		minsize.width = 0;

	Ref<Texture> _icon;
	if (icon.is_null() && has_icon("icon"))
		_icon = Control::get_icon("icon");
	else
		_icon = icon;

	if (!_icon.is_null()) {
		if (is_icon_scaling() && !_has_icon_bounds()) {
			// No icon_min_size/icon_max_size: original behaviour of scalable buttons, unchanged
			Ref<StyleBox> style = get_stylebox("normal");
			Size2 size = get_size() - style->get_minimum_size();
			float icon_scale = MIN(size.x / _icon->get_width(), size.y / _icon->get_height());

			minsize.height = MAX(minsize.height, MIN(24.0, _icon->get_height() * icon_scale));
			minsize.width += MIN(24.0, _icon->get_width() * icon_scale);
		} else if (is_icon_scaling()) {
			// The scaled icon fits the available height, so its width only depends on the height.
			// Using the same scale as the drawing code keeps the minimum size and the drawing consistent.
			float icon_scale = 0.0;
			float available_height = get_size().height - get_stylebox("normal")->get_minimum_size().height;

			if (available_height > 0 && _icon->get_height() > 0) {
				icon_scale = available_height / _icon->get_height();
			}

			icon_scale = _clamp_icon_scale(_icon->get_size(), icon_scale);

			// The button is at least as tall as the smallest allowed icon (icon_min_size)
			minsize.height = MAX(minsize.height, _icon->get_height() * _clamp_icon_scale(_icon->get_size(), 0.0));
			minsize.width += _icon->get_width() * icon_scale;
		} else {
			minsize.height = MAX(minsize.height, _icon->get_height());
			minsize.width += _icon->get_width();
		}

		if (text != "")
			minsize.width += get_constant("hseparation");
	}

	return get_stylebox("normal")->get_minimum_size() + minsize;
}

void Button::_notification(int p_what) {

	if (p_what == NOTIFICATION_RESIZED && is_icon_scaling() && _has_icon_bounds()) {
		// With icon bounds, the width of a scaled icon depends on the height of the button
		minimum_size_changed();
	}

	if (p_what == NOTIFICATION_DRAW) {

		RID ci = get_canvas_item();
		Size2 size = get_size();
		Color color;
		Ref<Font> font = get_font("font");
		Size2 string_size = font->get_string_size(text);
		Ref<StyleBox> style = get_stylebox("normal");
		Size2 minimum_style_size = style->get_minimum_size();
		Ref<Texture> _icon;
		if (icon.is_null() && has_icon("icon"))
			_icon = Control::get_icon("icon");
		else
			_icon = icon;

		float icon_scale = 1.0;
		Point2 icon_ofs = Point2();

		if (!_icon.is_null()) {
			if (is_icon_scaling() && !_has_icon_bounds()) {
				// original behaviour of scalable buttons, unchanged
				icon_scale = MIN((size.width - minimum_style_size.x) / _icon->get_width(), (size.height - minimum_style_size.y) / _icon->get_height());
			} else if (is_icon_scaling()) {
				if (_icon->get_width() > 0 && _icon->get_height() > 0) {
					icon_scale = MAX(0, MIN((size.width - minimum_style_size.x) / _icon->get_width(), (size.height - minimum_style_size.y) / _icon->get_height()));
					icon_scale = _clamp_icon_scale(_icon->get_size(), icon_scale);
				} else {
					icon_scale = 0.0;
				}
			}

			icon_ofs = Point2(_icon->get_width() * icon_scale + get_constant("hseparation"), 0);
		}

		Point2 stringPosition = size - minimum_style_size - icon_ofs - string_size;

		if (!clip_text && stringPosition.x < -0.1) {
			size.x += ABS(stringPosition.x);
			set_size(size);

			stringPosition = size - minimum_style_size - icon_ofs - string_size;
		}

		// Draw the background
		switch (get_draw_mode()) {

			case DRAW_NORMAL: {

				if (!flat)
					get_stylebox("normal")->draw(ci, Rect2(Point2(0, 0), size));
				color = get_color("font_color");
			} break;
			case DRAW_PRESSED: {

				get_stylebox("pressed")->draw(ci, Rect2(Point2(0, 0), size));
				if (has_color("font_color_pressed"))
					color = get_color("font_color_pressed");
				else
					color = get_color("font_color");

			} break;
			case DRAW_HOVER: {

				get_stylebox("hover")->draw(ci, Rect2(Point2(0, 0), size));
				color = get_color("font_color_hover");

			} break;
			case DRAW_DISABLED: {

				get_stylebox("disabled")->draw(ci, Rect2(Point2(0, 0), size));
				color = get_color("font_color_disabled");

			} break;
		}

		if (has_focus()) {

			Ref<StyleBox> focus_style = get_stylebox("focus");
			focus_style->draw(ci, Rect2(Point2(), size));
		}

		int text_clip = MAX(0, size.width - minimum_style_size.width - icon_ofs.width);

		if (autowrap) {
			// Theme constant, can be negative to tighten the lines.
			int line_spacing = get_constant("line_spacing");
			float line_height = MAX(1.0, font->get_height() + line_spacing);
			Size2 text_area = size - minimum_style_size - icon_ofs;
			int max_lines = MAX(1, (int)Math::floor((text_area.height + line_spacing) / line_height));

			Vector<String> splitted_text = text.split(" ");
			Vector<String> lines;
			String current_line = "";

			for (int index = 0; index < splitted_text.size(); index++) {
				String candidate = current_line.empty() ? splitted_text[index] : current_line + " " + splitted_text[index];

				if (current_line.empty() || font->get_string_size(candidate).width <= text_area.width) {
					current_line = candidate;
				} else if (lines.size() + 1 >= max_lines) {
					// Cannot fit the rest of the string
					current_line = candidate;
					break;
				} else {
					lines.push_back(current_line);
					current_line = splitted_text[index];
				}
			}

			if (current_line.length() > 0) {
				lines.push_back(current_line);
			}

			// Center the whole block vertically, the style offset is applied once.
			float block_height = lines.size() * line_height - line_spacing;
			float line_y = style->get_offset().y + (text_area.height - block_height) / 2.0 + font->get_ascent();

			for (int index = 0; index < lines.size(); index++) {

				float line_width = font->get_string_size(lines[index]).width;
				float line_x = 0;

				switch (align) {
					case ALIGN_LEFT: {
						line_x = style->get_margin(MARGIN_LEFT) + icon_ofs.x;
					} break;
					case ALIGN_CENTER: {
						line_x = MAX(0, (text_area.width - line_width) / 2.0) + icon_ofs.x + style->get_offset().x;
					} break;
					case ALIGN_RIGHT: {
						line_x = MAX(icon_ofs.width + minimum_style_size.width, size.x - style->get_margin(MARGIN_RIGHT) - line_width);
					} break;
				}

				font->draw(ci, Point2(line_x, line_y).floor(), lines[index], color, clip_text ? text_clip : -1);
				line_y += line_height;
			}

		} else {
			Point2 text_ofs = stringPosition / 2.0;

			switch (align) {
				case ALIGN_LEFT: {
					text_ofs.x = style->get_margin(MARGIN_LEFT) + icon_ofs.x;
					text_ofs.y += style->get_offset().y;
				} break;
				case ALIGN_CENTER: {
					if (text_ofs.x < 0)
						text_ofs.x = 0;
					text_ofs += icon_ofs;
					text_ofs += style->get_offset();
				} break;
				case ALIGN_RIGHT: {
					text_ofs.x = MAX(icon_ofs.width + minimum_style_size.width, size.x - style->get_margin(MARGIN_RIGHT) - string_size.x);
					text_ofs.y += style->get_offset().y;
				} break;
			}

			text_ofs.y += font->get_ascent();
			font->draw(ci, text_ofs.floor(), text, color, clip_text ? text_clip : -1);
		}

		if (!_icon.is_null()) {
			int valign = size.height - minimum_style_size.y;
			Color computed_modulation = modulate;

			if (is_disabled()) {
				computed_modulation.a = 0.4;
			}

			Size2 _icon_size = Size2(_icon->get_width() * icon_scale, _icon->get_height() * icon_scale);
			Point2 offset = style->get_offset() + Point2(0, Math::floor((valign - _icon_size.y) / 2.0));

			_icon->draw_rect(ci, Rect2(offset.x, offset.y, _icon_size.x, _icon_size.y), false, computed_modulation);
		}
	}
}

void Button::set_text(const String &p_text) {

	if (text == p_text)
		return;
	text = XL_MESSAGE(p_text);
	update();
	_change_notify("text");
	minimum_size_changed();
}
String Button::get_text() const {

	return text;
}

void Button::set_icon(const Ref<Texture> &p_icon) {

	if (icon == p_icon)
		return;
	icon = p_icon;
	update();
	_change_notify("icon");
	minimum_size_changed();
}

Ref<Texture> Button::get_icon() const {

	return icon;
}

void Button::set_flat(bool p_flat) {

	if (flat != p_flat) {
		flat = p_flat;
		update();
		_change_notify("flat");
	}
}

bool Button::is_flat() const {

	return flat;
}

void Button::set_clip_text(bool p_clip_text) {

	if (clip_text != p_clip_text) {
		clip_text = p_clip_text;
		update();
		minimum_size_changed();
	}
}

bool Button::get_clip_text() const {

	return clip_text;
}

void Button::set_text_align(TextAlign p_align) {

	if (align != p_align) {
		align = p_align;
		update();
	}
}

Button::TextAlign Button::get_text_align() const {

	return align;
}

void Button::_bind_methods() {

	ObjectTypeDB::bind_method(_MD("set_text", "text"), &Button::set_text);
	ObjectTypeDB::bind_method(_MD("get_text"), &Button::get_text);
	ObjectTypeDB::bind_method(_MD("set_button_icon", "texture:Texture"), &Button::set_icon);
	ObjectTypeDB::bind_method(_MD("get_button_icon:Texture"), &Button::get_icon);
	ObjectTypeDB::bind_method(_MD("set_flat", "enabled"), &Button::set_flat);
	ObjectTypeDB::bind_method(_MD("set_icon_scale", "enable"), &Button::set_icon_scale);
	ObjectTypeDB::bind_method(_MD("is_icon_scaling"), &Button::is_icon_scaling);
	ObjectTypeDB::bind_method(_MD("set_icon_min_size", "size"), &Button::set_icon_min_size);
	ObjectTypeDB::bind_method(_MD("get_icon_min_size"), &Button::get_icon_min_size);
	ObjectTypeDB::bind_method(_MD("set_icon_max_size", "size"), &Button::set_icon_max_size);
	ObjectTypeDB::bind_method(_MD("get_icon_max_size"), &Button::get_icon_max_size);
	ObjectTypeDB::bind_method(_MD("set_icon_modulate", "modulate"), &Button::set_modulate);
	ObjectTypeDB::bind_method(_MD("get_icon_modulate"), &Button::get_modulate);
	ObjectTypeDB::bind_method(_MD("set_autowrap", "enable"), &Button::set_autowrap);
	ObjectTypeDB::bind_method(_MD("has_autowrap"), &Button::has_autowrap);
	ObjectTypeDB::bind_method(_MD("set_clip_text", "enabled"), &Button::set_clip_text);
	ObjectTypeDB::bind_method(_MD("get_clip_text"), &Button::get_clip_text);
	ObjectTypeDB::bind_method(_MD("set_text_align", "align"), &Button::set_text_align);
	ObjectTypeDB::bind_method(_MD("get_text_align"), &Button::get_text_align);
	ObjectTypeDB::bind_method(_MD("is_flat"), &Button::is_flat);

	BIND_CONSTANT(ALIGN_LEFT);
	BIND_CONSTANT(ALIGN_CENTER);
	BIND_CONSTANT(ALIGN_RIGHT);

	ADD_PROPERTYNZ(PropertyInfo(Variant::STRING, "text", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT_INTL), _SCS("set_text"), _SCS("get_text"));
	ADD_PROPERTYNZ(PropertyInfo(Variant::OBJECT, "icon", PROPERTY_HINT_RESOURCE_TYPE, "Texture"), _SCS("set_button_icon"), _SCS("get_button_icon"));
	ADD_PROPERTYNZ(PropertyInfo(Variant::BOOL, "icon_scale"), _SCS("set_icon_scale"), _SCS("is_icon_scaling"));
	ADD_PROPERTYNZ(PropertyInfo(Variant::VECTOR2, "icon_min_size"), _SCS("set_icon_min_size"), _SCS("get_icon_min_size"));
	ADD_PROPERTYNZ(PropertyInfo(Variant::VECTOR2, "icon_max_size"), _SCS("set_icon_max_size"), _SCS("get_icon_max_size"));
	ADD_PROPERTYNO(PropertyInfo(Variant::COLOR, "modulate"), _SCS("set_icon_modulate"), _SCS("get_icon_modulate"));
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "flat"), _SCS("set_flat"), _SCS("is_flat"));
	ADD_PROPERTYNZ(PropertyInfo(Variant::BOOL, "autowrap"), _SCS("set_autowrap"), _SCS("has_autowrap"));
	ADD_PROPERTYNZ(PropertyInfo(Variant::BOOL, "clip_text"), _SCS("set_clip_text"), _SCS("get_clip_text"));
	ADD_PROPERTYNO(PropertyInfo(Variant::INT, "align", PROPERTY_HINT_ENUM, "Left,Center,Right"), _SCS("set_text_align"), _SCS("get_text_align"));
}

Button::Button(const String &p_text) {

	flat = false;
	clip_text = false;
	autowrap = false;
	icon_scale = false;
	icon_min_size = Size2();
	icon_max_size = Size2();
	modulate = Color(1, 1, 1, 1);
	set_stop_mouse(true);
	set_text(p_text);
	align = ALIGN_CENTER;
}

Button::~Button() {
}
