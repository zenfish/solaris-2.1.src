#ifndef lint
static	char sccsid[] = "@(#)cf.c 2.4 91/03/06 Copyright Sun Micro";
#endif

/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */
#include "sundiag.h"
#include <sys/time.h>
#include <xview/xview.h>
#include <xview/notice.h>

static Frame		msg_popup=NULL;

/*  confirmer package routines(forward references) */
extern	int      confirm();

static Frame    init_confirmer();
static void     yes_no_ok();

/******************************************************************************
 * Confirmer with "no" and "yes" buttons.				      *
 ******************************************************************************/
int	confirm_yes(message)
char    *message;
{
        return confirm(message, FALSE);
}
 
/******************************************************************************
 * Bring up the confirmer, and wait for user's response.		      *
 * Return: TRUE if NOTICE_BUTTON_YES; FALSE otherwise.			      *
 ******************************************************************************/
int	confirm(message, ok_only)
char    *message;
int     ok_only;
{
  int	result;

	if (tty_mode)		/* running in TTY mode */
	{
	  tty_message(message);
	  return(TRUE);
	}

	if (ok_only)	/* just acknownage it */
	  result = notice_prompt(sundiag_frame, (Event *)NULL,
		NOTICE_MESSAGE_STRINGS, message, 0,
		NOTICE_BUTTON_YES,	"OK",
		0);
	else
	  result = notice_prompt(sundiag_frame, (Event *)NULL,
		NOTICE_MESSAGE_STRINGS, message, 0,
		NOTICE_BUTTON_YES,	"Yes",
		NOTICE_BUTTON_NO,	"No",
		0);

	if (result == NOTICE_YES)
	  return(TRUE);
	else
	  return(FALSE);
}

/******************************************************************************
 * "Done" button notify procedure for sundiag's message popup.		      *
 ******************************************************************************/
static	int	*done_flag;
static	void	done_proc()
{
        (void)xv_set(msg_popup, FRAME_NO_CONFIRM, TRUE, 0);
        (void)xv_destroy_safe(msg_popup);
	*done_flag = TRUE;
	msg_popup = NULL;
}

/******************************************************************************
 * Brings up the popup with passed message in it(non-blocking mode).	      *
 * Input: msg, message to be displayed.					      *
 *	  waiting, pointer to a integer which is used as a flag to indicate   *
 *		   whether user has responded or not(== TRUE, if yes. And,    *
 *		   will be set by done_proc()).				      *
 * Output: TRUE, if successful; FALSE, if failed.			      *
 ******************************************************************************/
int	popup_info(msg, waiting)
char	*msg;
int	*waiting;
{
        Panel           panel;
        Panel_item      message_item, pr;
        int             left, top, width, height;
        Rect            *r;

	if (msg_popup != NULL)
	  return(FALSE);  /* return error(FALSE) if popup is already used */

        msg_popup = xv_create(sundiag_frame, FRAME,
			FRAME_SHOW_LABEL, FALSE,
			FRAME_DONE_PROC, done_proc,
			XV_WIDTH,	800,
			XV_HEIGHT,	200,
			0);
        panel = xv_create(msg_popup, PANEL, 0);
        message_item = xv_create(panel, PANEL_MESSAGE,
                PANEL_LABEL_STRING, msg, 0);

        (void)xv_create(panel, PANEL_BUTTON,
                XV_X, 			130, 
		XV_Y, 			35,
		PANEL_LABEL_STRING, 	"Done",
		XV_SHOW,		TRUE,
                PANEL_NOTIFY_PROC, 	done_proc,
        	0);

	window_fit(panel);
	window_fit(msg_popup);

        /* center the confirmer frame on the screen */
        r = (Rect *) xv_get(msg_popup, WIN_SCREEN_RECT);
        width = (int) xv_get(msg_popup, XV_WIDTH);
        height = (int) xv_get(msg_popup, XV_HEIGHT);
        left = (r->r_width - width) / 2;
        top = (r->r_height - height) / 2;
        if (left < 0)
                left = 0;
        if (top < 0)
                top = 0;

	done_flag = waiting;
        (void)xv_set(msg_popup, WIN_X, left, WIN_Y, top, 0);
	(void)xv_set(msg_popup, WIN_SHOW, TRUE, 0);	/* non-blocking popup */

	return(TRUE);
}
