#ident	"@(#)memlist.c	1.5	92/07/14 SMI"
/* Copyright (c) 1990 Sun Microsystems, Inc. */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/machparam.h>
#include <sys/promif.h>
#include <sys/pte.h>
#include <sys/openprom.h>	/* probably not needed */
#include <sys/bootconf.h>

#ifdef DEBUG
static int memlistdebug = 1;
#else DEBUG
#define memlistdebug  0
#endif DEBUG

#define	dprintf		if (memlistdebug) printf

#define NIL	0
#define roundup(x, y)   ((((x)+((y)-1))/(y))*(y)) 

extern caddr_t memlistpage;

extern struct memlist 	*vfreelistp, 	/* virtmem avail */
			*pfreelistp, 	/* physmem avail */
			*pinstalledp; 	/* physmem installed */

/* Always pts to the next free link in the headtable */
/* i.e. it is always memlistpage+tableoffset */
caddr_t tablep = (caddr_t)0;
static int table_freespace;

u_int	memory_avail = 0;

/*
 *	Function prototypes
 */
extern struct memlist *	fill_memlists(char *name, char *prop);
extern void 		sort_reglist(struct avreg *ar, int size);
extern struct memlist *	reg_to_list(struct avreg *a, int size);
extern void 		insert_node(struct memlist *node, 
				struct memlist *newnode);
extern caddr_t 		getlink(u_int n);
extern struct memlist *	get_min_node(struct memlist *list, caddr_t lo, 
				u_int size);
extern struct memlist *	search_list(struct memlist *list, struct memlist *request);
extern struct prom_memlist *	list_invert_sense(struct prom_memlist *list);
extern void		thread_links(struct memlist *list);
extern struct prom_memlist *	prom_memory_available(void);
extern struct prom_memlist *	prom_memory_physical(void);
extern struct prom_memlist *	prom_memory_virtual(void);

struct memlist *
fill_memlists(char *name, char *prop)
{
	dnode_t	node;
	struct memlist *al;
	struct avreg *ar;
	int i, len = 0;
	int links = 0;
	dnode_t sp[OBP_STACKDEPTH];
	pstack_t *stk;

	stk = prom_stack_init(sp, sizeof(sp));
	node = prom_findnode_byname(prom_rootnode(), name, stk);
	prom_stack_fini(stk);
	
	if (node == OBP_NONODE) {
		if (prom_getversion() > 0) {
			prom_panic("Cannot find node.\n");

		} else if (!strcmp(prop,"available") 
				&& !strcmp(name,"memory")) {

			struct prom_memlist *list, *dbug;
			struct avreg *ap;

			dbug = list = prom_memory_available();

			if (memlistdebug) {
				printf("physmem-avail:\n");
				do {
					printf("start = 0x%x, size = 0x%x list = 0x%x\n",
						dbug->address,dbug->size,dbug);
				} while (dbug = dbug->next);
			}

			do {
				ap = (struct avreg *)getlink(
					sizeof(struct avreg));
				/* if first link, then squirrel 
					away the ptr for later */
				if (links == 0)
					ar = ap;
				ap->type = 0;
				ap->start = list->address;
				ap->size = list->size;
				links++;
			} while (list = list->next);

		} else if (!strcmp(prop,"available") && 
				!strcmp(name,"virtual-memory")) {

			struct prom_memlist *list, *dbug, *inv_list;
			struct avreg *ap;

			dbug = list = prom_memory_virtual();

			if (memlistdebug) {
				printf("virtmem-avail: \n");
				do {
					printf("start = 0x%x, size = 0x%x list = 0x%x\n",
						dbug->address,dbug->size,dbug);
				} while (dbug = dbug->next);
			}

			if (prom_getversion() == 0)
				list = list_invert_sense(list);

			do {
				ap = (struct avreg *)getlink(sizeof(
						struct avreg));
				/* 
				 *  if first link, then squirrel 
				 *  away the ptr for later 
				 */
				if (links == 0)
					ar = ap;
				ap->type = 0;
				ap->start = list->address;
				ap->size = list->size;
				links++;
			} while (list = list->next);

		} else if (!strcmp(prop,"reg")  && 
				!strcmp(name,"memory")) {
			struct prom_memlist *list, *dbug;
			struct avreg *ap;

			dbug = list = prom_memory_physical();

			if (memlistdebug) {

				printf("physmem-installed: \n");
				do {
					printf("start = 0x%x, size = 0x%x list = 0x%x\n",
						dbug->address,dbug->size,dbug);
				} while (dbug = dbug->next);
			}

			do {
				ap = (struct avreg *)getlink(sizeof(
					struct avreg));
				/* if first link, then squirrel 
					away the ptr for later */
				if (links == 0)
					ar = ap;
				ap->type = 0;
				ap->start = list->address;
				ap->size = list->size;
				links++;
			} while (list = list->next);
		}
	} else {
		/*
		 * XXX  I know, I know.
		 * But this will get fixed when boot uses arrays, not lists.
		 */
		char buf[200];

			/* Read memory node, if it is there */
		if ((len = prom_getproplen(node, prop)) == 
						OBP_BADNODE)
			prom_panic("Cannot get list.\n");

		/* Oh, malloc, where art thou? */
		ar = (struct avreg *)buf;
		prom_getprop(node,prop,(caddr_t)ar);

		/* calculate the number of entries we will have */
		links = len / sizeof (struct avreg);
	}

	sort_reglist(ar, links);

	al = reg_to_list(ar, links);

	thread_links(al);

	return (al);
}

/*
 *  This routine just sews all of the memlist nodes
 *  together, both forw and back.
 */
void
thread_links(struct memlist *al)
{
	int i, links;
       	/*
         * We may have coalesced some nodes, so we gotta
	 * count the links again here.
	 * We rely on the fact that the first unused node
	 * is of size zero since we bzero'd the memory 
	 * before we used it.
	 */
       	for (i=0; al[i].size; i++) ;
        links = i;

        /* Now forward link all the nodes together */
        for (i=0; i<links-1; i++)
               al[i].next = &al[i+1];
 
        al[i].next = NIL;
 
        /* Now the backward links */
        for (i=links-1; i>0; i--)
                al[i].prev = &al[i-1];

        /* finish off the job */
        al[i].prev = NIL;

}

/*
 *  Returns the link that engulfs the given node.
 */
struct memlist *
node_in_list(struct memlist *list, struct memlist *node)
{
	while (list != NIL) {
		if (list->address > node->address && list->size >= node->size)
			return list;
		list = list->next;
	}
	return (struct memlist *)0;
}

/*
 *  Simple selection sort routine.
 *  Sorts avreg's into ascending order 
 */

void
sort_reglist(struct avreg *ar, int n)
{
	int i, j, min;
	struct avreg temp;

	for (i=0; i<n; i++) {
		min = i;

		for (j=i+1; j<n; j++) 
			if (ar[j].start < ar[min].start)
				min = j;

		/* Swap ar[i] and ar[min] */
		temp = ar[min];
		ar[min] = ar[i];
		ar[i] = temp;
	}
}

/* 
 *  This routine will convert our struct avreg's into
 *  struct memlists's.  And it will also coalesce adjacent
 *  nodes if possible.
 */
struct memlist *
reg_to_list(struct avreg *ar, int n)
{
	struct memlist *al;
	int i, size = 0;
	caddr_t addr = 0;
	int flag = 0, j = 0;

	if (n == 0)
		return (struct memlist *)0;

	if ((al = (struct memlist *)getlink(n*sizeof(struct memlist))) == 
				(struct memlist *)0)
			return (struct memlist *)0;
	else
		bzero(al, n*sizeof(struct memlist));

	for (i=0; i<n; i++) {
		if (i<n-1 && (ar[i+1].start == ar[i].size + ar[i].start)) {
			size += ar[i].size;
			if (!flag) {
				addr = (caddr_t)ar[i].start;
				flag++;
			}
			continue;	
		} else if (flag) {
			/* catch the last one on the way out of this iteration */
			size += ar[i].size;
		}

		al[j].address = flag ? (u_int)addr : (u_int)ar[i].start;
		al[j].size = size ? size : ar[i].size;
		al[j].next = NIL;
		al[j].prev = NIL;
		j++;
		size = flag = 0;
		addr = (caddr_t)0;
	}
	return al;
}

void
print_memlist(struct memlist *av)
{
	struct memlist *p = av;

	while (p != NIL) {
		printf("addr = %x, size = %x\n",p->address, p->size);
		p = p->next;
	}

}
/*
 *	This does a linear search thru the list until it finds
 *	a node that matches or engulfs the request addr and size.
 *	That node is returned.
 */
struct memlist *
search_list(struct memlist *list, struct memlist *request)
{
	while (list != (struct memlist *)NIL) {

		if ((list->address == request->address) && 
			(list->size >= request->size)) 
				break;	

		if ((list->address < request->address) && 
			((list->address + list->size) >= 
			(request->address + request->size)))
				break;

		list = list->next;
	}
	return	list;
}
/*
 *	This does a linear search thru the list until it finds
 *	a node whose startaddr lies above lo and whose size is 
 *	at least the size of the requested size. That node is returned.
 *	If no node is found, NIL is returned.
 */
struct memlist *
get_min_node(struct memlist *list, caddr_t lo, u_int size)
{
	struct memlist *n;

	for (n = list; n != NIL; n = n->next) {

		if ((u_int)lo >= n->address && 
			((u_int)lo + size) <= (n->address + n->size))
			return (n);

		/* skip over all nodes not meeting min requirement */
		if ((u_int)lo >= (n->address + n->size))
			continue;
		else
			return (n);
	}
	return (n);
}
/*
 *	Once we know if and my what node the request can be
 *	satisfied, we use this routine to stick it in.
 *	There is NO ERROR RETURN from this routine.
 *	The caller MUST call search_list() before this
 *	to assure success.
 */
void
insert_node(struct memlist *node, struct memlist *request)
{
	struct memlist *np;

	if (request->address == node->address) {

		/* See if we completely replace an existing node */
		/* if so, then just dork with pointers */
		/* there is no sizing to worry about */

		if (request->size == node->size) {
			if (node->prev != NIL) {
				node->prev->next = node->next;
				node->next->prev = node;	
			} else {
				node = node->next;
			}
			return;
		/* else our request is replacing the front half */
		} else {
			node->address = request->address + request->size;
			node->size -= request->size;
			return;
		}
	} else if ((request->address + request->size) == 
			(node->address + node->size)) {
		node->size -= request->size;
		return;
	}

	/* else we have to split a node */

	np = (struct memlist *)getlink(sizeof(struct memlist));

	/* setup the new data link and */
	/* point the new link at the larger node */
	np->address = request->address + request->size;
	np->size = (node->address + node->size) - 
			(request->address + request->size);
	np->next = node->next;
	np->prev = node;

	node->size = node->size - request->size - np->size;
	node->next = np;
	return;
}

/* allocate room for n bytes */
caddr_t
getlink(u_int n)
{
	caddr_t p;
	extern int pagesize;

	if (memlistpage == (caddr_t)0) {
		reset_alloc();
	/*
	 *  We want to put 3 pointers at the start of this space
	 *  so the kernel can find the headnodes.
	 */
		table_freespace = pagesize - sizeof(struct bsys_mem);
		tablep = memlistpage + sizeof(struct bsys_mem);
	}

	if (n == 0)
		return ((caddr_t)0);

	p = (caddr_t)tablep;
	
	table_freespace -= n;
	tablep += n;
	if (table_freespace <= 0)
		prom_panic("Boot: Table too damn big.\n");

	return (p);
}
struct prom_memlist *
list_invert_sense(struct prom_memlist *list)
{
	caddr_t va ;
	struct prom_memlist *inv_list, *mylist, *ret_list;
	extern caddr_t hole_start, hole_end;

	/* Splatt */
	/* XXX */
	inv_list = ret_list = mylist = (struct prom_memlist *)
			getlink(sizeof(struct prom_memlist));
	inv_list->address = 0;
	inv_list->size = (u_int)hole_start;
		
	va = hole_end;

	while (va != (caddr_t)0 && list) {
		inv_list = (struct prom_memlist *)
			getlink(sizeof(struct prom_memlist));
		mylist->next = inv_list;
		mylist = mylist->next;
		inv_list->address = (u_int)va;
		inv_list->size = list->address - (u_int)va;
		va = (caddr_t)(list->address + list->size) ;
		if (!(list = list->next)) {
			inv_list = (struct prom_memlist *)
				getlink(sizeof(struct prom_memlist));
			mylist->next = inv_list;
			mylist = mylist->next;
			inv_list->address = (u_int)va;
			inv_list->size = (u_int)((caddr_t)0 - va);
			break;
		}
	}

	mylist->next = NIL;

	return ret_list;
}

void
coalesce_list(struct memlist *list)
{
	while (list && list->next) {
		while (list->address + list->size == 
				list->next->address) {

			list->size += list->next->size;
			if (list->next->next) {
				list->next->next->prev = list;
				list->next = list->next->next;
			} else {
				list->next = NIL;
				return;
			}
		}
		list = list->next;
	}
}
