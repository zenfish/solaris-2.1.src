/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident	"@(#)admin.c 1.6 92/08/10"

#include "defs.h"
#include "hash.h"
#include "admin.h"
#include "ui.h"
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

struct symbol {
	char	*name;		/* config file keyword */
	int	admin;		/* =1 if symbol written to admin file */
	char	**value;	/* value for keyword */
};

static Config config = {	/* current configuration parameters */
	{			/* default admin parameters */
		(char *)0,		/* mail */
		"ask",			/* instance */
		"ask",			/* partial */
		"ask",			/* runlevel */
		"ask",			/* idepend */
		"ask",			/* rdepend */
		"ask",			/* space */
		"ask",			/* setuid */
		"ask",			/* action */
		"ask",			/* conflict */
		"default",		/* basedir */
	},
	"yes",			/* show copyrights */
	"yes",			/* allow interactive package commands */
	(char *)0,		/* list of spool directories */
	(char *)0,		/* remote mount point for pkg spool dir */
	"no",			/* eject CD on last close */
	(char *)0		/* target host list */
};

static Config configbuf;	/* scratch config struct */
static char configfile[MAXPATHLEN] = CONFIG_DEFAULT;
static char adminfile[MAXPATHLEN];

static struct symbol symtab[] = {
	{
		"showcr",
		0,
		&configbuf.showcr
	},
	{
		"askok",
		0,
		&configbuf.askok
	},
	{
		"spooldir",
		0,
		&configbuf.spooldirs
	},
	{
		"rmntdir",
		0,
		&configbuf.rmntdir
	},
	{
		"eject",
		0,
		&configbuf.eject
	},
	{
		"hosts",
		0,
		&configbuf.hosts
	},
	/*
	 * The following keywords are recognized
	 * by swmtool but should be ignored by
	 * this version of swm.
	 */
	{
		"gui_mode",
		0,
		0
	},
	{
		"namelen",
		0,
		0
	},
	{
		"ncols",
		0,
		0
	},
	{
		"notice",
		0,
		0
	},
	/*
	 * The following keywords are specified
	 * by the ABI for the package admin file
	 */
	{
		"mail",
		1,
		&configbuf.admin.mail
	},
	{
		"instance",
		1,
		&configbuf.admin.instance
	},
	{
		"partial",
		1,
		&configbuf.admin.partial
	},
	{
		"runlevel",
		1,
		&configbuf.admin.runlevel
	},
	{
		"idepend",
		1,
		&configbuf.admin.idepend
	},
	{
		"rdepend",
		1,
		&configbuf.admin.rdepend
	},
	{
		"space",
		1,
		&configbuf.admin.space
	},
	{
		"setuid",
		1,
		&configbuf.admin.setuid
	},
	{
		"conflict",
		1,
		&configbuf.admin.conflict
	},
	{
		"action",
		1,
		&configbuf.admin.action
	},
	{
		"basedir",
		1,
		&configbuf.admin.basedir
	},
	{
		(char *)0,
		0,
		(char **)0
	}
};

static List	*hashsym;	/* hashed list of above symbols */

#ifdef __STDC__
extern char *fpkgparam(FILE *, char *);		/* from libadm */
#else
extern char *fpkgparam();
#endif
/*
 * Initialize configuration file data structures.  The
 * main work here is to create a hashed list of all the
 * keyword structures for quick lookup.  We also initialize
 * the mail and spooldirs members of "config", because
 * they need to be dynamically allocated (they may be
 * realloc'ed later in the program).
 */
void
#ifdef __STDC__
config_init(void)
#else
config_init()
#endif
{
	register struct symbol *sym;
	Node	*tnode;
	char	*cfname;
	int	nocfile = 0;

	if (hashsym != (List *)0)
		return;

	hashsym = getlist();
	if (hashsym == (List *)0)
		die("PANIC:  cannot allocate symbol table\n");

	for (sym = symtab; sym->name != (char *)0; sym++) {
		tnode = getnode();
		if (tnode == (Node *)0)
			die("PANIC:  cannot allocate symbol table entry\n");
		tnode->key = sym->name;
		tnode->data = (void *)sym;
		(void) addnode(hashsym, tnode);
	}

	cfname = config_file((char *)0);
	if (access(cfname, R_OK) < 0) {
		cfname = ADMIN_DEFAULT;
		nocfile++;
	}

	if (config_read(cfname, &config) == 0 && !nocfile)
		config.saved = 1;
	else
		config.saved = 0;

	/*
	 * Initialize real host list from
	 * hosts listed in file
	 */
	host_init(config.hosts);

	if (config.admin.mail == (char *)0)
		config.admin.mail = xstrdup("");
	if (config.hosts == (char *)0)
		config.hosts = host_string();
	if (config.spooldirs == (char *)0)
		config.spooldirs = xstrdup(SPOOL_DEFAULT);
	if (config.rmntdir == (char *)0)
		config.rmntdir = xstrdup(RMNT_DEFAULT);
}

int
config_read(filename, conf)
	char	*filename;
	Config	*conf;
{
	struct symbol *sym;
	Node	*tnode;
	FILE	*fp;
	int	mail = 0;	/* saw mail parameter */
	char	param[1024];
	char	*value;

	configbuf = config;		/* use current values as defaults */

	if (filename == (char *)0)
		filename = config_file((char *)0);

	fp = fopen(filename, "r");
	if (fp == (FILE *)0)
		return (-1);

	param[0] = '\0';
	while (value = fpkgparam(fp, param)) {
		if (strcmp(param, "mail") == 0)
			mail = 1;
		if (value[0] == '\0') {
			param[0] = '\0';
			continue; /* same as not being set at all */
		}
		tnode = findnode(hashsym, param);
		if (tnode == (Node *)0)
			msg(1,
			    "Warning:  unknown configuration keyword <%s>\n",
				param);
		else {
			sym = tnode->data;
			if (sym->value != (char **)0)
				*sym->value = value;
		}
		param[0] = '\0';
	}
	(void) fclose(fp);

	if (!mail)
		/* if we don't assign anything to "mail" */
		configbuf.admin.mail = xstrdup(MAIL_DEFAULT);

	*conf = configbuf;
	return (0);
}

#define	EXT	".tmp"

int
config_write(filename, conf)
	char	*filename;
	Config	*conf;
{
	register struct symbol *sym;
	register char *cp;
	char	tmpfile[MAXPATHLEN];
	FILE	*fp;
	int	errs = 0;
	char	*comment = "\
#\n\
# This file is generated and maintained by the Software\n\
# Manager, swm.  You may edit this file if you wish;\n\
# however, swm will not preserve formatting changes.\n\
#\n";

	if (filename == (char *)0)
		filename = config_file((char *)0);

	(void) sprintf(tmpfile, "%.*s%s",
		MAXPATHLEN - (strlen(EXT) + 1), filename, EXT);
	fp = fopen(tmpfile, "w");
	if (fp == (FILE *)0)
		return (-1);

	if (fprintf(fp, "%s", comment) == EOF)
		errs++;

	configbuf = *conf;

	errs = 0;
	for (sym = symtab; sym->name != (char *)0; sym++) {
		/*
		 * Skip keywords we recognize but
		 * that don't pertain to us.
		 */
		if (sym->value == (char **)0)
			continue;
		if (fprintf(fp, "%s=", sym->name) == EOF)
			errs++;
		if (*sym->value != (char *)0) {
			for (cp = *sym->value; *cp != '\0'; cp++) {
				switch (*cp) {
				case '\n':
					/* escape newlines */
					if (fputs("\\\n", fp) == EOF)
						errs++;
					break;
				case '\\':
					/* escape backslashes */
					if (fputc('\\', fp) == EOF)
						errs++;
					/* FALLTHROUGH */
				default:
					/* print everything else */
					if (fputc(*cp, fp) == EOF)
						errs++;
				}
			}
		}
		if (fputc('\n', fp) == EOF)
			errs++;
	}

	if (fclose(fp) == 0 && errs == 0) {
		if (rename(tmpfile, filename) == 0) {
			conf->saved = 1;
			return (0);
		}
	}

	return (-1);	/* errors on write, close, or rename */
}

int
config_save(conf)
	Config	*conf;
{
	char	filename[MAXPATHLEN];

	(void) strcpy(filename, getfilename(configfile));
	if (filename[0] == '\0') {
		asktoproceed(
  "Attempt to save current configuration aborted:  Configuration not saved\n");
		return (-1);
	}
	if (config_write(filename, conf) < 0) {
		asktoproceed(
	    "Warning:  your configuration could not be saved to file %s:  %s\n",
			filename, strerror(errno));
		return (-1);
	}
	(void) config_file(filename);
	return (0);
}

/*
 * Set program's idea of current configuration.
 * NB:  the mail and host members point to dynamically-
 * allocated data, so we need to reallocate the old
 * data and fill it in with the new data.  Because
 * of this, only the program's copy of the configuration
 * structure should be considered writable.
 */
void
config_set(uconf)
	Config	*uconf;
{
	char	*mptr = config.admin.mail;
	char	*hptr = config.hosts;

	config = *uconf;

	config.admin.mail = (char *)
		xrealloc(mptr, strlen(uconf->admin.mail) + 1);
	(void) strcpy(config.admin.mail, uconf->admin.mail);

	config.hosts = (char *)
		xrealloc(hptr, strlen(uconf->hosts) + 1);
	(void) strcpy(config.hosts, uconf->hosts);
}

/*
 * Get program's idea of current configuration.
 * NB:  the mail and host members point to dynamically-
 * allocated data, so we need to reallocate the old
 * data and fill it in with the new data.  Because
 * of this, only the program's copy of the configuration
 * structure should be considered writable.
 */
void
config_get(uconf)
	Config	*uconf;
{
	*uconf = config;
}

char *
#ifdef __STDC__
get_spooldir(void)
#else
get_spooldir()
#endif
{
	return (config.spooldirs);
}

char *
#ifdef __STDC__
get_rmntdir(void)
#else
get_rmntdir()
#endif
{
	return (config.rmntdir);
}

int
#ifdef __STDC__
get_interactive(void)
#else
get_interactive()
#endif
{
	return (strcmp("yes", config.askok) == 0 ? 1 : 0);
}

int
#ifdef __STDC__
get_showcr(void)
#else
get_showcr()
#endif
{
	return (strcmp("yes", config.showcr) == 0 ? 1 : 0);
}

/*
 * Get/set name of current configuration file.
 * Set if argument is non-null, get if null.
 * Returns name of current filename.
 */
char *
config_file(filename)
	char	*filename;
{
	if (filename != (char *)0)
		(void) strcpy(configfile, filename);
	return (configfile);
}

/*
 * The package admin file is a subset of the configuration
 * file.  These routines that manipulate admin files are
 * used to create admin files for pkgadd and pkgrm.
 */
/*
 * Store configuration data in specified or current
 * admin file.  2nd argument controls whether file
 * to be written is configuration or admin file.
 */
int
admin_write(filename, uadmin)
	char	*filename;
	Admin	*uadmin;
{
	register struct symbol *sym;
	FILE	*fp;

	if (filename == (char *)0)
		return (-1);

	fp = fopen(filename, "w");
	if (fp == (FILE *)0)
		return (-1);

	if (uadmin == (Admin *)0)
		/* use current program values */
		configbuf.admin = config.admin;
	else
		/* copy in user's values */
		configbuf.admin = *uadmin;

	for (sym = symtab; sym->name != (char *)0; sym++) {
		if (sym->value == (char **)0 || sym->admin == 0)
			continue;
		(void) fprintf(fp, "%s=%s\n",
		    sym->name, *(char **)sym->value);
	}
	(void) fclose(fp);
	return (0);
}

/*
 * Set program's idea of current admin values
 */
void
admin_set(uadmin)
	Admin	*uadmin;
{
	Config	conf;

	(void) memset((void *)&conf, 0, sizeof (conf));
	config_get(&conf);
	conf.admin = *uadmin;
	config_set(&conf);
}

/*
 * Get program's idea of current admin values
 */
void
admin_get(uadmin)
	Admin	*uadmin;
{
	Config	conf;

	(void) memset((void *)&conf, 0, sizeof (conf));
	config_get(&conf);
	*uadmin = conf.admin;
}

/*
 * Get/set name of current admin file.  This
 * is used during pkgadd/pkgrm.  Set if argument
 * is non-null, get if null.  Returns name of
 * current filename.
 */
char *
admin_file(filename)
	char	*filename;
{
	if (filename != (char *)0)
		(void) strcpy(adminfile, filename);
	return (adminfile);
}

/*
 * Make a temporary admin file containing
 * the specified parameters
 */
char *
admin_tmp(parms)
	Admin	*parms;
{
	static char tmpname[] = "/tmp/swmXXXXXX";

	(void) mktemp(tmpname);
	if (tmpname[0] == '\0')
		return ((char *)0);

	if (admin_write(tmpname, parms) < 0)
		return ((char *)0);

	return (tmpname);
}
