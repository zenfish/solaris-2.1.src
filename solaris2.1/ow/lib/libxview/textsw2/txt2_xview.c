#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_xview.c 1.11 92/01/06";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */


/*
 * txt2_xview.c	-- routines to interface with xview package interface.
 */

#include <xview/notice.h>
#include <xview_private/txt2_impl.h>

Pkg_private void textsw2_notify_proc();


/*
 * this is the routine called by the xview packaging model to create the
 * textsw. it allocates the textsw package and links it into the other parts
 * of the object. the call to do the real initialization is done in the
 * following routine.
 */
/*ARGSUSED*/
Pkg_private int
txt2_xview_create(parent, textsw_public, avlist)
    Xv_Window       parent;
    Textsw          textsw_public;
    Attr_avlist     avlist;
{
    Attr_avlist	    attrs;
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_public;
    Textob         *textsw;

    /* this is the first place that the code comes in. ask the user if */
    /* there is additional debugging info needed if desired		   */

    /* Allocate Textsw private data */
    textsw = txt2_alloc(Textob);

    /* Set xview object links */
    xv_textsw->private_data = (Xv_opaque) textsw;
    textsw->public_self = (Xv_opaque) textsw_public;

    /* Set magic numbers sprinkled throughout object */
    textsw->Magic1 = TEXTSW_MAGIC_NUMBER;
    textsw->Magic2 = TEXTSW_MAGIC_NUMBER;
    textsw->Magic3 = TEXTSW_MAGIC_NUMBER;

    /* Set the default notify procs, retain in object */
    textsw->notify_proc = textsw2_notify_proc;
    textsw->view_notify_proc = textsw2_notify_proc;

    /* Parse create-only attributes */
    for (attrs = avlist; *attrs; attrs = attr_next(attrs)) {
      switch (attrs[0]) {
	case TEXTSW_IS_TTY:
	  textsw->is_tty_mode = attrs[1];
	  break;
      }
    }

    xv_set(textsw_public,
	   OPENWIN_AUTO_CLEAR, FALSE,
	   OPENWIN_ADJUST_FOR_VERTICAL_SCROLLBAR, TRUE,
	   XV_FOCUS_RANK, XV_FOCUS_PRIMARY,
	   0);

    return XV_OK;
}


Pkg_private int
txt2_xview_destroy(textsw_pub, status)
    Textsw          textsw_pub;
    Destroy_status  status;
{
    Xv_textsw      *xv_textsw = (Xv_textsw *) textsw_pub;
    Textob         *textsw = (Textob *) xv_textsw->private_data;
    int             result;

    /* catch object problems first off (magic number check) */
    txt2_check_object_integrity(textsw, "txt2_xview_destroy");

    switch (status) {
      case DESTROY_CHECKING:
	if (textsw->modified == FALSE)
	    break;

	/* determine what the user wants to do */
	result = notice_prompt(textsw->frame,
			       (Event *) 0,
			       NOTICE_MESSAGE_STRINGS,
			       "The text has been edited.",
			       " ",
			    "You may discard edits now and quit, or cancel",
		      "the request to Quit and go back and either save the",
			    "contents or store the contents as a new file.",
			       0,
			       NOTICE_BUTTON_YES, "Cancel, do NOT Quit",
			     NOTICE_BUTTON, "Discard edits, then Quit", 123,
			       0);

	if ((result == ACTION_STOP) || (result == NOTICE_YES)
	    || (result == NOTICE_FAILED))
	    return (XV_ERROR);
	else
	    txt2_perform_action(textsw, NULL, TEXT_ACTION_RESET_BUFFER);
	break;
      case DESTROY_CLEANUP:
      case DESTROY_PROCESS_DEATH:
	(void) notify_remove((Notify_client) textsw_pub);

	/* this cleans up everything local to the textsw */
	txt2_destroy_textsw(textsw);
	break;

      default:
	break;
    }

    return (XV_OK);
}
