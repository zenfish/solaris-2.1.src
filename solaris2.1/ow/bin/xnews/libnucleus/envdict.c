#ident "@(#)envdict.c	24.8 91/07/07 LIBNUCLEUS SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <NeWS/PostScript.h>
#include <NeWS/input.h>
#include <NeWS/environ.h>

#include <string.h>

struct environment *currentenvironment;
static int env_size, env_alloc;

/*
 * returns NULL if a environment with "name" has already been alloc'ed 
 */

struct environment *
alloc_environment(name)
    register char *name;
{
    register int i;

    /* BUG FIXED: alloc_environment did not handle VMerror */
    /* BUG: alloc_environment does not distinguish VMerror from duplicate name */

    for (i=0; i<env_size; i++) {
        if (strcmp(currentenvironment[i].devname, name) == 0)
            return NULL;
    }

    if (env_size >= env_alloc) {
        register int new_size;
        register struct environment *new_env;

        new_size = (env_alloc == 0) ? 2 : (env_alloc + 2);

        if (currentenvironment == NULL) {
            new_env = (struct environment *)
                palloc(server_pool, new_size * sizeof(struct environment));
        } else {
            new_env = (struct environment *)
                prealloc((char *) currentenvironment,
                    new_size * sizeof(struct environment));
        }


        if (new_env == NULL)
            return NULL;

        env_alloc = new_size;
        currentenvironment = new_env;
    }

    currentenvironment[env_size].devname = (char *)
        palloc(server_pool, strlen(name)+1);

    if (currentenvironment[env_size].devname == NULL)
        return NULL;

    strcpy(currentenvironment[env_size].devname, name);

    return (&currentenvironment[env_size++]);
}


/*
 * most of this stuff is for X support.  It probably should be in X11,
 * but it links in much easier here.
 */

int
findfirstenvironment(type)
	enum dev_type type;
{
	int i;

	for (i=0; i<env_size; i++)
		if (currentenvironment[i].type == type)
			return(i);
	return(-1);
}




initialize_environdict()
{
}

