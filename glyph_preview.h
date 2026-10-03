/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 Cyril Hrubis <metan@ucw.cz>
 */
/**
 * @file glyph_preview.h
 * @brief The preview.
 *
 * The preview draws through gfxprim's own text renderer with the resolved
 * variant compiled into a gp_font_face, so what is on the screen is what a
 * consumer of the font would render, bearings included.  It does not follow
 * the table's zoom: it is there to show the font at its own size.
 */
#ifndef GPFORGE_GLYPH_PREVIEW_H
#define GPFORGE_GLYPH_PREVIEW_H

#include <widgets/gp_widgets.h>

/**
 * @brief Paints the sample text into the preview pixmap.
 *
 * Draws the sample of the block being browsed, the selected glyph between
 * reference glyphs, the line typed into the preview text box, and the
 * underline, strikethrough and overline the check boxes ask for, all in the
 * variant being edited.  Each line is drawn at 1x and 2x, and at 3x as well
 * when the preview has room for all of them.
 *
 * @param self The preview pixmap widget.
 */
void gpf_glyph_preview_draw(gp_widget *self);

#endif /* GPFORGE_GLYPH_PREVIEW_H */
