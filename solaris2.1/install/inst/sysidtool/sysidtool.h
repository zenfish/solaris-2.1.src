
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

#ifndef _SYSIDTOOL_
#define	_SYSIDTOOL_

#pragma	ident	"@(#)sysidtool.h	1.28	92/06/18 SMI"

#include <sys/param.h>
#include <menu.h>
#include <form.h>
#include <locale.h>
#include "sysid_msgs.h"

#define	NETINIT		1
#define	NISINIT		2
#define	SYSINIT		3

#define TIMEHOST        "timehost"
#define NO_DOMAIN	""
#define	DISPATCHFLAG	B_TRUE
#define DEFAULT_NETMASK	"255.255.255.0"

#define	MAX_DOMAINNAME	256
#define	MAX_YEAR	4
#define	MAX_MONTH	2
#define	MAX_DAY		2
#define	MAX_HOUR	2
#define	MAX_MINUTE	2
#define	MAX_HOSTNAME	63
#define	MAX_IPADDR	15
#define	MAX_NETMASK	15
#define MAX_PASSWORD	MAXPATHLEN
#define	MAX_TZ		MAXPATHLEN
#define	MAX_TERM	256	/* is this sufficient??? */
#define ERR_ROWS	3	/* no. of error msg display rows in a form */
#define CLEAR_ERR	3	/* no. of keystrokes after which to clear err */

extern	int	top_of_form;	/* Top line of displayed form */
extern	int	left_of_form;	/* Left most column in form */
extern	int	error_row;	/* Line on which to display errors */
extern	int	clear_error;	/* Keystrokes since error was displayed */

/* The following macro displays an error message on a form */
#define DISPLAY_ERR(msg)				\
	    { int i, j;					\
	      for (i = 0; i < ERR_ROWS; i++) {		\
		move(error_row + i, 0);			\
		clrtoeol();				\
	      }						\
	      print_message(msg, error_row, 0, &j);		\
	      clear_error = 0;				\
	    }

typedef	Sysid_msgs	Sysid_msg;

typedef	struct field_desc	Field_desc;
struct field_desc {
	Sysid_msg	label;		/* tag for display text lookup */
	char		*value;		/* value entered by user */
	int		field_length;	/* maximum field display length */
	int		value_length;	/* maximum length of value */
	int		vmin;		/* minimum value */
	int		vmax;		/* maximum value */
	int		no_opts;	/* options to disable */
	int		(*validate)();	/* field validation function */
};

typedef	struct menu_desc	Menu_desc;
struct	menu_desc {
	Sysid_msg	msgid;		/* tag for display text lookup */
	char		*token;		/* internal token identifier */
};

typedef	struct confirm_data	Confirm_data;
struct	confirm_data {
	char *field_id;		/* Tag to place on field for display */
	char *value;		/* Value of field */
};



#ifdef __STDC__
extern	int	menu_show(MENU *, int, ITEM *);
extern	int	do_menu2(char *, Menu_desc *, int, int);
extern	int	do_menu(Sysid_msg, Menu_desc *, int, int);
extern	void	form_show(FORM *, int);
extern	void	do_form(Sysid_msg, Field_desc *, int, int, void (*)(FORM *));
extern	char	**format_message(char *, int);
extern	void	print_message(char *, int, int, int *);
extern	void	print_message_args(Sysid_msg, int, int *, ...);
extern	void	prompt_error(Sysid_msg, ...);
extern	void	prompt_terminal(char *);
extern	void	get_locale();
extern	void	prompt_hostname(char *);
extern	void	prompt_hostIP(char *);
extern	void	prompt_name_service(char *, int *);
extern	void	prompt_broadcast(char *, int *);
extern	void	prompt_nisservers(char *, char *);
extern	void	prompt_domain(char *);
extern	void	prompt_role(char *);
extern	int	prompt_isit_subnet(int *);
extern	int	prompt_isit_standalone(int *);
extern	void	prompt_netmask(char *);
extern	void	prompt_date(char *, char *, char *, char *, char *);
extern	int	prompt_isit_timehost();
extern	int	prompt_password(char *, char *);
extern	int	prompt_confirm(Confirm_data *, int);
extern	int	set_publickey(char *);
extern	void	prompt_timezone(char *, int *, int *);
extern	int	prompt_save_NIS(int *);
extern	void	start_curses();
extern	void	welcome();
extern	int	ws_is_cons();
extern	void	end_curses();
extern	void	goodbye();
extern	int	init_yp_aliases(char *, char *);
extern	int	init_yp_binding(char *, int, char *, char *);
extern	int	init_nis_plus(int, char *, char *);
extern	int	set_date(char *, char *, char *);
extern	int	set_rdate();
extern	int	set_domain(char *, char *);
extern	int	set_ent_bootp(char *, char *, char *);
extern	int	set_ent_ethers(char *, char *, char *, char *);
extern	int	set_ent_hosts(char *, char *, char *, char *, char *);
extern	int	get_ent_netmask(char *, char *, char *);
extern	int	set_ent_netmask(char *, char *, char *);
extern	int	set_ent_netmasks(char *, char *, char *, char *);
extern	int	set_ent_timezone(char *, char *, char *, char *);
extern	int	get_net_domainname(char *);
extern	int	get_net_ethers(char *, char *, char *);
extern	int	get_net_hostname(char *);
extern	int	set_net_hostname(char *, char *, char *);
extern	int	get_net_if_name(char *);
extern	int	set_net_ifup(char *, boolean_t);
extern	int	get_net_ipaddr(char *, char *);
extern	int	set_net_ipaddr(char *, char *);
extern	int	set_root_password(char *, char *);
extern	int	set_net_netmask(char *, char *, char *);
extern	int	get_nodename();
extern	int	get_timezone(char *, char *, char *);
extern	int	set_env_timezone(char *, char *);
extern	int	get_default_msg_width();
extern	void	set_default_msg_width(int);
extern	int	config_nsswitch(char *, char *);
extern	int	get_state(int *, int *, int *, int *, int *, int *, char *, int *);
extern	int	put_state(int, int, int, int, int, int, char *);
extern	int	autobind(char *, char *);

#else

extern	int	menu_show();
extern	int	do_menu2();
extern	int	do_menu();
extern	void	form_show();
extern	void	do_form();
extern	char	**format_message();
extern	void	print_message();
extern	void	print_message_args();
extern	void	prompt_error();
extern	void	prompt_terminal();
extern	void	get_locale();
extern	void	prompt_hostname();
extern	void	prompt_hostIP();
extern	void	prompt_name_service();
extern	void	prompt_nisservers();
extern	void	prompt_domain();
extern	void	prompt_role();
extern	int	prompt_isit_subnet();
extern	int	prompt_isit_standalone();
extern	void	prompt_netmask();
extern	void	prompt_date();
extern	int	prompt_isit_timehost();
extern	int	prompt_password();
extern	int	prompt_confirm();
extern	int	set_publickey();
extern	void	prompt_timezone();
extern	int	prompt_save_NIS();
extern	void	start_curses();
extern	void	welcome();
extern	int	ws_is_cons();
extern	void	end_curses();
extern	void	goodbye();
extern	int	init_yp_aliases();
extern	int	init_yp_binding();
extern	int	init_nis_plus();
extern	int	set_date();
extern	int	set_rdate();
extern	int	set_domain();
extern	int	set_ent_bootp();
extern	int	set_ent_ethers();
extern	int	set_ent_hosts();
extern	int	get_ent_netmask();
extern	int	set_ent_netmask();
extern	int	set_ent_netmasks();
extern	int	set_ent_timezone();
extern	int	get_net_domainname();
extern	int	get_net_ethers();
extern	int	get_net_hostname();
extern	int	get_net_if_name();
extern	int	set_net_ifup();
extern	int	get_net_ipaddr();
extern	int	set_net_netmask();
extern	int	set_net_ipaddr();
extern	int	set_root_password();
extern	int	get_nodename();
extern	int	get_timezone();
extern	int	set_env_timezone();
extern	void	get_default_msg_width();
extern	void	set_default_msg_width();
extern	int	config_nsswitch();
extern	int	get_state();
extern	int	put_state();
extern	int	autobind();

#endif /* __STDC__ */

#ifdef __STDC__
#define	TAG(m)		(SYSID_##m)
#else
#define	TAG(m)		(SYSID_/**/m)
#endif

#define	MSG(i)	dgettext(SYSID_MSGS_TEXTDOMAIN, sysid_msgs[TAG(i)-SYSID_MSGS_BASE])
#define	SMSG(i)	dgettext(SYSID_MSGS_TEXTDOMAIN, sysid_msgs[i-SYSID_MSGS_BASE])

#endif /* _SYSIDTOOL_ */
