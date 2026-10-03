/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 Cyril Hrubis <metan@ucw.cz>
 */
/**
 * @file glyph_variant.h
 * @brief The variant strip.
 *
 * The selected glyph in all four variants, which is also the variant selector.
 * It is a selector and does not follow the table's zoom, each glyph is scaled
 * to fit its cell.
 */
#ifndef GPFORGE_GLYPH_VARIANT_H
#define GPFORGE_GLYPH_VARIANT_H

#include <widgets/gp_widgets.h>

/**
 * @brief Paints the variant strip.
 *
 * The selected glyph once per variant, as each of them resolves it, with the
 * variant being edited highlighted, on gpf_gui_back_color().
 *
 * @param self The variant strip pixmap widget.
 */
void gpf_glyph_variant_draw(gp_widget *self);

/**
 * @brief Handles an input event on the variant strip.
 *
 * The strip is the variant selector, there is no separate widget for it: a
 * click on a cell switches to its variant.
 *
 * @param ev An input event.
 * @return Non-zero when the event was handled.
 */
int gpf_glyph_variant_input(gp_event *ev);

#endif /* GPFORGE_GLYPH_VARIANT_H */
