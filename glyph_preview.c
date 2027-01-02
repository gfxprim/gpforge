/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 Cyril Hrubis <metan@ucw.cz>
 */

#include <gfxprim.h>

#include "unicode_blocks.h"
#include "gui.h"
#include "glyph_preview.h"

/*
 * Sidebearings are judged in context, never on a single glyph, so the second
 * line puts the glyph between reference glyphs.
 */
static void spacing_str(char *buf, size_t len)
{
	char ch[5];

	ch[gp_to_utf8(gui.code, ch)] = 0;

	snprintf(buf, len, "non%snon  HOH%sHOH", ch, ch);
}

/*
 * A block with no sample text of its own is previewed with its own glyphs,
 * which is all a block of symbols can be shown as anyway.
 */
static const char *block_sample(char *buf, size_t len)
{
	const struct gpf_ucode_block *block = gpf_gui_block();
	struct gpf_resolved res;
	const char *sample;
	uint32_t code;
	size_t pos = 0;

	if (!block)
		return "";

	sample = gpf_ucode_block_sample(block->name);
	if (sample)
		return sample;

	for (code = block->min; code <= block->max; code++) {
		if (pos + 5 >= len)
			break;

		if (gpf_resolve(gui.font, gui.variant, code, &res))
			continue;

		gpf_resolved_clear(&res);

		pos += gp_to_utf8(code, buf + pos);
		buf[pos++] = ' ';
	}

	buf[pos] = 0;

	return buf;
}

/*
 * The line the user typed, drawn under the two the preview picks for itself.
 * It is read off the widget at every paint rather than kept anywhere: the
 * widget is where it lives, and the preview is recomputed either way.
 */
static const char *custom_line(void)
{
	const char *text;

	if (!gui.glyph_preview_text)
		return NULL;

	text = gp_widget_tbox_text(gui.glyph_preview_text);

	if (!text || !text[0])
		return NULL;

	return text;
}

/*
 * The underline, the strikethrough and the overline, where the font says and
 * at the size the line is drawn at: gp_text_decor_pos() and
 * gp_text_decor_thickness() scale the face's metric by the style, which is
 * what they are for.  The position is the top of the rule, counted up from the
 * baseline.
 */
static void draw_rule(gp_pixmap *p, const gp_text_style *style, int x,
                      int baseline, unsigned int w,
                      enum gp_text_decor_type type, gp_pixel fg)
{
	gp_fill_rect_xywh(p, x, baseline - gp_text_decor_pos(style, type),
	                  w, gp_text_decor_thickness(style, type), fg);
}

static void draw_rules(gp_pixmap *p, const gp_text_style *style, int x, int y,
                       const char *str, gp_pixel fg)
{
	int baseline = y + (int)gp_text_ascent(style);
	unsigned int w = gp_text_width(style, GP_TEXT_BOX, str);

	if (gui.rule_underline) {
		draw_rule(p, style, x, baseline, w, GP_TEXT_DECOR_UNDERLINE,
		          fg);
	}

	if (gui.rule_strike) {
		draw_rule(p, style, x, baseline, w,
		          GP_TEXT_DECOR_STRIKETHROUGH, fg);
	}

	if (gui.rule_overline)
		draw_rule(p, style, x, baseline, w, GP_TEXT_DECOR_OVERLINE, fg);
}

/* the space between the zooms of a line, and between the lines */
#define ZOOM_GAP 2
#define LINE_GAP 6

#define MAX_ZOOM 3

/*
 * A line of the preview, drawn once at each zoom its mask has a bit for, bit
 * zero being 1x.
 */
struct preview_line {
	const char *str;
	unsigned int zooms;
};

static int lines_height(const gp_font_face *face,
                        const struct preview_line *lines, unsigned int cnt)
{
	unsigned int i, z;
	int h = 2;

	for (i = 0; i < cnt; i++) {
		for (z = 1; z <= MAX_ZOOM; z++) {
			if (lines[i].zooms & (1u << (z - 1)))
				h += z * gp_font_height(face) + ZOOM_GAP;
		}

		h += LINE_GAP - ZOOM_GAP;
	}

	/* nothing follows the last line */
	return h - LINE_GAP;
}

/*
 * Every line at 1x and 2x, and at 3x as well when there is room for all of
 * them.  A preview too short for all the 2x lines drops them one at a time:
 * the context line keeps its 2x the longest, since spacing is what is judged
 * at a zoom, then the typed line, then the sample.
 */
static void lines_fit(const gp_font_face *face, struct preview_line *lines,
                      unsigned int cnt, int h)
{
	static const unsigned int prio[] = {1, 2, 0};
	unsigned int i;

	for (i = 0; i < GP_ARRAY_SIZE(prio); i++) {
		if (prio[i] >= cnt)
			continue;

		lines[prio[i]].zooms |= 2;

		if (lines_height(face, lines, cnt) > h)
			lines[prio[i]].zooms &= ~2u;
	}

	for (i = 0; i < cnt; i++) {
		if (!(lines[i].zooms & 2))
			return;
	}

	for (i = 0; i < cnt; i++)
		lines[i].zooms |= 4;

	if (lines_height(face, lines, cnt) <= h)
		return;

	for (i = 0; i < cnt; i++)
		lines[i].zooms &= ~4u;
}

void gpf_glyph_preview_draw(gp_widget *self)
{
	gp_pixmap *p = gp_widget_pixmap_get(self);
	const gp_widget_render_ctx *ctx = gp_widgets_render_ctx();
	const gp_font_face *face = gpf_gui_face(gui.variant);
	gp_text_style style = {};
	struct preview_line lines[3];
	const char *custom = custom_line();
	char sample[256], spacing[64];
	unsigned int i, z, cnt = 0;
	gp_pixel fg, bg;
	int y = 2;

	if (!p)
		return;

	fg = gp_widgets_color(ctx, GP_WIDGETS_COL_TEXT);
	bg = gp_widgets_color(ctx, GP_WIDGETS_COL_FG);

	gp_fill(p, bg);

	if (!face)
		return;

	style.font = face;

	spacing_str(spacing, sizeof(spacing));

	/*
	 * The sample follows the block being worked on, the context line the
	 * glyph, and the typed line is whatever the user wants to look at.
	 */
	lines[cnt++] = (struct preview_line){
		.str = block_sample(sample, sizeof(sample)), .zooms = 1};
	lines[cnt++] = (struct preview_line){.str = spacing, .zooms = 1};

	if (custom)
		lines[cnt++] = (struct preview_line){.str = custom, .zooms = 1};

	lines_fit(face, lines, cnt, p->h);

	for (i = 0; i < cnt; i++) {
		for (z = 1; z <= MAX_ZOOM; z++) {
			if (!(lines[i].zooms & (1u << (z - 1))))
				continue;

			style.pixel_xmul = z;
			style.pixel_ymul = z;

			gp_text(p, &style, 2, y, GP_ALIGN_RIGHT | GP_VALIGN_BELOW,
			        fg, bg, lines[i].str);

			draw_rules(p, &style, 2, y, lines[i].str, fg);

			y += gp_text_height(&style) + ZOOM_GAP;
		}

		y += LINE_GAP - ZOOM_GAP;
	}
}
