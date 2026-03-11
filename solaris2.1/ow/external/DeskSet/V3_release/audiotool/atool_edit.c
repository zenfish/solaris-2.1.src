/* Copyright (c) 1991 by Sun Microsystems, Inc. */
#ident	"@(#)atool_edit.c	1.25	91/08/16 SMI"

#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <stropts.h>
#include <math.h>

#include <multimedia/libaudio.h>
#include "segment/segment_canvas.h"

#include "atool_types.h"
#include "atool_panel_impl.h"
#include "atool_panel.h"
#include "atool_i18n.h"

/* save a ptr to the last Edit function called for the Again function */
static void (*again_fcn)(ptr_t) = NULL;

/* Check if Undo is possible (used for menu item handlers to determine
 * if Undo item should be set inactive).
 */

AudPanel_Canundo(ptr_t atd)
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	return list_canundo(ap->lp);
}

/* Check if Redo is possible (used for menu item handlers to determine
 * if Redo item should be set inactive).
 */

AudPanel_Canredo(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	return list_canredo(ap->lp);
}

/*
 * Undo the last edit (cut, copy, paste, Insert).
 */
void
AudPanel_Undo(ptr_t atd)
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	again_fcn = AudPanel_Undo; /* set the again function */

	AudPanel_Stop(ap);

	/*
	 * If undo is successful and another undo is possible, do nothing.
	 * If we've done the last possible undo, set state to unmodified.
	 * If they hit undo in unmodified mode, print a message.
	 */
	if (list_undo(ap->lp)) {
		/* there are no more edits left to undo */
		if (!unmodify(ap)) {
			/* there were no edits previously */
			AudPanel_Errormessage(ap, MGET("No Edit to Undo."));
			return;
		}
	}

	/* reset pointer since it's position is meaningless */
	ap->insert = 0.0;

	/* clear selection because range is meaning less */
	AudPanel_Clearselect(ap);

	/* Update display to reflect changes */
	update_graph(ap, 0.0, AUDIO_UNKNOWN_TIME);

	AudPanel_Changestate(ap);
}

/*
 * Undo the all edits (cut, copy, paste, Insert).
 */
void
AudPanel_Undoall(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	again_fcn = AudPanel_Undoall;

	AudPanel_Stop(ap);

	/*
	 * If undo is successful and another undo is possible, do nothing.
	 * If we've done the last possible undo, set state to unmodified.
	 * If they hit undo in unmodified mode, print a message.
	 */
	if (!list_undoall(ap->lp)) {
		/* there are no more edits left to undo */
		(void) unmodify(ap); 
	} else {
		/* there were no edits previously */
		AudPanel_Errormessage(ap, MGET("No Edits to Undo."));
		return;
	}

	/* reset pointer since it's position is meaningless */
	ap->insert = 0.0;

	/* clear selection because range is meaning less */
	AudPanel_Clearselect(ap);

	/* Update display to reflect changes */
	update_graph(ap, 0.0, AUDIO_UNKNOWN_TIME);

	AudPanel_Changestate(ap);
}

/*
 * Undo the last undo.
 */
void
AudPanel_Redo(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	again_fcn = AudPanel_Redo;

	AudPanel_Stop(ap);

	if (list_redo(ap->lp)) {
		/* redo was unsuccessful */
		AudPanel_Errormessage(ap, MGET("No Undo to Redo."));
		return;
	} else {
		/* redo was successful */
		modify(ap);
	}


	/* reset pointer since it's position is meaningless */
	ap->insert = 0.0;

	/* clear selection because range is meaning less */
	AudPanel_Clearselect(ap);

	/* Update display to reflect changes */
	update_graph(ap, 0.0, AUDIO_UNKNOWN_TIME);

	AudPanel_Changestate(ap);
}

/*
 * Undo the last series of undos.
 */
void
AudPanel_Redoall(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	again_fcn = AudPanel_Redoall;

	AudPanel_Stop(ap);

	if (list_redoall(ap->lp)) {
		/* redo was unsuccessful */
		AudPanel_Errormessage(ap, MGET("No Undos to Redo."));
		return;
	} else {
		/* redo succeeded */
		modify(ap);
	}

	/* reset pointer since it's position is meaningless */
	ap->insert = 0.0;

	/* clear selection because range is meaning less */
	AudPanel_Clearselect(ap);

	/* Update display to reflect changes */
	update_graph(ap, 0.0, AUDIO_UNKNOWN_TIME);

	AudPanel_Changestate(ap);
}

/*
 * Copy selection to the shelf
 */
AudPanel_Putshelf(ptr_t atd, double st, double end)
	       			    	/* audio tool data */
	      			   	/* start of selection */
	      			    	/* end of selection */
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	Audio_Object		svshelf;

	ap = (struct atool_panel_data *)atd;

	/* Save the current shelf, in case of error */
	svshelf = ap->shelf;

	/* Copy the selected region to the shelf */
	if (list_copy(ap->lp, st, end, &(ap->shelf)) == AUDIO_SUCCESS) {
		/* If there was something on the shelf, throw it away */
		if (svshelf != NULL)
			audio_dereference(svshelf);
	}

	/* assert ownership of window system clipboard */
	Audio_OWN_CLIPBOARD(ap->panel);

	AudPanel_Changestate(ap);
}

/*
 * Return a ptr to an audio object that contains the current selection
 * 
 * Args: 
 * ptr_t atd	audio tool data 
 * int all	all or just selection?
 * int shelf	get data from shelf (or use seln)?
 */
Audio_Object
AudPanel_GetSelData(ptr_t atd, int all, int shelf)
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	Audio_Object			svshelf; /* this is really a void* */
	double				start, end;

	ap = (struct atool_panel_data *)atd;

	if (shelf) {
		/* returns ptr to shelf object */
		if (!(svshelf = AudPanel_Getshelf(ap))) {
			fprintf(stderr, 
				MGET("** error: can't get copy of shelf\n"));
			return(NULL);
		}
		/* 
		 * since seln code deref's audio object, we must
		 * reference it here.
		 */
		audio_reference(svshelf);
		return (svshelf);
	}

	/* if there's no selection, zilch ... */
	if (!all && !SegCanvas_Selection(ap->subp.segment)) {
		fprintf(stderr, MGET("** error: no selection to copy\n"));
		return (NULL);
	}

	if (all) {
		start = 0.0;
		end = AUDIO_UNKNOWN_TIME;
	} else {
		start = ap->start;
		end = ap->end;
	}

	/* Copy the selected region to the shelf */
	if (list_copy(ap->lp, start, end, &svshelf) != AUDIO_SUCCESS) {
		fprintf(stderr, MGET("** error: can't copy selection\n"));
		return (NULL);
	}

	return svshelf;
}

/*
 * Clear current audio selection.
 */
void
AudPanel_Clearselect(ptr_t atd)
	       			    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	SegCanvas_Clearselect(ap->subp.segment);
	ap->start = ap->insert;
	ap->end = ap->insert;

	AudPanel_Changestate(ap);
}

/*
 * Get selection from the selection shelf
 */
Audio_Object
AudPanel_Getshelf(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	/* get data from server shelf XXX */

	/* Return current shelf data */
	return (ap->shelf);
}

/*
 * Copy the selection to the internal, and server shelves.
 */
void
AudPanel_Copy(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	again_fcn = AudPanel_Copy;

	if (ap->tstate == Recording) {
		AudPanel_Errormessage(ap, MGET(
			"Can't Copy while Recording."));
		return;
	}

	if (SegCanvas_Selection(ap->subp.segment)) {
		/* copy selection to the shelf */
		AudPanel_Putshelf(ap, ap->start, ap->end);
	} else {
		/* if there's no selection, print an error */
		AudPanel_Errormessage(ap, MGET("No Selection to Copy."));
	}
}

/*
 * Copy the selection to a pipe (doing a drag)
 */
int
AudPanel_SendSelection(ptr_t atd, Audio_Object asel, int fd)
	       				    	/* audio tool data */
	            			     
	   				   
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	int				err;
	ap = (struct atool_panel_data *)atd;

	if (asel) {
		/* copy selection to the pipe */
		/* err = list_write_pipe(ap->lp, fd, ap->start, ap->end); */
		err = audio_write_pipe(asel, fd);
	} else {
		/* if there's no selection, print an error */
		AudPanel_Errormessage(ap, MGET("No Selection to Copy."));
		err = AUDIO_ERR_NOEFFECT;
	}

	if (err != AUDIO_SUCCESS)
	    fprintf(stderr,MGET("audio error: %s\n"), audio_errmsg(err));
	return err;
}

/*
 * Cut silent ends from current file.
 */
void
AudPanel_Deletesilentends(ptr_t atd)
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	int				err;

	ap = (struct atool_panel_data *)atd;

	if (ap->empty || ap->tstate == Unloaded)
		return;

	again_fcn = AudPanel_Deletesilentends;

	AudPanel_Stop(ap);

	err = list_trimends(ap->lp);
	switch(err) {
	      case AUDIO_SUCCESS:
		(void) modify(ap);

		/* reset pointer since it's position is meaningless */
		ap->insert = 0.0;

		/* clear selection because range is meaning less */
		AudPanel_Clearselect(ap);

		/* Update display to reflect changes */
		update_graph(ap, ap->start, ap->end);
		break;
	      case AUDIO_ERR_NOEFFECT:
		AudPanel_Errormessage(ap, 
			MGET("No silence to trim."));
		break;
	      default:
		AudPanel_Errormessage(ap, 
			MGET("Error trimming silent ends."));
		break;
	}
}

/*
 * Cut silent ends from current file.
 */
void
AudPanel_Deleteallsilence(ptr_t atd)
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	int				err;

	ap = (struct atool_panel_data *)atd;

	if (ap->empty || ap->tstate == Unloaded)
		return;

	again_fcn = AudPanel_Deleteallsilence;

	AudPanel_Stop(ap);

	err = list_trimsilence(ap->lp);
	switch(err) {
	      case AUDIO_SUCCESS:
		(void) modify(ap);

		/* reset pointer since it's position is meaningless */
		ap->insert = 0.0;

		/* clear selection because range is meaning less */
		AudPanel_Clearselect(ap);

		/* Update display to reflect changes */
		update_graph(ap, ap->start, ap->end);
		break;
	      case AUDIO_ERR_NOEFFECT:
		AudPanel_Errormessage(ap, 
			MGET("No silence to delete."));
		break;
	      default:
		AudPanel_Errormessage(ap, 
			MGET("Error deleting all silence."));
		break;
	}
}


/*
 * Delete unselected parts from current file.
 */
void
AudPanel_Deleteunselected(ptr_t atd)
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	if (ap->empty || ap->tstate == Unloaded)
		return;

	again_fcn = AudPanel_Deleteunselected;

	AudPanel_Stop(ap);

	if (!SegCanvas_Selection(ap->subp.segment)) {
		/* there's no selection, print an error */
		AudPanel_Errormessage(ap, MGET("No Selection."));
		return;
	}

#ifdef notdef
	/* copy selection to the shelf */
	AudPanel_Putshelf(ap, ap->start, ap->end);
#endif

	/* cut unselected portions from the current edit list */
	(void) list_prune(ap->lp, ap->start, ap->end);
	(void) modify(ap);

	/* reset pointer since it's position is meaningless */
	ap->insert = 0.0;

	/* clear selection because range is meaning less */
	AudPanel_Clearselect(ap);

	/* Update display to reflect changes */
	update_graph(ap, ap->start, ap->end);

	AudPanel_Changestate(ap);
}

/*
 * perform cut/delete operation
 */

void
AudPanel_Docut(ptr_t atd, int saveflag)
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	switch (ap->tstate) {
	case Recording:
		AudPanel_Errormessage(ap, MGET(
			"Can't Cut while Recording."));
		return;
	case Playing:
		/* stop activity */
		AudPanel_Stop(ap);
		break;
	case Unloaded:
	case Stopped:
		break;
	}

	if (!SegCanvas_Selection(ap->subp.segment)) {
		/* there's no selection, print an error */
		AudPanel_Errormessage(ap, MGET("No Selection to Cut."));
		return;
	}

	/* copy selection to the shelf - for Cut only */
	if (saveflag)
	    AudPanel_Putshelf(ap, ap->start, ap->end);

	/* cut selection from the current edit list */
	(void) list_replace(ap->lp, ap->start, ap->end, (Audio_Object *) NULL);
	(void) modify(ap);

	/* clear selection, and set pointer to old start of selection */
	ap->insert = ap->start;		/* gets displayed by update_graph */
	AudPanel_Clearselect(ap);

	/* Update display to reflect changes */
	update_graph(ap, ap->start, ap->end);

	AudPanel_Changestate(ap);
}

/*
 * Cut range of selection from current file.
 */
void
AudPanel_Cut(ptr_t atd)
{
	again_fcn = AudPanel_Cut;

	AudPanel_Docut(atd, TRUE);
}

/*
 * Delete range of selection from current file (like cut, don't save).
 */
void
AudPanel_Delete(ptr_t atd)
{
	again_fcn = AudPanel_Delete;

	AudPanel_Docut(atd, FALSE);
}

/*
 * Insert shelf data at insertion point, or replace current selection with
 * shelf data.
 */
void
AudPanel_Paste(ptr_t atd)
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	double				start;	/* start of selection */
	double				end;	/* end of selection */
	Audio_Object			shelf;	/* shelf data */
	double				p_secs;/* length of pasted data */

	/* 
	 * Get selection and replace it with shelf data.
	 * If there was no selection, this is an insert.
	 * If there was a selection, replace the shelf after cut and insert.
	 */
	ap = (struct atool_panel_data *)atd;

	again_fcn = AudPanel_Paste;

	switch (ap->tstate) {
	case Recording:
		AudPanel_Errormessage(ap, MGET(
			"Can't Paste while Recording."));
		return;
	case Playing:
		/* stop activity */
		AudPanel_Stop(ap);
		break;
	case Unloaded:
	case Stopped:
		break;
	}

	/* if TRUE, will get clipboard via seln svc, so just return ... */
	if (Audio_GET_CLIPBOARD(ap->panel))
		return;

	/* get data from selection shelf and ensure it doesn't go away */
	shelf = AudPanel_Getshelf(ap);
	if (shelf != NULL)
		audio_reference(shelf);

	/* If no shelf, paste is a no-op */
	if (shelf == NULL) {
		AudPanel_Errormessage(ap, MGET("Nothing to Paste."));
		return;
	}

	/* if there's no selection */
	if (!SegCanvas_Selection(ap->subp.segment)) {
		/* set insert point to current pointer position */
		start = ap->insert;
		end = start;
	} else {
		/* save selection range */
		start = ap->start;
		end = ap->end;

		AudPanel_Clearselect(ap);
	}

	(void) list_replace(ap->lp, start, end, shelf);

	p_secs = audio_getlength(shelf);

	/* set pointer position to end of pasted data */
	ap->insert = start + p_secs;

	/* Now the shelf can go away */
	if (shelf != NULL)
		audio_dereference(shelf);
	(void) modify(ap);
	ap->empty = FALSE;

	/* Update display to reflect changes */
	update_graph(ap, start, start + p_secs);

	/* XXX set selection */

	/* if tool was unloaded, paste puts it in stopped state */
	if (ap->tstate == Unloaded) {
		ap->tstate = Stopped;
	}

	AudPanel_Changestate(ap);
}

/*
 * Insert dropped data be reading AudioBuffer at insertion point, 
 * or replace current selection with data from AudioBuffer.
 *
 */
int
AudPanel_InsertFromBufferList(ptr_t atd,    	/* audio tool data */
	Audio_Object	*abuflist,		/* list 'o buf's */
	int 		nbufs,			/* # bufs to insert */
	int 		rflag,      		/* replace all? */
	int 		sflag,			/* select after insert? */
	int		pflag)			/* auto play if load? */
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	double				start;	/* start of selection */
	double				end;	/* end of selection */
	double				p_secs;	/* length of pasted data */
	Audio_Object			shelf;	/* shelf data */
	int				err;
	int				i;
	Audio_hdr			hdr;
	int				iscompressed;
	char 				msg[BUFSIZ];

	/* 
	 * Get selection and replace it with shelf data.
	 * If there was no selection, this is an insert.
	 * If there was a selection, replace the shelf after cut and insert.
	 */
	ap = (struct atool_panel_data *)atd;

	AudPanel_Stop(ap);

	if (!abuflist) {
		AudPanel_Errormessage(ap, MGET("Buffer list empty, nothing to insert?!?"));
		return(FALSE);
	}
	    
	/* if we're reloading everything, try to unload (and return
	 * if the user cancel's it)
	 */
	if (rflag) {
		if (!AudPanel_Unloadfile(ap, TRUE)) /* force unload */
		    return (FALSE);
	}

	/* if there's no selection */
	if (!SegCanvas_Selection(ap->subp.segment)) {
		/* set insert point to current pointer position */
		start = ap->insert;
		end = start;
	} else {
		/* save selection range */
		start = ap->start;
		end = ap->end;

		AudPanel_Clearselect(ap);
	}

	/*
	 * check all buffers and see if we have compressed data - so we
	 * can put up the apropriate message. also, if the first file
	 * is compressed (G721) and we're doing a load, the default will 
	 * be to save as compressed.
	 */
	
	for (i = 0, iscompressed = 0; i<nbufs; i++) {
		if (audio_getfilehdr(abuflist[i], &hdr) == AUDIO_SUCCESS &&
		    hdr.encoding == AUDIO_ENCODING_G721) {
			if ((i == 0) && rflag)
				ap->Save_compressed = TRUE;
			iscompressed = TRUE;
			break;
		}
	}
	sprintf(msg, MGET("%s%s Selection"), 
		iscompressed ? MGET("De-compressing & "): "",
		rflag ? MGET("Loading") : 
			MGET("Inserting"));
	AudPanel_Message(ap, msg);

	/* insert all the buffers back to back */
	for (p_secs = i = 0; i<nbufs; i++) {
		if (abuflist[i]) {
			audio_reference(abuflist[i]);
			(void) list_replace(ap->lp, start + p_secs, 
					    i ? (start + p_secs) : end,
					    abuflist[i]);
			p_secs += audio_getlength(abuflist[i]);

			audio_dereference(abuflist[i]);
		}
	}

	/* set pointer to end of pasted data */
	ap->insert = rflag ? 0 : (start + p_secs);

	if (!rflag)		/* don't modify if doing a load */
	    (void) modify(ap);
	ap->empty = FALSE;

	/* Update display to reflect changes */
	update_graph(ap, start, start + p_secs);

	/* set selection if this is a drop */
	if (sflag) {
		ap->start = start;
		ap->end = start + p_secs;
		SegCanvas_Setselect(ap->subp.segment, ap->start, ap->end);
	}

	/* if tool was unloaded, paste puts it in stopped state */
	if (ap->tstate == Unloaded) {
		ap->tstate = Stopped;
	}

	AudPanel_Changestate(ap);

	if (rflag && (ap->Autoplay_load || pflag)) {
		AudPanel_Play(ap);
	} else if (sflag) {
		select_proc(ap->subp.segment); /* play seln if enabled */
	}
	return(TRUE);
}

/*
 * select all audio data.
 */
void
AudPanel_Selectall(ptr_t atd)
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	if (ap->empty || (ap->tstate == Unloaded) || (ap->tstate == Recording))
		return;

	again_fcn = AudPanel_Selectall; /* set the again function */

	AudPanel_Stop(ap);

	ap->start = 0.0;
	ap->end = list_getlength(ap->lp);

	SegCanvas_Setselect(ap->subp.segment, ap->start, ap->end);

	AudPanel_Changestate(ap); /* update menus, etc. */

	select_proc(ap->subp.segment); /* play selection if enabled */
}

/*
 * Insert dropped data be reading pipe at insertion point, 
 * or replace current selection with data from pipe
 *
 * XXX - this code should be merged with the paste code!!!
 * for now keep it seperate so we can debug.
 * XXX - also, need to make newly inserted data selected if
 * this was the result of a drop.
 */
int
AudPanel_InsertFromPipe(ptr_t atd, int fd, int rflag, int sflag)
	       				    	/* audio tool data */
	   				    	/* fd of pipe to read */
	   				      	/* replace all audio? */
	   				      	/* select after insert? */
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	double				start;	/* start of selection */
	double				end;	/* end of selection */
	double				p_secs;	/* length of pasted data */
	Audio_Object			shelf;	/* shelf data */
	int				err;

	/* 
	 * Get selection and replace it with shelf data.
	 * If there was no selection, this is an insert.
	 * If there was a selection, replace the shelf after cut and insert.
	 */
	ap = (struct atool_panel_data *)atd;

	AudPanel_Stop(ap);

	/* if we're reloading everything, try to unload (and return
	 * if the user cancel's it
	 */
	if (rflag) {
		if (!AudPanel_Unloadfile(ap, TRUE)) /* force unload */
		    return (FALSE);
	}

	/* snarf data from pipe */
	err = list_read_pipe(ap->lp, fd, &shelf);

	/* bail out on errors */
	if (err) {
		fprintf(stderr,MGET("error reading pipe: %s\n"),
			audio_errmsg(err));
		return err;
	}

	/* if there's no selection */
	if (!SegCanvas_Selection(ap->subp.segment)) {
		/* set insert point to current pointer position */
		start = ap->insert;
		end = start;
	} else {
		/* save selection range */
		start = ap->start;
		end = ap->end;

		AudPanel_Clearselect(ap);
	}

	(void) list_replace(ap->lp, start, end, shelf);

	p_secs = audio_getlength(shelf);

	/* set pointer to end of pasted data */
	ap->insert = start + p_secs;

	/* dereference shelf so it gets freed */
	audio_dereference(shelf);

	(void) modify(ap);
	ap->empty = FALSE;

	/* Update display to reflect changes */
	/* XXX - is this right?!?!? */
	update_graph(ap, start, start + p_secs);

	/* set selection if this is a drop. need to consider
	 * the length of the previous selection and new length
	 * after replace.
	 */
	if (sflag) {
		ap->start = start;
		ap->end = start + p_secs;
		SegCanvas_Setselect(ap->subp.segment, ap->start, ap->end);
	}

	/* if tool was unloaded, paste puts it in stopped state */
	if (ap->tstate == Unloaded) {
		ap->tstate = Stopped;
	}

	AudPanel_Changestate(ap);

	/* XXX - broken for multi-file loads. should
	 * not really do this in here
	 */
	if (rflag && ap->Autoplay_load) {
		AudPanel_Play(ap);
	} 

	return AUDIO_SUCCESS;
}

void
AudPanel_Again(ptr_t atd)
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	if (again_fcn)
	    (*again_fcn)(ap);
}

/*
 * Called from the Audio Display Canvas while rubberbanding a selection.
 * Note:  Selection does not officially exist yet, just the image of the
 *	  selection exists in the user's mind (XXX?).
 *	  In other words, no data is saved on a shelf.
 */
rubberband_select_proc(ptr_t spd)
	                        	/* segment data handle */
{
	struct atool_panel_data		*ap;	/* audio tool panel data  */
	double				ostart;	/* old start of selection */
	double				oend;	/* old end of selection */
	double				npos;	/* new play position */

	ap = AudPanel_KEYDATA(SegCanvas_Getowner(spd));

	/* can't adjust a selection in these states */
	if ((ap->tstate == Unloaded) || (ap->tstate == Recording) || ap->empty)
		return;

	/* save old and new selection ranges */
	ostart = ap->start;
	oend = ap->end;

	/* get new play range */
	(void) SegCanvas_Getselect(spd, &(ap->start), &(ap->end));

	/* if old start equals new start we're adjusting the end of selection */
	ap->adjust_end = SECS_EQUAL(ostart, ap->start);

	/*
	 * Constrain the pointer to the selection.  If adjusting the
	 * start/left side of selection, move pointer to the start of
	 * the selection.
	 * NOTE: SegCanvas_Getinsert is used because the pointer position 
	 * is not updated for us.  So we need to get insert position and 
	 * move the pointer ourselves.
	 */
	if (!ap->adjust_end) {
		/* adjusting left/start of the selection, move pointer there */
		AudPanel_Stop(ap);
		AudPanel_Setpointer(ap, ap->start);
	} else {
		/* don't let pointer beyond end of selection */
		if (ap->end < SegCanvas_Getinsert(spd)) {
			AudPanel_Stop(ap);
			AudPanel_Setpointer(ap, ap->end);
		}

	}

	/* display size of selection */
	AudPanel_Displaysize(ap);

	/* set new range using list_playstart */
	if (ap->tstate == Playing) {
		audio_play(ap, AUDIO_UNKNOWN_TIME, ap->Play_speed);
	}
}

/*
 * Called from the Audio Display Canvas whenever a new selection is made.
 */
select_proc(ptr_t spd)
	                        	/* segment data handle */
{
	struct atool_panel_data	*ap;	/* audio tool panel data  */
	double			len;		/* length of audio */
	double			auto_st;	/* auto play start pos */
	double			auto_end;	/* auto play end pos */
	double			insert;		/* new insert pos */

	ap = AudPanel_KEYDATA(SegCanvas_Getowner(spd));

	/* can't adjust a selection in these states */
	if ((ap->tstate == Unloaded) || (ap->tstate == Recording) || ap->empty)
		return;

	/* init insert */
	insert = AUDIO_UNKNOWN_TIME;

	AudPanel_Changestate(ap);

	if ((ap->tstate != Playing) && (!ap->Autoplay_select))
		return;

	/* XXX hardwire auto edit feed back time to 1 secs */
#define	EDIT_CUE	1.0

	len = list_getlength(ap->lp);
	auto_st = ((len - ap->start) < EDIT_CUE) ? len : (ap->start + EDIT_CUE);
	auto_end = (ap->end < EDIT_CUE) ? 0.0 : (ap->end - EDIT_CUE);

	if ((ap->Autoplay_select) &&
	    (ap->adjust_end) && (auto_end < SegCanvas_Getinsert(spd))) {
		/* 
		 * if we adjusted the right side and it is somewhat close to 
		 * the pointer, assume user is trying to find exact 
		 * end of selection, help by setting insert to just before end
		 */
		insert = auto_end;
	}

	/* 
	 * if already playing, stop audio and reset pointer to posibly "better" 
	 * position. if stoppped, auto play on select is on so start
	 * play at current position
	 */
	if (ap->tstate == Playing) {
		audio_play(ap, insert, ap->Play_speed);
	} else {
		/* only set pointer if variable "insert" was modified */
		if (!SECS_EQUAL(insert, AUDIO_UNKNOWN_TIME)) {
			AudPanel_Setpointer(ap, insert); 
		}
		AudPanel_Play(ap);
	}
	return;
}

