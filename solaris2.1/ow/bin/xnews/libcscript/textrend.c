#ident "@(#)textrend.c	24.9 92/09/01 LIBCSCRIPT SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <cscript/cs_common.h>
#include <graphics/shapes.h>
#include <cscript/cs_font.h>
#include "textrend.h"

struct wglyph cv_EmptyWGlyph = {&EmptyGlyph, 0, 0, 0, 0};
struct lpoint this_glyph_size;

/*
 * Build encoding specific dispatch tables.  These tables are only
 * used by PostScript operations--X11 operations use a different
 * mechanism.
 */

extern Sgn32 cv_text_ri_8();
extern Sgn32 cv_text_width_8();
extern Sgn32 cv_text_bbox_8();
extern Sgn32 cv_text_glyphs_8();
extern Sgn32 cv_text_charpath_8();
extern Sgn32 cv_text_cshow_8();

extern Sgn32 cv_text_ri_euc();
extern Sgn32 cv_text_width_euc();
extern Sgn32 cv_text_bbox_euc();
extern Sgn32 cv_text_glyphs_euc();

extern Sgn32 cv_text_ri_matrix();
extern Sgn32 cv_text_width_matrix();
extern Sgn32 cv_text_bbox_matrix();
extern Sgn32 cv_text_glyphs_matrix();

extern Sgn32 cv_text_ri_8_8();
extern Sgn32 cv_text_width_8_8();
extern Sgn32 cv_text_bbox_8_8();
extern Sgn32 cv_text_glyphs_8_8();
extern Sgn32 cv_text_charpath_8_8();
extern Sgn32 cv_text_cshow_8_8();

extern Sgn32 cv_text_ri_esc();
extern Sgn32 cv_text_width_esc();
extern Sgn32 cv_text_bbox_esc();
extern Sgn32 cv_text_glyphs_esc();
extern Sgn32 cv_text_charpath_esc();
extern Sgn32 cv_text_cshow_esc();

extern Sgn32 cv_text_ri_1_7();
extern Sgn32 cv_text_width_1_7();
extern Sgn32 cv_text_bbox_1_7();
extern Sgn32 cv_text_glyphs_1_7();
extern Sgn32 cv_text_charpath_1_7();
extern Sgn32 cv_text_cshow_1_7();

extern Sgn32 cv_text_ri_9_7();
extern Sgn32 cv_text_width_9_7();
extern Sgn32 cv_text_bbox_9_7();
extern Sgn32 cv_text_glyphs_9_7();
extern Sgn32 cv_text_charpath_9_7();
extern Sgn32 cv_text_cshow_9_7();

extern Sgn32 cv_text_ri_subsv();
extern Sgn32 cv_text_width_subsv();
extern Sgn32 cv_text_bbox_subsv();
extern Sgn32 cv_text_glyphs_subsv();
extern Sgn32 cv_text_charpath_subsv();
extern Sgn32 cv_text_cshow_subsv();

extern Sgn32 cv_text_ri_8_or_16();
extern Sgn32 cv_text_width_8_or_16();
extern Sgn32 cv_text_bbox_8_or_16();
extern Sgn32 cv_text_glyphs_8_or_16();
extern Sgn32 cv_text_charpath_8_or_16();
extern Sgn32 cv_text_cshow_8_or_16();

static Sgn32
oops()
{
    return 0;
}

static struct font_opsvector enc_8_ops = {
    cv_text_ri_8,
    cv_text_width_8,
    cv_text_bbox_8,
    cv_text_glyphs_8,
    cv_text_charpath_8,
    cv_text_cshow_8
};

static struct font_opsvector enc_8_or_16_ops = {
    cv_text_ri_8_or_16,
    cv_text_width_8_or_16,
    cv_text_bbox_8_or_16,
    cv_text_glyphs_8_or_16,
    cv_text_charpath_8_or_16,
    cv_text_cshow_8_or_16
};

static struct font_opsvector enc_euc_ops = {
    cv_text_ri_euc,
    cv_text_width_euc,
    cv_text_bbox_euc,
    cv_text_glyphs_euc,
    oops,
    oops
};

static struct font_opsvector enc_matrix_ops = {
    cv_text_ri_matrix,
    cv_text_width_matrix,
    cv_text_bbox_matrix,
    cv_text_glyphs_matrix,
    oops,
    oops
};

static struct font_opsvector enc_8_8_ops = {
    cv_text_ri_8_8,
    cv_text_width_8_8,
    cv_text_bbox_8_8,
    cv_text_glyphs_8_8,
    cv_text_charpath_8_8,
    cv_text_cshow_8_8
};

static struct font_opsvector enc_esc_ops = {
    cv_text_ri_esc,
    cv_text_width_esc,
    cv_text_bbox_esc,
    cv_text_glyphs_esc,
    cv_text_charpath_esc,
    cv_text_cshow_esc
};

static struct font_opsvector enc_1_7_ops = {
    cv_text_ri_1_7,
    cv_text_width_1_7,
    cv_text_bbox_1_7,
    cv_text_glyphs_1_7,
    cv_text_charpath_1_7,
    cv_text_cshow_1_7
};

static struct font_opsvector enc_9_7_ops = {
    cv_text_ri_9_7,
    cv_text_width_9_7,
    cv_text_bbox_9_7,
    cv_text_glyphs_9_7,
    cv_text_charpath_9_7,
    cv_text_cshow_9_7
};

static struct font_opsvector enc_subsvector_ops = {
    cv_text_ri_subsv,
    cv_text_width_subsv,
    cv_text_bbox_subsv,
    cv_text_glyphs_subsv,
    cv_text_charpath_subsv,
    cv_text_cshow_subsv
};


struct font_opsvector *encoding_table[] = {
    &enc_8_ops,			/* ascii */
    &enc_8_ops,			/* adobe */
    &enc_euc_ops,		/* JISC6226 */
    &enc_8_ops,			/* Cyrillic */
    &enc_8_ops,			/* Hangul */
    &enc_8_ops,			/* Devenageri */
    &enc_8_ops,			/* AdobeSymbol */
    &enc_8_ops,			/* Dingbats */
    &enc_8_ops,			/* Unknown */
    &enc_matrix_ops,		/* Matrix */
    &enc_8_or_16_ops,			/* Folio Row Encoding */
    &enc_8_8_ops,
    &enc_esc_ops,
    &enc_1_7_ops,
    &enc_9_7_ops,
    &enc_subsvector_ops,
};

