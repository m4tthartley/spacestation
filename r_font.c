//
//  Created by Matt Hartley on 02/12/2026.
//  Copyright 2026 GiantJelly. All rights reserved.
//


#include <core/math.h>
#include <core/font.h>

#include "r_render.h"


embedded_font_t* font = &FONT_DEFAULT;


void R_BlitGlyph(vec2_t pos, char glyph)
{
	renderer_t* rdr = GetRenderer();

	for (int y=0; y<8; ++y) {
		for (int x=0; x<8; ++x) {
			int bitShift = y*8 + x;
			uint64_t texel = font->data[glyph] & ((uint64_t)1 << bitShift);
			if (texel) {
				int index = (y+pos.y)*320 + (x+pos.x);
				if (index >= 0 && index < (320*240)) {
					rdr->framebuffer[index] = 0xFFFFFF;
				}
			}
		}
	}
}

void R_BlitFont(vec2_t pos, char* text)
{
	vec2_t cursor = {0};
	char* str = text;

	while (*str) {
		if (*str == '\n') {
			cursor.x = 0;
			cursor.y -= 12;
			++str;
			continue;
		}

		font_kern_result_t kern = font_get_kerning(font, str[0], str[1]);
		R_BlitGlyph(add2(pos, sub2(cursor, vec2(0, kern.y))), *str);
		cursor.x += (8 - kern.x);
		++str;
	}
}
