/*************************************************************************/
/*  editor_themes.cpp                                                    */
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

#include "editor_themes.h"
#include "core/io/resource_loader.h"
#include "editor_fonts.h"
#include "editor_icons.h"
#include "editor_scale.h"
#include "editor_settings.h"
#include "scene/resources/style_box.h"

// Flat dark editor theme, close to the Godot 4 editor ("Nuit" palette).
// Only the editor uses it: games keep the engine default theme.

#define C_BG0 Color::html("1b1e24") // deepest: trees, lists, text fields, inactive tabs
#define C_BG1 Color::html("23272e") // panels
#define C_BG2 Color::html("2c3139") // buttons
#define C_BG3 Color::html("363c46") // hover, current tab
#define C_BG_PRESSED Color::html("1f2329")
#define C_BORDER Color::html("14161a")
#define C_ACCENT Color::html("4c9bff")
#define C_SELECTION Color::html("2d4a70")
#define C_SELECTION_FOCUS Color::html("35588a")
#define C_SCROLL_GRAB Color::html("4a5260")
#define C_SCROLL_GRAB_HI Color::html("6a7485")
#define C_TEXT Color::html("d7dce4")
#define C_TEXT_DIM Color::html("98a1ae")
#define C_TEXT_DISABLED Color::html("5a616c")
#define C_TEXT_HI Color::html("ffffff")

static Ref<StyleBoxFlat> _flat(const Color &p_bg, const Color &p_border, int p_border_size = 0, bool p_draw_center = true) {

	Ref<StyleBoxFlat> sb = memnew(StyleBoxFlat);
	sb->set_bg_color(p_bg);
	sb->set_light_color(p_border);
	sb->set_dark_color(p_border);
	sb->set_border_size(p_border_size * EDSCALE);
	sb->set_border_blend(false);
	sb->set_draw_center(p_draw_center);
	return sb;
}

static Ref<StyleBoxFlat> _flat(const Color &p_bg) {

	return _flat(p_bg, p_bg, 0);
}

// Same content margins as the engine default stylebox, so the editor layout
// (button heights, tree rows...) does not change
static void _put(Ref<Theme> &p_theme, const String &p_type, const String &p_name, Ref<StyleBox> p_sb) {

	Ref<StyleBox> orig = Theme::get_default()->get_stylebox(p_name, p_type);
	int border = 0;
	if (p_sb->cast_to<StyleBoxFlat>())
		border = p_sb->cast_to<StyleBoxFlat>()->get_border_size();

	for (int i = 0; i < 4; i++)
		p_sb->set_default_margin(Margin(i), MAX(orig.is_valid() ? orig->get_margin(Margin(i)) : 0, border));

	p_theme->set_stylebox(p_name, p_type, p_sb);
}

// A StyleBoxFlat has no center size: the default textures gave scrollbars and
// separators their thickness, so it comes from explicit content margins
static void _put_m(Ref<Theme> &p_theme, const String &p_type, const String &p_name, Ref<StyleBox> p_sb, int p_left, int p_top, int p_right, int p_bottom) {

	p_sb->set_default_margin(MARGIN_LEFT, p_left * EDSCALE);
	p_sb->set_default_margin(MARGIN_TOP, p_top * EDSCALE);
	p_sb->set_default_margin(MARGIN_RIGHT, p_right * EDSCALE);
	p_sb->set_default_margin(MARGIN_BOTTOM, p_bottom * EDSCALE);
	p_theme->set_stylebox(p_name, p_type, p_sb);
}

static Ref<ImageTexture> _texture(const Image &p_image) {

	Ref<ImageTexture> tex = memnew(ImageTexture);
	tex->create_from_image(p_image, 0);
	return tex;
}

// Flat tab with a 2 px line on top. StyleBoxFlat borders go on all four sides,
// so this is a tiny 9-patch texture
static void _put_tab(Ref<Theme> &p_theme, const String &p_type, const String &p_name, const Color &p_bg, const Color &p_top) {

	Image img(4, 6, false, Image::FORMAT_RGBA);
	for (int y = 0; y < 6; y++)
		for (int x = 0; x < 4; x++)
			img.put_pixel(x, y, y < 2 ? p_top : p_bg);

	Ref<StyleBoxTexture> sb = memnew(StyleBoxTexture);
	sb->set_texture(_texture(img));
	sb->set_margin_size(MARGIN_TOP, 2 * EDSCALE);
	_put(p_theme, p_type, p_name, sb);
}

// The window title is drawn above the panel, inside the top expand margin:
// a 9-patch texture with a darker title bar and a 1 px frame
static Ref<StyleBox> _window_style() {

	Ref<StyleBox> orig = Theme::get_default()->get_stylebox("panel", "WindowDialog");
	Ref<StyleBoxTexture> orig_tex = orig;
	int title = orig_tex.is_valid() ? int(orig_tex->get_expand_margin_size(MARGIN_TOP)) : 26 * EDSCALE;

	const int w = 6;
	const int h = title + 6;
	Image img(w, h, false, Image::FORMAT_RGBA);
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			Color c = y < title ? C_BG0 : C_BG1;
			if (x == 0 || x == w - 1 || y == 0 || y == h - 1)
				c = C_BORDER;
			img.put_pixel(x, y, c);
		}
	}

	Ref<StyleBoxTexture> sb = memnew(StyleBoxTexture);
	sb->set_texture(_texture(img));
	// The title bar is the top slice, it fills the whole top expand margin
	sb->set_margin_size(MARGIN_LEFT, 1);
	sb->set_margin_size(MARGIN_RIGHT, 1);
	sb->set_margin_size(MARGIN_BOTTOM, 1);
	sb->set_margin_size(MARGIN_TOP, title);
	for (int i = 0; i < 4; i++) {
		if (orig.is_valid())
			sb->set_default_margin(Margin(i), orig->get_margin(Margin(i)));
		if (orig_tex.is_valid())
			sb->set_expand_margin_size(Margin(i), orig_tex->get_expand_margin_size(Margin(i)));
	}
	return sb;
}

static Ref<ImageTexture> _cross_icon(const Color &p_color) {

	int n = 16 * EDSCALE;
	Image img(n, n, false, Image::FORMAT_RGBA);
	for (int y = 0; y < n; y++) {
		for (int x = 0; x < n; x++) {
			float px = x + 0.5;
			float py = y + 0.5;
			float a = 0;
			float lo = n * 0.22;
			float hi = n * 0.78;
			if (px >= lo && px <= hi && py >= lo && py <= hi) {
				float d = MIN(Math::abs(px - py), Math::abs(px + py - n)) / 1.41421;
				a = CLAMP(0.8 * EDSCALE + 0.8 - d, 0, 1);
			}
			img.put_pixel(x, y, Color(p_color.r, p_color.g, p_color.b, a));
		}
	}
	return _texture(img);
}

static void _set_colors(Ref<Theme> &p_theme, const String &p_type, const char *p_names[], const Color p_colors[], int p_count) {

	for (int i = 0; i < p_count; i++)
		p_theme->set_color(p_names[i], p_type, p_colors[i]);
}

static void _button_like(Ref<Theme> &p_theme, const String &p_type, const Color &p_normal, bool p_flat_normal) {

	// p_flat_normal: no frame until hovered (tool buttons, menus, check boxes)
	if (p_flat_normal)
		_put(p_theme, p_type, "normal", _flat(p_normal, p_normal, 0, false));
	else
		_put(p_theme, p_type, "normal", _flat(p_normal, C_BORDER, 1));

	_put(p_theme, p_type, "hover", _flat(C_BG3, C_BORDER, 1));
	_put(p_theme, p_type, "pressed", _flat(C_BG_PRESSED, C_ACCENT, 1));
	_put(p_theme, p_type, "disabled", _flat(C_BG1, C_BG1, 1, !p_flat_normal));
	_put(p_theme, p_type, "focus", _flat(C_BG0, C_ACCENT, 1, false));

	const char *names[] = { "font_color", "font_color_hover", "font_color_pressed", "font_color_disabled" };
	const Color colors[] = { C_TEXT, C_TEXT_HI, C_ACCENT, C_TEXT_DISABLED };
	_set_colors(p_theme, p_type, names, colors, 4);
}

static void _editor_register_styles(Ref<Theme> &p_theme) {

	// Panels and windows
	_put(p_theme, "Panel", "panel", _flat(C_BG1));
	_put(p_theme, "Panel", "panelf", _flat(C_BG1, C_BORDER, 1));
	_put(p_theme, "Panel", "panelnc", _flat(C_BG1));
	_put(p_theme, "PanelContainer", "panel", _flat(C_BG1));
	_put(p_theme, "PopupPanel", "panel", _flat(C_BG1, C_BORDER, 1));
	p_theme->set_stylebox("panel", "WindowDialog", _window_style());
	p_theme->set_color("title_color", "WindowDialog", C_TEXT);
	p_theme->set_icon("close", "WindowDialog", _cross_icon(C_TEXT_DIM));
	p_theme->set_icon("close_hilite", "WindowDialog", _cross_icon(C_TEXT_HI));
	_put(p_theme, "TooltipPanel", "panel", _flat(C_BG0, C_ACCENT, 1));
	p_theme->set_color("font_color", "TooltipLabel", C_TEXT);
	p_theme->set_color("font_color_shadow", "TooltipLabel", Color(0, 0, 0, 0));
	_put(p_theme, "ButtonGroup", "panel", _flat(C_BG0, C_BORDER, 1));
	_put(p_theme, "ReferenceFrame", "border", _flat(C_BG1, C_ACCENT, 1, false));

	// Menus
	_put(p_theme, "PopupMenu", "panel", _flat(C_BG1, C_BORDER, 1));
	_put(p_theme, "PopupMenu", "panel_disabled", _flat(C_BG1, C_BORDER, 1));
	_put(p_theme, "PopupMenu", "hover", _flat(C_SELECTION_FOCUS));
	_put_m(p_theme, "PopupMenu", "separator", _flat(C_BG3), 0, 1, 0, 1);
	{
		const char *names[] = { "font_color", "font_color_hover", "font_color_accel", "font_color_disabled" };
		const Color colors[] = { C_TEXT, C_TEXT_HI, C_TEXT_DIM, C_TEXT_DISABLED };
		_set_colors(p_theme, "PopupMenu", names, colors, 4);
	}

	// Buttons
	_button_like(p_theme, "Button", C_BG2, false);
	_button_like(p_theme, "MenuButton", C_BG1, true);
	_button_like(p_theme, "ToolButton", C_BG1, true);
	_button_like(p_theme, "OptionButton", C_BG2, false);
	_button_like(p_theme, "ColorPickerButton", C_BG2, false);
	_button_like(p_theme, "CheckBox", C_BG1, true);
	_button_like(p_theme, "CheckButton", C_BG1, true);
	p_theme->set_color("font_color", "LinkButton", C_ACCENT);
	p_theme->set_color("font_color_hover", "LinkButton", C_TEXT_HI);
	p_theme->set_color("font_color_pressed", "LinkButton", C_TEXT);

	const char *button_arrays[] = { "HButtonArray", "VButtonArray" };
	for (int i = 0; i < 2; i++) {
		_put(p_theme, button_arrays[i], "normal", _flat(C_BG2, C_BORDER, 1));
		_put(p_theme, button_arrays[i], "hover", _flat(C_BG3, C_BORDER, 1));
		_put(p_theme, button_arrays[i], "selected", _flat(C_BG_PRESSED, C_ACCENT, 1));
		_put(p_theme, button_arrays[i], "focus", _flat(C_BG0, C_ACCENT, 1, false));
		p_theme->set_color("font_color", button_arrays[i], C_TEXT_DIM);
		p_theme->set_color("font_color_selected", button_arrays[i], C_TEXT_HI);
	}

	// Text
	p_theme->set_color("font_color", "Label", C_TEXT);
	p_theme->set_color("font_color_shadow", "Label", Color(0, 0, 0, 0));
	_put(p_theme, "LineEdit", "normal", _flat(C_BG0, C_BORDER, 1));
	_put(p_theme, "LineEdit", "focus", _flat(C_BG0, C_ACCENT, 1, false));
	_put(p_theme, "LineEdit", "read_only", _flat(C_BG1, C_BORDER, 1));
	{
		const char *names[] = { "font_color", "font_color_selected", "cursor_color", "selection_color" };
		const Color colors[] = { C_TEXT, C_TEXT_HI, C_ACCENT, C_SELECTION };
		_set_colors(p_theme, "LineEdit", names, colors, 4);
	}
	_put(p_theme, "TextEdit", "normal", _flat(C_BG0));
	_put(p_theme, "TextEdit", "focus", _flat(C_BG0, C_ACCENT, 1, false));
	_put(p_theme, "TextEdit", "completion", _flat(C_BG1, C_BORDER, 1));
	_put(p_theme, "RichTextLabel", "focus", _flat(C_BG0, C_ACCENT, 1, false));
	p_theme->set_color("default_color", "RichTextLabel", C_TEXT);
	p_theme->set_color("font_color_selected", "RichTextLabel", C_TEXT_HI);
	p_theme->set_color("selection_color", "RichTextLabel", C_SELECTION);
	p_theme->set_color("font_color", "ProgressBar", C_TEXT);
	p_theme->set_color("font_color_shadow", "ProgressBar", Color(0, 0, 0, 0));

	// Trees and lists
	const char *lists[] = { "Tree", "ItemList" };
	for (int i = 0; i < 2; i++) {
		_put(p_theme, lists[i], "bg", _flat(C_BG0));
		_put(p_theme, lists[i], "bg_focus", _flat(C_BG0, C_ACCENT, 1, false));
		_put(p_theme, lists[i], "selected", _flat(C_SELECTION));
		_put(p_theme, lists[i], "selected_focus", _flat(C_SELECTION_FOCUS));
		_put(p_theme, lists[i], "cursor", _flat(C_BG0, C_ACCENT, 1, false));
		_put(p_theme, lists[i], "cursor_unfocused", _flat(C_BG0, C_BG3, 1, false));
		p_theme->set_color("font_color", lists[i], C_TEXT);
		p_theme->set_color("font_color_selected", lists[i], C_TEXT_HI);
		p_theme->set_color("guide_color", lists[i], Color(1, 1, 1, 0.05));
	}
	_put(p_theme, "Tree", "button_pressed", _flat(C_BG_PRESSED, C_ACCENT, 1));
	_put(p_theme, "Tree", "title_button_normal", _flat(C_BG2, C_BORDER, 1));
	_put(p_theme, "Tree", "title_button_hover", _flat(C_BG3, C_BORDER, 1));
	_put(p_theme, "Tree", "title_button_pressed", _flat(C_BG_PRESSED, C_ACCENT, 1));
	{
		const char *names[] = { "title_button_color", "selection_color", "cursor_color", "drop_position_color", "relationship_line_color" };
		const Color colors[] = { C_TEXT, C_SELECTION, C_ACCENT, C_ACCENT, Color(1, 1, 1, 0.1) };
		_set_colors(p_theme, "Tree", names, colors, 5);
	}

	// Tabs: the current one is lifted with an accent line, the others recessed
	const char *tabs[] = { "TabContainer", "Tabs" };
	for (int i = 0; i < 2; i++) {
		_put_tab(p_theme, tabs[i], "tab_fg", C_BG3, C_ACCENT);
		_put_tab(p_theme, tabs[i], "tab_bg", C_BG0, C_BG0);
		_put(p_theme, tabs[i], "panel", _flat(C_BG1));
		p_theme->set_color("font_color_fg", tabs[i], C_TEXT_HI);
		p_theme->set_color("font_color_bg", tabs[i], C_TEXT_DIM);
	}
	_put(p_theme, "Tabs", "button", _flat(C_BG1, C_BG1, 0, false));
	_put(p_theme, "Tabs", "button_pressed", _flat(C_BG_PRESSED, C_ACCENT, 1));

	// Scrollbars: 12 px thick like the default theme. The grabber has a 2 px
	// border in the track color, so it reads as a thinner bar inside the track
	_put_m(p_theme, "VScrollBar", "scroll", _flat(C_BG0), 6, 0, 6, 0);
	_put_m(p_theme, "VScrollBar", "scroll_focus", _flat(C_BG0), 6, 0, 6, 0);
	_put_m(p_theme, "VScrollBar", "grabber", _flat(C_SCROLL_GRAB, C_BG0, 2), 0, 8, 0, 8);
	_put_m(p_theme, "VScrollBar", "grabber_hilite", _flat(C_SCROLL_GRAB_HI, C_BG0, 2), 0, 8, 0, 8);
	_put_m(p_theme, "HScrollBar", "scroll", _flat(C_BG0), 0, 6, 0, 6);
	_put_m(p_theme, "HScrollBar", "scroll_focus", _flat(C_BG0), 0, 6, 0, 6);
	_put_m(p_theme, "HScrollBar", "grabber", _flat(C_SCROLL_GRAB, C_BG0, 2), 8, 0, 8, 0);
	_put_m(p_theme, "HScrollBar", "grabber_hilite", _flat(C_SCROLL_GRAB_HI, C_BG0, 2), 8, 0, 8, 0);

	// Sliders, bars, separators
	const char *sliders[] = { "HSlider", "VSlider" };
	for (int i = 0; i < 2; i++) {
		_put(p_theme, sliders[i], "slider", _flat(C_BG0, C_BORDER, 1));
		_put(p_theme, sliders[i], "grabber_hilite", _flat(C_ACCENT));
	}
	_put(p_theme, "HSlider", "focus", _flat(C_BG0, C_ACCENT, 1, false));
	_put(p_theme, "ProgressBar", "bg", _flat(C_BG0, C_BORDER, 1));
	_put(p_theme, "ProgressBar", "fg", _flat(C_ACCENT));
	_put_m(p_theme, "HSeparator", "separator", _flat(C_BG3), 0, 1, 0, 1);
	_put_m(p_theme, "VSeparator", "separator", _flat(C_BG3), 1, 0, 1, 0);
	_put(p_theme, "HSplitContainer", "bg", _flat(C_BG1));
	_put(p_theme, "VSplitContainer", "bg", _flat(C_BG1));
	_put(p_theme, "GraphEdit", "bg", _flat(C_BG0));

	// Inspector categories and sections
	p_theme->set_color("prop_category", "Editor", Color::html("2f3540"));
	p_theme->set_color("prop_section", "Editor", Color::html("292e37"));
	p_theme->set_color("prop_subsection", "Editor", Color::html("262a32"));
	p_theme->set_color("fg_selected", "Editor", C_ACCENT);
	p_theme->set_color("fg_error", "Editor", Color::html("ff7b72"));
}

Ref<Theme> create_default_theme() {
	Ref<Theme> theme = Ref<Theme>(memnew(Theme));

	editor_register_fonts(theme);
	editor_register_icons(theme);

	Ref<StyleBoxTexture> focus_sbt = memnew(StyleBoxTexture);
	focus_sbt->set_texture(theme->get_icon("EditorFocus", "EditorIcons"));
	for (int i = 0; i < 4; i++) {
		focus_sbt->set_margin_size(Margin(i), 16);
		focus_sbt->set_default_margin(Margin(i), 16);
	}
	focus_sbt->set_draw_center(false);
	theme->set_stylebox("EditorFocus", "EditorStyles", focus_sbt);

	_editor_register_styles(theme);

	return theme;
}

Ref<Theme> create_editor_theme() {
	Ref<Theme> theme = NULL;

	String custom_theme = EditorSettings::get_singleton()->get("global/custom_theme");
	if (custom_theme != "") {
		theme = ResourceLoader::load(custom_theme);
	}

	if (theme.is_null() || !theme.is_valid()) {
		theme = create_default_theme();
	}

	String global_font = EditorSettings::get_singleton()->get("global/custom_font");
	if (global_font != "") {
		Ref<Font> fnt = ResourceLoader::load(global_font);
		if (fnt.is_valid()) {
			theme->set_default_theme_font(fnt);
		}
	}

	return theme;
}

// Tooltips are parented to the topmost Control, which holds the built-in
// editor theme, not the custom one. Copy the tooltip items over so that
// "global/custom_theme" also styles them.
void editor_apply_tooltip_theme(Ref<Theme> p_from, Ref<Theme> p_to) {

	if (p_from.is_null() || p_to.is_null() || p_from == p_to)
		return;

	const StringName types[2] = { "TooltipPanel", "TooltipLabel" };
	for (int i = 0; i < 2; i++) {

		List<StringName> names;
		p_from->get_stylebox_list(types[i], &names);
		for (List<StringName>::Element *E = names.front(); E; E = E->next())
			p_to->set_stylebox(E->get(), types[i], p_from->get_stylebox(E->get(), types[i]));

		names.clear();
		p_from->get_font_list(types[i], &names);
		for (List<StringName>::Element *E = names.front(); E; E = E->next())
			p_to->set_font(E->get(), types[i], p_from->get_font(E->get(), types[i]));

		names.clear();
		p_from->get_color_list(types[i], &names);
		for (List<StringName>::Element *E = names.front(); E; E = E->next())
			p_to->set_color(E->get(), types[i], p_from->get_color(E->get(), types[i]));

		names.clear();
		p_from->get_constant_list(types[i], &names);
		for (List<StringName>::Element *E = names.front(); E; E = E->next())
			p_to->set_constant(E->get(), types[i], p_from->get_constant(E->get(), types[i]));
	}
}
