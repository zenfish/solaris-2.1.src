/*
 * Copyright (c) 1991 Sun Microsystems, Inc.
 */

#pragma ident	"@(#)bootprop.c	1.6	92/07/14 SMI" 

#include <sys/types.h>
#include <sys/promif.h>
#include <sys/bootconf.h>

extern struct memlist *vfreelistp, *pfreelistp, *pinstalledp;
extern char *v2path, *v2args, *kernname, *systype, *my_own_name;
extern int	vac;
extern int	cache_state;

#ifdef PROP_DEBUG
static int debug = 1;
#else PROP_DEBUG
#define debug	0
#endif PROP_DEBUG

#define	dprintf		if (debug) printf

/*
 *  Exported prototypes
 */
extern	int	bgetprop(struct bootops *, char *name, void *buf);
extern	int	bgetproplen(struct bootops *, char *name);
extern	char	*bnextprop(struct bootops *, char *name);

#define BOOT_BADPROP	-1
#define BOOT_SUCCESS	0
#define	BOOT_FAILURE	-1
#define NIL		0

static const struct bplist {
	char	*name;
	void	*val;
	u_int	size;
} bprop_tab[] = {

	"boot-args",		&v2args,		0,
	"boot-path",		&v2path,		0,
	"fstype",		&systype,		0,
	"whoami",		&my_own_name,		0,
	"virt-avail",		&vfreelistp,		0,
	"phys-avail",		&pfreelistp,		0,
	"phys-installed",	&pinstalledp,		0,
	"default-name",		&kernname,		0,
	"vac",			&vac,			sizeof (vac),
	"cache-on?",		&cache_state,		sizeof (int),
	"memory-update",	0,			0,
	0,			0,			0
};

/*
 *  These routines implement the boot getprop interface.
 *  They are designed to mimic the corresponding devr_{getprop,getproplen}
 *  functions.
 *  The assumptions is that the basic property is an unsigned int.  Other
 *  types (including lists) are special cases.
 */

int
bgetproplen(struct bootops *bop, char *name)
{
	int size = 0;
	struct bplist *p;
	struct memlist *ml;
	caddr_t lp;

	/* this prop has side effects only.  No length.  */
	if (!strcmp(name, "memory-update"))
		return (BOOT_SUCCESS);	

	for (p = (struct bplist *)bprop_tab; p->name != (char *)0; p++) {

		/* got a linked list?  */
		if ((!strcmp(name,"virt-avail") && !strcmp(name,p->name)) ||
		    (!strcmp(name,"phys-avail") && !strcmp(name,p->name)) ||
			(!strcmp(name,"phys-installed") && 
				!strcmp(name,p->name)) ) {

			for (ml = *((struct memlist **)p->val);
					ml != NIL; 
					ml = ml->next)

				/*
				 *  subtract out the ptrs for our local
				 *  linked list.  The application will
				 *  only see an array.
				 */
				size += (sizeof(struct memlist) - 
						2*sizeof(u_int));
			return (size);

		} else if (!strcmp(name,p->name)) {

			/* if we already know the size, return it */
			if (p->size != 0)
				return (p->size);
			else {
				/* don't forget the null termination */
				return (strlen(*((char **)p->val)) + 1);
			}
		}
	}
	printf("Property (%s) not supported by %s\n",name,my_own_name);
	return (BOOT_BADPROP);
}

int
bgetprop(struct bootops *bop, char *name, void *buf)
{
	struct bplist *p;
	struct memlist *ml;

	if (!strcmp(name, "memory-update")) {
/*
		dprintf("bgetprop:  updating memlists.\n");
*/
		update_memlist("virtual-memory", "available", &vfreelistp);
		update_memlist("memory", "available", &pfreelistp);
		return (BOOT_SUCCESS);
	}

        for (p = (struct bplist *)bprop_tab; p->name != (char *)0; p++) {

		/* gotta linked list? */
		if ((!strcmp(name,"virt-avail") && !strcmp(name,p->name)) ||
		    (!strcmp(name,"phys-avail") && !strcmp(name,p->name)) ||
			(!strcmp(name,"phys-installed") && 
				!strcmp(name,p->name)) ) {

			u_int *t = buf;

			for (ml = *((struct memlist **)p->val);
					ml != NIL; 
					ml = ml->next) {

				/* copy out into an array */
				*t++ = ml->address;
				*t++ = ml->size;
			}
			return (BOOT_SUCCESS);

		} else if (!strcmp(name, p->name)) {
			if (p->size != 0) {
				u_int *t = buf;
				*t = *(u_int *)p->val;
			} else {
				char *t = (char *)buf;

				strcpy((char *)t, *((char **)p->val)); 
			}
			return (BOOT_SUCCESS);
		}
	}
	return (BOOT_FAILURE);
}

/*
 *  If the user wants the first property in the list, he passes in a 
 *  null string.  The routine will always return a ptr to the name of the
 *  next prop, except when there are no more props.  In that case, it will
 *  return a null string.
 */
char *
bnextprop(struct bootops *bop, char *prev)
{
	struct bplist *p;
	
	/* user wants the firstprop */
	if (*prev == 0)
		return (bprop_tab->name);

        for (p = (struct bplist *)bprop_tab; p->name != (char *)0; p++) {

		if (!strcmp(prev,p->name)) 
			/*
			 * if prev is the last valid prop,
			 * we will return our terminator (0).
			 */
			return ((++p)->name);


	}
	return ((char *)0);
}
