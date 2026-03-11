#ident  "@(#)xv_host.c 1.2 92/08/10"

#include "ui.h"
#include "host.h"
#include "swmtool.h"

#ifdef __STDC__
static Xv_opaque HostImage(Hostlist *);
static void SetHostFooter(void);
#else
static Xv_opaque HostImage();
static void SetHostFooter();
#endif

void
#ifdef __STDC__
HostSelectMode(void)
#else
HostSelectMode()
#endif
{
	Hostlist	*hlp;
	register int i;

	xv_set(Host_HostWin->HostList,
	    PANEL_ITEM_MENU, Host_HostNonExMenu_create(
		(caddr_t)Host_HostWin, Base_BaseWin->BaseWin),
	    NULL);

	xv_set(Host_HostWin->HostMode, PANEL_VALUE, 0, NULL);
	xv_set(Host_HostWin->HostAdd, PANEL_INACTIVE, TRUE, NULL);
	xv_set(Host_HostWin->HostDel, PANEL_INACTIVE, TRUE, NULL);
	xv_set(Host_HostWin->HostChange, PANEL_INACTIVE, TRUE, NULL);
	xv_set(Host_HostWin->HostName, PANEL_INACTIVE, TRUE, NULL);
	xv_set(Host_HostWin->HostPwd, PANEL_INACTIVE, TRUE, NULL);
	xv_set(Host_HostWin->HostList, PANEL_CHOOSE_ONE, FALSE, NULL);

	/*
	 * Set selected from host structure
	 * pointed to by client data.
	 */
	for (i = 0; i < xv_get(Host_HostWin->HostList, PANEL_LIST_NROWS); i++) {
		hlp = (Hostlist *)xv_get(
		    Host_HostWin->HostList, PANEL_LIST_CLIENT_DATA, i);
		if (hlp->h_status & HOST_SELECTED)
			xv_set(Host_HostWin->HostList,
			    PANEL_LIST_SELECT, i, TRUE, NULL);
		else
			xv_set(Host_HostWin->HostList,
			    PANEL_LIST_SELECT, i, FALSE, NULL);
	}
}

void
#ifdef __STDC__
HostEditMode(void)
#else
HostEditMode()
#endif
{
	register int i;

	xv_set(Host_HostWin->HostList,
	    PANEL_ITEM_MENU, Host_HostExMenu_create(
		(caddr_t)Host_HostWin, Base_BaseWin->BaseWin),
	    NULL);

	xv_set(Host_HostWin->HostMode, PANEL_VALUE, 1, NULL);
	xv_set(Host_HostWin->HostAdd, PANEL_INACTIVE, FALSE, NULL);
	xv_set(Host_HostWin->HostDel, PANEL_INACTIVE, FALSE, NULL);
	xv_set(Host_HostWin->HostChange, PANEL_INACTIVE, FALSE, NULL);
	xv_set(Host_HostWin->HostName, PANEL_INACTIVE, FALSE, NULL);
	xv_set(Host_HostWin->HostPwd, PANEL_INACTIVE, FALSE, NULL);
	xv_set(Host_HostWin->HostPwd, PANEL_MASK_CHAR, ' ', NULL);
	xv_set(Host_HostWin->HostList, PANEL_CHOOSE_ONE, TRUE, NULL);

	xv_set(Host_HostWin->HostList,
		PANEL_LIST_INSERT_DUPLICATE, FALSE, NULL);

	for (i = 0; i < xv_get(Host_HostWin->HostList, PANEL_LIST_NROWS); i++)
		xv_set(Host_HostWin->HostList,
		    PANEL_LIST_SELECT, i, FALSE, NULL);
}

/*
 * Called to initialize the scrolling list
 * from the linked list of hosts.
 */
void
#ifdef __STDC__
GetHosts(void)
#else
GetHosts()
#endif
{
	Xv_opaque ip = Host_HostWin->HostList;
	Hostlist	*hlp, *new;
	int	rows = (int)xv_get(ip, PANEL_LIST_NROWS);
	int	edit = (int)xv_get(Host_HostWin->HostMode, PANEL_VALUE);

	if (rows)
		xv_set(ip, PANEL_LIST_DELETE_ROWS,
			0, (int)xv_get(ip, PANEL_LIST_NROWS), NULL);

	for (hlp = hostlist.h_prev; hlp != &hostlist; hlp = hlp->h_prev) {
		new = host_alloc(hlp->h_name);
		new->h_passwd = xstrdup(hlp->h_passwd);
		new->h_rootdir = xstrdup(hlp->h_rootdir);
		new->h_status = hlp->h_status;
		new->h_type = hlp->h_type;
		xv_set(ip,
		    PANEL_LIST_INSERT,		0,
		    PANEL_LIST_STRING,		0,	new->h_name,
		    PANEL_LIST_GLYPH,		0,	HostImage(new),
		    PANEL_LIST_CLIENT_DATA,	0,	new,
		    PANEL_LIST_SELECT,		0,
			!edit && new->h_status & HOST_SELECTED ? TRUE : FALSE,
		    NULL);
	}

	SetHostFooter();
}

/*
 * Called to re-initialized the linked list of
 * hosts from the contents of the scrolling list.
 */
void
#ifdef __STDC__
SetHosts(void)
#else
SetHosts()
#endif
{
	Xv_opaque ip = Host_HostWin->HostList;
	Hostlist *hlp, *new;
	Config	config;
	register int i;

	host_clear(&hostlist);

	for (i = 0; i < (int)xv_get(ip, PANEL_LIST_NROWS); i++) {
		hlp = (Hostlist *)xv_get(ip, PANEL_LIST_CLIENT_DATA, i);
		new = host_insert(&hostlist, hlp->h_name);
		new->h_passwd = xstrdup(hlp->h_passwd);
		new->h_rootdir = xstrdup(hlp->h_rootdir);
		new->h_status = hlp->h_status;
		new->h_type = hlp->h_type;
		if (hlp->h_status & HOST_SELECTED) {
			new->h_status &= ~HOST_SELECTED;
			host_select(new);
			if ((int)xv_get(
			    Host_HostWin->HostMode, PANEL_VALUE) == 0) {
				if (new->h_status & HOST_SELECTED) {
					xv_set(ip,
					    PANEL_LIST_SELECT, i, TRUE,
					    PANEL_LIST_GLYPH, i, HostImage(new),
					    NULL);
				} else
					xv_set(ip,
					    PANEL_LIST_SELECT, i, FALSE,
					    PANEL_LIST_GLYPH, i, HostImage(new),
					    NULL);
			}
			hlp->h_status = new->h_status;
			hlp->h_type = new->h_type;
		}
	}
	config_get(&config);
	config.hosts = host_string(&hostlist);
	config_set(&config);

	SetHostFooter();
}

void
#ifdef __STDC__
AddHost(void)
#else
AddHost()
#endif
{
	Host_HostWin_objects *ip = Host_HostWin;
	register int i;
	char	*name = (char *)xv_get(ip->HostName, PANEL_VALUE);
	char	*passwd = (char *)xv_get(ip->HostPwd, PANEL_VALUE);
	int	row = (int)xv_get(ip->HostList, PANEL_LIST_FIRST_SELECTED);
	Hostlist *hlp;
	
	/*
	 * Add a host with the given name to the
	 * list AFTER the selected position (or
	 * bottom, if none selected).  We don't
	 * allow anything to be inserted before
	 * the local host.
	 */
	if (row == -1)
		row = (int)xv_get(ip->HostList, PANEL_LIST_NROWS);
	else
		row += 1;	/* for APPEND */

	if (name == (char *)0 || name[0] == '\0') {
		asktoproceed(Hostscreen, gettext(
		    "First enter a host name, then press \"Add\"."));
		return;
	}

	for (i = 0; i < (int)xv_get(ip->HostList, PANEL_LIST_NROWS); i++) {
		if (strcmp((char *)
		    xv_get(ip->HostList, PANEL_LIST_STRING, i), name) == 0) {
			asktoproceed(Hostscreen, gettext(
			    "Host `%s' is already in the list.\n\
You are only allowed to move or delete it."),
				name);
			return;
		}
	}

	hlp = host_alloc(name);
	if (passwd != (char *)0 && passwd[0] != '\0')
		hlp->h_passwd = xstrdup(passwd);
	else
		hlp->h_passwd = (char *)0;
	
	check_host_info(hlp);
	
	xv_set(ip->HostList,
	    PANEL_LIST_INSERT,		row,
	    PANEL_LIST_STRING,		row,	name,
	    PANEL_LIST_GLYPH,		row,	HostImage(hlp),
	    PANEL_LIST_CLIENT_DATA,	row,	hlp,
	    PANEL_LIST_SELECT,		row,	TRUE,
	    NULL);

	SetHostFooter();
}

void
#ifdef __STDC__
DeleteHost(void)
#else
DeleteHost()
#endif
{
	Host_HostWin_objects *ip = Host_HostWin;
	int	row = (int)xv_get(ip->HostList, PANEL_LIST_FIRST_SELECTED);
	int	nrows = (int)xv_get(ip->HostList, PANEL_LIST_NROWS);
	Hostlist *hlp;
	
	if (row == -1) {
		asktoproceed(Hostscreen, gettext(
			"You have not selected a host."));
		return;
	}

	if (row == 0) {
		asktoproceed(Hostscreen, gettext(
		    "Sorry, you cannot remove the\nlocal host from the list."));
		return;
	}

	hlp = (Hostlist *)xv_get(ip->HostList, PANEL_LIST_CLIENT_DATA, row);
	host_remove(hlp);

	xv_set(ip->HostList, PANEL_LIST_DELETE, row, NULL);

	/*
	 * Just deleted a row.  If we deleted the
	 * last row and there are rows left, select
	 * the new last row.  If we deleted something
	 * other than the last row, select the new
	 * occupant of the deleted position.
	 */
	if (--nrows > 0) {
		if (row >= nrows)
			xv_set(ip->HostList,
				PANEL_LIST_SELECT, nrows - 1, TRUE, NULL);
		else
			xv_set(ip->HostList,
				PANEL_LIST_SELECT, row, TRUE, NULL);
	}
}

void
#ifdef __STDC__
ChangeHost(void)
#else
ChangeHost()
#endif
{
	Host_HostWin_objects *ip = Host_HostWin;
	register int i;
	char	*name = (char *)xv_get(ip->HostName, PANEL_VALUE);
	char	*passwd = (char *)xv_get(ip->HostPwd, PANEL_VALUE);
	int	row = (int)xv_get(ip->HostList, PANEL_LIST_FIRST_SELECTED);
	char	*entry;
	Hostlist *hlp;

	if (row == -1) {
		asktoproceed(Hostscreen, gettext(
			"To change an entry, select it from\n\
the list, enter its new name or\n\
password, then press \"Change\"."));
		return;
	}

	if (row == 0) {
		asktoproceed(Hostscreen, gettext(
		    "Sorry, you cannot change the\nentry for the local host."));
		return;
	}

	if (name == (char *)0 || name[0] == '\0' &&
	    passwd == (char *)0 && passwd[0] == '\0') {
		asktoproceed(Hostscreen, gettext(
	    "First enter a host name or\npassword, then press \"Change\"."));
		return;
	}

	for (i = 0; i < (int)xv_get(ip->HostList, PANEL_LIST_NROWS); i++) {
		entry = (char *)xv_get(ip->HostList, PANEL_LIST_STRING, i);
		if (strcmp(entry, name) == 0 && i != row) {
			asktoproceed(Hostscreen, gettext(
			    "Host `%s' is already in the list.\n\
You are only allowed to delete it."),
				name);
			return;
		}
	}

	hlp = (Hostlist *)xv_get(ip->HostList, PANEL_LIST_CLIENT_DATA, row);
	if (strcmp(hlp->h_name, name) == 0)
		xfree(hlp->h_passwd);
	else {
		host_remove(hlp);
		hlp = host_alloc(name);
	}
	if (passwd != (char *)0 && passwd[0] != '\0')
		hlp->h_passwd = xstrdup(passwd);
	else
		hlp->h_passwd = (char *)0;

	check_host_info(hlp);

	xv_set(Host_HostWin->HostList,
	    PANEL_LIST_STRING,		row,	name,
	    PANEL_LIST_GLYPH,		row,	HostImage(hlp),
	    PANEL_LIST_CLIENT_DATA,	row,	hlp,
	    NULL);

	SetHostFooter();
}

static Xv_opaque passwd_image;
static u_short passwd_bits[] = {
#include "icons/Interdit.icon"
};

static Xv_opaque up_image;
static u_short up_bits[] = {
#include "icons/Up.icon"
};

static Xv_opaque down_image;
static u_short down_bits[] = {
#include "icons/Down.icon"
};

static Xv_opaque unknown_image;
static u_short unknown_bits[] = {
#include "icons/Question.icon"
};

/*
 * Create/return host status glyph to
 * include in host list.
 */
static Xv_opaque
HostImage(host)
	Hostlist *host;
{
	Xv_opaque	*imagep;
	u_short		*bits;

	if (host->h_type == unknown || host->h_type == error) {
		imagep = &unknown_image;
		bits = unknown_bits;
	} else if ((host->h_status & HOST_UP) == 0) {
		imagep = &down_image;
		bits = down_bits;
	} else if ((host->h_status & HOST_PWDREQ) &&
	    (host->h_status & HOST_PWDOK) == 0) {
		imagep = &passwd_image;
		bits = passwd_bits;
	} else {
		imagep = &up_image;
		bits = up_bits;
	}

	if (*imagep == (Xv_opaque)0) {
		*imagep = xv_create(XV_NULL, SERVER_IMAGE,
		    SERVER_IMAGE_DEPTH, 1,
		    SERVER_IMAGE_BITS, bits,
		    XV_WIDTH, 16,
		    XV_HEIGHT, 16,
		    NULL);
	}

	return (*imagep);
}

static void
#ifdef __STDC__
SetHostFooter(void)
#else
SetHostFooter(void)
#endif
{
	Host_HostWin_objects *ip = Host_HostWin;
	char	*passwd = (char *)xv_get(ip->HostPwd, PANEL_VALUE);

	if (passwd != (char *)0 && passwd[0] != '\0')
		xv_set(ip->HostWin, FRAME_LEFT_FOOTER,
			gettext("Password field contains a value"), NULL);
	else
		xv_set(ip->HostWin, FRAME_LEFT_FOOTER,
			gettext("Password field is empty"), NULL);
}
