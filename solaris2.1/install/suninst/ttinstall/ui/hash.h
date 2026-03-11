#ifndef lint
#ident "@(#)hash.h 1.5 92/06/19"
#endif

/*
 * Copyright (c) 1991, Brian Berliner and Jeff Polk
 * 
 * You may distribute under the terms of the GNU General Public License as
 * specified in the README file that comes with the CVS 1.3 kit.
 */

/*
 * The number of buckets for the hash table contained in each list.  This
 * should probably be prime.
 */
#define NULL 		0
#define HASHSIZE	151

/*
 * Types of nodes
 */

#ifdef BSD

enum ntype
{
    UNKNOWN, HEADER
};
typedef enum ntype Ntype;

#else

#define 	UNKNOWN 0
#define 	HEADER 1

typedef int     Ntype;

#endif

#define xmalloc	malloc
struct node
{
    Ntype           type;
    struct node    *next;
    struct node    *prev;
    struct node    *hashnext;
    struct node    *hashprev;
    char           *key;
    char           *data;
    void            (*delproc) ();
};
typedef struct node Node;

struct list
{
    Node           *list;
    Node           *hasharray[HASHSIZE];
    struct list    *next;
};
typedef struct list List;

struct entnode
{
    char           *version;
    char           *timestamp;
    char           *options;
    char           *tag;
    char           *date;
};
typedef struct entnode Entnode;

extern Node    *getnode();	/* node = getnode();			 */
extern int      addnode();	/* exist_err = addnode(list, node);	 */
extern void     delnode();	/* delnode(node);			 */
extern Node    *findnode();	/* node = findnode(list, key);		 */
extern int      walklist();	/* errors = walklist(list, function);	 */
extern void     sortlist();	/* sortlist(list, compare);		 */
extern List    *getlist();	/* list = getlist();			 */
extern void     dellist();	/* dellist(&list);			 */
extern void     freenode();	/* freenode(node)			 */
