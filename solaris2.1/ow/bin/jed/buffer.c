/*
 *	@(#)buffer.c 1.27 92/05/06 Copyright 1990-91 Sun Microsystems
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


#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <setjmp.h>
#include <errno.h>
#include "buffer.h"
#include "keymap.h"
#include "utils.h"

#define CHECK_POINT_THRESH  150

int	this_cmd = 0;
int	last_cmd;

Buffer	*current_buffer = 0;

Buffer *
Buffer_New()
{
    Buffer  *b;

    b = (Buffer *) jot_alloc(sizeof (Buffer));
    memset((char *) b, 0, sizeof (Buffer));
    b->text = JotText_New(0);
    b->file_format = UNDETERMINED;

    return b;
}

void
Buffer_SetBuffer(Buffer *b)
{
    current_buffer = b;
    JotView_SetText(The_View, b->text);
}    

static void
build_file_from_template(Buffer *b, char *template, char *buffer)
{
    int	    c;
    char    *bp = buffer;

    while ((c = *template++) != '\0') {
	if (c != '%') {
	    *bp++ = c;
	    continue;
	}
	c = *template++;
	switch (c) {
	case 'd':
	    strcpy(bp, b->directory);
	    bp += strlen(bp);
	    break;

	case 'f':
	    if (b->filename != 0) {
		strcpy(bp, b->filename);
		bp += strlen(bp);
	    }
	    break;

	case '%':
	    *bp++ = '%';
	    break;
	}
    }
    *bp = '\0';
    if (file_expand(buffer) > 1)
	signal_warning(gettext("While creating the checkpoint/backup file name, wild-card expansion produced two results: %s.  Check your backup/checkpoint templates.  File is not backed up.\n"), buffer);
}

char *
Buffer_MakeFilename(Buffer *b, char *name)
{
    static char	filename[1024];
    char	*cp;

    if (name[0] == '/')
	strcpy(filename, name);
    else
	sprintf(filename, "%s/%s", b->directory, name);

    if ((cp = strchr(filename, '\n')) != 0)
	*cp = '\0';

    return filename;
}

void
Buffer_SetFileName(Buffer *b, char *name)
{
    struct stat	stbuf;
    char	mybuf[512], *cp;

    if (b->filename != 0)
	free(b->filename);
    if (name != 0) {
	strcpy(mybuf, name);
	cp = strrchr(mybuf, '/');
	if (cp == 0)
	    cp = mybuf;
	else {
	    while (cp > mybuf + 1 && cp[-1] == '/')
		cp -= 1;
	    *cp++ = '\0';
	    Buffer_SetDirectory(b, mybuf);
	}
	b->filename = copystr(cp);

	if (stat(name, &stbuf) < 0) {
	    b->dev = 0;
	    b->ino = 0;
	} else {
	    b->dev = stbuf.st_dev;
	    b->ino = stbuf.st_ino;
	}
    } else
	b->filename = 0;
    b->update_modeline = 1;
}

void
Buffer_SetDirectory(Buffer *b, char *dname)
{
    if (b->directory != 0)
	free(b->directory);
    b->directory = (char *) copystr(dname);
    b->update_modeline = 1;
}

extern char	*SAVE_ATTRIBUTES;
static object	*save_attributes = 0;

void
Buffer_InsertFile(Buffer *b, char *filename, boolean is_insert)
{
    FILE    *fp;
    int	    nbytes;
    char    *fname;
    boolean use_attributes;
    int	    (*readfcn)();
    int	    seek_ptr;

    if (filename == 0)
	return;
    fname = Buffer_MakeFilename(b, filename);
    if ((fp = fopen(fname, "r")) == NULL) {
	if (errno == EPERM || is_insert)
	    signal_warning(gettext("Couldn't open \"%s\".\n"), fname);
	if (errno == ENOENT)
	    frame_Message(gettext("[New file]"));
	return;
    }	
    seek_ptr = tell(fileno(fp));
    nbytes = -1;
    if (b->file_format == UNDETERMINED || b->file_format == JOTFORMAT) {
	nbytes = JotText_ReadRtf(b->text, JotText_Caret(b->text), fileno(fp));
	if (nbytes == -1)
	    lseek(fileno(fp), seek_ptr, SEEK_SET);
	else {
	    if (!is_insert)
		b->file_format = JOTFORMAT;
	}
    }
    if (nbytes == -1) {
	nbytes = JotText_Read(b->text, JotText_Caret(b->text), fileno(fp));
	if (!is_insert)
	    b->file_format = TEXTONLY;
    }
    fclose(fp);
    Buffer_CaretVisible(b);
}

void
Buffer_UnModified(Buffer *b)
{
    b->last_saved = JotText_Modified(b->text);
}

void
Buffer_Clear(Buffer *b)
{
    JotText_Clear(b->text);
    JotRuler_Delete(b->text, 0);
}

void
Buffer_LoadFile(Buffer *b, char *name)
{
    if (JotText_Modified(b->text) > b->last_saved)
	if (!ask_yes_no(gettext("\nBuffer is modified.  Loading a file will erase those changes.  Do you really want to do this?")))
	    return;

    Buffer_Clear(b);

    Buffer_FlushUndo(b);
    Buffer_InsertFile(b, name, FALSE);
    Buffer_EnableUndo(b);

    Buffer_SetFileName(b, name);
    Buffer_SetCaret(b, 0);
    Buffer_UnModified(b);
    frame_Modeline();
}

void
error()
{
    extern jmp_buf  mainloop;

    macro_unwind();
    longjmp(mainloop, 1);
}

boolean
Buffer_ConfirmWrite(Buffer *b, char *filename)
{
    struct stat	stbuf;

    if (filename == 0)
	return;
    if (stat(filename, &stbuf) < 0)
	return;
    if (((stbuf.st_dev != b->dev) ||
	 (stbuf.st_ino != b->ino)) &&
	(b->filename == 0 || strcmp(filename, b->filename) != 0)) {
	if (!ask_yes_no(gettext("\n\n\"%s\" already exists.  Are you sure you want to overwrite it?"), filename))
	    error();
    }
}

boolean
Buffer_WriteFile(Buffer *b, char *filename, boolean do_warnings)
{
    extern char	*sys_errlist[];
    extern int	errno;
    FILE    *fp;
    int	    nbytes;
    char    *fname;
    boolean use_attributes;
    int	    (*writefcn)();

    if (filename == 0)
	return FALSE;
    fname = Buffer_MakeFilename(b, filename);
    if ((fp = fopen(fname, "w")) == NULL) {
	if (do_warnings)
	    signal_warning(gettext("\n\nCouldn't create \"%s\"."), fname);
	return FALSE;
    }
    if (b->file_format == UNDETERMINED) {
	if (JotText_HasStyles(b->text))
	    b->file_format = JOTFORMAT;
	else
	    b->file_format = TEXTONLY;
    }
    writefcn = (b->file_format == TEXTONLY) ? JotText_Write : JotText_WriteRtf;
    nbytes = (*writefcn)(b->text, 0, JotText_Characters(b->text),
			 fileno(fp));
    if (nbytes != JotText_Characters(b->text) && writefcn == JotText_Write) {
	if (do_warnings)
	    signal_warning(gettext("\n\nError \"%s\" occurred while writing to %s - be careful!"),
			   sys_errlist[errno], fname);
	return FALSE;
    }
    frame_Message(gettext("\"%s\" -- %d bytes written."), fname, nbytes);
    fclose(fp);

    return TRUE;
}

#define Buffer_ResetCheckpoint(b) \
    (b)->check_point = JotText_Modified((b)->text)

void
Buffer_MaybeCheckpoint(Buffer *b)
{
    if (JotText_Modified(b->text) < b->check_point)
	Buffer_ResetCheckpoint(b);    /* we must have undo'd or something */
    else if (JotText_Modified(b->text) - b->check_point >= CHECK_POINT_THRESH)
	Buffer_Checkpoint(b);
}

static void
make_ckp_name(Buffer *b, char *buffer)
{
    build_file_from_template(b, get_string_var("checkpoint-format"), buffer);
}

void
Buffer_CleanUp(Buffer *b)
{
    char    filename[512];

    if (b->check_pointed) {
	make_ckp_name(b, filename);
	unlink(filename);
    }
}

void
Buffer_Checkpoint(Buffer *b)
{
    char    filename[1024];
    int	    format;

    if (b->filename != 0) {
	b->check_pointed = 1;
	make_ckp_name(b, filename);
	(void) Buffer_WriteFile(b, filename, FALSE);
    }
    Buffer_ResetCheckpoint(b);
}

void
Buffer_SaveFile(Buffer *b)
{
    if (Buffer_Modified(b)) {
	Buffer_BackupFile(b);
	if (Buffer_WriteFile(b, b->filename, FALSE)) {
	    Buffer_UnModified(b);
	    Buffer_ResetCheckpoint(b);
	}
    } else
	frame_Message(gettext("No changes need to be written."));
}

void
Buffer_InsertChar(Buffer *b, int c)
{
    JotText *t = b->text;
    char    str;

    if (JotView_ReadOnly(The_View)) {
	ring_bell();
	return;
    }

    str = c;
    JotText_InsertCharacters(t, JotText_Caret(t), &str, 1);
    Buffer_CaretVisible(b);
    Buffer_MaybeCheckpoint(b);
}

void
Buffer_DeleteChar(Buffer *b, int dir)
{
    JotText *t = b->text;
    JotSpan *s;

    if (JotView_ReadOnly(The_View)) {
	ring_bell();
	return;
    }
    if ((s = JotSelection_Span(t, Jot_PRIMARY)) != 0 && JotSpan_Text(s) == t &&
	JotSpan_Length(s) > 0) {
	JotSpan_DeleteContents(s);
	JotSelection_Clear(t, Jot_PRIMARY);
    } else    
	JotText_DeleteCharacters(t, JotText_Caret(t), dir);
    JotView_EnsurePositionVisible(The_View, JotText_Caret(t) - 1);
    Buffer_MaybeCheckpoint(b);
}

void
Buffer_SetCaret(Buffer *b, int pos)
{
    JotText_SetCaret(b->text, pos);
    Buffer_CaretVisible(b);
}

void
Buffer_CaretVisible(Buffer *b)
{
    JotView_EnsurePositionVisible(The_View, JotText_Caret(b->text));
}

static int
move_word(Buffer *b, int n)
{
    int	pos;

    pos = JotText_Caret(b->text);
    if (n > 0) {
	int limit = JotText_Characters(b->text);

	while (--n >= 0) {
	    while (pos < limit && !isalnum(JotText_FastCharacterAt(b->text, pos)))
		pos += 1;
	    while (pos < limit && isalnum(JotText_FastCharacterAt(b->text, pos)))
		pos += 1;
	}
    } else {
	n = -n;
	while (--n >= 0) {
	    while (pos > 0 && !isalnum(JotText_FastCharacterAt(b->text, pos - 1)))
		pos -= 1;
	    while (pos > 0 && isalnum(JotText_FastCharacterAt(b->text, pos - 1)))
		pos -= 1;
	}
    }
    return pos;
}

void
Buffer_ForwardWord(Buffer *b, int n)
{
    int	pos;

    pos = move_word(b, n);
    Buffer_SetCaret(b, pos);
}

void
Buffer_DeleteWord(Buffer *b, int n)
{
    int	pos0, pos1;

    if (JotView_ReadOnly(The_View)) {
	ring_bell();
	return;
    }

    pos0 = JotText_Caret(b->text);
    pos1 = move_word(b, n);
    JotText_DeleteCharacters(b->text, pos0, pos1 - pos0);
    Buffer_CaretVisible(b);
}

int linemotion_caret_x;

void
Buffer_NextLine(Buffer *b, int n)
{
    JotBoundingBox  bbox;
    int		    pos, line, dummy;

    this_cmd = LINE_CMD;
    pos = JotText_Caret(b->text);
    Buffer_CaretVisible(b);
    if (last_cmd != LINE_CMD)
	(void) JotView_XYFromPosition(The_View, pos, &linemotion_caret_x, &dummy);
    line = JotView_RelativeLineFromPosition(The_View, pos);
    if (line == -1) {
	if (pos == JotText_Characters(b->text))
	    line = JotView_Lines(The_View) - 1;
	else
	    return;
    }
    line += n;
    if (line < 0 || line >= JotView_Lines(The_View)) {
	int	top = JotView_PositionFromLine(The_View, 0);

	if (n > 0)
	    pos = top + JotView_Characters(The_View) + 1;
	else
	    pos = top - 1;
	Buffer_SetCaret(b, pos);
	line = JotView_RelativeLineFromPosition(The_View, pos);
    }
    if (line == -1)
	return;
    JotView_LineBoundingBox(The_View, &bbox, line);
    pos = JotView_PositionFromXY(The_View, linemotion_caret_x,
				 bbox.y + bbox.height / 2);
    Buffer_SetCaret(b, pos);
}

void
Buffer_BackupFile(Buffer *b)
{
    struct stat	stbuf;
    boolean	backup_by_copying;
    char	backup_name[1024], cmd[1024], *fname;

    if (b->filename == 0)
	return;

    backup_by_copying = FALSE;
    fname = Buffer_MakeFilename(b, b->filename);

    if (lstat(fname, &stbuf) < 0) {
	if (errno == ENOENT)	    /* no file to backup */
	    return;
    } else if (S_ISLNK(stbuf.st_mode))
	backup_by_copying = TRUE;

    build_file_from_template(b, get_string_var("backup-format"), backup_name);
    (void) unlink(backup_name);
    sprintf(cmd, "%s %s %s",
	    backup_by_copying ? "cp" : "mv",
	    fname, backup_name);
    if (system(cmd) != 0)
	frame_Message("[Unable to backup %s to %s]", fname, backup_name);
}

/* builtin commands */

void
save_file()
{
    Buffer_SaveFile(current_buffer);
}

void
self_insert()
{
    Buffer_InsertChar(current_buffer, last_key_typed);
}

void
insert_newline()
{
    Buffer_InsertChar(current_buffer, '\n');
}

void
delete_backward()
{
    Buffer_DeleteChar(current_buffer, -1);
}

void
delete_forward()
{
    Buffer_DeleteChar(current_buffer, 1);
}

void
beginning_of_line()
{
    Buffer *b = current_buffer;
    JotText *t = b->text;
    int	    line, pos;

    line = JotView_RelativeLineFromPosition(The_View, JotText_Caret(t));
    if (line >= 0)
	JotText_SetCaret(t, JotView_PositionFromLine(The_View, line));
    else {
	pos = JotText_Caret(t);
	while (pos > 0 && JotText_FastCharacterAt(t, pos - 1) != '\n')
	    pos -= 1;
	JotText_SetCaret(t, pos);
    }
    Buffer_CaretVisible(b);
}

void
end_of_line()
{
    Buffer *b = current_buffer;
    JotText *t = b->text;
    int	    line, pos, limit;

    line = JotView_RelativeLineFromPosition(The_View, JotText_Caret(t));
    if (line >= 0) {
	if (line == JotView_Lines(The_View) - 1)
	    pos = JotView_PositionFromLine(The_View, 0) +
		JotView_Characters(The_View);
	else
	    pos = JotView_PositionFromLine(The_View, line + 1) - 1;
	JotText_SetCaret(t, pos);
    } else {
	pos = JotText_Caret(t);
	limit = JotText_Characters(t);
	while (pos < limit && JotText_FastCharacterAt(t, pos) != '\n')
	    pos += 1;
	JotText_SetCaret(t, pos);
    }
    Buffer_CaretVisible(b);
}

void
beginning_of_file()
{
    Buffer_SetCaret(current_buffer, 0);
}

void
end_of_file()
{
    Buffer *b = current_buffer;

    JotText_SetCaret(b->text, JotText_Characters(b->text));
    Buffer_CaretVisible(b);
}

void
delete_word_backward()
{
    Buffer_DeleteWord(current_buffer, -1);
}

void
delete_word_forward()
{
    Buffer_DeleteWord(current_buffer, 1);
}

void
forward_word()
{
    Buffer_ForwardWord(current_buffer, 1);
}

void
backward_word()
{
    Buffer_ForwardWord(current_buffer, -1);
}

void
next_line()
{
    Buffer_NextLine(current_buffer, 1);
}

void
previous_line()
{
    Buffer_NextLine(current_buffer, -1);
}

void
newline_and_backup()
{
    insert_newline();
    backward_character();
}

void
quote_next_character()
{
    current_buffer->quote_next = TRUE;
}

Buffer_init()
{
    object  *insert_cmd;
    int	    ch;
    u_char    str[2];

    define_variable("checkpoint-format", string, strdup("%d/%f%%%%"));
    define_variable("backup-format", string, strdup("%d/%f%%"));

    define_cmd("beginning-of-file", beginning_of_file,
		   "^[<", (char *) 0);
    define_cmd("beginning-of-line", beginning_of_line,
		   "^A", (char *) 0);
    define_cmd("delete-backward", delete_backward,
		   "^?", "\b", (char *) 0);
    define_cmd("delete-forward", delete_forward,
		   "^D", (char *) 0);
    define_cmd("delete-word-backward", delete_word_backward,
		   "^[^?", "^W", (char *) 0);
    define_cmd("delete-word-forward", delete_word_forward,
		   "^[d", "^[D", (char *) 0);
    define_cmd("end-of-file", end_of_file, "^[>", (char *) 0);
    define_cmd("end-of-line", end_of_line, "^E", (char *) 0);
    define_cmd("insert-newline", insert_newline, "\r", (char *) 0);
    define_cmd("save-current-file", save_file, "^X^S", (char *) 0);
    define_cmd("self-insert", self_insert, (char *) 0);
    define_cmd("forward-word", forward_word, "^[F", "^[f", (char *) 0);
    define_cmd("backward-word", backward_word, "^[B", "^[b", (char *) 0);
    define_cmd("next-line", next_line, "^N", "^[[B", (char *) 0);
    define_cmd("previous-line", previous_line, "^P", "^[[A", (char *) 0);
    define_cmd("newline-and-backup", newline_and_backup, "^O", (char *) 0);
    define_cmd("quote-next-character", quote_next_character, "^Q", (char *) 0);

    insert_cmd = object_find("self-insert");
    str[1] = '\0';
    for (ch = 32; ch < 127; ch++) {
	str[0] = ch;
	keymap_Bind(global_map, insert_cmd, (char *) str);
    }
    for (ch = 160; ch < 256; ch++) {
	str[0] = ch;
	keymap_Bind(global_map, insert_cmd, (char *) str);
    }
    str[0] = '\n';
    keymap_Bind(global_map, insert_cmd, (char *) str);
    str[0] = '\t';
    keymap_Bind(global_map, insert_cmd, (char *) str);
}
