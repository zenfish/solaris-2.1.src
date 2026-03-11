/*
 * Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved. Sun
 * considers its source code as an unpublished, proprietary trade secret, and
 * it is available only under strict license provisions.  This copyright
 * notice is placed here only to protect Sun in the event the source is
 * deemed a published work.  Dissassembly, decompilation, or other means of
 * reducing the object code to human readable form is prohibited by the
 * license agreement under which this code is provided to the user or company
 * in possession of this copy.
 *
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the Government
 * is subject to restrictions as set forth in subparagraph (c)(1)(ii) of the
 * Rights in Technical Data and Computer Software clause at DFARS 52.227-7013
 * and in similar clauses in the FAR and NASA FAR Supplement.
 */

#ifndef lint
#ident "@(#)buildtoc.c 1.13 92/10/21"
#endif

#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "software.h"

/* TRUE and FALSE get defined so many times, */
/* let's not get in the way of other definitions. */
#if     !defined(TRUE) || ((TRUE) != 1)
#define TRUE    (1)
#endif
#if     !defined(FALSE) || ((FALSE) != 0)
#define FALSE   (0)
#endif

/*
 * generate list of dependencies this way: 
 * foreach i ( * ) echo $i >> /tmp/bleen 
 * egrep '"^[PIR] SUNW*" | "^[ ]*("' $i/install/depend >> /tmp/bleen
 * end
 * 
 * 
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
 * add SUNW_PDEPEND=<pkg.abbr>(arch)version
 * add SUNW_RDEPEND=<pkg.abbr>(arch)version
 * add SUNW_IDEPEND=<pkg.abbr>(arch)version
 */

/*
 * List of known SUNW pkgtypes
 */
struct ptype
{
    char            name[25];
    int             namelen;
    char            flag;
};

static struct ptype known_ptypes[] = {
    {"root", 4, PTYPE_ROOT},
    {"kvm", 3, PTYPE_KVM},
    {"usr", 3, PTYPE_USR},
    {"ow", 2, PTYPE_OW},
    {"", 0, '\0'}
};

/*
 * */
void            load_pkgs(Product * prod, char *dir);
void            read_pkg_depends(Modinfo * mod, char *dir, char *pfn);
void            read_pkg_info(Product * prod, Modinfo * mod, char *dir, char *pfn);
void            read_pkg_map(Modinfo * mod, char *dir, char *pfn);
static char    *get_value(char *str, char delim);

static void     order_pkgs(Product * prod);
static void     chk_pkg_order(Product * prod);
static void     chk_pkg_pre_depends(Product * prod);
static void     prnt_pkg_order(Product * prod);
static void     prnt_order(Product * prod, char *fn);
static void     prnt_toc(Product * prod, char *fn);
static void     prnt_pkg_info(FILE *fp, Modinfo *info);

static void     list_insert(Node * p, Node * q);
static void     list_append(Node * p, Node * q);
static void     list_unlink(Node * q);
static int      found(char *pkgid, Node * ante, Node *end);

static char    *get_value(char *str, char delim);

main(int argc, char **argv)
{
    int             c;
    extern char    *optarg;
    char           *topdir;
    char           *orderfile="order.out";
    char           *tocfile="toc.out";
    Product        *prod;
    int             readproducts=0;

    while ((c = getopt(argc, argv, "d:po:t:")) != EOF)
    {
	switch (c)
	{
	case 'd':
	    topdir = optarg;
	    break;
	  case 'p':
	    readproducts=1;
	    break;
	  case 'o':
	    orderfile=optarg;
	    break;
	  case 't':
	    tocfile=optarg;
	    break;
	default:
	    break;
	}
    }

    if (readproducts) {
      load_products(topdir);
      prod = get_head_product();

      load_pkgs(prod, prod->pkgdir);
    }
    else {
      prod = (Product *) xcalloc(sizeof(Product));
      set_head_product(prod);
      set_current_product(prod);
      prod->pkgdir = topdir;
      load_pkgs(prod, prod->pkgdir);
    }

    order_pkgs(prod);
    chk_pkg_order(prod);
    prnt_order(prod, orderfile);
    
    prnt_toc(prod, tocfile);
    
    exit(0);

}

void
load_pkgs(Product * prod, char *dir)
{

    DIR            *opendir(), *dp;
    struct dirent  *entry;
    Modinfo        *info;
    char            path[MAXPATHLEN];

    /*
     * make new a new hashlist for the packages
     */
    prod->packages = getlist();

    /*
     * pass in directory with packages...
     */
    if (dir && *dir)
    {

	if ((dp = opendir(dir)) == (DIR *) NULL)
	{
	    perror("");
	    return;
	}
	/*
	 * for each package, read pkg info read pkg map read pkg depends add
	 * package to list
	 */
	while ((entry = readdir(dp)) != NULL)
	{

	    (void) sprintf(path, "%s/%s/pkginfo", dir,
			   (char *) entry->d_name);
	    if ((path_is_readable(path) != 0))
	    {
		fprintf(stdout, "Doing package: %s\n", entry->d_name);

		info = (Modinfo *) xcalloc(sizeof(Modinfo));

		read_pkg_info(prod, info, dir, entry->d_name);
		read_pkg_map(info, dir, entry->d_name);
		read_pkg_depends(info, dir, entry->d_name);

		add_package(prod, info);
	    }
	}
    }
    if (dp)
	closedir(dp);

    localize_packages(prod);

}

/*
 * parses .packagetoc file for a product. populates the hashed list of
 * packages
 */
void 
read_pkg_info(Product * prod, Modinfo * info, char *dir, char *pfn)
{
    FILE           *fp;
    char            path[MAXPATHLEN];
    char            buf[BUFSIZ + 1];
    char           *str;
    int             i;

    (void) sprintf(path, "%s/%s/pkginfo", dir, pfn);

    if ((path_is_readable(path) == 0) ||
	((fp = fopen(path, "r")) == (FILE *) NULL))
    {
	die("can't open package info file: %s", path);
    }
    info->pkg_dir = xstrdup(pfn);
    info->sunw_ptype = PTYPE_USR;	/* just in case it's missing */

    while (fgets(buf, BUFSIZ, fp))
    {
	buf[strlen(buf) - 1] = '\0';

	if (buf[0] == '#' || buf[0] == '\n')
	    continue;
	else if (strncmp(buf, "PKG=", 4) == 0)
	    info->pkgid = xstrdup(get_value(buf, '='));
	else if (strncmp(buf, "DESC=", 5) == 0)
	    info->desc = xstrdup(get_value(buf, '='));
	else if (strncmp(buf, "BASEDIR=", 8) == 0)
	    info->basedir = xstrdup(get_value(buf, '='));
	else if (strncmp(buf, "CATEGORY=", 9) == 0)
	    info->category = xstrdup(get_value(buf, '='));
	else if (strncmp(buf, "NAME=", 5) == 0)
	    info->name = xstrdup(get_value(buf, '='));
	else if (strncmp(buf, "VENDOR=", 7) == 0)
	    info->vendor = xstrdup(get_value(buf, '='));
	else if (strncmp(buf, "VERSION=", 8) == 0)
	    info->version = xstrdup(get_value(buf, '='));
	else if (strncmp(buf, "PRODNAME=", 9) == 0)
	    info->prodname = xstrdup(get_value(buf, '='));
	else if (strncmp(buf, "PRODVERS=", 9) == 0)
	    info->prodvers = xstrdup(get_value(buf, '='));
	else if (strncmp(buf, "SUNW_PKGTYPE=", 12) == 0)
	{
	    str = get_value(buf, '=');
	    for (i = 0; known_ptypes[i].namelen; i++)
	    {
		if (strncmp(str, known_ptypes[i].name,
			    known_ptypes[i].namelen) == 0)
		{
		    info->sunw_ptype = known_ptypes[i].flag;
		    break;
		}
	    }
	} else if (strncmp(buf, "ARCH=", 5) == 0)
	{
	    info->arch = xstrdup(get_value(buf, '='));	/* save a copy */
	    add_arch(prod, info->arch);
	} else if (strncmp(buf, "SUNW_LOC=", 8) == 0)
	{
	    info->locale = xstrdup(get_value(buf, '='));
	    add_locale(prod, info->locale);
	} else if (strncmp(buf, "SUNW_PKGLIST=", 13) == 0)
	{
	    info->l10n_pkglist = xstrdup(get_value(buf, '='));
	}
    }

    fclose(fp);
}

void 
read_pkg_depends(Modinfo * info, char *dir, char *pfn)
{
    FILE           *fopen(), *fp = (FILE *) NULL;
    char            path[MAXPATHLEN];
    char            buf[BUFSIZ + 1];
    char           *cp, *cp1;
    int             i;
    Depend         *dpnd;

    (void) sprintf(path, "%s/%s/install/depend", dir, pfn);
    if (!path_is_readable(path))
	return;

    fp = fopen(path, "r");

    info->pdepends = info->idepends = info->rdepends = (Depend *) NULL;
    dpnd = (Depend *) NULL;

    /*
     * parse out dependency info.  keep three lists, one each for P, I, R
     * dependenecies.  Remember most recent dependency package (dpnd) since
     * we may have to deal with instance specifiers later.
     */
    while (fgets(buf, BUFSIZ, fp))
    {
	buf[strlen(buf) - 1] = '\0';

	while (buf[strlen(buf) - 1] == ' ')
	    buf[strlen(buf) - 1] = '\0';

	if (buf[0] == '#' || buf[0] == '\n')
	    continue;
        else if (buf[0] == ' ' || buf[0] == '\t') 
	  {  
	    /* instance specficiations start with white space */
	    cp = buf;
	    while (cp && *cp && (*cp == ' ' || *cp == '\t'))
	      ++cp;

	    /*
	     *  can be of the form: (arch)version
	     *                  or: version
	     *                  or: arch
	     */
	    parse_instance_spec(dpnd, cp);

	  } 
	else if (strncmp(buf, "P ", 2) == 0)
	  {
	    cp = buf;
	    cp += 2;

	    for (cp1 = cp; cp1 && *cp1; cp1++)
		if (*cp1 == ' ' || *cp1 == '\t')
		    break;

	    if (cp1 && *cp1 && (*cp1 == ' ' || *cp1 == '\t'))
		*cp1 = '\0';

	    if (info->pdepends == (Depend *) NULL)
		info->pdepends = dpnd =
		    (Depend *) xcalloc(sizeof(Depend));
	    else
	    {
		dpnd = info->pdepends;
		while (dpnd->next)
		    dpnd = dpnd->next;

		dpnd->next = (Depend *) xcalloc(sizeof(Depend));
		dpnd->next->prev = dpnd;
		dpnd = dpnd->next;
	    }
	    dpnd->next = (Depend *) NULL;
	    dpnd->pkgid = xstrdup(cp);
	} else if (strncmp(buf, "I ", 2) == 0)
	{
	    cp = buf;
	    cp += 2;

	    for (cp1 = cp; cp1 && *cp1; cp1++)
		if (*cp1 == ' ' || *cp1 == '\t')
		    break;

	    if (cp1 && *cp1 && (*cp1 == ' ' || *cp1 == '\t'))
		*cp1 = '\0';

	    if (info->idepends == (Depend *) NULL)
		info->idepends = dpnd =
		    (Depend *) xcalloc(sizeof(Depend));
	    else
	    {
		dpnd = info->pdepends;
		while (dpnd->next)
		    dpnd = dpnd->next;

		dpnd->next = (Depend *) xcalloc(sizeof(Depend));
		dpnd->next->prev = dpnd;
		dpnd = dpnd->next;
	    }
	    info->idepends->next = (Depend *) NULL;
	    info->idepends->pkgid = xstrdup(cp);
	} else if (strncmp(buf, "R ", 2) == 0)
	{
	    cp = buf;
	    cp += 2;

	    for (cp1 = cp; cp1 && *cp1; cp1++)
		if (*cp1 == ' ' || *cp1 == '\t')
		    break;

	    if (cp1 && *cp1 && (*cp1 == ' ' || *cp1 == '\t'))
		*cp1 = '\0';

	    if (info->rdepends == (Depend *) NULL)
		info->rdepends = dpnd =
		    (Depend *) xcalloc(sizeof(Depend));
	    else
	    {
		dpnd = info->pdepends;
		while (dpnd->next)
		    dpnd = dpnd->next;

		dpnd->next = (Depend *) xcalloc(sizeof(Depend));
		dpnd->next->prev = dpnd;
		dpnd = dpnd->next;
	    }
	    info->rdepends->next = (Depend *) NULL;
	    info->rdepends->pkgid = xstrdup(cp);
	}
    }
    fclose(fp);

}

static void
chk_pkg_pre_depends(Product * prod)
{
    /*
     * for each un-selected package, are there any selected packages which
     * depend on it?
     */
}

static void
chk_pkg_rev_depends(Product * prod)
{
    /*
     * for each selected package, are there any pre-requisite packages that
     * aren't selected?
     */
}

static void
chk_pkg_order(Product * prod)
{
    Node           *tmp;
    Modinfo        *info;
    Depend         *dpnd;

    /*
     * for each package, do all of the packages it depends on preceed it?
     */
    for (tmp = (Node *) prod->packages->list->next;
	 tmp != (Node *) prod->packages->list;
	 tmp = (Node *) tmp->next)
    {
	info = (Modinfo *) tmp->data;
	for (dpnd = (Depend *) info->pdepends; dpnd; dpnd = dpnd->next)
	    if (!found(dpnd->pkgid, tmp->prev, prod->packages->list))
		fprintf(stderr,
		    "Package %s depends on %s which does not preceed it.\n",
			info->pkgid, dpnd->pkgid);
    }
}

static int
found(char *pkgid, Node * ante, Node *end)
{
    Node           *tmp;
    Modinfo        *info;
    int             len = strlen(pkgid);

    for (tmp = ante; tmp != end; tmp = tmp->prev)
	if (strcmp(pkgid, ((Modinfo *) tmp->data)->pkgid) == 0)
	    return (1);

    return (0);
}

static void
prnt_order(Product * prod, char *fn)
{
    Node           *pkg;
    FILE           *fopen(), *fp;

    if ((fp = fopen(fn, "w")) == (FILE *) NULL)
	die("can't open %s for output", fn);

    for (pkg = prod->packages->list->next;
	 pkg != prod->packages->list;
	 pkg = pkg->next)

	/*
	 * Skip the CDROM package, since it isn't really delivered
	 * as part of the normal distribution
	 */
	if (strcmp(((Modinfo *) pkg->data)->pkgid, "SUNWcdrom") == 0)
	    continue;
	else
	    fprintf(fp, "%s\n", ((Modinfo *) pkg->data)->pkgid);

    fclose(fp);
}

static void
prnt_toc(Product * prod, char *fn)
{
    Node           *pkg, *instp;
    FILE           *fopen(), *fp;

    if ((fp = fopen(fn, "w")) == (FILE *) NULL)
	die("can't open %s for output", fn);

    for (pkg = prod->packages->list->next;
	 pkg != prod->packages->list;
	 pkg = pkg->next)
    {
	/*
	 * Skip the CDROM package, since it isn't really delivered as part of
	 * the normal distribution
	 */
	if (strcmp(((Modinfo *) pkg->data)->pkgid, "SUNWcdrom") == 0)
	    continue;
	else
	{
	    prnt_pkg_info(fp, (Modinfo *) pkg->data);

	    /*
	     * is this an architecture specific package?
	     * if so, dump all instances
	     */
	    if (((Modinfo *) pkg->data)->arch_specific == TRUE)
	    {
		for (instp = ((Modinfo *) pkg->data)->instances;
		     instp;
		     instp = instp->next)
		    prnt_pkg_info(fp, ((Modinfo *)instp->data));
	    }
	}

    }

    fclose(fp);
}

static void
prnt_pkg_info(FILE * fp, Modinfo * info)
{
    Depend         *dpnd;
    int             i;

    fprintf(fp, "PKG=%s\n", info->pkgid);
    fprintf(fp, "PKGDIR=%s\n", info->pkg_dir);
    fprintf(fp, "DESC=%s\n", info->desc);
    fprintf(fp, "NAME=%s\n", info->name);
    if (info->vendor)
	fprintf(fp, "VENDOR=%s\n", info->vendor);
    if (info->version)
	fprintf(fp, "VERSION=%s\n", info->version);
    if (info->prodname)
	fprintf(fp, "PRODNAME=%s\n", info->prodname);
    if (info->prodvers)
	fprintf(fp, "PRODVERS=%s\n", info->prodvers);
    fprintf(fp, "BASEDIR=%s\n", info->basedir);
    if (info->category)
	fprintf(fp, "CATEGORY=%s\n", info->category);
    fprintf(fp, "SUNW_PKGTYPE=");
    for (i = 0; known_ptypes[i].namelen; i++)
	if (info->sunw_ptype == known_ptypes[i].flag)
	{
	    fprintf(fp, "%s\n", known_ptypes[i].name);
	    break;
	}
    fprintf(fp, "ARCH=%s\n", info->arch);

    if (info->locale)
	fprintf(fp, "SUNW_LOC=%s\n", info->locale);
    if (info->l10n_pkglist)
	fprintf(fp, "SUNW_PKGLIST=%s\n",
		info->l10n_pkglist);

    /*
     * dump out dependency info, if any
     * SUNW_{P|R|I}DEPEND=pkgid[:[(arch)][version]]
     */
    for (dpnd = (Depend *) info->pdepends;
	 dpnd;
	 dpnd = dpnd->next)
	fprintf(fp, "SUNW_PDEPEND=%s%s%s%s%s%s\n", dpnd->pkgid,
		(dpnd->version || dpnd->arch) ? ":" : "",
		(dpnd->arch) ? "(" : "",
		(dpnd->arch) ? dpnd->arch : "",
		(dpnd->arch) ? ")" : "",
		(dpnd->version) ? dpnd->version : "");

    for (dpnd = (Depend *) info->rdepends;
	 dpnd;
	 dpnd = dpnd->next)
	fprintf(fp, "SUNW_RDEPEND=%s%s%s%s%s%s\n", dpnd->pkgid,
		(dpnd->version || dpnd->arch) ? ":" : "",
		(dpnd->arch) ? "(" : "",
		(dpnd->arch) ? dpnd->arch : "",
		(dpnd->arch) ? ")" : "",
		(dpnd->version) ? dpnd->version : "");

    for (dpnd = (Depend *) info->idepends;
	 dpnd;
	 dpnd = dpnd->next)
	fprintf(fp, "SUNW_IDEPEND=%s%s%s%s%s%s\n", dpnd->pkgid,
		(dpnd->version || dpnd->arch) ? ":" : "",
		(dpnd->arch) ? "(" : "",
		(dpnd->arch) ? dpnd->arch : "",
		(dpnd->arch) ? ")" : "",
		(dpnd->version) ? dpnd->version : "");

    fprintf(fp, "ROOTSIZE=%d\n",
	    info->reqd_in_root);
    fprintf(fp, "VARSIZE=%d\n",
	    info->reqd_in_var);
    fprintf(fp, "OPTSIZE=%d\n",
	    info->reqd_in_opt);
    fprintf(fp, "EXPORTSIZE=%d\n",
	    info->reqd_in_export);
    fprintf(fp, "USRSIZE=%d\n",
	    info->reqd_in_usr);
    fprintf(fp, "USROWNSIZE=%d\n",
	    info->reqd_in_usrown);
}

static
void 
order_pkgs(Product * prod)
{
    Node           *p, *q;
    Node           *srtd, *rest;

    p = q = srtd = rest = (Node *) NULL;

    srtd = prod->packages->list->next;
    rest = srtd->next;

    srtd->next = srtd->prev = prod->packages->list;

    /*
     * modified list_insertion sort...
     * 
     * if p has no dependencies, place at beginning of list.
     * 
     * else place p in list before first package dependent on it or at end.
     * 
     * If p is placed into the middle of the list, check remaining packages for
     * any the p depends on, put them before p.
     */
    while (rest != prod->packages->list)
    {
	p = rest;
	rest = rest->next;

	if (((Modinfo *) p->data)->pdepends == (Depend *) NULL)
	{			/* no dependency */
	    list_insert(p, srtd);	/* p is new head */
	    srtd = p;
	} else
	{
	    for (q = srtd; q->next != prod->packages->list; q = q->next)
		if (dependson(q, p))
		{		        /* q has 1st dep. on p */
		    list_insert(p, q);	/* put p before q */

		    if (q == srtd)	/* HACK! q is 1st srtd pkg */
		       srtd=p;		/* caused by hashed list end nodes */
		    break;
		}
		
	    if (q->next == prod->packages->list)	/* q is last pkg  */
		if (dependson(q, p))	/* is q dep. on p? */
		{
		    list_insert(p, q);	/* put p before q */
		    
		    if (q == srtd)	/* HACK! q was only srtd pkg */
		       srtd=p;		/* caused by hashed list end nodes */
		}
		else
		    list_append(p, q);	/* put p after q */
	    else
	    {
		/*
		 * search remainder for any packages p depends on
		 */
		q = q->next;
		while (q != prod->packages->list)
		    if (dependson(p, q))
		    {
			list_unlink(q);
			list_insert(q, p);	/* q before p */

			/* 
			 * if p was the head of the list, 
			 * q is now the new list head 
			 */
			if (p == srtd)
				srtd = q;

			q = p->next;
		    } else
			q = q->next;
	    }
	}
    }
    prod->packages->list->next = srtd;	/* put sorted list back */
}

static void
list_insert(Node * p, Node * q)
{
    if (q->prev)
	q->prev->next = p;

    p->prev = q->prev;
    q->prev = p;
    p->next = q;
}

static void
list_append(Node * p, Node * q)
{
    p->next = q->next;
    q->next = p;
    p->prev = q;
}

static void
list_unlink(Node * q)
{
    if (q->prev)
	q->prev->next = q->next;

    if (q->next)
	q->next->prev = q->prev;

    q->prev = q->next = (Node *) NULL;
}

int
dependson(Node * n1, Node * n2)
{
    Depend         *tmp;
    Modinfo        *info1 = (Modinfo *) n1->data, *info2 = (Modinfo *) n2->data;

    /*
     * does n1 depend on n2? is n2's name on n1's dependency list?
     */
    for (tmp = info1->pdepends; tmp; tmp = tmp->next)
	if (strcmp(tmp->pkgid, info2->pkgid) == 0)
	    return (1);

    return (0);
}


static int 
selected(char *str)
{
    return (1);
}

/*
 * parse out value from string passed in. str should be of the form:
 * "TOKENxVALUE\n" where x=delim
 * 
 * return pointer to VALUE
 */

#define GET_VALUE_ERROR_FMT gettext("get_value(): unexpected line read: %s\n")

static char    *
get_value(char *str, char delim)
{
    char           *cp, *cp1;

    if (cp = strchr(str, delim))
    {				/* TOKEN=value\n */
	cp += 1;		/* value\n       */
	cp1 = strchr(cp, '\n');
	if (cp1 && *cp1)
	    *cp1 = '\0';	/* value	 */
	for (; cp && *cp && (*cp == ' '); ++cp);	/* chop white space */

	if (cp && *cp)
	    return (cp);
	else
	    return ("");
    } else
	die(GET_VALUE_ERROR_FMT, str);
}

/* ------------------------ */

/*
 * Rote Constants
 */
int             meg = 1024 * 1024;

/*
 * File System Relative Stuff (Default Values)
 */
int             fs_frag = 1024;
int             fs_blk = 8192;

/* Determine the file system limits */

int             long_size;
int             fs_nindir;
int             direct;
int             sindir;
int             se_blks;
long long dindir;
int             de_blks;
long long tindir;

#define ROOT_INDX 0
#define ETC_INDX 1
#define EXPORT_INDX 2
#define OPT_INDX 3
#define USR_INDX 4
#define USROWN_INDX 5
#define VAR_INDX 6

#define NDIRS 7

static char    *inter_dirs[] = {
    "/", "/etc/", "/export/", "/opt/", "/usr/", "/usr/openwin/",
    "/var/"
};

static int      pkdfs[NDIRS];

typedef struct pathtab
{
    char           *name;
    int             bytes;
}               Pathtab;

static char *basedir;
static char *pkgdir;

static List    *pathlist;

/* Return Megabytes from bytes */
float
b2mb(int bytes)
{
    return ((float) (bytes / meg));
}

int how_many(int num, int blk)
{
    return ((num + (blk - 1)) / blk);
}

int blkrnd(int num, int blk)
{
    return (how_many(num, blk) * blk);
}

/* Collect stats for each directory */
int
statent(char *file, int bytes)
{

    int             frags = 0;
    int 	    i;
    char   	    path[MAXPATHLEN];
    
    if (bytes < direct)
    {
	frags = blkrnd(bytes, fs_frag);
    } else if (bytes < sindir)
    {
	frags = blkrnd(bytes, fs_blk);
	frags += fs_blk;
    } else if ((long long) bytes < dindir)
    {
	frags = blkrnd(bytes, fs_blk);
	frags += (((how_many((frags - sindir), fs_blk) / fs_nindir)
			* fs_blk) + se_blks);
    } else if ((long long) bytes < tindir)
    {
	frags = blkrnd(bytes, fs_blk);
	frags += (((how_many((frags - dindir), fs_blk) / fs_nindir / fs_nindir) * fs_blk) + se_blks);
    }
    if (*file != '/')
	sprintf(path, "%s%s%s", basedir, 
		((strlen(basedir) == 1 )&& *basedir=='/') ? "" : "/",
		file);
    else
    	strcpy(path, file);
    	
    for (i = NDIRS - 1; i >= 0; i--)
    {
	if (strncmp(inter_dirs[i], path, strlen(inter_dirs[i])) == 0)
	{

	    pkdfs[i] += frags;
	    break;
	}
    }

    doadir(path);
}

stat_each_path(Node * np)
{
    statent(np->key, ((Pathtab *) np->data)->bytes);
    return (0);
}

void 
read_pkg_map(Modinfo * info, char *dir, char *pfn)
{

    FILE           *fp;
    char            path[MAXPATHLEN];
    char            buf[BUFSIZ + 1];
    char           *str;
    int             i;
    char            dirpath[MAXPATHLEN + 1];
    char	    f0[100];
    char	    f1[100];
    char	    f2[100];
    char	    f3[100];
    char	    f4[100];
    char	    f5[100];
    char	    f6[100];
    char	    f7[100];
    char	    f8[100];
    char	    f9[100];
    char           *cp;
    struct stat     statbuf;
    int             pkgmapsize;
    long long	    intermediate;

    long_size = 4;
    fs_nindir = fs_blk / long_size;
    direct = (12 * fs_blk);
    sindir = direct + (fs_nindir * fs_blk);
    se_blks = fs_blk;
    intermediate = (long long) fs_nindir * fs_nindir * fs_blk;
    dindir = sindir + intermediate;
    de_blks = se_blks + fs_blk + (fs_nindir * fs_blk);
    intermediate = (long long) intermediate * fs_nindir;
    tindir = dindir + intermediate;
    
    pkdfs[ROOT_INDX] = pkdfs[ETC_INDX] = pkdfs[VAR_INDX] = 0;
    pkdfs[OPT_INDX] = pkdfs[EXPORT_INDX] = pkdfs[USR_INDX] = 0;
    pkdfs[USROWN_INDX] = 0;

    basedir = info->basedir;
    pkgdir = info->pkg_dir;
    
    (void) sprintf(path, "%s/%s/pkgmap", dir, pfn);

    if ((path_is_readable(path) == 0) ||
	((fp = fopen(path, "r")) == (FILE *) NULL))
    {
	die("can't open package info file: %s", path);
    }

   /*
    * stat the pkgmap file and get it's size
    */
    lstat(path, &statbuf);
    pkgmapsize=(int) statbuf.st_size;

    pathlist = getlist();

    while (fgets(buf, BUFSIZ, fp))
    {
	buf[strlen(buf) - 1] = '\0';

	if (buf[0] == '#' || buf[0] == '\n' || buf[0] == ':')
	    continue;

	sscanf(buf, "%s %s", f0, f1);

	if (*f1 == 'f' || *f1 == 'v')
	{
	    /* Regular Files or volatile files */
	    sscanf(buf, "%s %s %s %s %s %s %s %s",
		   f0, f1, f2, f3, f4, f5, f6, f7);

		statent(f3, atoi(f7));

	} else if (*f1 == 'c' ||
		   *f1 == 'b' ||
		   *f1 == 'p')
	{
	    sscanf(buf, "%s %s %s %s", f0, f1, f2, f3);

	    /* Char/Block/Pipe Special Files */
	    statent(f3, 0);
	} else if (*f1 == 'l')
	{
	    sscanf(buf, "%s %s %s %s", f0, f1, f2, f3);

	    /* #Hard links */
	    if (cp = strchr(f3, '='))
		*cp = '\0';

	    statent(f3, 0);
	} else if (*f1 == 's')
	{
	    sscanf(buf, "%s %s %s %s", f0, f1, f2, f3);

	    /* #Symbolic Links */
	    if (cp = strchr(f3, '='))
	    {
		*cp = '\0';
	    }
	    statent(f3, strlen(cp+1));

	} else if (*f1 == 'd' || *f1 == 'x')
	{
	    sscanf(buf, "%s %s %s %s", f0, f1, f2, f3);
	    /* Directories */

	    if (*f3 != '/')
		sprintf(dirpath, "%s%s%s", basedir, 
			(strlen(basedir)==1 && *basedir=='/')?"":"/", f3);
	    else
		strcpy(dirpath, f3);

	    if (dirpath[strlen(dirpath) - 1] != '/')
	    {
	      int i = strlen(dirpath);
	      dirpath[i] = '/';
	      dirpath[i+1] = '\0';
	    }
	    statent(dirpath, 0);

	} else if (*f1 == 'i')
	{
	    sscanf(buf, "%s %s %s %s", f0, f1, f2, f3);

	    /* Packaging Files */
	    if (strncmp(f2, "pkginfo", 7)==0)
	    {
		sprintf(dirpath, "%s/%s/%s", "/var/sadm/pkg", pkgdir, f2);

		statent(dirpath, atoi(f3));
	    } 
	    else
	    {
		sprintf(dirpath, "%s/%s/%s/%s", "/var/sadm/pkg", pkgdir,
			"install", f2);

		statent(dirpath, atoi(f3));
	    }
	}
    }

    fclose(fp);

    sprintf(dirpath, "/var/sadm/pkg/%s/save/", pkgdir);
    statent(dirpath, 0);
    statent("/var/sadm/install/", 0);

    /* 
     * use the size of the pkgmap file as an approxmation of the size 
     * added to the contents file
     */
    statent("/var/sadm/install/contents", pkgmapsize);

    walklist(pathlist, &stat_each_path);


    dellist(&pathlist);
	    
    info->reqd_in_root = pkdfs[ROOT_INDX] + pkdfs[ETC_INDX];
    info->reqd_in_var = pkdfs[VAR_INDX];
    info->reqd_in_opt = pkdfs[OPT_INDX] ;
    info->reqd_in_export = pkdfs[EXPORT_INDX];
    info->reqd_in_usr = pkdfs[USR_INDX];
    info->reqd_in_usrown = pkdfs[USROWN_INDX];
}

void
free_pathtab(Node * np)
{
    free((char *) np->data);
}

/*
 * Keep track of bytes used by each director
 */
static int
doadir(char *pathname)
{
    int             comp_len;
    int             isdir;
    Node           *np;
    char           path_comp[MAXPATHLEN], *comp_name;
    char           *path;

    strcpy(path_comp, pathname);

    isdir = pathname[strlen(pathname) - 1] == '/' ? 1 : 0;

    if (isdir && findnode(pathlist, pathname))
	return ;

    /* remove trailing '/' */
    if (isdir)
      path_comp[strlen(pathname) - 1] = '\0';

    while (path_comp && *path_comp)
    {
	comp_name = strrchr(path_comp, '/');

	if (comp_name == (char *) NULL)
	  break;
	else {		
	  comp_len = strlen(comp_name+1);
	  *(comp_name+1)='\0';
	}

	path = path_comp;

	if (np = findnode(pathlist, path))
	{

	    ((Pathtab *) np->data)->bytes =
		blkrnd((((Pathtab *) np->data)->bytes + comp_len + 8), 4);

	    if (isdir && !(np = findnode(pathlist, pathname)))
	    {

		/* create new node, key: pathname */
		np = getnode();
		np->delproc = &free_pathtab;

		np->data = (char *) xcalloc(sizeof(Pathtab));
		    np->key = ((Pathtab *) np->data)->name = xstrdup(pathname);
		((Pathtab *) np->data)->bytes = 24;
		addnode(pathlist, np);
	    }
	    break;
	} else			/* if ((np = findnode(pathlist, path)) ==
				 * (Node *) NULL) */
	{
	    /* create new node, key: path */
	    np = getnode();
	    np->delproc = &free_pathtab;
	    np->data = (char *) xcalloc(sizeof(Pathtab));
		np->key = ((Pathtab *) np->data)->name = xstrdup(path);
	    ((Pathtab *) np->data)->bytes = 24;
	    addnode(pathlist, np);
	}

	/* this seems odd? */
	if (np = findnode(pathlist, path))
	    ((Pathtab *) np->data)->bytes =
		blkrnd((((Pathtab *) np->data)->bytes + comp_len + 8), 4);

	/* remove trailing '/' */
	*comp_name = '\0';
    }
    if (isdir && (np = findnode(pathlist, pathname)) == (Node *) NULL)
    {
	/* create new node, key: pathname */
	np = getnode();
	np->delproc = &free_pathtab;
	np->data = (char *) xcalloc(sizeof(Pathtab));
	    np->key = ((Pathtab *) np->data)->name = xstrdup(pathname);
	((Pathtab *) np->data)->bytes = 24;
	addnode(pathlist, np);
    }

}
