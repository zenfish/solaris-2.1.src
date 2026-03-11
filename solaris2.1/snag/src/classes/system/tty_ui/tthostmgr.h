#ident "@(#)tthostmgr.h 1.2 91/12/09 SMI"

/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

#include <sys/param.h>
#include <menu.h>
#include <form.h>
#include <locale.h>
#include "hostid_msgs.h"

/*
 * Selections for name service
 */
#define UFS		0
#define NIS		1
#define NIS_PLUS	2
#define NS_EXIT		3

/*
 * Selections in the main window
 */
#define ACTION_ADD      0
#define ACTION_VIEW     1
#define ACTION_DELETE   2
#define ACTION_RETURN	3
#define ACTION_EXIT     4

/*
 * Selections from client type menu
 */
#define STANDALONE	0
#define DISKLESS	1
#define DATALESS	2

#define	DISKLESS_DISPLAY	"diskless"
#define	DISKFULL_DISPLAY	"standalone"
#define	DATALESS_DISPLAY	"dataless"

/*
 * Selections from remote install menu
 */
#define INSTALL_REMOTE		0
#define INSTALL_LOCAL		1

/*
 * Return values from display routines
 */
#define	RETURN_TO_MAIN	TRUE
#define	CONTINUE	FALSE

/*
 * Max values for text fields
 */
#define	MAX_DOMAINNAME	256
#define	MAX_HOSTNAME	63
#define	MAX_IPADDR	15
#define	MAX_TZ		MAXPATHLEN
#define	MAX_TERM	256	/* is this sufficient??? */
#define	MAX_SIZE	4
#define	MAX_CPU		10
#define	MAX_ARCH	10
#define	MAX_OSNAME	10
#define	MAX_OSVER	20
#define	MAX_OS_RELEASE	40
#define	MAXSTR		10

/*
 * Default values
 */
#define DEFAULT_OS_RELEASE	"sparc sun4c sunos 5.0"
#define DEFAULT_ROOTPATH	"/export/root"
#define DEFAULT_SWAPPATH	"/export/swap"
#define DEFAULT_SWAPSIZE	"24"
#define DEFAULT_COREPATH	"/export/swap"
#define DEFAULT_CORESIZE	"24"
#define DEFAULT_TERMTYPE	"sun"
#define	SUNOS		"sunos"
#define SUNOS_4X	'4'

#define INVALID_MSGID   -1

typedef	Hostid_msgs	Hostid_msg;

typedef	struct field_desc	Field_desc;
struct field_desc {
	Hostid_msg	label;		/* tag for display text lookup */
	char		*value;		/* value entered by user */
	int		field_length;	/* maximum field display length */
	int		value_length;	/* maximum length of value */
	int		vmin;		/* minimum value */
	int		vmax;		/* maximum value */
	int		no_opts;	/* options to disable */
};

typedef	struct menu_desc	Menu_desc;
struct	menu_desc {
	Hostid_msg	msgid;		/* tag for display text lookup */
	char		*token;		/* internal token identifier */
};

typedef struct info_header      Info_header;
struct  info_header     {
        int             numstr;
        Menu_desc       substrings[MAXSTR];
};

typedef	struct confirm_data	Confirm_data;
struct	confirm_data {
	char *field_id;		/* Tag to place on field for display */
	char *value;		/* Value of field */
};



#ifdef __STDC__
extern	int	menu_show(MENU *, int, int);
extern	int	do_menu2(char *, Menu_desc *, int, int);
extern	int	do_menu(Hostid_msg, Menu_desc *, int, Hostid_msg, int, Info_header);
extern	void	form_show(FORM *, int);
extern	void	do_form(Hostid_msg, Field_desc *, int, Hostid_msg, Info_header);
extern	char	**format_message(char *);
extern	void	print_message(char *, int, int *, int);
extern	void	prompt_error(Hostid_msg, int *, Hostid_msg, ...);
extern	int	prompt_confirm(Confirm_data *, int);
extern	void	start_curses();
extern	int	get_default_msg_width();
extern	void	set_default_msg_width(int);

#else

extern	int	menu_show();
extern	int	do_menu2();
extern	int	do_menu();
extern	void	form_show();
extern	void	do_form();
extern	char	**format_message();
extern	void	print_message();
extern	void	prompt_error();
extern	int	prompt_confirm();
extern	void	start_curses();
extern	void	get_default_msg_width();
extern	void	set_default_msg_width();

#endif /* __STDC__ */

#ifdef __STDC__
#define	TAG(m)		(HOSTID_##m)
#else
#define	TAG(m)		(HOSTID_/**/m)
#endif

#define	MSG(i)	dgettext(HOSTID_MSGS_TEXTDOMAIN, hostid_msgs[TAG(i)-HOSTID_MSGS_BASE])
#define	SMSG(i)	dgettext(HOSTID_MSGS_TEXTDOMAIN, hostid_msgs[i-HOSTID_MSGS_BASE])
