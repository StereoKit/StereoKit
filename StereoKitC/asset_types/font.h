#pragma once

#include "../stereokit.h"
#include "../libraries/array.h"
#include "../rect_atlas.h"
#include "assets.h"

namespace sk {

struct font_char_t {
	float x0,y0,x1,y1;
	float xadvance;
	uint16_t u0,v0,u1,v1; // unsigned normalized, as text vertices store them
};

struct font_glyph_t {
	int32_t idx;
	int32_t font;
};

struct _font_t {
	asset_header_t header;
	tex_t       font_tex;
	float       layout_ascend_pct;
	float       layout_descend_pct;
	float       render_ascend_pct;
	float       render_descend_pct;
	float       cap_height_pct;

	hashmap_t<font_glyph_t, font_char_t> glyph_map;
	hashmap_t<char32_t,     font_char_t> character_map;
	array_t  <font_glyph_t>              update_queue;
	array_t  <int32_t>                   font_ids;

	rect_atlas_t   atlas;
	uint8_t       *atlas_data;

	font_char_t    characters[128];
};

font_t font_create_default();
void   font_destroy       (font_t font);
void   font_update_fonts  ();

const font_char_t *font_get_glyph(font_t font, char32_t character);

} // namespace sk