#ident  "@(#)xv_admin.c 1.2 92/09/15"

#include "ui.h"
#include <ctype.h>
#include <sys/param.h>
#include "swmtool.h"

#define	NCHOICES	15		/* XXX must match GUI */

static	Xv_opaque items[NCHOICES];	/* array of panel items */
static 	Config	ui_config;		/* displayed configuration */

#ifdef __STDC__
static void GetMail(void);
static void SetMail(void);
#else
static void GetMail();
static void SetMail();
#endif

void
#ifdef __STDC__
GetAdmin(void)
#else
GetAdmin()
#endif
{
	Choice	*chp;
	register int i;

	/*
	 * Copy in program config parameters.
	 */
	config_get(&ui_config);

	for (i = 0; i < NCHOICES; i++) {
		chp = (Choice *)xv_get(items[i], PANEL_CLIENT_DATA);
		if (chp->value == -1 || chp->value >= chp->nchoice)
			chp->value = 0;
		xv_set(items[i], PANEL_VALUE, chp->value, NULL);
	}
	GetMail();
}

void
#ifdef __STDC__
SetAdmin(void)
#else
SetAdmin()
#endif
{
	Choice	*chp;
	Config	config;
	register int i;

	/*
	 * The host data is maintained by the
	 * host properties code, so we need to
	 * be careful to preserve it.  We free
	 * our old copy, then grab and duplicate
	 * the new data.
	 */
	xfree(ui_config.hosts);
	config_get(&config);
	ui_config.hosts = xstrdup(config.hosts);

	for (i = 0; i < NCHOICES; i++) {
		chp = (Choice *)xv_get(items[i], PANEL_CLIENT_DATA);
		if (chp->value == -1 || chp->value >= chp->nchoice)
			chp->value = 0;
		chp->value = (int)xv_get(items[i], PANEL_VALUE);
	}
	SetMail();
	config_set(&ui_config);
}

static void
#ifdef __STDC__
GetMail(void)
#else
GetMail()
#endif
{
	Config_ConfigWin_objects *ip = Config_ConfigWin;
	int	nrows = (int)xv_get(ip->MailList, PANEL_LIST_NROWS);
	char	*cp, *next;
	char	namebuf[256];
	register int i;

	if (nrows)
		xv_set(ip->MailList, PANEL_LIST_DELETE_ROWS, 0, nrows, NULL);
#ifdef lint
	next = namebuf;
#endif

	for (cp = ui_config.admin.mail, i = 0; *cp; cp = next) {
		while (*cp && (isspace((u_int)*cp) || *cp == ','))
			cp++;
		next = cp;
		while (*next && !isspace((u_int)*next) && *next != ',')
			next++;
		if (next != cp) {
			(void) strncpy(namebuf, cp, next - cp);
			namebuf[next - cp] = '\0';
			xv_set(ip->MailList,
			    PANEL_LIST_INSERT,	i,
			    PANEL_LIST_STRING,	i,	namebuf,
			    PANEL_LIST_SELECT,	i,	TRUE,
			    NULL);
			++i;
		}
	}
}

static void
#ifdef __STDC__
SetMail(void)
#else
SetMail()
#endif
{
	Config_ConfigWin_objects *ip = Config_ConfigWin;
	int	nrows = (int)xv_get(ip->MailList, PANEL_LIST_NROWS);
	char	mailbuf[MAXMAIL + 1], *name;
	int	used, left;
	register int i;

	mailbuf[0] = '\0';
	mailbuf[sizeof (mailbuf) - 1] = '\0';
	used = 0;
	left = sizeof (mailbuf);
	for (i = 0; i < nrows; i++) {
		name = (char *)xv_get(ip->MailList, PANEL_LIST_STRING, i);
		left -= strlen(name);
		used += strlen(name);
		if (left < 0) {
			asktoproceed(Adminscreen, gettext(
				"Maximum length of mail (%s) string\n\
would be exceeded; truncating before\nrecipient \"%s\""),
				MAXMAIL, name);
			break;
		}
		(void) strncat(mailbuf, name, left);
		mailbuf[used] = '\0';
	}
	if (used > (int)strlen(ui_config.admin.mail))
		ui_config.admin.mail = xrealloc(ui_config.admin.mail, used);
	(void) strcpy(ui_config.admin.mail, mailbuf);
}

void
#ifdef __STDC__
AddMail(void)
#else
AddMail()
#endif
{
	Config_ConfigWin_objects *ip = Config_ConfigWin;
	char	*name = (char *)xv_get(ip->MailSet, PANEL_VALUE);
	int	row = (int)xv_get(ip->MailList, PANEL_LIST_FIRST_SELECTED);
	
	/*
	 * Add a host with the given name to the
	 * list after the selected position (or
	 * bottom, if none selected).
	 */
	if (row == -1)
		row = (int)xv_get(ip->MailList, PANEL_LIST_NROWS);
	else
		row += 1;	/* for append */

	if (name == (char *)0 || name[0] == '\0') {
		asktoproceed(Adminscreen, gettext(
		    "First enter a recipient address, then press \"Add\"."));
		return;
	}

	xv_set(ip->MailList,
	    PANEL_LIST_INSERT,		row,
	    PANEL_LIST_STRING,		row,	name,
	    PANEL_LIST_SELECT,		row,	TRUE,
	    NULL);
}

void
#ifdef __STDC__
DeleteMail(void)
#else
DeleteMail()
#endif
{
	Config_ConfigWin_objects *ip = Config_ConfigWin;
	int	row = (int)xv_get(ip->MailList, PANEL_LIST_FIRST_SELECTED);
	int	nrows = (int)xv_get(ip->MailList, PANEL_LIST_NROWS);
	
	if (row == -1) {
		asktoproceed(Adminscreen, gettext(
			"You have not selected a recipient."));
		return;
	}
	xv_set(ip->MailList, PANEL_LIST_DELETE, row, NULL);

	/*
	 * Just deleted a row.  If we deleted the
	 * last row and there are rows left, select
	 * the new last row.  If we deleted something
	 * other than the last row, select the new
	 * occupant of the deleted position.
	 */
	if (--nrows > 0) {
		if (row >= nrows)
			xv_set(ip->MailList,
				PANEL_LIST_SELECT, nrows - 1, TRUE, NULL);
		else
			xv_set(ip->MailList,
				PANEL_LIST_SELECT, row, TRUE, NULL);
	}
}

void
#ifdef __STDC__
ChangeMail(void)
#else
ChangeMail()
#endif
{
	Config_ConfigWin_objects *ip = Config_ConfigWin;
	char	*name = (char *)xv_get(ip->MailSet, PANEL_VALUE);
	int	row = (int)xv_get(ip->MailList, PANEL_LIST_FIRST_SELECTED);

	if (row == -1) {
		asktoproceed(Adminscreen, gettext(
			"To change an entry, select it from\n\
the list, enter a new recipient name,\n\
then press \"Change\"."));
		return;
	}
	if (name == (char *)0 || name[0] == '\0') {
		asktoproceed(Adminscreen, gettext(
	    "First enter a recipient name, then press \"Change\"."));
		return;
	}
	xv_set(Config_ConfigWin->MailList,
	    PANEL_LIST_STRING,		row,	name,
	    NULL);
}

void
ConfigInit(config)
	Config	*config;
{
	Config_ConfigWin_objects *cw = Config_ConfigWin;
	BaseMenu_DispWin_objects *dw = BaseMenu_DispWin;
	BaseMenu_SaveWin_objects *sw = BaseMenu_SaveWin;
	Admin	*admin = &ui_config.admin;
	Choice	*chp;
	register int	i, j;

	/*
	 * Copy in program config parameters
	 */
	ui_config = *config;

	/*
	 * We are supposed to treat the strings we
	 * get as read-only, so make our own copy
	 * of the mail and host strings.
	 */
	ui_config.admin.mail = xstrdup(ui_config.admin.mail);
	ui_config.hosts = xstrdup(ui_config.hosts);

	i = 0;
	xv_set(cw->ConflictSet,	PANEL_CLIENT_DATA, &admin->conflict, NULL);
	items[i++] = cw->ConflictSet;

	xv_set(cw->InstanceSet,	PANEL_CLIENT_DATA, &admin->instance, NULL);
	items[i++] = cw->InstanceSet;

	xv_set(cw->PartialSet,	PANEL_CLIENT_DATA, &admin->partial, NULL);
	items[i++] = cw->PartialSet;

	xv_set(cw->SetuidSet,	PANEL_CLIENT_DATA, &admin->setuid, NULL);
	items[i++] = cw->SetuidSet;

	xv_set(cw->ActionSet,	PANEL_CLIENT_DATA, &admin->action, NULL);
	items[i++] = cw->ActionSet;

	xv_set(cw->IdependSet,	PANEL_CLIENT_DATA, &admin->idepend, NULL);
	items[i++] = cw->IdependSet;

	xv_set(cw->RdependSet,	PANEL_CLIENT_DATA, &admin->rdepend, NULL);
	items[i++] = cw->RdependSet;

	xv_set(cw->RunlevelSet,	PANEL_CLIENT_DATA, &admin->runlevel, NULL);
	items[i++] = cw->RunlevelSet;

	xv_set(cw->SpaceSet,	PANEL_CLIENT_DATA, &admin->space, NULL);
	items[i++] = cw->SpaceSet;

	xv_set(cw->VerboseSet,	PANEL_CLIENT_DATA, &ui_config.showcr, NULL);
	items[i++] = cw->VerboseSet;

	xv_set(cw->InteractSet, PANEL_CLIENT_DATA, &ui_config.askok, NULL);
	items[i++] = cw->InteractSet;

	/*
	 * Display parameters
	 */
	xv_set(dw->DispIconic, PANEL_CLIENT_DATA, &ui_config.gui_mode, NULL);
	items[i++] = dw->DispIconic;

	xv_set(dw->DispName, PANEL_CLIENT_DATA, &ui_config.namelen, NULL);
	items[i++] = dw->DispName;

	xv_set(dw->DispCols, PANEL_CLIENT_DATA, &ui_config.ncols, NULL);
	items[i++] = dw->DispCols;

	xv_set(dw->DispNotice, PANEL_CLIENT_DATA, &ui_config.notice, NULL);
	items[i++] = dw->DispNotice;

	for (i = 0; i < NCHOICES; i++) {
		chp = (Choice *)xv_get(items[i], PANEL_CLIENT_DATA);
		for (j = 0; j < chp->nchoice; j++) {
			chp->prompts[j] = xstrdup(gettext(chp->cprompts[j]));
			xv_set(items[i],
			    PANEL_CHOICE_STRING, j, chp->prompts[j], NULL);
		}
	}

	GetAdmin();
	ResetDisplayModes();

	xv_set(sw->SaveText, PANEL_VALUE, config_file((char *)0), NULL);
}
