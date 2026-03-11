/*
 *
 * 		Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 * 	(c) 1991  Sun Microsystems, Inc
 *
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <string.h>
#include <errno.h>
#include <dlfcn.h>
#include <limits.h>
#include <nsswitch.h>
#include <syslog.h>

static struct translator {
	int (*lookup)();
	char	module_name[_POSIX_PATH_MAX];
	void	*module_handle;
	struct translator	*next;
};

/* default policy is similar to SunOS 4.1 */
static struct __nsw_lookup lkp2 = { "files", {1, 1, 1, 1}, NULL, NULL};
static struct __nsw_lookup lkp1 = { "nis", {1, 1, 0, 0}, NULL, &lkp2};
static struct __nsw_switchconfig bootparams_default =
	{ 0, "bootparams", 2, &lkp1 };

static struct translator *xlate_list = NULL;
static struct __nsw_switchconfig *conf = NULL;

static struct translator *load_xlate();

bootparams_getbyname(name, linebuf, linelen)
	char *name;	/* lookup key */
	char *linebuf;	/* buffer to put the answer in */
	int linelen;	/* max # of bytes to put into linebuf */
{
	struct	translator   *xlate; /* pointer to translator list */
	char	*cur_module;
	struct	__nsw_lookup *lkp;
	int reason;
	enum	__nsw_parse_err pserr;
	int	nserr = __NSW_NOTFOUND;
#ifdef DEBUG
	char *dl;
#endif

	/* validate input */
	if ((name == (char *) 0) ||
	    (linebuf == (char *) 0) ||
	    (linelen <= 0) ||
	    (*name == '\0'))
		return (__NSW_NOTFOUND);

	if (!conf &&
	    (conf = __nsw_getconfig(__NSW_BOOTPARAMS_DB, &pserr)) == NULL)
		conf = &bootparams_default;

	for (lkp = conf->lookups; lkp; lkp = lkp->next) {
		cur_module = lkp->service_name;
		nserr = __NSW_SUCCESS;
		xlate = load_xlate(&nserr, cur_module);
		if (!xlate && __NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
		if (!xlate)
			continue;
		nserr = __NSW_SUCCESS;
		if (!(xlate->lookup))
			nserr = __NSW_UNAVAIL;
		else
			(void) (*(xlate->lookup))(&nserr, name, linebuf,
						  linelen);
#ifdef DEBUG
		dl = dlerror();
		if (dl)
			syslog(LOG_ALERT, "bootparams_getbyname: backend %s\n",
			       dl);
#endif
		if (__NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
	}
	return (nserr);
}


static struct translator *
load_xlate(nserr, module_name)
	int *nserr;
	char *module_name;
{
	struct  translator   *xlate;
	char    full_mod_name[_POSIX_PATH_MAX];
	char    *mp = full_mod_name;
	void    *mod_handle;

	for (xlate = xlate_list; xlate; xlate = xlate->next)
		if (strcmp(module_name, xlate->module_name) == 0)
			return (xlate);
	memset(mp, 0, _POSIX_PATH_MAX);
	sprintf(mp, "%s%s%s", __NSW_LIB, module_name, ".so");
	mod_handle = dlopen(mp, RTLD_LAZY);
	if (mod_handle == NULL) {
		*nserr = __NSW_UNAVAIL;
#ifdef DEBUG
		syslog(LOG_ALERT, "%s\n", dlerror());
#endif
		return (NULL);
	}
	xlate = (struct translator *) malloc (sizeof (struct translator));
	if (xlate == NULL) {
		*nserr = __NSW_UNAVAIL; /* XXX: really means something else */
		return (NULL);
	}
	xlate->next = xlate_list;
	xlate_list = xlate;
	xlate->module_handle = mod_handle;
	strcpy(xlate->module_name, module_name);
	xlate->lookup = (int (*)())dlsym(mod_handle, "_bootparams_getbyname");
	*nserr = __NSW_SUCCESS;
	return (xlate);
}
