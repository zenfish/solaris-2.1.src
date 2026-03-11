/*
 *	@(#)cmds.c 1.6 92/05/06 Copyright 1990-91 Sun Microsystems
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

#include "buffer.h"
#include "keymap.h"

void
undo()
{
    JotText_Undo(current_buffer->text);
    Buffer_CaretVisible(current_buffer);
}

void
redo()
{
    JotText_Redo(current_buffer->text);
    Buffer_CaretVisible(current_buffer);
}

static void
meat_of_find(int direction)
{
    JotText *text;
    JotSpan *span;
    char    *string;
    int	    pos;

    /* If the selection we want is the primary selection, and there
       is no primary selection, OR, there is one but it's 0 length, then
       let's see if there is a shelf selection instead. */
    text = current_buffer->text;
    string = JotSelection_Contents(text, Jot_PRIMARY);
    if (string == 0 || string[0] == '\0') {
	if (string != 0)
	    free(string);
	string = JotSelection_Contents(text, Jot_SHELF);
    }
    if (string == 0 || string[0] == '\0') {
	if (string != 0)
	    free(string);
	ring_bell();
	return;
    }
    span = JotSelection_Span(text, Jot_PRIMARY);

    if (span != 0)
	pos = (direction == Jot_FORWARD) ?
	    JotSpan_Position(span) + JotSpan_Length(span) :
	    JotSpan_Position(span);
    else
	pos = JotText_Caret(text);

    if (!JotSearch_Find(text, pos, direction, string, FALSE))
	ring_bell();
    else
	Buffer_CaretVisible(current_buffer);
    free(string);
}

void
find_forward()
{
    meat_of_find(Jot_FORWARD);
}

void
find_backward()
{
    meat_of_find(Jot_BACKWARD);
}

void
handle_find(JotView *v, int rank, int direction)
{
    if (direction == Jot_FORWARD)
	exec_object(object_find("find-forward"));
    else
	exec_object(object_find("find-backward"));
}

void
backward_character()
{
    int	pos;

    if ((pos = JotText_Caret(current_buffer->text)) > 0)
	Buffer_SetCaret(current_buffer, pos - 1);
}

void
forward_character()
{
    JotText *t;
    int	    pos;

    t = current_buffer->text;
    if ((pos = JotText_Caret(t)) < JotText_Characters(t))
	Buffer_SetCaret(current_buffer, pos + 1);
}

void
transpose_characters()
{
    JotText *t;
    int	    pos;
    char    before;

    t = current_buffer->text;
    pos = JotText_Caret(t);
    if (JotText_CharacterAt(t, pos) == '\n') {
	backward_character();
	pos -= 1;
    } else if (pos == 0 || JotText_CharacterAt(t, pos - 1) == '\n')
	return;
    if (pos <= 0 || pos >= JotText_Characters(t))
	return;
    JotText_UndoBegin(t);
	before = JotText_CharacterAt(t, pos - 1);
	delete_backward();
	forward_character();
	JotText_InsertCharacters(t, pos, &before, 1);
    JotText_UndoEnd(t);
}    

void
load_file()
{
    map_popup("LoadPopup");
}

void
write_file()
{
    map_popup("SavePopup");
}

cmds_init()
{
    define_cmd("undo", undo, "^U", (char *) 0);
    define_cmd("redo", redo, "^R", (char *) 0);
    define_cmd("find-forward", find_forward, (char *) 0);
    define_cmd("find-backward", find_backward, (char *) 0);
    define_cmd("backward-character", backward_character,
		   "^B", "^[[D", (char *) 0);
    define_cmd("forward-character", forward_character,
		   "^F", "^[[C", (char *) 0);
    define_cmd("load-file", load_file, "^[l", "^[L", "^X^R", (char *) 0);
    define_cmd("write-file", write_file, "^[s", "^[S",
		   "^X^W", (char *) 0);
    define_cmd("transpose-characters", transpose_characters, "^T", (char *) 0);

    JotView_SetEventHandlers(The_View, Jot_FIND_EVENT, handle_find,
			     Jot_NULL_EVENT);
}
