/*static  char sccsid[] = "@(#)gettext.h 1.6 91/07/26 Copyr 1991 Sun Microsystems, Inc.";
		gettext.h */

#ifdef XGETTEXT
#define MSGFILE_ERROR     "cm.err_msgs"
#define MSGFILE_LABEL     "cm.labels"
#define MSGFILE_MESSAGE   "cm.messages"
#else
extern char *MSGFILE_ERROR;
extern char *MSGFILE_LABEL;
extern char *MSGFILE_MESSAGE;
#endif

#define EGET(s)    (char *)dgettext(MSGFILE_ERROR, s)
#define LGET(s)    (char *)dgettext(MSGFILE_LABEL, s)
#define MGET(s)    (char *)dgettext(MSGFILE_MESSAGE, s)

