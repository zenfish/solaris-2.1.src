/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)software.c 1.5 92/08/05"

#include "defs.h"
#include "ui.h"
#include "software.h"
#include "admin.h"
#include "events.h"
#include "swmtool.h"

#include <time.h>
#include <unistd.h>
#include <sys/time.h>
#include <string.h>

int	notinstalled;		/* number modules selected but not installed */
int	notremoved;		/* ditto for removal */

#ifdef __STDC__
static void doinstall(Node *);
static void doremove(Node *);
/*
 * XXX broken header files
 */
extern int select(int, fd_set *, fd_set *, fd_set *, struct timeval *);
#else
static void doinstall();
static void doremove();
#endif

/*
 * Exported names:
 *
 * install_software() is the function which actually goes off and installs
 * the selected software.
 *
 * remove_software() is the function which removes the selected software
 *
 */

static void
doinstall(tnode)
	Node	*tnode;
{
	Module	*mod = (Module *)tnode->data;

	if (mod->type == PACKAGE)
		pkg_exec(tnode);
	else {
		if (mod->type == UNBUNDLED_4X) {
			if (mod->install == (File *)0)
				asktoproceed(Termscreen, gettext(
			    "Sorry, I don't know how to install %s\n"),
					mod->full_name);
			else
#ifdef DEMO
				msg(Termscreen, 1, gettext(
				    "Executing '%s'\n"), mod->install->path);
#else
				runfile(mod->install);
#endif
		}
		post_next_pkg_event((Client_event_arg)tnode);
	}
}

static void
doremove(tnode)
	Node	*tnode;
{
	Module	*mod = (Module *)tnode->data;

	if (mod->type == PACKAGE)
		pkg_exec(tnode);
	else {
		if (mod->type == UNBUNDLED_4X)
			asktoproceed(Termscreen, gettext(
		    "Removal of 4.x unbundled software is not supported\n"));
		post_next_pkg_event((Client_event_arg)tnode);
	}
}

/*
 * install_softawre() called from the "Doit" button notify
 * handler.  This routine does some setup, generates a "media
 * found" event, and returns.  The event handler will call
 * the media found routine which will continue processing.
 */
void
#ifdef __STDC__
install_software(void)
#else
install_software()
#endif
{
	static Client_event client_event;
	char	*adminfile;
	Admin	tmpadmin;

	if (notinstalled == 0) {
		/*
		 * This should never happen, as the "Doit"
		 * button only becomes activated if there
		 * is software selected for installation.
		 */
		asktoproceed(Basescreen, gettext(
	"No software products are currently selected for installation.\n"));
		return;
	}

	if (hosts_selected == 0) {
		asktoproceed(Basescreen, gettext(
	"No hosts are currently selected for installation.\n"));
		return;
	}

	if (tty_busy() < 0)
		return;

	begin_wait(Basescreen,
		xstrdup(gettext("Installing software modules")),
		xstrdup(""));
	/*
	 * Get current admin parameters, get current
	 * admin file name and save for later, make
	 * new [temporary] admin file and install as
	 * current file.
	 */
	admin_get(&tmpadmin);
	adminfile = admin_tmp(&tmpadmin);
	(void) admin_file(adminfile);

	client_event.ce_code = INTERNAL_CLIENT_EVENT;
	client_event.ce_type = CLIENT_START_MEDIA;
	client_event.ce_arg = (Client_event_arg)avail_media;
	notify_post_event(Termscreen, (Notify_event)&client_event, NOTIFY_SAFE);
}

/*ARGSUSED*/
Notify_value
start_media_event(client, event, arg, when)
	Notify_client client;
	Notify_event event;
	Notify_arg arg;
	Notify_event_type when;
{
	static Client_event next_event;
	Client_event *this_event = (Client_event *)event;
	/*LINTED [alignement ok]*/
	Media	*m = (Media *)this_event->ce_arg;
	Media	*loaded;
	Node	*tnode;

	if (this_event->ce_type != CLIENT_START_MEDIA)
		return (NOTIFY_UNEXPECTED);

	while (m != (Media *)0) {
		order_pkgs(m);
		/*
		 * Make sure something on this media is
		 * selected for installation before we
		 * go through the mount/load process.
		 */
		tnode = m->med_hash->list->next;
		while (tnode != m->med_hash->list &&
		    (strcmp(tnode->key, ((Module *)tnode->data)->dir_name) ||
		    !ISSELECTED(((Module *)tnode->data)->status)))
			tnode = tnode->next;
		if (tnode != m->med_hash->list) {
			if (m->med_type == CDROM) {
				loaded = mount_media(m->med_type,
				    m->med_host, m->med_device,
				    m->med_dir, m->med_volume,
				    ((Module *)tnode->data)->full_name);
				if (loaded != m) {
					asktoproceed(Basescreen,
					    gettext(
"By not mounting this CD-ROM at the present\n\
time, you are electing to skip installation\n\
of the software on this disk.  This software\n\
will remain selected and you may install it\n\
later if you wish.\n"));
				} else
					break;	/* found modules */
			} else
				break;	/* found modules */
		}
		m = m->med_next;
	}

	if (m != (Media *)0) {
		next_event.ce_type = CLIENT_START_MODULE;
		next_event.ce_arg = (Client_event_arg)tnode;
	} else {
		next_event.ce_type = CLIENT_RESET;
		next_event.ce_arg = (Client_event_arg)0;
	}

	next_event.ce_code = INTERNAL_CLIENT_EVENT;
	notify_post_event(Termscreen, (Notify_event)&next_event, NOTIFY_SAFE);

	return (NOTIFY_DONE);
}

/*
 * Process START_MODULE evnets.  Such an event is generated
 * by the START_MEDIA handler once a piece of media has been
 * identified for installation/removal, and by the START_HOST
 * handler (called from  doinstall or doremove) after the
 * last host for some module has been processed.
 *
 * NB:  This routine must not be passed a client_event structure
 * pointing to the head of the module (Node *) list.  Before
 * generating a START_MODULE event, the code always ensures there
 * is a module to process, otherwise it generates START_MEDIA.
 */
/*ARGSUSED*/
Notify_value
start_module_event(client, event, arg, when)
	Notify_client	client;
	Notify_event	event;
	Notify_arg	arg;
	Notify_event_type when;
{
	static Client_event next_event;
	Client_event	*this_event = (Client_event *)event;
	/*LINTED [alignment ok]*/
	Node		*tnode = (Node *)this_event->ce_arg;
	Media		*media = ((Module *)tnode->data)->media;
	Function	mode = get_mode();

	if (this_event->ce_type != CLIENT_START_MODULE)
		return (NOTIFY_UNEXPECTED);

	/*
	 * Find the next module to be processed
	 * on this piece of media.  Skip "alias"
	 * entries and non-selected modules.
	 */
	while (tnode != media->med_hash->list &&
	    (strcmp(tnode->key, ((Module *)tnode->data)->dir_name) ||
	    !ISSELECTED(((Module *)tnode->data)->status)))
		tnode = tnode->next;

	if (tnode != media->med_hash->list) {
		if (mode == INSTALL)
			doinstall(tnode);
		else
			doremove(tnode);
	} else {
		/*
		 * Done with this piece of media.
		 * Tell notifier to find us another.
		 */
		next_event.ce_code = INTERNAL_CLIENT_EVENT;
		next_event.ce_type = CLIENT_START_MEDIA;
		next_event.ce_arg = (Client_event_arg)media->med_next;
		notify_post_event(Termscreen,
			(Notify_event)&next_event, NOTIFY_SAFE);
	}
	return (NOTIFY_DONE);
}

/*ARGSUSED*/
Notify_value
reset_event(client, event, arg, when)
	Notify_client	client;
	Notify_event	event;
	Notify_arg	arg;
	Notify_event_type when;
{
	Media	*installed;

	Client_event	*this_event = (Client_event *)event;

	if (this_event->ce_type != CLIENT_RESET)
		return (NOTIFY_UNEXPECTED);

	begin_wait(Basescreen,
		xstrdup(gettext("Re-initializing list of installed software")),
		xstrdup(gettext("0 modules")));
	/*
	 * Blow away the old installed software list
	 * (including any removal selections not yet
	 * satisfied) and re-read /var/sadm/pkg
	 */
	notremoved = 0;
	clear_installed(thishost);
	installed = load_installed(thishost);

	if (get_media() == installed) {
		/*
		 * Since modules were removed, both
		 * the category display and the module
		 * display geometry may have changed,
		 * so re-initialize them both.
		 */
		InitCategory();
		ResetModules();
	}
	DisplayModules();

	end_wait();

	(void) unlink(admin_file((char *)0));

	tty_free();

	return (NOTIFY_DONE);
}

void
#ifdef __STDC__
remove_software(void)
#else
remove_software()
#endif
{
	static Client_event client_event;
	char	*adminfile;
	Admin	tmpadmin;

	if (notremoved == 0) {
		/*
		 * This should never happen, as the "Doit"
		 * button only becomes activated if there
		 * is software selected for removal.
		 */
		asktoproceed(Basescreen, gettext(
	"No software products are currently selected for removal.\n"));
		return;
	}

	if (hosts_selected == 0) {
		asktoproceed(Basescreen, gettext(
	"No hosts are currently selected for removal.\n"));
		return;
	}

	if (tty_busy() < 0)
		return;

	begin_wait(Basescreen,
		xstrdup(gettext("Removing software modules")),
		xstrdup(""));
	/*
	 * Get current admin parameters, get current
	 * admin file name and save for later, make
	 * new [temporary] admin file and install as
	 * current file.
	 */
	admin_get(&tmpadmin);
	adminfile = admin_tmp(&tmpadmin);
	(void) admin_file(adminfile);

	client_event.ce_code = INTERNAL_CLIENT_EVENT;
	client_event.ce_type = CLIENT_START_MEDIA;
	client_event.ce_arg = (Client_event_arg)inst_media;
	notify_post_event(Termscreen, (Notify_event)&client_event, NOTIFY_SAFE);
}
