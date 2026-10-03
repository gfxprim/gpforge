/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 Cyril Hrubis <metan@ucw.cz>
 */

#include <stdlib.h>

#include <gfxprim.h>

#include "compose.h"
#include "gui.h"
#include "glyph_accents.h"
#include "glyph_cell.h"

/*
 * Everything composed from the glyph being edited, in the same cells as the
 * glyph table and at its zoom: fixing a base letter is worth doing because of
 * what it does to these, so they are on the screen while it is being done, and
 * clicking one goes there.
 */
/* the longest list the strip holds: a caron goes on thirty-five letters */
#define GPF_GLYPH_ACCENTS_MAX 256

/* the first cell of the strip, which scrolls */
static unsigned int glyph_accents_off;
/* the letter or the mark the strip lists, so that the offset resets */
static uint32_t glyph_accents_anchor;

/*
 * What the strip shows: the accented forms of the selected letter, or of the
 * letter it is an accented form of — so selecting `i` and selecting `í` show
 * the same list.  Picking one out of the strip then leaves the strip alone,
 * with the glyph you picked marked in it.
 *
 * A mark is not a letter with accented forms, it is the accent itself, and
 * selecting one lists the letters that wear it instead — drawn with the mark
 * as it is being drawn now, since editing a caron is editing every letter that
 * has one and this is where that is seen.
 *
 * Returns non-zero when the list is an accent's letters, which is what is
 * drawn composed rather than as the font has it.
 */
static int glyph_accents_codes(uint32_t *codes, unsigned int max,
                               unsigned int *cnt)
{
	*cnt = gpf_decompose_by_accent(gui.code, codes, max);

	if (*cnt)
		return 1;

	*cnt = gpf_decompose_accented(gpf_decompose_base(gui.code), codes, max);

	return 0;
}

/*
 * The letter as it would come out with this accent on it: the base the font
 * has, plus the ink being edited, where gpf_accent_offset() puts it — which is
 * where clicking an empty slot would draw it.  Nothing is stored; the compose
 * view shows what drawing it now would give.
 */
static int compose_preview(uint32_t code, const struct gpf_glyph *accent,
                           struct gpf_glyph *out)
{
	const struct gpf_decomposition *decomp = gpf_decompose(code);
	struct gpf_resolved base;
	int dx, dy, ret;

	if (!decomp)
		return 1;

	if (gpf_draw_base(gui.font, gui.variant, decomp, &base))
		return 1;

	gpf_accent_offset(gui.font, &base.glyph, accent, decomp->place,
	                  &dx, &dy);

	ret = gpf_compose(out, &base.glyph, accent, dx, dy);

	gpf_resolved_clear(&base);

	return ret;
}

static int glyph_accents_grid(gp_pixmap *p, struct gpf_glyph_cell *cell,
                              unsigned int *cols, unsigned int *rows)
{
	const gp_widget_render_ctx *ctx = gp_widgets_render_ctx();

	if (!p || !gui.font)
		return 1;

	gpf_glyph_cell_init(cell, ctx, p->h);

	cell->bg = gpf_gui_back_color(gui.glyph_accents);

	*cols = GPF_MAX(1u, p->w / cell->w);
	*rows = GPF_MAX(1u, p->h / cell->h);

	gpf_glyph_cell_center(cell, p, *cols, *rows);

	return 0;
}

/*
 * The list, and where in it the strip is looking.  The whole list is fetched,
 * since what fits is rarely all of it — a caron goes on thirty-five letters —
 * and the offset is clamped here, so that the drawing and the clicking cannot
 * disagree about which cell is which.
 */
static int glyph_accents_list(uint32_t *codes, unsigned int max,
                              unsigned int *cnt, unsigned int visible)
{
	int compose = glyph_accents_codes(codes, max, cnt);
	uint32_t anchor = compose ? gui.code : gpf_decompose_base(gui.code);

	/* another letter is another list, and it starts at its beginning */
	if (anchor != glyph_accents_anchor) {
		glyph_accents_anchor = anchor;
		glyph_accents_off = 0;
	}

	if (*cnt <= visible)
		glyph_accents_off = 0;
	else if (glyph_accents_off > *cnt - visible)
		glyph_accents_off = *cnt - visible;

	return compose;
}

/*
 * A wheel step is one cell.  The strip is a list of letters and not a page of
 * codepoints like the table, so it is nudged along rather than turned over;
 * scrolling is browsing and leaves the selection where it is.
 */
static int glyph_accents_scroll(int delta)
{
	gp_pixmap *p = gp_widget_pixmap_get(gui.glyph_accents);
	uint32_t codes[GPF_GLYPH_ACCENTS_MAX];
	struct gpf_glyph_cell cell;
	unsigned int cols, rows, cnt, visible;
	long off;

	if (glyph_accents_grid(p, &cell, &cols, &rows))
		return 0;

	visible = cols * rows;

	glyph_accents_list(codes, GPF_GLYPH_ACCENTS_MAX, &cnt, visible);

	if (cnt <= visible)
		return 0;

	off = (long)glyph_accents_off + delta;

	off = GPF_MAX(0l, GPF_MIN(off, (long)(cnt - visible)));

	if ((unsigned int)off == glyph_accents_off)
		return 0;

	glyph_accents_off = off;

	gpf_glyph_accents_draw(gui.glyph_accents);
	gp_widget_redraw(gui.glyph_accents);

	return 1;
}

void gpf_glyph_accents_draw(gp_widget *self)
{
	gp_pixmap *p = gp_widget_pixmap_get(self);
	const gp_widget_render_ctx *ctx = gp_widgets_render_ctx();
	uint32_t codes[GPF_GLYPH_ACCENTS_MAX];
	struct gpf_glyph_cell cell;
	struct gpf_resolved accent;
	unsigned int cols, rows, cnt, shown, i;
	int compose;

	if (p)
		gp_fill(p, gp_widgets_color(ctx, GP_WIDGETS_COL_BG));

	if (glyph_accents_grid(p, &cell, &cols, &rows))
		return;

	compose = glyph_accents_list(codes, GPF_GLYPH_ACCENTS_MAX, &cnt, cols * rows);

	shown = GPF_MIN(cnt - glyph_accents_off, cols * rows);

	/*
	 * The mark itself, which is the ink the letters are drawn with here.
	 * A mark the variant has no glyph for has nothing to put on them, so
	 * the letters are shown as the font has them instead.
	 */
	if (compose && gpf_resolve(gui.font, gui.variant, gui.code, &accent))
		compose = 0;

	for (i = 0; i < shown; i++) {
		uint32_t code = codes[glyph_accents_off + i];
		int x = (i % cols) * cell.w;
		int y = (i / cols) * cell.h;
		struct gpf_glyph glyph = {};

		if (compose && !compose_preview(code, &accent.glyph, &glyph)) {
			gpf_glyph_cell_draw_glyph(p, ctx, &cell, x, y, code, &glyph);
			free(glyph.bits);
			continue;
		}

		gpf_glyph_cell_draw(p, ctx, &cell, x, y, code);
	}

	if (compose)
		gpf_resolved_clear(&accent);

	if (shown)
		gpf_glyph_cell_grid(p, ctx, &cell, cols, (shown + cols - 1) / cols);
}

int gpf_glyph_accents_input(gp_event *ev)
{
	gp_pixmap *p = gp_widget_pixmap_get(gui.glyph_accents);
	uint32_t codes[GPF_GLYPH_ACCENTS_MAX];
	struct gpf_glyph_cell cell;
	struct gpf_resolved res;
	unsigned int cols, rows, cnt, idx;
	int cell_idx;

	if (!gui.font)
		return 0;

	if (ev->type == GP_EV_REL && ev->code == GP_EV_REL_WHEEL)
		return glyph_accents_scroll(ev->val < 0 ? 1 : -1);

	if (ev->type != GP_EV_KEY || ev->code != GP_EV_KEY_DOWN)
		return 0;

	if (ev->key.key != GP_BTN_LEFT && ev->key.key != GP_BTN_TOUCH)
		return 0;

	if (glyph_accents_grid(p, &cell, &cols, &rows))
		return 0;

	glyph_accents_list(codes, GPF_GLYPH_ACCENTS_MAX, &cnt, cols * rows);

	cell_idx = gpf_glyph_cell_at(&cell, cols, rows, ev->st->cursor_x,
	                             ev->st->cursor_y);
	if (cell_idx < 0)
		return 0;

	idx = cell_idx;

	if (idx >= GPF_MIN(cnt - glyph_accents_off, cols * rows))
		return 0;

	idx += glyph_accents_off;

	/* the table keeps its page, it is not what was clicked */
	gpf_gui_select_keep(codes[idx]);

	/*
	 * An empty slot is a letter the font has not got, and clicking it is
	 * how it gets one: the glyph is created from the base and the accent.
	 */
	if (gpf_resolve(gui.font, gui.variant, codes[idx], &res))
		gpf_gui_create_glyph(codes[idx]);
	else
		gpf_resolved_clear(&res);

	return 1;
}
