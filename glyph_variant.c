/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 Cyril Hrubis <metan@ucw.cz>
 */

#include <gfxprim.h>

#include "gui.h"
#include "glyph_variant.h"

/*
 * The same glyph in all four variants, and the variant selector: the whole
 * format is derivation, so the payoff of an edit is what happens downstream,
 * and clicking the variant you want to look at is the natural way to switch.
 */
static const char *short_names[GPF_VARIANTS] = {
	[GPF_MONO] = "mono",
	[GPF_REGULAR] = "reg",
	[GPF_BOLD_MONO] = "bmono",
	[GPF_BOLD] = "bold",
};

/*
 * The label has to survive a bigger UI font, a TrueType one included, so it
 * falls back to a short name and then to nothing rather than running into the
 * next cell.
 */
static const char *fit_label(const gp_widget_render_ctx *ctx,
                             enum gpf_variant_id id, unsigned int cell_w)
{
	const char *name = gpf_variant_name(id);

	if (gp_text_width(ctx->font, GP_TEXT_BOX, name) <= cell_w)
		return name;

	name = short_names[id];

	if (gp_text_width(ctx->font, GP_TEXT_BOX, name) <= cell_w)
		return name;

	return NULL;
}

static void draw_variant(gp_pixmap *p, const gp_widget_render_ctx *ctx,
                         enum gpf_variant_id id, unsigned int cell_w)
{
	struct gpf_resolved res;
	unsigned int label_h = gp_text_height(ctx->font);
	unsigned int line_h = gui.font->meta.ascent + gui.font->meta.descent;
	unsigned int gx, gy, zoom;
	const char *label;
	int x = id * cell_w;
	int ox, oy;
	gp_pixel bg, fg;

	bg = id == gui.variant ? gp_widgets_color(ctx, GP_WIDGETS_COL_SELECT)
	                       : gpf_gui_back_color(gui.glyph_variant);
	fg = gp_widgets_color(ctx, GP_WIDGETS_COL_TEXT);

	gp_fill_rect_xywh(p, x, 0, cell_w, p->h, bg);

	label = fit_label(ctx, id, cell_w - 2);

	if (label) {
		/*
		 * The text background has to be the colour that is actually
		 * under it, or an antialiased font fringes against the wrong
		 * one on the selected cell.
		 */
		gp_text(p, ctx->font, x + cell_w/2, 0,
		        GP_ALIGN_CENTER | GP_VALIGN_BELOW, fg, bg, label);
	}

	if (!line_h)
		return;

	zoom = GPF_MAX(1u, (p->h - label_h - 2) / line_h);

	if (gpf_resolve(gui.font, id, gui.code, &res))
		return;

	oy = label_h + 2 + zoom * gui.font->meta.ascent;
	ox = x + ((int)cell_w - zoom * res.glyph.advance) / 2;

	for (gy = 0; gy < res.glyph.height; gy++) {
		for (gx = 0; gx < res.glyph.width; gx++) {
			if (!gpf_glyph_pixel(&res.glyph, gx, gy))
				continue;

			gp_fill_rect_xywh(p,
			        ox + zoom * (res.glyph.bearing_x + (int)gx),
			        oy - zoom * (res.glyph.bearing_y - (int)gy),
			        zoom, zoom, fg);
		}
	}

	gpf_resolved_clear(&res);
}

void gpf_glyph_variant_draw(gp_widget *self)
{
	gp_pixmap *p = gp_widget_pixmap_get(self);
	const gp_widget_render_ctx *ctx = gp_widgets_render_ctx();
	unsigned int i, cell_w;

	if (!p)
		return;

	gp_fill(p, gpf_gui_back_color(self));

	if (!gui.font)
		return;

	cell_w = GPF_MAX(1u, p->w / GPF_VARIANTS);

	for (i = 0; i < GPF_VARIANTS; i++)
		draw_variant(p, ctx, i, cell_w);
}

int gpf_glyph_variant_input(gp_event *ev)
{
	gp_pixmap *p = gp_widget_pixmap_get(gui.glyph_variant);
	unsigned int cell_w, id;

	if (!gui.font || !p)
		return 0;

	if (ev->type == GP_EV_REL && ev->code == GP_EV_REL_WHEEL) {
		gpf_gui_move_variant(ev->val);
		return 1;
	}

	if (ev->type != GP_EV_KEY || ev->code != GP_EV_KEY_DOWN)
		return 0;

	switch (ev->key.key) {
	case GP_BTN_LEFT:
	case GP_BTN_TOUCH:
		cell_w = GPF_MAX(1u, p->w / GPF_VARIANTS);
		id = ev->st->cursor_x / cell_w;
		if (id >= GPF_VARIANTS)
			return 0;

		gpf_gui_set_variant(id);

		return 1;
	break;
	case GP_KEY_LEFT:
		gpf_gui_move_variant(-1);
	break;
	case GP_KEY_RIGHT:
		gpf_gui_move_variant(1);
	break;
	case GP_KEY_HOME:
		gpf_gui_set_variant(0);
	break;
	case GP_KEY_END:
		gpf_gui_set_variant(GPF_VARIANTS-1);
	break;
	}

	return 0;
}
