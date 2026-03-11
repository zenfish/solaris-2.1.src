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
#ident "@(#)sw_util.c 1.13 92/09/21"
#endif

#include <stdio.h>
#include <string.h>
#include <sys/param.h>
#include <libintl.h>

#include "install.h"
#include "environ.h"
#include "software.h"
#include "filesys.h"

/*
 * Exported functions:
 */
Module         *get_mod_hier(void);
Module         *sort_modules(Module * list);
Module         *get_default_metaclst(void);
Module         *get_current_metaclst(void);
Module         *set_current_metaclst(Module * meta);
void            mark_required(Module * modp);
int             toggle_module(Module * mod);
int             mark_metacluster(char *name, ModStatus status);
int             software_ok(void);
int             cluster_status(Module * mod);

int             calc_space(Node * np);
void            free_modinfo(Node * np);
void            update_space(void);
void            free_sw_mem(void);

Product        *get_product(char *name, char *version);
Product        *get_head_product(void);
Product        *get_current_product(void);
void            set_current_product(Product * product);
void            set_head_product(Product * product);

Arch           *get_all_arches(void);
void            add_arch(Product * prod, char *archstr);
int             supports_arch(char *archstr, char *arch);

void            sort_packages(Product * prod, char *ofn);
void            add_package(Product * prod, Modinfo * info);
void            promote_packages(List * packages, Module * curclst);
int             package_selected(Node * np);
void            localize_packages(Product * prod);
int             selectable_package(Module * mod);

void            add_locale(Product * prod, char *locale);
Locale         *get_all_locales(void);
void            sort_locales(Product *prod);
int             l10n_status_from_locale_status(Node * np);
void            update_l10n_package_status(void);

/*
 * Forward declaration of local functions:
 */
static void     free_mod_hier(Module * first);
static int      pkg_order_cmp(Node * a, Node * b);
static void     mark_submodules(Module * first, ModStatus status);
static int      resolve_package_l10n(Node * np);
static char    *get_lang_from_locale(char *locale);
static void     mark_locales(Module * mod, ModStatus status);

/*
 * `current_product' remembers which product is currently selected
 * `head_product' remember head of product list
 */
static Product *current_product = (Product *) NULL;
static Product *head_product = (Product *) NULL;

/*
 * current_metaclst tracks the currently selected meta-cluster, only one
 * meta-cluster at a time is selectable....
 */
static Module  *current_metaclst = (Module *) NULL;

/*
 * Products -----------------------------------------------------------------
 */

/*
 * set head of product chain to `prod'
 */
void
set_head_product(Product * prod)
{
    head_product = prod;
}

/*
 * set current product to 'prod'
 */
void
set_current_product(Product * prod)
{
    current_product = prod;
}

/*
 * return pointer to product matching `name' and `version' or (Product *)
 * NULL if no match.
 */
Product        *
get_product(char *name, char *version)
{
    Product        *tp = get_head_product();

    for (; tp; tp = tp->next)
	if ((strcoll(tp->name, name) == 0) && (strcoll(tp->version, version) == 0))
	    return (tp);

    return ((Product *)NULL);
}

/*
 * return pointer to head of product chain.
 */
Product        *
get_head_product(void)
{
    return (head_product);
}

/*
 * return pointer current product
 */
Product        *
get_current_product(void)
{
    return (current_product);
}

/*
 * Modules ----------------------------------------------------------------
 */

/*
 * return pointer to top of module hierarchy for current product
 */
Module         *
get_mod_hier(void)
{
    Product        *prod = get_current_product();

    return (prod->modules);
}

/*
 * traverse the sub-tree marking all modules as REQUIRED and SELECTED
 */
void
mark_required(Module * modp)
{
    Module         *mp;

    for (mp = modp; mp; mp = mp->next)
    {
	mp->info->mclass = REQUIRED;
	if (mp->type == CLUSTER)
	    mark_required(mp->sub);
    }
}

int
cluster_status(Module * mod)
{
    register int    n, m;
    register Module *mp;

    if (mod->info->mclass == REQUIRED)
	return (SELECTED);

    for (n = 0, m = 0, mp = mod->sub; mp; mp = mp->next)
    {
	n++;
	if (mp->info->status == SELECTED ||
	    mp->info->mclass == REQUIRED)
	    m++;
    }

    if (m == 0)
	return (UNSELECTED);
    else if (m == n)
	return (SELECTED);
    else if (m < n)
	return (PARTIAL);

}

int
toggle_module(Module * mod)
{
    register Module *mod1;

#define mod_info ((Modinfo *) mod->info)

    /*
     * mark module as SELECTED or UNSELECTED update reference counter if
     * already selected...
     * 
     */
    if (mod_info->mclass != REQUIRED)
    {

	if (mod_info->status == SELECTED)
	{
	    /*
	     * if explicitly deselecting a package, set refcnt to 0.
	     */
	    if (mod->type == PACKAGE)
		mod_info->refcnt = 0;
	    else
		mod_info->refcnt = (mod_info->refcnt ? mod_info->refcnt - 1 : 0);

	} else
	{
	    mod_info->status = SELECTED;
	    mod_info->refcnt += 1;
	}

	if (mod_info->refcnt == 0)
	    mod_info->status = UNSELECTED;

    }
    /*
     * if this is a package, and it has localizations mark any localization
     * packages whose locales have been selected
     */
    if ((mod->type == PACKAGE || mod->type == PCLUSTER) && mod_info->l10n)
	mark_locales(mod, mod_info->status);
    else if (mod->type == CLUSTER)
    {
	mark_submodules(mod->sub, mod_info->status);
	mod_info->status = cluster_status(mod);
    }
    /*
     * mark components of CLUSTERS and METACLUSTERs with the same status as
     * their parent,
     * 
     * PCLUSTERS share their Modinfo structs with the packages that they
     * represent, so we've handled them at this level.
     * 
     * Yuck! if deselecting a METACLUSTER, need to deselect all possible
     * components (bugid 1082126), some other stuff may have been selected
     * that we need to deselect.  Pass `all' subtree into
     * unselect_submodules() to explicitly mark them. maybe should do this
     * explicit marking at a higher level in the software?
     * 
     */
    else if (mod->type == METACLUSTER)
    {
	if (mod_info->status == UNSELECTED)
	    mark_submodules(mod->all, mod_info->status);
	else
	    mark_submodules(mod->sub, mod_info->status);

	for (mod1 = mod->all; mod1 != NULL; mod1 = mod1->next)
	    mod1->info->status = cluster_status(mod1);

    }
    return (mod_info->status);

#undef mod_info

}

static void
mark_submodules(Module * first, ModStatus status)
{
    register Module *mod;

#define mod_info  ((Modinfo *) mod->info)

    for (mod = first; mod != NULL; mod = mod->next)
    {
	/*
	 * maintain refcnts for packages and clusters: 
	 * select an unselected package/cluster->       set selected, incr refcnt 
	 * select a selected package/cluster->          incr refcnt 
	 * unselect an unselected p/c->                 do nothing 
	 * unselect a selected p/c->                    decr refcnt, 
	 *                                              if refcnt = 0 set unselected
	 */
	if (mod_info->mclass != REQUIRED)
	    if (status == SELECTED)
	    {
		mod_info->refcnt += 1;
		mod_info->status = SELECTED;
	    } else if (status == UNSELECTED)
	    {
		if (mod_info->status == SELECTED && mod_info->refcnt)
		    mod_info->refcnt = (mod_info->refcnt ? mod_info->refcnt - 1 : 0);

		if (mod_info->refcnt == 0)
		    mod_info->status = UNSELECTED;
	    }

	if (mod->type == CLUSTER) {
	    mark_submodules(mod->sub, status);
	    mod_info->status = cluster_status(mod);
	}
	
	/*
	 * if this is a package, and it has localizations mark any
	 * localization packages whose locales have been selected
	 */
	else if ((mod->type == PACKAGE || mod->type == PCLUSTER) &&
		 mod_info->l10n)
	    mark_locales(mod, mod_info->status);
    }

#undef mod_info

}

Module         *
sort_modules(Module * list)
{
    register Module *p, *q, *remain, *sorted;
    remain = sorted = (Module *) NULL;

    sorted = list;
    remain = sorted->next;
    sorted->next = (Module *) NULL;

    /*
     * modified insertion sort for a singly linked list... slower and uglier
     * than for a doubly linked list, but didn't want to add 'prev' pointer
     * to Module struct just for sorting
     */
    while (remain != (Module *) NULL)
    {
	/*
	 * pick off next remaining
	 */
	p = remain;
	remain = remain->next;
	p->next = (Module *) NULL;

	/*
	 * add to sorted list in proper place special case for head of list
	 */
	if (strcoll(p->info->name, sorted->info->name) < 0)
	{
	    /*
	     * p comes before first on list
	     */
	    p->next = sorted;
	    sorted = p;
	} else
	    for (q = sorted; q; q = q->next)
		if (q->next &&
		    strcoll(p->info->name, q->next->info->name) < 0)
		{
		    /*
		     * p comes before q->next
		     */
		    p->next = q->next;
		    q->next = p;
		    break;
		} else if (q->next == (Module *) NULL)
		{
		    q->next = p;
		    break;
		}
    }
    return (sorted);
}

/*
 * remove the module hierarchy
 * 
 * for each top level module if it is a Metacluster or a cluster free it's
 * children free module
 */

static void
free_mod_hier(Module * first)
{
    Module         *modp, *nextmodp;

    for (modp = first, nextmodp = (Module *) (modp ? modp->next : NULL);
	 modp != (Module *) NULL;
	 modp = nextmodp, nextmodp = (Module *) (modp ? modp->next : NULL))
    {
	if ((modp->type == CLUSTER || modp->type == METACLUSTER) && modp->sub)
	    free_mod_hier(modp->sub);
	free((char *) modp);
    }
}

/*
 * free all heap memory we've allocated.
 * 
 * hashed lists don't free all of their memory... so we never get back all of
 * the memory...
 * 
 */

void
free_sw_mem(void)
{
    Product        *prod = get_head_product();
    Module         *allclstr, *sw_modules = get_mod_hier();
    Node           *np, *nextnp;
    Arch           *ap, *nextap;

    /*
     * remove the module hierarchy: free up the Module structures, leave the
     * Modinfo structures behind.
     */
    if (prod->modules->all != (Module *) NULL)
	allclstr = prod->modules->all;

    free_mod_hier(prod->modules);
    free_mod_hier(allclstr);

    /*
     * remove the architecture list: a simple linked list of Arch structs
     */
    for (ap = get_all_arches(), nextap = (Arch *) (ap ? ap->next : NULL);
	 ap != (Arch *) NULL;
	 ap = nextap, nextap = (Arch *) (ap ? ap->next : NULL))
    {
	if (ap->arch != (char *) NULL)
	    free((char *) ap->arch);

	free((char *) ap);
    }

    /*
     * clean up all the Modinfo structures in the hashed lists of packages
     * and clusters
     */
    dellist(prod->packages);
    dellist(prod->clusters);

    /*
     * reset all global pointers
     */
    prod->packages = (List *) NULL;
    prod->clusters = (List *) NULL;
    /* sw_modules = (Module *) NULL; */
    /* all_arches = (Arch *) NULL; */

}

/*
 * Frees memory associated with a Node's Modinfo structure.
 */
void
free_modinfo(Node * np)
{
    register Modinfo *mod_info = (Modinfo *) np->data;

    /* heap allocated strings */
    if ((char *) mod_info->pkgid != (char *) NULL)
	free((char *) mod_info->pkgid);
    if ((char *) mod_info->name != (char *) NULL)
	free((char *) mod_info->name);
    if ((char *) mod_info->vendor != (char *) NULL)
	free((char *) mod_info->vendor);
    if ((char *) mod_info->version != (char *) NULL)
	free((char *) mod_info->version);
    if ((char *) mod_info->prodname != (char *) NULL)
	free((char *) mod_info->prodname);
    if ((char *) mod_info->prodvers != (char *) NULL)
	free((char *) mod_info->prodvers);
    if ((char *) mod_info->arch != (char *) NULL)
	free((char *) mod_info->arch);
    if ((char *) mod_info->desc != (char *) NULL)
	free((char *) mod_info->desc);
    if ((char *) mod_info->basedir != (char *) NULL)
	free((char *) mod_info->basedir);
    if ((char *) mod_info->category != (char *) NULL)
	free((char *) mod_info->category);

    free((char *) mod_info);

#undef mod_info
}

/*
 * (Meta)clusters
 * ------------------------------------------------------------
 */

Module         *
  get_default_metaclst(void)
{
  Module *mod;
  
  if ((mod = get_current_metaclst()) == (Module *) NULL)
    {
      mark_metacluster(REQD_METACLUSTER, SELECTED);
      mod=get_current_metaclst();
    }
  
  return(mod);
  
}

Module         *
get_current_metaclst(void)
{
    return (current_metaclst);
}

Module         *
set_current_metaclst(Module * meta)
{
    current_metaclst = meta;
    return (current_metaclst);
}

int
software_ok(void)
{
    if (current_metaclst != (Module *) NULL)
	return (SW_CONFIG_OK);
    else
	return (NO_SW_CONFIG);
}

/*
 * needed programmatic mechanism to mark certain meta-clusters as selected or
 * unselected.
 */
int
mark_metacluster(char *name, ModStatus status)
{

    Module         *curmeta = (Module *) get_mod_hier();
    Module         *selmeta = (Module *) get_current_metaclst();
    Module         *mod;
    
    for (; curmeta; curmeta = curmeta->next)
	if (strcoll(curmeta->info->pkgid, name) == 0)
	{
	    /* unselect previously selected meta-cluster if necessary */
	    if (status == SELECTED && selmeta)
	    {
		selmeta->info->status = UNSELECTED;
		selmeta->info->refcnt = 0;
		(void) mark_submodules(selmeta->all, selmeta->info->status);
		(void) set_current_metaclst((Module *) NULL);
	    }
	    /* mark new meta-cluster */
	    curmeta->info->status = status;
	    curmeta->info->refcnt = (status == SELECTED ? 1 : 0);
	    (void) mark_submodules(curmeta->sub, curmeta->info->status);

	    for (mod = curmeta->all; mod != NULL; mod = mod->next)
	        mod->info->status = cluster_status(mod);

	    update_space();

	    /* set current meta-cluster */
	    if (status == SELECTED)
		(void) set_current_metaclst(curmeta);
	    else
		(void) set_current_metaclst((Module *) NULL);

	    return (SUCCESS);	/* marked ok */
	}
    return (FAILURE);		/* failed to find meta-cluster */

}

/*
 * Architectures ----------------------------------------------------------
 */
/*
 * return pointer to head of list of architectures (isa.impl) supported by
 * current product
 */
Arch           *
get_all_arches(void)
{
    Product        *prod = get_current_product();

    return (prod->arches);
}


/*
 * problem here is that this code assumes that there are two parts to 
 * an architecture specification: the ISA and the IMPL,  in the case
 * of Intel support, this doesn't hold.
 * 
 * need to change this to handle:
 * 	i386
 *	i386.all
 *	i386.any
 *	...
 *	
 * 	each of these would ndicate the same arch, what to do about 486?
 *
 * cope with the architecture string.
 * 
 * need to track all unique architecture specifications. reducing the
 * architectures to those in <isa.impl> form. This derivation tells us which
 * architectures to offer in the list of possible `client architectures' for
 * servers...
 * 
 * the possible architectures are: 
 * sparc.sun4 
 * sparc.sun4c 	campus 
 * sparc.sun4d  Dragon 
 * sparc.sun4e 	4e (6U vme cards) 
 * sparc.sun4m	galaxy/c2
 * 
 * what we'll see is stuff like this:
 * <>:	        any 
 * all:		any
 * sparc:            all sparc 
 * sparc.all:	all sparc 
 * sparc.sun4c: sparc.sun4c only 
 * none:        not supported any more
 * 
 */
void
add_arch(Product * prod, char *archstr)
{
    char           *cp, *cp1;
    Arch           *ap, *last_arch;

    /*
     * parse each architecture out, break tokens at ARCH_DELIMITER
     */
    cp = archstr;
    do
    {
	if (cp1 = strchr(cp, ARCH_DELIMITER))
	    *cp1 = '\0';	/* zap ARCH_DELIMITER */

	/*
	 * look for unique isa.impl strings
	 */
	if (strchr(cp, ARCH_SEPARATOR) && (strcoll(cp, "sparc.all") != 0))
	{
	    for (ap = prod->arches; ap; ap = ap->next)
		if (strcoll(cp, ap->arch) == 0)
		    break;	/* found a duplicate */
		else
		    last_arch = ap;

	    /* need to add this architecture to the list? */
	    if (ap == (Arch *) NULL)
	    {
		ap = (Arch *) xcalloc(sizeof(Arch));
		ap->arch = xstrdup(cp);

		if (prod->arches == (Arch *) NULL)
		    prod->arches = ap;	/* first arch */
		else if (last_arch)
		    last_arch->next = ap;	/* add to end */
	    }
	}
	/*
	 * cp1 non-NULL -> more tokens
	 */
	if (cp1)
	{
	    *cp1 = ',';		/* put delimiter back */
	    while (*++cp1 == ' ' || *cp1 == '\t')
		;

	    cp = cp1;
	}
    } while (cp1);

}

/*
 * Packages ---------------------------------------------------------------
 */

/*
 * add package to list of packages. deal with duplicates by assuming that
 * they are architecture specific instances of the same package.  Keep
 * duplicates on separate list
 */
void
add_package(Product * prod, Modinfo * info)
{
    Node           *np, *tn;
    Modinfo        *orig_info;

    np = getnode();		/* new list node */
    np->key = info->pkgid;	/* make pkgid key */
    np->data = (char *) info;	/* put Modinfo into node */
    np->delproc = &free_modinfo;/* set delete function */

    if (addnode(prod->packages, np) == -1)
    {

	/*
	 * duplicate package.  Infer it is architecture specific... This
	 * heuristic is very weak, but it's all we have.
	 */
	((Modinfo *) np->data)->arch_specific = TRUE;
	tn = findnode(prod->packages, info->pkgid);
	((Modinfo *) tn->data)->arch_specific = TRUE;

	/*
	 * what architecture are we running on?  Keep that one in the main
	 * package list, and put the other one onto a special linked list of
	 * arch-spec packages.
	 */
	if (strcoll(get_default_arch(), info->arch) == 0)
	{
	    /*
	     * np is the new node 
	     * tp is the node on the main chain
	     *
	     * however, np is really the node we want on the main chain
	     * since it matches the machine architecture.
	     * so, swap the data fields (Modinfo structures) between 
	     * the two Node structures...
	     */
	    orig_info = (Modinfo *) tn->data;
	    tn->data = (char *) np->data;
	    np->data = (char *) orig_info;

	    /* 
	     * 9-21-92... 
	     * the Node structures are now correct, but we should
	     * also move the instance pointer from the Node that was
	     * previously on the main chain, since it may already
	     * be holding some instances 
	     */
	     ((Modinfo *) tn->data)->instances=
					((Modinfo *) np->data)->instances;
	     ((Modinfo *) np->data)->instances = (Node *) NULL;
	}

	/*
	 * at this point, np is pointing at a new instance, 
	 * Need to add this new instance to the list of package 
	 * instances (architecture specific packages...)
	 * 
	 * use the Node structure (np) as a simple linked list...
	 */
	if (((Modinfo *) tn->data)->instances == (Node *) NULL)
	    ((Modinfo *) tn->data)->instances = np;
	else
	{
	    for (tn = ((Modinfo *) tn->data)->instances;
		 tn && tn->next;
		 tn = tn->next)
		;
	    tn->next = np;
	}
    }
}

int
selectable_package(Module * mod)
{
    if (((Modinfo *) mod->info)->locale)
	return (FALSE);
    else if (get_machinetype() == SERVER ||
	     supports_arch(((Modinfo *) mod->info)->arch, get_default_arch()))
	return (TRUE);
    else
	return (FALSE);
}

/*
 * is `arch' represented in `archstr'?
 */
int
supports_arch(char *archstr, char *arch)
{
    if (archstr == (char *) NULL)
	return (TRUE);
    else if (strcmp(archstr, "all") == 0)
	return (TRUE);
    else if ((strchr(archstr, ARCH_DELIMITER) == 0) &&
	     (strstr(arch, archstr) != (char *) NULL))
	return (TRUE);
    else 
        return(FALSE);
}

/*
 * Is package selected. (use the total number of packages selected to derive
 * an estimate of time to complete installation.)
 */
int
package_selected(Node * np)
{

#define		n_data	((Modinfo *) np->data)

    if (n_data->status == SELECTED || n_data->mclass == REQUIRED)
	if (get_machinetype() == DATALESS)
	    if (n_data->sunw_ptype == PTYPE_ROOT)
		return (1);	/* only count root pacakges for dataless */
	    else
		return (0);
	else
	    return (1);
    else
	return (0);

#undef n_data

}

/*
 * need to find every package that isn't already in a cluster...
 * 
 * find each unselected package and add to list of clusters for consistency in
 * displaying, make each of these packages a cluster of one package...
 * 
 * Hashed lists start with a special node, skip it. they also end at this
 * special node, stop at it... (see hash.c)
 */
void
promote_packages(List * packages, Module * curclst)
{
    Node           *np;
    Modinfo        *info;

    np = (Node *) packages->list;
    for (np = np->next; np != packages->list; np = np->next)
    {
        info = (Modinfo *) np->data;

	if (info->status == SELECTED)
	{
	    /* it's in a cluster, unselect... */
	    info->status = UNSELECTED;
	} else
	{
	    /*
	     * not in a cluster, fit into hierarchy as a cluster if it isn't
	     * a l10n package.
	     * 
	     * NB: can't share info structures between cluster and package
	     * because this totally hoses the select/deselect algorithm.
	     * Finally added another module type, PCLUSTER (psuedo-cluster).
	     */
	    if (info->locale == (char *) NULL)
	    {
		curclst->next = (Module *) xcalloc(sizeof(Module));
		curclst = curclst->next;

		curclst->type = PCLUSTER;
		curclst->info = info;
		curclst->next = (Module *) NULL;

		curclst->sub = (Module *) xcalloc(sizeof(Module));
		curclst->sub->info = info;
	    }
	}
    }

}

void
update_space(void)
{
    Product        *prod = get_current_product();
    int             calc_space();

    /*
     * used to track space as modules selected/deselected, but it got ugly
     * keeping from counting packages multiple times. traversing the list of
     * packages each time is probably slower but it's guaranteed to be
     * correct in its sums.
     * 
     * lfs[] is the array of local filesystems... details in filesys.[ch]
     * 
     */
    lfs[ROOT_FS].reqd = (unsigned int) (MBYTE * 1.5);
    lfs[USR_FS].reqd = (unsigned int) 0;
    lfs[USR_OWN_FS].reqd = (unsigned int) 0;
    lfs[OPT_FS].reqd = (unsigned int) 0;
    lfs[VAR_FS].reqd = (unsigned int) 0;
    lfs[EXP_EXEC_FS].reqd = (unsigned int) 0;
    lfs[EXP_SWAP_FS].reqd = (unsigned int) 0;
    lfs[EXP_ROOT_FS].reqd = (unsigned int) 0;
    lfs[EXP_HOME_FS].reqd = (unsigned int) 0;
    lfs[EXPORT_FS].reqd = (unsigned int) 0;

    walklist(prod->packages, calc_space);

    /*
     * count /var space in /
     */
    lfs[ROOT_FS].reqd += lfs[VAR_FS].reqd;
}

/*
 * pass this into the walklist() function from hash.c passes over all nodes
 * in list and applies function to each
 */
int
calc_space(Node * np)
{
    register Node  *np1;
    register Arch  *ap;
    register Product *prod = get_current_product();

#define mod_info ((Modinfo *) np->data)

    if (mod_info->status == SELECTED || mod_info->mclass == REQUIRED)
    {
	/*
	 * add req'd space for this package (in bytes) to running total
	 * 
	 * decided that /usr/openwin will not be tracked separately from /usr...
	 * (1/15/92)
	 * 
	 */
	lfs[ROOT_FS].reqd += mod_info->reqd_in_root;
	lfs[USR_FS].reqd += mod_info->reqd_in_usr;
	lfs[OPT_FS].reqd += mod_info->reqd_in_opt;
	lfs[VAR_FS].reqd += mod_info->reqd_in_var;
	lfs[EXPORT_FS].reqd += mod_info->reqd_in_export;
	lfs[USR_OWN_FS].reqd += mod_info->reqd_in_usrown;

	/*
	 * also need to accumulate space used by client's root, usr and
	 * usr-kvm pacakges if we're a server...
	 * 
	 * for homogeneous servers the rules are:
	 *    1. selected PTYPE_ROOT packages get put into /export/root 
	 *    2. selected PTYPE_USR and PTYPE_KVM packages get put 
	 *       into /export/exec/Solaris2.0..../{usr | usr/kvm}
	 * 
	 * for heterogeneous servers the rules are: 
	 *    1. *all* PTYPE_ROOT packages whose architectures are selected 
	 *        get put into /export/root 
	 *    2. *all* PTYPE_USR and PTYPE_KVM packages whose architectures 
	 *        are selected get put into 
	 *        /export/exec/Solaris2.0..../{usr | usr/kvm}
	 */
	if (get_machinetype() == SERVER)
	{
	    if (!is_heterogeneous_server())
	    {
		if (mod_info->refcnt || mod_info->mclass == REQUIRED)
		    if (mod_info->sunw_ptype == PTYPE_ROOT)
		    {
			lfs[EXP_ROOT_FS].reqd += mod_info->reqd_in_root;
			lfs[EXP_ROOT_FS].reqd += mod_info->reqd_in_usr;
			lfs[EXP_ROOT_FS].reqd += mod_info->reqd_in_opt;
			lfs[EXP_ROOT_FS].reqd += mod_info->reqd_in_var;
			lfs[EXP_ROOT_FS].reqd += mod_info->reqd_in_export;
			lfs[EXP_ROOT_FS].reqd += mod_info->reqd_in_usrown;
		    } else if (mod_info->sunw_ptype == PTYPE_KVM)
		    {
			lfs[EXP_EXEC_FS].reqd += mod_info->reqd_in_root;
			lfs[EXP_EXEC_FS].reqd += mod_info->reqd_in_usr;
			lfs[EXP_EXEC_FS].reqd += mod_info->reqd_in_opt;
			lfs[EXP_EXEC_FS].reqd += mod_info->reqd_in_var;
			lfs[EXP_EXEC_FS].reqd += mod_info->reqd_in_export;
			lfs[EXP_EXEC_FS].reqd += mod_info->reqd_in_usrown;
		    }
	    } else {
		/*
		 * get all versions of this package
		 *
		 * will have to include /usr stuff later as well?
		 * like in support of Intel.
		 */
		if (mod_info->sunw_ptype == PTYPE_ROOT)
		{
		    lfs[EXP_ROOT_FS].reqd += mod_info->reqd_in_root;
		    lfs[EXP_ROOT_FS].reqd += mod_info->reqd_in_usr;
		    lfs[EXP_ROOT_FS].reqd += mod_info->reqd_in_opt;
		    lfs[EXP_ROOT_FS].reqd += mod_info->reqd_in_var;
		    lfs[EXP_ROOT_FS].reqd += mod_info->reqd_in_export;
		    lfs[EXP_ROOT_FS].reqd += mod_info->reqd_in_usrown;
		} else if (mod_info->sunw_ptype == PTYPE_KVM )
		{
		    lfs[EXP_EXEC_FS].reqd += mod_info->reqd_in_root;
		    lfs[EXP_EXEC_FS].reqd += mod_info->reqd_in_usr;
		    lfs[EXP_EXEC_FS].reqd += mod_info->reqd_in_opt;
		    lfs[EXP_EXEC_FS].reqd += mod_info->reqd_in_var;
		    lfs[EXP_EXEC_FS].reqd += mod_info->reqd_in_export;
		    lfs[EXP_EXEC_FS].reqd += mod_info->reqd_in_usrown;
		}
		/*
		 * and the other client architectures also.
		 */
		if (mod_info->arch_specific)
		{
#define mod_info1 ((Modinfo *) np1->data)
		    /*
		     * find this package on the arch-specific list if it's
		     * architeciture is selected
		     */
		    for (np1 = mod_info->instances; np1; np1 = np1->next)
			if (strcmp(np1->key, np->key) == 0)
			    /* found a matching package */
			    for (ap = get_all_arches(); ap;
				 ap = ap->next)
				if (ap->selected &&
				    (strcmp(ap->arch, mod_info1->arch)==0))
				    /* arch is selected */
				    if (mod_info1->sunw_ptype == PTYPE_ROOT)
				    {
					lfs[EXP_ROOT_FS].reqd +=
					    mod_info1->reqd_in_root;
					lfs[EXP_ROOT_FS].reqd +=
					    mod_info1->reqd_in_usr;
					lfs[EXP_ROOT_FS].reqd +=
					    mod_info1->reqd_in_opt;
					lfs[EXP_ROOT_FS].reqd +=
					    mod_info1->reqd_in_var;
					lfs[EXP_ROOT_FS].reqd +=
					    mod_info1->reqd_in_export;
					lfs[EXP_ROOT_FS].reqd +=
					    mod_info1->reqd_in_usrown;
				    } else if (mod_info1->sunw_ptype ==
					       PTYPE_USR ||
					       mod_info1->sunw_ptype ==
					       PTYPE_KVM)
				    {
					lfs[EXP_EXEC_FS].reqd +=
					    mod_info1->reqd_in_root;
					lfs[EXP_EXEC_FS].reqd +=
					    mod_info1->reqd_in_usr;
					lfs[EXP_EXEC_FS].reqd +=
					    mod_info1->reqd_in_opt;
					lfs[EXP_EXEC_FS].reqd +=
					    mod_info1->reqd_in_var;
					lfs[EXP_EXEC_FS].reqd +=
					    mod_info1->reqd_in_export;
					lfs[EXP_EXEC_FS].reqd +=
					    mod_info1->reqd_in_usrown;
				    }
#undef mod_info1
		}
	    }
	}
    }
    return (0);
#undef mod_info

}

/*
 * compare function for sorting packages.
 */
static int
pkg_order_cmp(Node * a, Node * b)
{
    register Modinfo *infoa, *infob;

    infoa = (Modinfo *) a->data;
    infob = (Modinfo *) b->data;
    return ((infoa->order) - (infob->order));
}

void
sort_packages(Product * prod, char *ofn)
{
    Node           *np;
    Modinfo        *info;
    int             i;
    FILE           *fp, *fopen();
    char            buf[BUFSIZ];

    /*
     * Read the order file for now, it tells us what order packages must be
     * installed in, so we sort them into this order on the hashed-list. When
     * we traverse the list to dump the packages, they get accessed in the
     * right order.
     */
    if ((path_is_readable(ofn) == 0) ||
	((fp = fopen(ofn, "r")) == (FILE *) NULL))
    {
	die("Can't open %s for package re-ordering", ofn);
    }
    for (i = 1; fgets(buf, BUFSIZ, fp) != (char *) NULL; i++)
    {
	buf[strlen(buf) - 1] = '\0';	/* chop newline */

	if (buf[0] == '#')
	    continue;
	else if (np = findnode(prod->packages, buf))
	{
	    info = (Modinfo *) np->data;
	    info->order = i;
	} else
	{
	    fclose(fp);
	    die("unknown package in %s: %s", ofn, buf);
	}
    }

    fclose(fp);

    /*
     * all packages should have order numbers, sort em.
     */
    sortlist(prod->packages, pkg_order_cmp);

}

/*
 * Localizations:
 * ------------------------------------------------------------------------
 */

void 
localize_packages(Product * prod)
{
    walklist(prod->packages, resolve_package_l10n);
}

static int
resolve_package_l10n(Node * np)
{
    char           *buf;
    char           *pkgid;
    char           *version;
    char           *delim;
    Node           *tn;
    Product        *prod = get_current_product();
    L10N           *lp, *lastlp;

    /*
     * if this package is a localization package (has locale and list of
     * affected packages that is non-NULL)
     */
    if (((Modinfo *) np->data)->locale && 
        (((Modinfo *) np->data)->l10n_pkglist) &&
        (*((Modinfo *) np->data)->l10n_pkglist))
    {
	buf = xstrdup(((Modinfo *) np->data)->l10n_pkglist);
	pkgid = buf;

	do
	{
	    /*
	     * break pkglist into components:
	     * 
	     * pkg1:version, pkg2:version..., pkgn:version 
	     *        ^    ^      ^
	     * pkgid__|    |      | 
	     * version_____|      | 
	     * delim______________|
	     */
	    if (delim = strchr(pkgid, ','))
		*delim = '\0';

	    if (version = strchr(pkgid, ':'))
	    {
		*version = '\0';
		++version;
	    }
	    
	    /*
	     * figure out if package specification matchings a package we
	     * know about
	     */
	    if ((tn = findnode(prod->packages, pkgid)) == (Node *) NULL)
	    {
		fprintf(stderr, "Package %s specifies a localization for an unknown package: %s... ignoring it\n", ((Modinfo *) np->data)->pkgid, pkgid);
	    } else
	    {

		/*
		 * point package tn at package np if no version is specified
		 * or if the version specified exactly matches tn's version
		 */
		if (version == (char *) NULL || (version &&
			  (strcmp(version, ((Modinfo *) tn->data)->version) == 0)))
		{
		    lp = (L10N *) xcalloc(sizeof(L10N));
		    lp->l10n_package = (Modinfo *) np->data;
		    lp->next = ((Modinfo *) tn->data)->l10n;
		    ((Modinfo *) tn->data)->l10n = lp;
		}
	    }

	    if (delim)
	    {			/* another token? */
		++delim;	/* skip delimiter */
		for (delim;	/* skip any leading white space */
		     delim && *delim && (*delim == ' ' | *delim == '\t');
		     ++delim)
		    ;

		pkgid = delim;
	    }
	} while (delim);

	free(buf);
    }
    return (0);
}

void
unselect_all_locales(void)
{
    Product        *prod = get_current_product();
    Locale         *lp;

    for (lp = prod->locale; lp; lp = lp->next)
	lp->selected = FALSE;
}

Locale         *
get_all_locales(void)
{
    Product        *prod = get_current_product();

    return (prod->locale);
}

void
add_locale(Product * prod, char *locale)
{
    Locale         *lp, *lastlocale;

    lp = lastlocale = (Locale *) NULL;

    for (lp = prod->locale; lp; lp = lp->next)
	if (strcmp(locale, lp->locale) == 0)
	    break;
	else
	    lastlocale = lp;

    if (lp == (Locale *) NULL)
    {
	lp = (Locale *) xcalloc(sizeof(Locale));
	lp->locale = xstrdup(locale);
	lp->language = get_lang_from_locale(locale);

	if (lastlocale)
	    lastlocale->next = lp;
	else
	    prod->locale = lp;
    }
}

static struct loclang
{
    char           *locale;
    char           *language;
};

static struct loclang loc_array[] = {
    {"C", "Default Locale"},
    {"ar", "Arabic"},
    {"bg", "Bulgarian"},
    {"ca", "Catalan"},
    {"co", "Corsican"},
    {"cs", "Czech"},
    {"cy", "Welsh"},
    {"da", "Danish"},
    {"de", "German"},
    {"de_CH", "Swiss German"},
    {"el", "Greek"},
    {"en", "English"},
    {"en_UK", "English/UK"},
    {"en_US", "English/US"},
    {"eo", "Esperanto"},
    {"es", "Spanish"},
    {"eu", "Basque"},
    {"fa", "Persian"},
    {"fi", "Finnish"},
    {"fr", "French"},
    {"fr_BE", "French/Belgium"},
    {"fr_CA", "Canadian French"},
    {"fr_CH", "Swiss French"},
    {"fy", "Frisian"},
    {"ga", "Irish"},
    {"gd", "Scots Gaelic"},
    {"hu", "Hungarian"},
    {"is", "Icelandic"},
    {"it", "Italian"},
    {"iw", "Hebrew"},
    {"ja", "Japanese"},
    {"ji", "Yiddish"},
    {"kl", "Greenlandic"},
    {"ko", "Korean"},
    {"lv", "Latvian"},
    {"nl", "Dutch"},
    {"no", "Norwegian"},
    {"pl", "Polish"},
    {"pt", "Portuguese"},
    {"ro", "Romanian"},
    {"ru", "Russian"},
    {"sh", "Serbo-Croatian"},
    {"sk", "Slovak"},
    {"sr", "Serbian"},
    {"sv", "Swedish"},
    {"tr", "Turkish"},
    {"zh", "Chinese"},
    {"zh_TW", "Chinese/Taiwan"}
};

/* 
 * this just gets the strings into the .po file for
 * translation.  I do a get text later when actually displaying
 * the string...
 */
#define DUMMY gettext("Default Locale")
#define DUMMY gettext("Arabic")
#define DUMMY gettext("Bulgarian")
#define DUMMY gettext("Catalan")
#define DUMMY gettext("Corsican")
#define DUMMY gettext("Czech")
#define DUMMY gettext("Welsh")
#define DUMMY gettext("Danish")
#define DUMMY gettext("German")
#define DUMMY gettext("Swiss German")
#define DUMMY gettext("Greek")
#define DUMMY gettext("English")
#define DUMMY gettext("English/UK")
#define DUMMY gettext("English/US")
#define DUMMY gettext("Esperanto")
#define DUMMY gettext("Spanish")
#define DUMMY gettext("Basque")
#define DUMMY gettext("Persian")
#define DUMMY gettext("Finnish")
#define DUMMY gettext("French")
#define DUMMY gettext("French/Belgium")
#define DUMMY gettext("Canadian French")
#define DUMMY gettext("Swiss French")
#define DUMMY gettext("Frisian")
#define DUMMY gettext("Irish")
#define DUMMY gettext("Scots Gaelic")
#define DUMMY gettext("Hungarian")
#define DUMMY gettext("Icelandic")
#define DUMMY gettext("Italian")
#define DUMMY gettext("Hebrew")
#define DUMMY gettext("Japanese")
#define DUMMY gettext("Yiddish")
#define DUMMY gettext("Greenlandic")
#define DUMMY gettext("Korean")
#define DUMMY gettext("Latvian")
#define DUMMY gettext("Dutch")
#define DUMMY gettext("Norwegian")
#define DUMMY gettext("Polish")
#define DUMMY gettext("Portuguese")
#define DUMMY gettext("Romanian")
#define DUMMY gettext("Russian")
#define DUMMY gettext("Serbo-Croatian")
#define DUMMY gettext("Slovak")
#define DUMMY gettext("Serbian")
#define DUMMY gettext("Swedish")
#define DUMMY gettext("Turkish")
#define DUMMY gettext("Chinese")
#define DUMMY gettext("Chinese/Taiwan")
#undef DUMMY

/*
 * returns a descriptive string describing the language represented
 * by `locale'
 */
char           *
get_lang_from_locale(char *locale)
{
    int             low = 0, high = (int) (sizeof(loc_array) / sizeof(struct loclang));
    int             i;
    int             result;

    while (high - low != 1)
    {
	i = low + (int) ((high - low) / 2);
	if ((result = strcoll(loc_array[i].locale, locale)) == 0)
	    return (gettext(loc_array[i].language));
	else if (result < 0)
	{
	    /* search top half */
	    low = i;
	} else if (result > 0)
	    /* search bottom half */
	    high = i;
    }
    return ((char *) NULL);

}

static void
mark_locales(Module * mod, ModStatus status)
{
    L10N           *l10np;	/* localizations for this package */
    Product        *prod = get_current_product();
    Locale         *lp;		/* locales to install */

#define l10np_info ((Modinfo *)l10np->l10n_package)

    /*
     * for each l10n of this package 
     *     for each locale of the product 
     *         if this localization package matches the locale 
     *             if the package is being selected & the locale is selected 
     *                 mark the l10n package as selected
     *             else 
     *                 mark the l10n package as
     */
    for (l10np = ((Modinfo *) mod->info)->l10n; l10np; l10np = l10np->next)
	for (lp = prod->locale; lp; lp = lp->next)
	    if (strcmp(lp->locale, l10np_info->locale) == 0)
	    {
		/*
		 * need to test both lengths since "de" == "de_CH" when only
		 * 2 chars are checked
		 */
		if (status == SELECTED && lp->selected)
		    l10np_info->refcnt += 1;
		else if (status == UNSELECTED && lp->selected)
		    l10np_info->refcnt = l10np_info->refcnt ?
			l10np_info->refcnt - 1 : 0;

		if (l10np_info->refcnt > 0)
		    l10np_info->status = SELECTED;
		else
		    l10np_info->status = UNSELECTED;
	    }
#undef l10np_info

}

/*
 * mark the localization packages as selected or unselected based on locale
 * status
 * 
 * this is used when adding or deleting localizations to be installed.
 */
void
update_l10n_package_status(void)
{
    Product        *prod = get_current_product();

    walklist(prod->packages, l10n_status_from_locale_status);
}

int
l10n_status_from_locale_status(Node * np)
{
    Product        *prod = get_current_product();
    Locale         *lp;		/* locales to install */

#define n_data ((Modinfo *)np->data)

    /*
     * if this is a localization package
     *   if it's corresponding locale is selected 
     *      set it's status to SELECTED
     *   else 
     *      set it's status to UNSELECTED
     */
    if (((Modinfo *) np->data)->locale)
	for (lp = prod->locale; lp; lp = lp->next)
	    if (strcmp(lp->locale, n_data->locale) == 0)
	      {
		n_data->status = lp->selected ? SELECTED : UNSELECTED;
		n_data->refcnt += lp->selected ? 1 : 0;
	      }
    return (0);

#undef n_data
}

void sort_locales(Product *prod)
{
  register Locale  *p, *q, *remain, *sorted;
  
  if (prod->locale)
    {
      remain = sorted = (Locale *) NULL;
      
      sorted = prod->locale;
      remain = sorted->next;
      sorted->next = (Locale *) NULL;
      
      /*
       * modified insertion sort for a singly linked list... slower and uglier
       * than for a doubly linked list, but didn't want to add 'prev' pointer
       * to Module struct just for sorting
       */
      while (remain != (Locale *) NULL)
	{
	  /*
	   * pick off next remaining
	   */
	  p = remain;
	  remain = remain->next;
	  p->next = (Locale *) NULL;
	  
	  /*
	   * add to sorted list in proper place special case for head of list
	   */
	  if (strcoll(p->language, sorted->language) < 0)
	    {
	      /*
	       * p comes before first on list
	       */
	      p->next = sorted;
	      sorted = p;
	    } else
	      for (q = sorted; q; q = q->next)
		if (q->next &&
		    strcoll(p->language, q->next->language) < 0)
		  {
		    /*
		     * p comes before q->next
		     */
		    p->next = q->next;
		    q->next = p;
		    break;
		  } else if (q->next == (Locale *) NULL)
		    {
		      q->next = p;
		      break;
		    }
	}
      
      prod->locale=sorted;
    }
}
