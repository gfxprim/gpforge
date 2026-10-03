/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 Cyril Hrubis <metan@ucw.cz>
 */
/**
 * @file glyph_accents.h
 * @brief The accented letters strip.
 *
 * Lists the accented forms of the selected letter, or the letters that wear
 * the selected mark, drawn as table cells.
 */
#ifndef GPFORGE_GLYPH_ACCENTS_H
#define GPFORGE_GLYPH_ACCENTS_H

#include <widgets/gp_widgets.h>

/**
 * @brief Paints the accented letters strip.
 *
 * Lists the accented forms of the selected letter, or of the letter the
 * selected glyph is an accented form of.  When a mark is selected it lists the
 * letters that wear it instead, each drawn composed with the mark being
 * edited.  The selected glyph is highlighted, on gpf_gui_back_color().
 *
 * @param self The accented letters strip pixmap widget.
 */
void gpf_glyph_accents_draw(gp_widget *self);

/**
 * @brief Handles an input event on the accented letters strip.
 *
 * A click selects the glyph without moving the table, and a click on a letter
 * the font has not got creates it from its base and accent.  The wheel
 * scrolls the strip by a cell.
 *
 * @param ev An input event.
 * @return Non-zero when the event was handled.
 */
int gpf_glyph_accents_input(gp_event *ev);

#endif /* GPFORGE_GLYPH_ACCENTS_H */
