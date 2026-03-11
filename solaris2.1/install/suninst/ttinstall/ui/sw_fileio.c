/*
 * Copyright (c) 1991 Sun Microsystems, Inc. All Rights Reserved. Sun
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
#ident "@(#)sw_fileio.c 1.13 92/08/24"
#endif

#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <sys/param.h>

#include "install.h"
#include "environ.h"
#include "software.h"

/*
 * exported functions
 */
void            load_modules(void);
void            load_products(char *dir);
void           *xcalloc(int size);
char           *xstrdup(char *str);
char           *get_clustertoc_path(void);
char           *get_packagetoc_path(void);
char           *get_orderfile_path(void);
int             dump_metaclst_defs(char *ifn);

/*
 * local function definitions
 */
static Module  *
load_subclusters(FILE * fp, char *buf, int parent,
		 Product * prod);
static void     load_clusters(Product * prod, char *cfn);
static void     load_packages(Product * prod, char *pfn);
static void     write_package(Product * prod, Modinfo * info);
static char    *get_value(char *str, char delim);
static int      dump_package(Node * np);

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
 * load all products names from the 'cdtoc' file. 
 * populate the linked list of products 
 * set the head product pointer
 * set the current product pointer
 */
void
load_products(char *dir)
{
    FILE           *fopen(), *fp = (FILE *) NULL;

    Product        *curprod, *hdprod = (Product *) NULL;
    char            path[MAXPATHLEN];
    char            buf[BUFSIZ + 1];

    curprod = hdprod = (Product *) NULL;

    /*
     * find CD table of contents, 
     * directory to search in is over-rideable (-d flag); 
     * `dir' is the place to look
     */
    if (dir && *dir)
    {
	sprintf(path, "%s/%s", dir, CD_TOC_NAME);

	if ((path_is_readable(path) == 0) ||
	    ((fp = fopen(path, "r")) == (FILE *) NULL))
	{
	    fprintf(stderr, "can't find %s in specified directory: %s.\n",
		    CD_TOC_NAME, path);
	    fprintf(stderr, "defaulting to %s/%s\n", PACKAGE_ROOT_DIR,
		    CD_TOC_NAME);
	}
    }
    /*
     * Product dir not over-ridden (or failed) try default place
     */
    if (fp == (FILE *) NULL)
    {
	sprintf(path, "%s/%s", PACKAGE_ROOT_DIR, CD_TOC_NAME);
	if ((path_is_readable(path) == 0) ||
	    ((fp = fopen(path, "r")) == (FILE *) NULL))
	    die("can't open CDROM table of contents file, %s", path);
	dir = PACKAGE_ROOT_DIR;
    }
    /*
     * parse out Product Name, Version, and package directory
     * 
     * PRODNAME, PRODVERS, PRODDIR
     */

    while (fgets(buf, BUFSIZ, fp))
    {
	buf[strlen(buf) - 1] = '\0';

	if (buf[0] == '#' || buf[0] == '\n')
	    continue;
	else if (strncmp(buf, "PRODNAME=", 9) == 0)
	{
	    if (curprod == (Product *) NULL)
		hdprod = curprod = (Product *) xcalloc(sizeof(Product));
	    else
	    {
		curprod->next = (Product *) xcalloc(sizeof(Product));
		curprod = curprod->next;
	    }

	    curprod->name = xstrdup(get_value(buf, '='));
	} else if (strncmp(buf, "PRODVERS=", 9) == 0)
	    curprod->version = xstrdup(get_value(buf, '='));
	else if (strncmp(buf, "PRODDIR=", 8) == 0)
	{
	  char *cp = get_value(buf, '=');

	  /* relative or absolute path ? */
	    if (*cp=='/')
	      curprod->pkgdir = xstrdup(cp);
	    else {
	      sprintf(path, "%s/%s", dir, cp);
	      curprod->pkgdir = xstrdup(path);
	    }
	}
    }
    fclose(fp);

    /*
     * for now, just force the first product to be the 'current product'
     */
    set_head_product(hdprod);
    set_current_product(get_head_product());

}

char *
get_clustertoc_path(void)
{
    static char     cluster_toc[MAXPATHLEN];
    Product        *prod = get_current_product();

    sprintf(cluster_toc, "%s/locale/%s/%s", prod->pkgdir, get_current_locale(),
	    CLUSTER_TOC_NAME);

    /*
     * make sure this file is readable, if it isn't, return path to
     * the default .clustertoc (.../locale/C/.clustertoc)
     */
    if (path_is_readable(cluster_toc) == 0)
    {
        sprintf(cluster_toc, "%s/locale/%s/%s", prod->pkgdir, 
        		get_default_locale(), CLUSTER_TOC_NAME);
    }

    return (cluster_toc);
}

char *
get_packagetoc_path(void)
{
    static char     package_toc[MAXPATHLEN];
    Product        *prod = get_current_product();

    sprintf(package_toc, "%s/locale/%s/%s", prod->pkgdir, get_current_locale(),
	    PACKAGE_TOC_NAME);
    /*
     * make sure this file is readable, if it isn't, return path to
     * the default .packagetoc (.../locale/C/.packagetoc)
     */
    if (path_is_readable(package_toc) == 0)
    {
        sprintf(package_toc, "%s/locale/%s/%s", prod->pkgdir, 
        		get_default_locale(), PACKAGE_TOC_NAME);
    }

    return (package_toc);
}

char *
get_orderfile_path(void)
{
    static char     order_file[MAXPATHLEN];
    Product        *prod = get_current_product();

    sprintf(order_file, "%s/%s", prod->pkgdir, ORDER_FILE_NAME);

    return (order_file);
}

/*
 * load software module hierarchy
 */
void
load_modules(void)
{
    char           *pkgfile, *clstrfile, *orderfile;
    Product        *prod = get_current_product();
    Module         *curmeta, *curclst;


    pkgfile = get_packagetoc_path();
    clstrfile = get_clustertoc_path();
    orderfile = get_orderfile_path();

    load_packages(prod, pkgfile);
    load_clusters(prod, clstrfile);

    /*
     * HACK! need to mark all submodules of the SUNWCreq metacluster as
     * REQUIRED
     */
    for (curmeta = prod->modules; curmeta; curmeta = curmeta->next)
    {
	if (strcoll(curmeta->info->pkgid, REQD_METACLUSTER) == 0)
	{
	    curmeta->info->mclass = REQUIRED;
	    mark_required(curmeta->sub);
	}
    }

    /*
     * set inital status on all clusters based on their contents
     */
    for (curclst = prod->modules->all; curclst; curclst = curclst->next)
	curclst->info->status = cluster_status(curclst);

    /*
     * sort packages into proper order for the interface file.
     */
    sort_packages(prod, orderfile);

    /*
     * Sort locale strings
     */
    sort_locales(prod);

    /*
     * make EndUser default metacluster, calculate space used for it
     */
    mark_metacluster(ENDUSER_METACLUSTER, SELECTED);
    update_space();

}

/*
 * parses .packagetoc file for a product. populates the hashed list of
 * packages
 */
static void
load_packages(Product * prod, char *pfn)
{

    FILE           *fp;
    char            buf[BUFSIZ + 1];
    Modinfo        *info = (Modinfo *) NULL;
    Depend         *tdpnd = (Depend *) NULL;
    char           *str, *cp;
    int             i;
    int             l10n = FALSE;

    if ((fp = fopen(pfn, "r")) == (FILE *) NULL)
    {
	die("can't open package file: %s", pfn);
    }
    /*
     * make new a new hashlist for the packages
     */
    prod->packages = getlist();

    while (fgets(buf, BUFSIZ, fp))
    {
	buf[strlen(buf) - 1] = '\0';

	if (buf[0] == '#' || buf[0] == '\n')
	    continue;
	else if (strncmp(buf, "PKG=", 4) == 0)
	{
	    /*
	     * put current Modinfo structure into list
	     */
	    if (info != (Modinfo *) NULL)
		add_package(prod, info);

	    /* make new Modinfo structure */
	    info = (Modinfo *) xcalloc(sizeof(Modinfo));
	    info->pkgid = xstrdup(get_value(buf, '='));

	} else if (strncmp(buf, "DESC=", 5) == 0)
	    info->desc = xstrdup(get_value(buf, '='));
	else if (strncmp(buf, "BASEDIR=", 8) == 0)
	    info->basedir = xstrdup(get_value(buf, '='));
	else if (strncmp(buf, "CATEGORY=", 9) == 0)
	    info->category = xstrdup(get_value(buf, '='));
	else if (strncmp(buf, "PKGDIR=", 7) == 0)
	    info->pkg_dir = xstrdup(get_value(buf, '='));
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
		info->sunw_ptype = PTYPE_USR;	/* missing */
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
	    l10n = TRUE;
	    info->l10n_pkglist = xstrdup(get_value(buf, '='));
	}
	else if (strncmp(buf, "SUNW_PDEPEND=", 13) == 0)
	  {
	    tdpnd=xcalloc(sizeof(Depend));
	    
	    str=get_value(buf, '=');
	    /* 
	     * need to parse instances out...
	     */
	    if (cp = strchr(str, ':')) {
	    	parse_instance_spec(tdpnd, cp+1);
		*cp='\0';
	      }
	    	    
	    tdpnd->pkgid=xstrdup(str);

	    if (info->pdepends != (Depend *) NULL)
	      {
		tdpnd->next = info->pdepends;
		info->pdepends->prev = tdpnd;
	      }
		info->pdepends = tdpnd;
	  }
	else if (strncmp(buf, "SUNW_IDEPEND=", 13) == 0)
	  {
	    tdpnd=xcalloc(sizeof(Depend));

	    str=get_value(buf, '=');
	    /* 
	     * need to parse instances out...
	     */
	    if (cp = strchr(str, ':')) {
	    	parse_instance_spec(tdpnd, cp+1);
		*cp='\0';              /* pitch the instance spec */
	      }

	    tdpnd->pkgid=xstrdup(str);

	    if (info->idepends != (Depend *) NULL)
	      {
		tdpnd->next = info->idepends;
		info->idepends->prev = tdpnd;
	      }
		info->idepends = tdpnd;
	  }
	else if (strncmp(buf, "SUNW_RDEPEND=", 13) == 0)
	  {
	    tdpnd=xcalloc(sizeof(Depend));

	    str=get_value(buf, '=');
	    /* 
	     * need to parse instances out...
	     */
	    if (cp = strchr(str, ':')) {
	    	parse_instance_spec(tdpnd, cp+1);
		*cp='\0';              /* pitch the instance spec */
	      }
	    	    
	    tdpnd->pkgid=xstrdup(str);

	    if (info->rdepends != (Depend *) NULL)
	      {
		tdpnd->next = info->rdepends;
		info->rdepends->prev = tdpnd;
	      }
		info->rdepends = tdpnd;
	  }

	else if (strncmp(buf, "ROOTSIZE=", 9) == 0)
	    info->reqd_in_root = (int) atoi(get_value(buf, '='));
	else if (strncmp(buf, "VARSIZE=", 8) == 0)
	    info->reqd_in_var = (int) atoi(get_value(buf, '='));
	else if (strncmp(buf, "OPTSIZE=", 8) == 0)
	    info->reqd_in_opt = (int) atoi(get_value(buf, '='));
	else if (strncmp(buf, "EXPORTSIZE=", 11) == 0)
	    info->reqd_in_export = (int) atoi(get_value(buf, '='));
	else if (strncmp(buf, "USRSIZE=", 8) == 0)
	    info->reqd_in_usr = (int) atoi(get_value(buf, '='));
	else if (strncmp(buf, "USROWNSIZE=", 11) == 0)
	    info->reqd_in_usrown = (int) atoi(get_value(buf, '='));
    }

    /* put last Modinfo structure into list */
    if (info != (Modinfo *) NULL)
	add_package(prod, info);

    if (l10n)
	localize_packages(prod);

    fclose(fp);
}

	
/*
 * load in all clusters and top-level clusters (Meta-clusters). Require all
 * clusters to be defined before any meta-clusters. If this condition is not
 * met, the parsing and construction of the software hierarchy will fail
 * ungracefully.
 * 
 */
static void
load_clusters(Product * prod, char *cfn)
{
    FILE           *fp;
    char            buf[BUFSIZ + 1];
    Node           *np;
    Modinfo        *info;
    Module         *hdclst, *curclst,	/* ptrs to regular clusters */
                   *hdmeta, *curmeta;	/* ptrs to meta-clusters */

    hdclst = curclst = hdmeta = curmeta = (Module *) NULL;

    if ((fp = fopen(cfn, "r")) == (FILE *) NULL)
    {
	die("can't open cluster file: %s", cfn);
    }
    /*
     * make new a new hashlist for the clusters
     */
    prod->clusters = getlist();

    while (fgets(buf, BUFSIZ, fp))
    {
	buf[strlen(buf) - 1] = '\0';

	if (buf[0] == '#' || buf[0] == '\n')
	    continue;
	else if (!strncmp(buf, "CLUSTER=", 8))
	{
	    if (curclst)
	    {
		curclst->next = (Module *) xcalloc(sizeof(Module));
		curclst = curclst->next;
	    } else
		hdclst = curclst = (Module *) xcalloc(sizeof(Module));

	    curclst->next = (Module *) NULL;
	    curclst->type = CLUSTER;
	    info = (Modinfo *) xcalloc(sizeof(Modinfo));
	    curclst->info = info;
	    info->pkgid = xstrdup(get_value(buf, '='));

	    while (fgets(buf, BUFSIZ, fp))
	    {
		buf[strlen(buf) - 1] = '\0';

		if (buf[0] == '#' || buf[0] == '\n')
		    continue;
		else if (strncmp(buf, "NAME=", 5) == 0)
		    info->name = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "DESC=", 5) == 0)
		    info->desc = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "VENDOR=", 7) == 0)
		    info->vendor = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "VERSION=", 8) == 0)
		    info->version = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "SUNW_CSRMEMBER", 14) == 0)
		{
		    curclst->sub = load_subclusters(fp, buf, CLUSTER, prod);
		    curclst->sub = sort_modules(curclst->sub);

		    /*
		     * save cluster for later lookup since a cluster may be a
		     * subcluster of several clusters
		     */
		    np = getnode();
		    np->key = info->pkgid;	/* make modID key */
		    np->data = (char *) curclst;
		    addnode(prod->clusters, np);

		    break;
		}
	    }
	} else if (!strncmp(buf, "METACLUSTER=", 12))
	{
	    if (curmeta)
	    {
		curmeta->next = (Module *) xcalloc(sizeof(Module));
		curmeta = curmeta->next;
	    } else
		hdmeta = curmeta = (Module *) xcalloc(sizeof(Module));

	    curmeta->next = (Module *) NULL;
	    curmeta->type = METACLUSTER;
	    info = (Modinfo *) xcalloc(sizeof(Modinfo));
	    curmeta->info = info;
	    info->pkgid = xstrdup(get_value(buf, '='));

	    while (fgets(buf, BUFSIZ, fp))
	    {
		buf[strlen(buf) - 1] = '\0';

		if (buf[0] == '#' || buf[0] == '\n')
		    continue;
		else if (strncmp(buf, "NAME=", 5) == 0)
		    info->name = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "DESC=", 5) == 0)
		    info->desc = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "VENDOR=", 7) == 0)
		    info->vendor = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "VERSION=", 8) == 0)
		    info->version = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "SUNW_CSRMEMBER", 14) == 0)
		{
		    /*
		     * get meta-cluster's list of subclusters and packages
		     */
		    curmeta->sub = load_subclusters(fp, buf, METACLUSTER, prod);
		    break;
		}
	    }
	} else
	    die("unexpected entry in %s: %s", cfn, buf);
    }
    fclose(fp);

    promote_packages(prod->packages, curclst);

    /*
     * Set each meta-cluster's `all' field to point at the first cluster.
     * This gives each meta-cluster access to the entire hierarchy.
     */
    hdmeta->all = sort_modules(hdclst);
    for (curmeta = hdmeta; curmeta; curmeta = curmeta->next)
	curmeta->all = (Module *) hdmeta->all;

    /*
     * put module hierarchy into product structure
     */
    prod->modules = hdmeta;
}

#define SUBCLUSTER_UNKNOWN_STR_FMT gettext("%s (read_subclusters()): unexpected string:\n\t%s\n")
#define SUBCLUSTER_BAD_ID_FMT gettext("%s (read_subclusters()): can't find: %s\n")

/*
 * read subclusters into a list of modules. first subcluster is passed in in
 * `buf'. if parent module is a CLUSTER, mark subs as `selected' so we know
 * which ones are included in CLUSTERS
 */
static Module  *
load_subclusters(FILE * fp, char *buf, int parent,
		 Product * prod)
{
    Modinfo        *info;
    Module         *head, *current, *mod;
    Node           *np;

    current = head = (Module *) NULL;

    do
    {

	if (strncmp(buf, "END", 3) == 0)
	    break;
	else if (strncmp(buf, "SUNW_CSRMEMBER", 14) == 0)
	{
	    if (current)
	    {
		current->next = (Module *) xcalloc(sizeof(Module));
		current = current->next;
	    } else
		head = current = (Module *) xcalloc(sizeof(Module));

	    /*
	     * get pkg/clstr from the appropriate hashed list
	     */
	    if (np = findnode(prod->packages, get_value(buf, '=')))
	    {
		info = (Modinfo *) np->data;
		current->info = info;
		current->type = PACKAGE;

		/*
		 * HACK reading a cluster definition, mark any packages...
		 */
		if (parent == CLUSTER)
		    info->status = SELECTED;

	    } else if (np = findnode(prod->clusters, get_value(buf, '=')))
	    {
		mod = (Module *) np->data;
		current->type = CLUSTER;
		current->info = (Modinfo *) mod->info;
		current->sub = (Module *) mod->sub;

	    } else
		die(SUBCLUSTER_BAD_ID_FMT, get_progname(), buf);
	} else
	    die(SUBCLUSTER_UNKNOWN_STR_FMT, get_progname(), buf);

	if (fgets(buf, BUFSIZ, fp))
	    buf[strlen(buf) - 1] = '\0';

    } while (1);

    if (current)
	current->next = (Module *) NULL;

    return (head);
}

/*
 * ---------------- Stuff for dumping out the interface file -------------
 */

/*
 * interface file file descriptor... make global so that the function passed
 * into walklist() can write into the file...
 */
FILE           *iffp;

int
dump_metaclst_defs(char *ifn)
{
    FILE           *fp, *fopen();
    Module         *meta;
    Product        *prod = get_current_product();
    
    if ((iffp = fopen(ifn, "w")) == (FILE *) NULL)
    {
	die("Can't open interface file for output: %s", ifn);
    }
    /*
     * dump currently selected packages...
     */
    fprintf(iffp, "Currently selected packages...\n");
    walklist(prod->packages, dump_package);
    fprintf(iffp, "\n");

    /*
     * start product section.
     */
    fprintf(iffp, "Product Name: %s\tVersion: %s\n\n",
	    prod->name, prod->version);

    for (meta=get_mod_hier(); meta; meta=meta->next)
    {
        fprintf(iffp, "\n\nMetaCluster Name: %s\nVersion: %s\n\n",
	    meta->info->name, meta->info->version);

    	mark_metacluster(meta->info->pkgid, SELECTED);
    	
	/*
	 * walk list of packages dumping them as necessary...
         */
	walklist(prod->packages, dump_package);
	
    	mark_metacluster(meta->info->pkgid, UNSELECTED);
    }

    fclose(iffp);
    return (1);

}

/*
 * for each selected package, write the interface file information
 */
static void
write_package(Product * prod, Modinfo * info)
{
    fprintf(iffp, "%-15s%-15s%-10s%s\n", info->pkgid, info->pkg_dir,
    					 info->version, info->name);
}

static int
dump_package(Node * np)
{
    Arch           *ap;		/* scratch arch pointer */
    Node           *tnp;	/* scratch node pointer */
    Product        *prod = get_current_product();
    int             machinetype = get_machinetype();
    char           *my_arch = get_default_arch();
    
#define		n_data	((Modinfo *) np->data)
#define		t_data	((Modinfo *) tnp->data)

    /*
     * dump selected packages or those that are required.
     */
    if (n_data->refcnt || n_data->mclass == REQUIRED)
	write_package(prod, n_data);

    /*
     * figure out if we need to do any other architecture specific files.
     * 
     * only worry about this if we're a server and the package is architecture
     * specific.
     */
    if (machinetype == SERVER && n_data->arch_specific)
    {
	for (ap = prod->arches; ap; ap = ap->next)
	{
	    /*
	     * if we have other selected architectures,
	     */
	    if (ap->selected && strcmp(ap->arch, my_arch))
	    {
		/*
		 * and a package for those specific architectures exists on
		 * our instance list (architecture specific instances) then
		 * also dump that package.
		 */
		for (tnp = n_data->instances; tnp; tnp = tnp->next)
		    if ((strcmp(t_data->pkgid, n_data->pkgid) == 0) &&
			(strcmp(t_data->arch, ap->arch) == 0))
			write_package(prod, t_data);
	    }
	}
    }
    return (0);

#undef 	n_data
#undef 	t_data
}

#define XCALLOC_ERROR_FMT gettext("%s: can't malloc memory...")

void           *
xcalloc(int size)
{
    void           *tmp;

    if ((tmp = (void *) malloc(size)) != NULL)
    {
	memset(tmp, '\0', size);
	return (tmp);
    } else
	die(XCALLOC_ERROR_FMT, get_progname());
}

char           *
xstrdup(char *str)
{
    char           *cp;

    if (str != (char *) NULL)
    {
	cp = (char *) xcalloc(strlen(str) + 1);
	(void) strcpy(cp, str);
    } else
	cp = str;
    return (cp);
}

/*
 * parse out value from string passed in. str should be of the form:
 * "TOKENxVALUE\n" where x=delim
 * 
 * return pointer to VALUE
 */

#define GET_VALUE_ERROR_FMT gettext("%s (get_value()): unexpected line read: %s\n")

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
	die(GET_VALUE_ERROR_FMT, get_progname, str);
}
