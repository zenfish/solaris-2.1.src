/*
 *	@(#)styles.c 1.37 92/07/13 Copyright 1990-91 Sun Microsystems
 *
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all tape
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 * 
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 * 
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 * 
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 * 
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 * 
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include <string.h>
#include <wire/wire.h>
#include <jot/jot.h>
#include <jot/cps.h>
#include <jot/undo.h>
#include <NeWS/psio.h>
#include "assert.h"
#include "jot_private.h"
#include "style_priv.h"

#if defined(SUNOS41)
    extern char *gettext        (const char *msgtag) ;
    extern char *dgettext       (const char *textdomain, const char *msgtag) ;
    extern char *textdomain     (const char *domainname) ;
#else
#   include <libintl.h>
#endif 


/* There are two kinds of stylerefs:  There are those associated
   with paragraphs, and those associated with character spans.
   Those associated with paragraphs are not pos/length references.
   Instead, they are open-ended, they are in effect until the next
   paragraph style.  They are more like barriers, walls of styles,
   think of them as rulers in MacWrite or Word.  These rulers have
   a description of how they modify the formatting parameters.
   They can modify any of the formatting parameters in any way
   they want.  These ruler styles can be defined in terms of other
   styles.

   Character stylerefs pos/length references, where the parameters
   they modify are modified for the duration of the span, and then
   restored upon completion.  These style refs can be arbitrarily
   nested.  They are described by a position and length, a parent
   ref, the parameter being modified, how to modify it, the value
   to use to modify it.  They cannot be used to modify paragraph
   formatting parameters.

   There will be no character stylerefs that span more than one
   paragraph ruler.  If an attempt is made to apply a style across
   ruler bounderies, that application will be split up into
   separate applications.

   When a new ruler is inserted into the document, any existing
   character stylerefs that span the new ruler are split. */

void Jot_style_apply(JotText *t, int pos, int length, Jot_mparam *mod);
void Jot_cfi_aux(JotText *t, Jot_formatter_info *fi, int si);
static void apply_minus_redundancies(JotText *t, int start,
				     int len, Jot_mparam *mod);
static void apply_between_rulers(JotText *t, int pos, 
				 int length, Jot_mparam *mod);
static void apply_before_splitting(JotText *t, int pos,
				   int endpos, Jot_mparam *mod);
void Jot_ruler_delete(JotText *t, int slot);
void Jot_ruler_cfi(JotText *t, int pos, Jot_formatter_info *fi);


/* Locates the first style whose pos is >= pos.  There is always one
   style whose pos is just beyond the end of the text. */

int
Jot_locate_nearest_styleref(JotText *t, int pos)
{
    register Jot_styleref	*s;
    register int		lo, mid, hi;

    if (t->stylerefs == 0)
	return -1;
    lo = 0;
    hi = t->nstylerefs;
    while (lo < hi) {
	mid = (lo + hi) >> 1;
	s = ref_styleref(t, mid);
	if (s->pos >= pos)
	    hi = mid;
	else
	    lo = mid + 1;
    }
    assert((s = ref_styleref(t, lo))->pos >= pos);
    assert(lo == 0 || ref_styleref(t, lo - 1)->pos < pos);
    return lo;
}

/* Returns the enclosing style -1 if there is no enclosing style.
   Stores the pos of the next style change in next_style_pos. */
int
Jot_locate_enclosing_styleref(JotText *t, int pos,
			      int slot, int *next_style_pos,
			      boolean include_end)
{
    Jot_styleref *sp, *nsp;

    if (slot == -1)
	return -1;
    sp = ref_styleref(t, slot);
    if (sp->pos == pos) {
	while (slot < t->nstylerefs) {
	    nsp = ref_styleref(t, slot + 1);
	    if (nsp->pos != sp->pos) {
		*next_style_pos = jot_min(*next_style_pos, nsp->pos);
		break;
	    }
	    slot += 1;
	}
    } else {
	slot -= 1;
	*next_style_pos = jot_min(*next_style_pos, sp->pos);
    }
    /* If the pos of slot == pos, then slot is the innermost child
       that begins at pos.  Otherwise, slot is the previous styleref.
       Either way, we look in slot to see if POS is contained in it,
       and if it is, that is our starting point, otherwise we look in
       slot's parent to see if we are contained in that.  Eventually
       we will be contained in a slot, or we reach slot = -1, which
       is the global style. */
    while (slot >= 0) {
	sp = ref_styleref(t, slot);
	if (pos >= sp->pos && (pos < sp->pos + sp->span ||
			       (include_end && pos == sp->pos + sp->span)))
	    break;
	slot = sp->parent;
    }
    if (slot >= 0)
	*next_style_pos = jot_min(*next_style_pos, sp->pos + sp->span);

    return slot;
}

Jot_style_find(JotText *text, int pos, int span, Jot_mparam *mod)
{
    Jot_styleref    *sr;
    int		    i;

    i = Jot_locate_nearest_styleref(text, pos);
    while (i < text->nstylerefs) {
	sr = ref_styleref(text, i);
	if (sr->pos != pos)
	    break;
	if (sr->span == span && sr->mod.which == mod->which &&
	    sr->mod.value == mod->value)
	    return i;
	i += 1;
    }
    return -1;
}

/* Delete styleref SLOT.  This has to reparent all the children of SLOT,
   and then decrement all the parent fields that are > SLOT. */

void
Jot_style_delete(JotText *t, int slot)
{
    register Jot_styleref	*s = ref_styleref(t, slot);
    register int		child;
    short			parent;

    if (slot < 0 || slot >= t->nstylerefs)
	return;
    JotSpan_ModifyInRange(t->spans, s->pos, s->pos + s->span);
    JotText_ModifyViews(t);
    JotText_UndoStyle(t, s->pos, s->span, &s->mod, undo_styledelete);
    parent = s->parent;
    child = slot + 1;
    while (child < t->nstylerefs) {
	s = ref_styleref(t, child);
	if (s->parent == slot)
	    s->parent = parent;
	else if (s->parent > slot)
	    s->parent -= 1;
	child += 1;
    }
    Bytestring_Delete(t->stylerefs, slot * sizeof(Jot_styleref),
		      sizeof(Jot_styleref));
    t->nstylerefs -= 1;
}

static void
split_stylerefs(JotText *text, int slot, int endslot, int pos)
{
    Jot_styleref    *s;
    int		    start, middle, end;
    short	    parent_slot;
    Jot_mparam	    mod;

    if (slot == endslot)
	return;
    s = ref_styleref(text, slot);
    mod = s->mod;
    parent_slot = s->parent;
    start = s->pos;
    middle = pos;
    end = start + s->span;

    /* If we need to split the thing, delete it, split any
       parents that need splitting, and then apply the two
       halfs of the split.  Otherwise, just because we don't
       need splitting, it doesn't mean one of our parents
       doesn't. */
    if (!(start == middle || middle == end)) {
	Jot_style_delete(text, slot);
	split_stylerefs(text, parent_slot, endslot, pos);
	apply_minus_redundancies(text, start, pos, &mod);
	apply_minus_redundancies(text, pos, end, &mod);
    } else
	split_stylerefs(text, parent_slot, endslot, pos);
}		

/* Styles are always applied on the outside of existing styles.  If
   two styles have the same pos and span, then the new span becomes
   a parent to the existing spans.

   If a span we become a parent of replaces a parameter that this
   new styleref is modifying, then we delete that internal span,
   since it will have precedence when the formatter info is
   calculated.

   If we discover that we're applying a style that replaces a
   parameter with its current value, we just do not apply the span
   at all.  But we do look to see if there are internal spans that
   we now have to delete. */

static void
apply_minus_redundancies(JotText *t, int pos, int endpos, Jot_mparam *mod)
{
    register Jot_styleref   *s;
    Jot_styleref	    new;
    int			    slot, parent, slot1, i, dummy;
    boolean		    do_apply = TRUE;

    if (pos == endpos)
	return;
    slot = Jot_locate_nearest_styleref(t, pos);
    if ((s = ref_styleref(t, slot))->pos > pos)
	parent = Jot_locate_enclosing_styleref(t, pos, slot, &dummy, FALSE);
    else {
	parent = s->parent;
	while (slot <= t->nstylerefs) {
	    s = ref_styleref(t, slot);
	    if (s->pos > pos || s->pos + s->span <= endpos)
		break;
	    parent = slot;
	    slot += 1;
	}
    }

    /* Now check to see if there's any point in applying this
       style change, unless we're reading rtf, in which case we
       assume everything is the way we want it. */
    if (!t->in_rtf_read) {
	Jot_formatter_info  fi;

	Jot_ruler_cfi(t, pos, &fi);
	Jot_cfi_aux(t, &fi, parent);
	if (mod->value == fi.parameters[mod->which])
	    do_apply = FALSE;
    }

    slot1 = slot;	/* remember starting slot */

    if (do_apply) {
	new.mod = *mod;
	new.pos = pos;
	new.span = endpos - pos;
	new.parent = parent;
	JotText_UndoStyle(t, pos, endpos - pos, mod, undo_styleapply);
	Bytestring_Insert(t->stylerefs, slot1 * sizeof(Jot_styleref),
			  (char *) &new, sizeof new);
	t->nstylerefs++;

	/* We've just inserted a new styleref at position SLOT.  Now we
	   have to go through the all the stylerefs and find the ones
	   with parent's that are >= to the slot we just moved over, and
	   bump their parent ref by one. */
	for (slot = slot1 + 1; slot < t->nstylerefs; slot++) {
	    s = ref_styleref(t, slot);
	    if (s->parent >= slot1) {
		s->parent += 1;
		assert(s->parent < slot);
	    }
	}

	slot = slot1 + 1;
	while (slot < t->nstylerefs) {
	    s = ref_styleref(t, slot);
	    if (s->pos + s->span <= endpos) {
		if (s->parent < slot1)
		    s->parent = slot1;
	    } else
		break;
	    slot += 1;
	}

	slot1 += 1;
    }
    if (t->in_rtf_read || t->eh.in_undo)
	return;
    slot = slot1;
    while (slot < t->nstylerefs) {
	s = ref_styleref(t, slot);
	if (s->pos + s->span <= endpos) {
	    if (s->mod.which == mod->which) {
		Jot_style_delete(t, slot);
		continue;
	    }
	} else
	    break;
	slot += 1;
    }

}

/* Create the new styleref, put it in the right place, splitting
   existing styles as necessary, and then go modify all the spans
   in the text object that are affected by this change. */

void
Jot_style_apply(JotText *t, int pos, int length, Jot_mparam *mod)
{
    /* First, make sure there is at least one style reference at the
       end of the document. */
    if (t->stylerefs == 0) {
	Jot_styleref new;

	t->stylerefs = Bytestring_New(4 * sizeof (new));
	memset((char *) &new, 0, sizeof (new));
	new.pos = t->data->size;
	new.span = 1;	/* not 0 for now */
	new.parent = -1;
	Bytestring_Insert(t->stylerefs, 0, (char *) &new, sizeof new);
    }

    apply_between_rulers(t, pos, length, mod);
}

/* Ruler is applied at pos.  This styleref's are not allowed to
   span rulers, split all the stylerefs at this pos, if necessary. */

void
JotCStyle_ruler_inserted(JotText *t, int pos)
{
    int	slot, dummy;

    slot = Jot_locate_nearest_styleref(t, pos);
    slot = Jot_locate_enclosing_styleref(t, pos, slot, &dummy, FALSE);
    split_stylerefs(t, slot, -1, pos);
}

void
JotCStyle_BytesInserted(JotText *t, int pos, int n)
{
    Jot_styleref    *s;
    int		    i, dummy;
    int		    slot;
    int		    enclosing_slot;

    assert(t->stylerefs != 0);

    /* Locate the first styleref >= pos, and then the enclosing styleref.
       Have to locate the enclosing styleref before we update POS. */

    slot = Jot_locate_nearest_styleref(t, pos);
    enclosing_slot = Jot_locate_enclosing_styleref(t, pos, slot, &dummy, FALSE);
    for (i = slot; i <= t->nstylerefs; i++) {
	s = ref_styleref(t, i);
	s->pos += n;
    }
    pos += n;
    while (enclosing_slot != -1) {
	s = ref_styleref(t, enclosing_slot);
	if (pos > s->pos)
	    s->span += n;
	enclosing_slot = s->parent;
    }
}

void
JotCStyle_BytesDeleted(JotText *t, int pos, int n)
{
    Jot_styleref	*s;
    int			i, dummy;
    int			style;
    boolean		undo_begun = FALSE;

    assert(t->stylerefs != 0);
    if (n < 0) {
	pos += n;
	n = -n;
    }
    style = 0;
    while (style <= t->nstylerefs) {
	s = ref_styleref(t, style);
	if (pos <= s->pos) {
	    if (pos + n <= s->pos)
		s->pos -= n;
	    else if (pos + n >= s->pos + s->span) {
		if (!undo_begun) {
		    JotText_UndoBegin(t);
		    undo_begun = TRUE;
		}
		Jot_style_delete(t, style);
		continue;
	    } else {
		s->span -= (pos + n) - s->pos;
		s->pos = pos;
	    }
	} else if (pos > s->pos) {
	    if (pos + n <= s->pos + s->span) {
		s->span -= n;
	    } else if (pos <= s->pos + s->span)
		s->span -= s->pos + s->span - pos;
	}
	assert(s->span > 0);
	style += 1;
    }
    if (undo_begun)
	JotText_UndoEnd(t);
}

void
Jot_apply_parameter(Jot_formatter_info *fi, Jot_mparam *mod)
{
    fi->parameters[mod->which] = mod->value;
}

/* This has a maximum of 512 nested stylerefs.  If you need more than
   this you're doing it wrong :-) */

void
Jot_cfi_aux(JotText *t, Jot_formatter_info *fi, int si)
{
    Jot_styleref    *sr, *sr_stack[512];
    int		    sp = 0;	/* stack pointer */

    if (si == -1)
	return;

    do {
	sr = ref_styleref(t, si);
	sr_stack[sp++] = sr;
	si = sr->parent;
    } while (si != -1);

    while (--sp >= 0) {
	int i;

	sr = sr_stack[sp];
	Jot_apply_parameter(fi, &sr->mod);
    }
}

/* Calculate the formatter info for POS in the document viewed by
   V.  This works by going back to the root of the stylerefs and
   THEN modifying FI on the way back down. */

void
Jot_calculate_fi_parameters(JotText *t, Jot_formatter_info *fi, int pos)
{
    int	slot;

    Jot_ruler_cfi(t, pos, fi);
    if (t->nstylerefs > 0) {
	slot = Jot_locate_nearest_styleref(t, pos);
	slot = Jot_locate_enclosing_styleref(t, pos, slot, &fi->next_style_pos, FALSE);
	Jot_cfi_aux(t, fi, slot);
    }
}

boolean
JotStyle_SetParameters(JotSpan *span, ...)
{
    Jot_mparam	mod;
    va_list	ap;
    boolean	return_status;

    return_status = TRUE;
    JotText_UndoBegin(JotSpan_Text(span));
    va_start(ap, span);
    while ((mod.which = va_arg(ap, int)) != Jot_NULL_PARAMETER) {
	mod.value = va_arg(ap, int);
	if (Jot_isparagraph_parameter(mod.which)) {
	    return_status = FALSE;
	    continue;
	}
	Jot_style_apply(JotSpan_Text(span), JotSpan_Position(span),
			JotSpan_Length(span), &mod);
    }
    JotText_UndoEnd(JotSpan_Text(span));

    return return_status;
}

void
JotStyle_GetParameters(JotText *t, int pos, ...)
{
    Jot_formatter_info	fi;
    va_list		ap;
    Jot_lineinfo	lni;
    int			p;

    Jot_calculate_fi_parameters(t, &fi, pos);
    va_start(ap, pos);
    while ((p = va_arg(ap, int)) != Jot_NULL_PARAMETER) {
	int	*ptr = va_arg(ap, int *);

	*ptr = fi.parameters[p];
    }
    va_end(ap);
}

/* Rulers ... */

#define Allocate(t) ((t *) malloc(sizeof (t)))

JotRuler    *Jot_pard_ruler;

/* Returns the last rulerref that begins before POS, or -1 if there
   is none. */

int
Jot_locate_rulerref(JotText *t, int pos)
{
    Jot_rulerref    *rr;
    int		    hi, lo, mid;

    if (t->nrulers == 0)
	return -1;
    lo = 0;
    hi = t->nrulers - 1;
    while (lo < hi) {
	mid = (hi + lo) / 2;
	rr = ref_rulerref(t, mid);
	if (rr->pos >= pos)
	    hi = mid;
	else
	    lo = mid + 1;
    }
    rr = ref_rulerref(t, lo);
    if (rr->pos > pos)
	return lo - 1;
    return lo;
}

void
JotRuler_BytesInserted(JotText *t, int pos, int n)
{
    Jot_rulerref    *r;
    int		    slot;

    slot = Jot_locate_rulerref(t, pos);
    for (slot = slot + 1; slot < t->nrulers; slot += 1) {
	r = ref_rulerref(t, slot);
	assert(r->pos >= pos);
	r->pos += n;
    }
}

void
JotRuler_BytesDeleted(JotText *t, int pos0, int n)
{
    int	pos1, slot0, slot1;

    if (t->nrulers == 0)
	return;
    pos1 = pos0 + n;
    slot0 = Jot_locate_rulerref(t, pos0);
    slot1 = Jot_locate_rulerref(t, pos1);
    slot0 += 1;
    while (slot0 <= slot1) {
	if (ref_rulerref(t, slot0)->pos <= pos1) {
	    Jot_ruler_delete(t, slot0);
	    slot1 -= 1;
	    continue;	/* no slot0++ because we just deleted one */
	}
	slot0 += 1;
    }
    while (slot0 < t->nrulers) {
	ref_rulerref(t, slot0)->pos -= n;
	slot0 += 1;
    }
}

void
Jot_ruler_setname(JotRuler *r, char *name)
{
    if (r->name != 0)
	free(r->name);
    if (name != 0)
	r->name = strdup(name);
    else
	r->name = 0;
}

JotRuler *
JotRuler_New()
{
    JotRuler	*r;

    r = Allocate(JotRuler);
    memset((char *) r, 0, sizeof (JotRuler));

    return r;
}

/*
void
JotRuler_Free(JotRuler *r)
{
    if (r->mods != 0)
	Bytestring_Free(r->mods);
    Jot_ruler_setname(r, (char *) 0);
    free((char *) r);
}
*/

void
JotRuler_Clear(JotRuler *r)
{
    Bytestring_Delete(r->mods, 0, Bytestring_Length(r->mods));
    r->nmods = 0;
}

boolean
JotRuler_Insert(JotText *t, JotRuler *r, int pos)
{
    Jot_rulerref    *rr, new;
    int		    pos1, slot;

    if (pos > 0 && JotText_CharacterAt(t, pos - 1) != '\n')
	return FALSE;
    JotText_UndoBegin(t);
	slot = Jot_locate_rulerref(t, pos);
	rr = 0;
	if (slot >= 0)
	    rr = ref_rulerref(t, slot);
	if (rr != 0 && rr->pos == pos) {
	    Jot_ruler_delete(t, slot);
	    slot -= 1;
	}
	new.pos = pos;
	new.ruler = r;
	if (t->rulers == 0)
	    t->rulers = Bytestring_New(sizeof (Jot_rulerref));
	slot += 1;
	Bytestring_Insert(t->rulers, slot * sizeof (new),
			  (char *) &new, sizeof (new));
	JotText_UndoRuler(t, pos, slot, r, undo_rulerinsert);
	t->nrulers += 1;
    JotText_UndoEnd(t);

    /* Now modify the spans between this new ruler and the next
       ruler, or to the end of the buffer. */
    slot += 1;
    if (slot < t->nrulers) {
	rr = ref_rulerref(t, slot);
	pos1 = rr->pos;
    } else
	pos1 = JotText_Characters(t);
    JotCStyle_ruler_inserted(t, pos);
    JotSpan_ModifyInRange(t->spans, pos, pos1);
    JotText_Modify(t);

    return TRUE;
}

void
Jot_ruler_delete(JotText *t, int slot)
{
    Jot_rulerref    *rr;
    int		    pos0, pos1;

    assert(slot < t->nrulers);
    rr = ref_rulerref(t, slot);
    pos0 = rr->pos;
    JotText_UndoRuler(t, pos0, slot, rr->ruler, undo_rulerdelete);
    if (slot + 1 < t->nrulers) {
	rr = ref_rulerref(t, slot + 1);
	pos1 = rr->pos;
    } else
	pos1 = JotText_Characters(t);
    Bytestring_Delete(t->rulers, slot * sizeof(Jot_rulerref),
		      sizeof (Jot_rulerref));
    t->nrulers -= 1;
    JotSpan_ModifyInRange(t->spans, pos0, pos1);
    JotText_Modify(t);
}

static JotRuler *
Jot_ruler_at_position(JotText *t, int pos, int *slot)
{
    Jot_rulerref    *rr;
    int		    rslot;

    *slot = rslot = Jot_locate_rulerref(t, pos);
    if (rslot != -1) {
	rr = ref_rulerref(t, rslot);
	return rr->ruler;
    }
    return 0;
}

JotRuler *
JotRuler_RulerAt(JotText *t, int pos)
{
    int	dummy;

    return Jot_ruler_at_position(t, pos, &dummy);
}

JotRuler *
JotRuler_Delete(JotText *t, int pos)
{
    JotRuler	*r;
    int		slot;

    r = Jot_ruler_at_position(t, pos, &slot);
    if (r != 0)
	Jot_ruler_delete(t, slot);
    return r;
}

boolean
JotRuler_Span(JotText *t, int pos, JotSpan *span)
{
    int	slot, pos0, pos1;

    if (pos < 0 || pos > JotText_Characters(t))
	return_error(FALSE, Jot_ERANGECHECK);

    (void) Jot_ruler_at_position(t, pos, &slot);
    if (slot == -1)
	pos0 = 0;
    else
	pos0 = ref_rulerref(t, slot)->pos;
    slot += 1;
    if (slot >= t->nrulers)
	pos1 = JotText_Characters(t);
    else
	pos1 = ref_rulerref(t, slot)->pos - 1;
    return JotSpan_SetText(span, t, pos0, pos1 - pos0);
}

boolean
Jot_ruler_hasmod(JotRuler *ruler, int which, int *value)
{
    int	i;

    if (which == Jot_RULER_NAME) {
	*value = (int) ruler->name;
	return TRUE;
    }
    for (i = 0; i < ruler->nmods; i++) {
	Jot_mparam  *mod = ref_mparam(ruler, i);

	if (mod->which == which) {
	    *value = mod->value;
	    return TRUE;
	}
    }
    return FALSE;
}

boolean
JotRuler_IsSet(JotRuler *ruler, int which)
{
    int	dummy;

    return Jot_ruler_hasmod(ruler, which, &dummy);
}

void
JotRuler_SetBasedOn(JotRuler *r, JotRuler *b)
{
    r->basedon = b;
}

void
JotRuler_SetFollowing(JotRuler *r, JotRuler *f)
{
    r->following = f;
}

static void
ruler_apply_mods_aux(JotRuler *ruler, Jot_formatter_info *fi)
{
    int	i;

    for (i = 0; i < ruler->nmods; i++) {
	Jot_mparam  *mod = ref_mparam(ruler, i);

	Jot_apply_parameter(fi, mod);
    }
}

void
Jot_ruler_apply_mods(JotRuler *r, Jot_formatter_info *fi)
{
    JotRuler	    *r_stack[182];
    int		    slot, sp = 0;		/* stack pointer */

    do {
	r_stack[sp++] = r;
	r = r->basedon;
    } while (r != 0);

    while (--sp >= 0) {
	int i;

	r = r_stack[sp];
	ruler_apply_mods_aux(r, fi);
    }
}

/* Get the parameters based on the ruler before pos.  This sets
   next_style_pos to the beginning of the next ruler, OR, the
   end of the buffer.  It's up to the inter-paragraph styles to
   further modify next_style_pos. */

void
Jot_ruler_cfi(JotText *t, int pos, Jot_formatter_info *fi)
{
    int		    slot;

    *fi = t->defaultinfo;
    fi->next_style_pos = 1 + JotText_Characters(t);	/* just past eob */
    if (t->nrulers == 0)
	return;
    slot = Jot_locate_rulerref(t, pos);
    if (slot >= 0)
	Jot_ruler_apply_mods(ref_rulerref(t, slot)->ruler, fi);
    slot += 1;
    if (slot < t->nrulers) {
	Jot_rulerref	*rr;

	rr = ref_rulerref(t, slot);
	fi->next_style_pos = rr->pos;
    }
}

void
JotRuler_SetParameters(JotRuler *r, ...)
{
    Jot_mparam	mod, *mp;
    va_list	ap;
    int		i;

    va_start(ap, r);
    if (r->mods == 0)
	r->mods = Bytestring_New(sizeof (mod));

loop:
    while ((mod.which = va_arg(ap, int)) != Jot_NULL_PARAMETER) {
	mod.value = va_arg(ap, int);
	if (mod.which == Jot_RULER_NAME) {
	    Jot_ruler_setname(r, (char *) mod.value);
	    continue;
	}
	for (i = 0; i < r->nmods; i++) {
	    mp = ref_mparam(r, i);
	    if (mp->which == mod.which) {
		mp->value = mod.value;
		goto loop;
	    }
	}
	Bytestring_Insert(r->mods, 0, (char *) &mod, sizeof (mod));
	r->nmods += 1;
    }
    va_end(ap);
}

void
JotRuler_GetParameters(JotRuler *r, JotText *t, ...) 
{
    int		which, *ptr;
    va_list	ap;

    va_start(ap, v);
    while ((which = va_arg(ap, int)) != Jot_NULL_PARAMETER) {
	ptr = va_arg(ap, int *);
	if (!Jot_ruler_hasmod(r, which, ptr))
	    *ptr = t->defaultinfo.parameters[which];
    }
    va_end(ap);
}

boolean
JotRuler_Copy(JotRuler *dest, JotRuler *src)
{
    if (dest->mods == 0)
	dest->mods = Bytestring_New(Bytestring_Length(src->mods));
    Bytestring_Delete(dest->mods, 0, Bytestring_Length(dest->mods));
    Bytestring_Copy(src->mods, 0, dest->mods, 0, Bytestring_Length(src->mods));
    dest->nmods = src->nmods;
}

void
list_ruler_refs(JotText *t)
{
    int	i;

    if (t->nrulers == 0) {
	printf(dgettext (LIBJOT_TEXTDOMAIN,
		"No rulers\n"));
	return;
    }
    for (i = 0; i < t->nrulers; i++)
	printf("%d: %s at %d\n", i, ref_rulerref(t, i)->ruler->name,
	       ref_rulerref(t, i)->pos);
}

static void
apply_between_rulers(JotText *t, int pos, int length, Jot_mparam *mod)
{
    register Jot_styleref   *s;
    JotSpan		    *sp;
    short		    slot, slot1, slot2, parent;
    int			    pos0, pos1, i, endpos, dummy, ruler0, ruler1;

    pos0 = pos;
    pos1 = pos0 + length;
    ruler0 = Jot_locate_rulerref(t, pos0);
    ruler1 = Jot_locate_rulerref(t, pos1);
    while (ruler0 < ruler1) {
	ruler0 += 1;
	endpos = ref_rulerref(t, ruler0)->pos;

	apply_before_splitting(t, pos0, endpos, mod);
	pos0 = endpos;
    }
    apply_before_splitting(t, pos0, pos1, mod);
    JotText_Modify(t);
    JotSpan_ModifyInRange(t->spans, pos, pos1);
}

static void
apply_before_splitting(JotText *t, int pos, int endpos, Jot_mparam *mod)
{
    int	slot, slot1, slot2, dummy, parent;

    if (pos == endpos)
	return;
    slot = Jot_locate_nearest_styleref(t, pos);
    slot1 = Jot_locate_enclosing_styleref(t, pos, slot, &dummy, FALSE);
    slot2 = Jot_locate_enclosing_styleref(t, endpos,
				      Jot_locate_nearest_styleref(t, endpos),
				      &dummy, TRUE);

    if (slot1 != slot2) {
	short	p1, p2;

	p1 = slot1;
	p2 = slot2;
	while (p1 != p2) {
	    if (p1 < p2)
		p2 = ref_styleref(t, p2)->parent;
	    else
		p1 = ref_styleref(t, p1)->parent;
	}
	parent = p1;

	/* OK, split the spans at slot2 BEFORE slot1, since any
	   additions into the styleref's array will not affect
	   the slot numbers of earlier ones (I think). */
	split_stylerefs(t, slot2, parent, endpos);
	assert(slot1 == Jot_locate_enclosing_styleref(t, pos, slot, &dummy, FALSE));
	split_stylerefs(t, slot1, parent, pos);
    }

    apply_minus_redundancies(t, pos, endpos, mod);
}

void
JotStyle_BytesInserted(JotText *t, int pos, int n)
{
    if (t->rulers != 0)
	JotRuler_BytesInserted(t, pos, n);
    if (t->stylerefs != 0)
	JotCStyle_BytesInserted(t, pos, n);
}

void
JotStyle_BytesDeleted(JotText *t, int pos, int n)
{
    if (t->rulers != 0)
	JotRuler_BytesDeleted(t, pos, n);
    if (t->stylerefs != 0)
	JotCStyle_BytesDeleted(t, pos, n);
}

static char *parameter_names[] = {
    "linestyle",
    "firstindent",
    "leftindent",
    "rightindent",
    "spacebefore",
    "spaceafter",
    "linespacing",
    "tabstops",
    "fontfamily",
    "bold",
    "italic",
    "underline",
    "strikethru",
    "fontsize",
    "baseline",
    "fg color",
    "bg color"
};

Jot_print_styles(JotText *d)
{
    int	slot;

    if (d->nstylerefs <= 0) {
	printf(dgettext (LIBJOT_TEXTDOMAIN,
		"no styles\n"));
	return;
    }
    printf(dgettext (LIBJOT_TEXTDOMAIN,
	"%d styles\n"), d->nstylerefs);
    printf(dgettext (LIBJOT_TEXTDOMAIN,
		"  #  pos1  pos2  span  parent   value    what\n"));
    for (slot = 0; slot < d->nstylerefs; slot++) {
	register Jot_styleref *s = ref_styleref(d, slot);
	char	*comment = NULL;

	comment = parameter_names[s->mod.which];
	if (comment == NULL)
	    comment = "?";

	printf("%3d%6d%6d%6d%8d %7d  %s\n", slot, s->pos, s->pos + s->span,
	       s->span, s->parent, s->mod.value, comment);
    }
}

Jot_style_init()
{
    extern Jot_formatter_info	Jot_defaultinfo;

#define P   Jot_defaultinfo.parameters

    P[Jot_LINE_STYLE] = (int) Jot_LEFT_ALIGN;
    P[Jot_FIRST_INDENT] = 0;
    P[Jot_LEFT_INDENT] = 0;
    P[Jot_RIGHT_INDENT] = 0;
    P[Jot_SPACE_BEFORE] = 0;
    P[Jot_SPACE_AFTER] = 0;
    P[Jot_LINE_SPACING] = 0;
    P[Jot_TAB_STOPS] = 0;
    P[Jot_FONT] = (int) JotFont_New("LucidaSans");
    P[Jot_BOLD] = FALSE;
    P[Jot_ITALIC] = FALSE;
    P[Jot_UNDERLINE] = FALSE;
    P[Jot_FONT_SIZE] = 12;
    P[Jot_BASELINE_OFFSET] = 0;
    P[Jot_FG_COLOR] = (int) JotColor_New(0, 0, 0);
    P[Jot_BG_COLOR] = (int) JotColor_New(255, 255, 255);
    Jot_defaultinfo.font = 
	Jot_font_from_family((JotFont *) P[Jot_FONT], Jot_FC_ROMAN,
			     P[Jot_FONT_SIZE], FALSE);

#undef P

    Jot_pard_ruler = JotRuler_New();
    JotRuler_SetParameters(Jot_pard_ruler, Jot_RULER_NAME, "NORMAL",
			   Jot_NULL_PARAMETER);
}
