#ident "@(#)order.c 1.1 92/07/30"

#include "hash.h"
#include "software.h"
#include <unistd.h>
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/stat.h>

/*
 * info from a depend file:
 * 
 * # This package information file defines software dependencies associated 
 * # with the pkg.  You can define three types of pkg dependencies with 
 * # this file:
 * #        P indicates a prerequisite for installation
 * #        I indicates an incompatible package
 * #        R indicates a reverse dependency 
 * # <pkg.abbr> see pkginfo(4), PKG parameter 
 * # <name> see pkginfo(4), NAME parameter 
 * # <version> see pkginfo(4), VERSION parameter
 * # <arch> see pkginfo(4), ARCH parameter 
 * # <type> <pkg.abbr> <name> 
 * #        (<arch>)<version>		<== must have white space && '('
 * #        (<arch>)<version>
 * #       ... 
 * # <type> <pkg.abbr> <name> 
 * # ...
 * 
 */

#ifdef DEBUG
static void	chk_pkg_order(Media *);
static int	found(char *, Node *, Node *);
#endif
static void	list_insert(Node *, Node *);
static void	list_append(Node *, Node *);
static void	list_unlink(Node *);
static int	dependson(Node *, Node *);
static Depend	*add_dependency(Depend **, char *);
static void	parse_instance_spec(Depend *, char *);

void 
load_depend(Module	*module,
	char	*media_dir,
	char	*prod_dir,
	char	*name)
{
	MFILE	*mp;
	char	path[MAXPATHLEN];
	char	buf[BUFSIZ];
	char	*cp, *cp1;
	Depend	*dpnd, **listp;

	(void) sprintf(path, "%s/%s/%s/install/depend",
		media_dir, prod_dir, name);

	mp = mopen(path);
	if (mp == (MFILE *)0)
		return;

	module->pdepends = module->idepends = module->rdepends = (Depend *)0;
	dpnd = (Depend *)0;

	/*
	 * parse out dependency info.  keep three lists, one each for P, I, R
	 * dependenecies.  Remember most recent dependency package (dpnd) since
	 * we may have to deal with instance specifiers later.
	 */
	while (mgets(buf, sizeof (buf), mp)) {
		if (buf[0] == '#' || buf[0] == '\n')
			continue;
		/*
		 * Strip trailing white space
		 * (including newline)
		 */
		cp = &buf[strlen(buf) - 1];
		while (cp > buf && isspace((u_char)*cp))
			*cp-- = '\0';

		if (isspace((u_char)buf[0])) {
			/*
			 * instance specficiations start
			 * with white space
			 */
			cp = buf;
			while (*cp && isspace((u_char)*cp))
				++cp;
			/*
			 *  can be of the form: (arch)version
			 *                  or: version
			 *                  or: arch
			 */
			parse_instance_spec(dpnd, cp);
		} else if (strchr("PIR", buf[0]) && buf[1] == ' ') {
			/*
			 * figure out to which list
			 * we'll be adding dependency
			 */
			switch (buf[0]) {
			case 'P':
				listp = &module->pdepends;
				break;
			case 'I':
				listp = &module->idepends;
				break;
			case 'R':
				listp = &module->rdepends;
				break;
			}
			cp = &buf[2];
			/*
			 * find beginning of package name
			 */
			while (*cp && isspace((u_char)*cp))
				cp++;
			/*
			 * find end of package name
			 */
			for (cp1 = cp; *cp1; cp1++)
				if (isspace((u_char)*cp1))
					break;
			/*
			 * terminate package name string
			 */
			if (*cp1 && isspace((u_char)*cp1))
				*cp1 = '\0';

			dpnd = add_dependency(listp, cp);
		}
	}
	mclose(mp);
}

void 
order_pkgs(Media *media)
{
	Node	*p, *q;
	Node	*srtd, *rest;
	Node	*list = media->med_hash->list;

	p = q = srtd = rest = (Node *) NULL;

	srtd = list->next;
	rest = srtd->next;

	srtd->next = srtd->prev = list;

	/*
	 * modified list_insertion sort...
	 * 
	 * if p has no dependencies, place at beginning of list.
	 * 
	 * else place p in list before first package dependent on
	 *	it or at end.
	 * 
	 * If p is placed into the middle of the list,
	 * check remaining packages for any p depends on,
	 * put them before p.
	 */
	while (rest != list) {
		p = rest;
		rest = rest->next;

		if (((Module *) p->data)->pdepends == (Depend *) NULL) {
			list_insert(p, srtd);	/* p is new head */
			srtd = p;
		} else {
			for (q = srtd; q->next != list; q = q->next) {
				if (dependson(q, p)) {
					/*
					 * q has 1st dep. on p,
					 * put p before q
					 */
					list_insert(p, q);
					/*
					 * HACK! q is 1st srtd pkg
					 * caused by hashed list
					 * end nodes
					 */
					if (q == srtd)
						srtd = p;	
					break;
				}
			}
			if (q->next == list) {
				/* q is last pkg  */
				if (dependson(q, p)) {
					/*
					 * is q dep. on p?
					 * put p before q
					 */
					list_insert(p, q);

					if (q == srtd)
						/*
						 * HACK! q was only
						 * srtd pkg caused by
						 * hashed list end nodes
						 */
						srtd = p;
				} else
					list_append(p, q); /* put p after q */
			} else {
				/*
				 * search remainder for any
				 * packages p depends on
				 */
				q = q->next;
				while (q != list) {
					if (dependson(p, q)) {
						/* q before p */
						list_unlink(q);
						list_insert(q, p);
						q = p->next;
					} else
						q = q->next;
				}
			}
		}
	}
	list->next = srtd;	/* put sorted list back */
}

#ifdef DEBUG
static void
chk_pkg_order(Media *media)
{
	Node	*tmp;
	Module	*module;
	Depend	*dpnd;

	/*
	 * for each package, do all of the packages it depends on preceed it?
	 */
	for (tmp = media->med_hash->list->next;
	    tmp !=  media->med_hash->list; tmp = tmp->next) {
		module = (Module *)tmp->data;
		for (dpnd = module->pdepends; dpnd; dpnd = dpnd->next)
			if (!found(
			    dpnd->pkgid, tmp->prev, media->med_hash->list))
				(void) fprintf(stderr,
		"Package %s depends on %s which does not preceed it.\n",
					module->short_name, dpnd->pkgid);
	}
}

void
print_order(Media *media)
{
	Node	*tmp;
	Module	*module;

	for (tmp = media->med_hash->list->next;
	    tmp !=  media->med_hash->list; tmp = tmp->next) {
		module = (Module *)tmp->data;
		if (strcmp(tmp->key, module->dir_name) == 0)
			(void) fprintf(stderr, "%s\n", module->short_name);
	}
}

static int
found(char *pkgid, Node *ante, Node *end)
{
	Node	*tmp;
	int	len = strlen(pkgid);

	for (tmp = ante; tmp != end; tmp = tmp->prev)
		if (strncmp(pkgid, ((Module *)tmp->data)->short_name, len) == 0)
			return (1);
	return (0);
}
#endif

static void
list_insert(Node *p, Node *q)
{
	if (q->prev)
		q->prev->next = p;

	p->prev = q->prev;
	q->prev = p;
	p->next = q;
}

static void
list_append(Node *p, Node *q)
{
	p->next = q->next;
	q->next = p;
	p->prev = q;
}

static void
list_unlink(Node *q)
{
	if (q->prev)
		q->prev->next = q->next;

	if (q->next)
		q->next->prev = q->prev;

	q->prev = q->next = (Node *) NULL;
}

static int
dependson(Node *n1, Node *n2)
{
	Depend	*tmp;
	Module	*mod1 = (Module *)n1->data;
	Module	*mod2 = (Module *)n2->data;

	/*
	 * does n1 depend on n2? is n2's name on n1's dependency list?
	 */
	for (tmp = mod1->pdepends; tmp; tmp = tmp->next)
		if (strcmp(tmp->pkgid, mod2->short_name) == 0)
			return (1);
	return (0);
}

static Depend *
add_dependency(Depend **listp, char *name)
{
	Depend *new, *dlp;

	new = (Depend *)xmalloc(sizeof (Depend));
	(void) memset((void *)new, 0, sizeof (Depend));
	new->next = (Depend *)0;

	if (*listp == (Depend *)0)
		*listp = new;
	else {
		dlp = *listp;
		while (dlp->next)
			dlp = dlp->next;
		dlp->next = new;
	}
	new->pkgid = xstrdup(name);
	new->version = (char *)0;
	new->arch = (char *)0;
	return (new);
}

/*
 * instance specs are of the form:
 *     (arch)version
 *     (arch)
 *     version
 *
 * NB:  This routine destroys the string pointed to by "cp"
 */
static void
parse_instance_spec(Depend *dpnd, char *cp)
{
	char *cp1, *cp2;
 
	if (*cp == '(') {
		/*
		 * arch spec
		 */
		cp1 = strrchr(cp, ')');
		cp2 = cp1 + 1;
		if (*cp2) {
			/*
			 * arch and version specs:  chop
			 * trailing ')' from arch, save it
			 * skipping leading ')'
			 */
			dpnd->version = xstrdup(cp2);
			*cp1 = '\0';
			dpnd->arch = xstrdup(cp+1);
		} else {
			/*
			 * arch only, save it
			 * minus '(' and ')'
			 */
			*cp1 = '\0';
			dpnd->arch = xstrdup(cp+1);
		}
	} else
		/*
		 * version only, save it
		 */
		dpnd->version = xstrdup(cp);
}
