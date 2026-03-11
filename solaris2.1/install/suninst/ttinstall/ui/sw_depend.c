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
#ident "@(#)sw_depend.c 1.5 92/08/24"
#endif

#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/param.h>

#include "software.h"

/*
 * exported functions
 */
int      check_sw_depends(void);
Depend  *add_depend_pkg(Depend *dpnd_pkgs, char *pkgid);
Depend  *get_depend_pkgs(void);
void     set_depend_pkgs(Depend *dpnd_pkgs);
void     parse_instance_spec(Depend *dpnd, char *cp);

/*
 * instance specs are of the form:
 *     (arch)version
 *     (arch)
 *     version
 */
void 
parse_instance_spec(Depend *dpnd, char *cp)
{
  char *cp1, *cp2;

  if (*cp == '(')                        /* arch spec? */
    {
      cp1 = strrchr(cp, ')');
      if ((cp2=cp1+1) && *cp2)           /* version spec? */
	{
	  dpnd->version = xstrdup(cp2);  /* save version spec */
	  *cp1='\0';                     /* chop trailing ')' */
	  dpnd->arch = xstrdup(cp+1);    /* save arch, skip leading '(' */
	}
      else
	{
	  *cp1='\0';                     /* chop trailing ')' */            
	  dpnd->arch = xstrdup(cp+1);      /* only arch, save it */
	}
    }
  else
    dpnd->version = xstrdup(cp);         /* only version, save it */
}

int
check_sw_depends(void)
{
    Product        *prod = get_current_product();
    Node           *pkg = prod->packages->list;
    Depend         *dpnd;
    Depend         *dpnd_pkgs=(Depend *)NULL;
    Node           *np;

#define p_data ((Modinfo *)pkg->data)
#define n_data ((Modinfo *)np->data)

#define SELECTED(x) ((x)->status == SELECTED || (x)->mclass == REQUIRED)

/*
 * need to handle architecture specific packages when 
 * checking instance specifiers.
 */
/*
 * dependency problems mean that either additional packages
 * must be selected or that the problematic packages must be
 * deseleted.
 *
 * are there hueristics to determine which is the 'better' resolution?
 * Doing it either way seems to require a recursion since any
 * status change for any package implies that we should re-check all
 * dependencies.  This could actually require several recursions.
 *
 * just selecting all additional packages also affects the space 
 * checking... more packages => more file system space
 * 
 * Best thing to do is tell them what packages have which problems,
 * this means a display nightmare...
 */
    for (pkg = pkg->next;
	 pkg != prod->packages->list;
	 pkg = pkg->next)

    {
	if (p_data->status == SELECTED)
	{
	    /*
	     * pdepends: 
	     * for each pdependency of this package 
	     *   if pre-requisite package not selected 
	     *                 (pkgid, arch & version match) 
	     *     add pre-requisite package to list of unsat pdepends
	     */
	    for (dpnd = p_data->pdepends;
		 dpnd;
		 dpnd = dpnd->next)
		if (np = findnode(prod->packages, dpnd->pkgid))
		{
		    if (dpnd->arch || dpnd->version)
		    {
			if (supports_arch(n_data->arch, dpnd->arch) &&
			    (strcmp(n_data->version, dpnd->version)==0))
			    if (SELECTED(n_data) == 0)
				dpnd_pkgs = add_depend_pkg(dpnd_pkgs, 
							n_data->pkgid);	
		    } else if (SELECTED(n_data) == 0)
			dpnd_pkgs = add_depend_pkg(dpnd_pkgs, n_data->pkgid);	
		} else
		{
		    /*
		     * unknown pkg specified as dependency
		     */
		}

	    /*
	     * idepends: 
	     * for each idependency of this package 
	     *   if idependency package is selected 
	     *                          (pkgid, arch & version match) 
	     *     add idependency package to list of unsat idepends
	     */
	    for (dpnd = p_data->idepends;
		 dpnd;
		 dpnd = dpnd->next)
		if (np = findnode(prod->packages, dpnd->pkgid))
		{
		    if (SELECTED(n_data) == 0)
		      if (dpnd->arch || dpnd->version)
			{
			  if (supports_arch(n_data->arch, dpnd->arch) &&
			      (strcmp(n_data->version, dpnd->version)==0))
			    if (SELECTED(n_data) == 0)
			      dpnd_pkgs = add_depend_pkg(dpnd_pkgs, 
							 n_data->pkgid);
			}
		      else
			;	/* error */
		  } else
		{
		    /*
		     * unknown pkg specified as dependency
		     */
		}
	} else
	{   /* package not selected */

	    /*
	     * rdepends:
	     * for each rdependency of this package 
	     *    if rdependency package is selected 
	     *                 (pkgid, arch & version match) 
	     *       add package to list of unsat rdepends
	     */
	    for (dpnd = p_data->rdepends;
		 dpnd;
		 dpnd = dpnd->next)
		if (np = findnode(prod->packages, dpnd->pkgid))
		{
		    if (SELECTED(n_data) == 1)
		      if (dpnd->arch || dpnd->version)
			{
			  if (supports_arch(n_data->arch, dpnd->arch) &&
			      (strcmp(n_data->version, dpnd->version)==0))
			    dpnd_pkgs = add_depend_pkg(dpnd_pkgs,
						       p_data->pkgid);
			} else
			  dpnd_pkgs = add_depend_pkg(dpnd_pkgs, p_data->pkgid);
		} else
		{
		    /*
		     * unknown pkg specified as dependency
		     */
		}
	}
    }

#undef p_data
#undef n_data

    if (dpnd_pkgs!=(Depend *) NULL)
    {
    	set_depend_pkgs(dpnd_pkgs);
    	return(1);
    }
    else
        return(0);
}

static Depend  *dependencies = (Depend *) NULL;

void 
set_depend_pkgs(Depend * dpnd_pkgs)
{
    dependencies = dpnd_pkgs;
}

Depend         *
get_depend_pkgs(void)
{
    return (dependencies);
}

Depend         *
add_depend_pkg(Depend * dpnd_pkgs, char *pkgid)
{
    Depend         *dp = xcalloc(sizeof(Depend));
    Depend         *tmp, *last;

    dp->pkgid = pkgid;

    if (dpnd_pkgs == (Depend *) NULL)
	dpnd_pkgs = dp;
    else
    {
	for (last = tmp = dpnd_pkgs; tmp; last = tmp, tmp = tmp->next)
	    if ((strcmp(pkgid, tmp->pkgid) == 0))
	    {
		free(dp);	/* don't need */
		return (dpnd_pkgs);	/* duplicate */
	    }
	last->next = dp;
	dp->prev = last;
    }

    return (dpnd_pkgs);
}
