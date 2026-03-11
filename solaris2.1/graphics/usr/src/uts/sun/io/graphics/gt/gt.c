#ident  "@(#)gt.c  1.1 92/09/23 SMI"
/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * gt.c (SVR4 version) - includes the following:
 *	the gt (hawk) device driver.
 *	the gt segment driver to handle accelerated (gta) segments.
 *	the gt segment driver to handle vm unbacked (gtx) segments.
 *	the gt hat layer: drives the gt mmu (ATU).
 *	the gt pagedaemon: a kernel mode process.
 *	the gt scheduler: a kernel mode process.
 *	support routines private to gt.c shared by the above.
 */

/*
 * Wish List:
 *	Make modunloadable
 *	Confirm support for multiple gt units
 * 	MT HOT support
 *	Make all list heads struct gt_list instead of full fledged 
 *		members of the lists.
 *	Utilize the new list management routines for all the lists.
 */

/*
 * Configuration Switches:
 */
#define	GT_MT_SAFE		/* required unless GT_MT_HOT is on  */
#define	GT_STATISTICS_ON 1	/* 1 = counts, 2 = counts+timing    */
#define	GT_ERROR_MSG_ON		/* turn off for no error messages   */
#if !defined(WARLOCK) && !defined(LOCKNEST)
#define	GT_DEBUG_ON		/* turn off for dramatic compaction */
#endif
#undef	USE_CMN_ERR		/* try it out, see which is better  */
#define	DEVELOPMENT_ONLY	/* always off for integrated code   */
#define	GT_USE_COND_VAR		/* use cv instead of sleep/wakeup   */
#undef	GT_USE_DDI_SOFT_STATE	/* use builtin ddi softc functions  */
#define	BELOW_TOP_32M_HACK	/* make addr of softc below top 32M */
#define	GT_USE_HAT_MUTEX	/* use hat_mutex instead of splvm() */
#define	GT_USE_HAT_OPS		/* use hat_ops instead of sunm_xxx  */
#undef	GT_RECURSIVE_MUTEX_PROT	/* protect against recursive mutexs */
#define FBIOGPIXRECT_PLANEGROUP_INIT /* XXX			    */
/*#define GT_USE_HAT_PROBE	!* new hat entry point in alpha3.2  */


/********************************************************************/
/********************************************************************/
/*******************                              *******************/
/*******************     INCLUDES AND DEFINES     *******************/
/*******************                              *******************/
/********************************************************************/
/********************************************************************/


#include <sys/param.h>
#include <sys/types.h>
#include <sys/errno.h>
#include <sys/sysmacros.h>
#include <sys/pr_impl_util.h>
#include <sys/cmn_err.h>
#include <sys/varargs.h>
#include <sys/t_lock.h>
#include <sys/autoconf.h>
#include <sys/conf.h>
#include <sys/kmem.h>
#include <sys/pixrect.h>
#include <sys/fbio.h>
#include <sys/ddi.h>
#include <sys/ddi_impldefs.h>
#include <sys/sunddi.h>
#include <sys/devops.h>
#include <sys/cpu.h>
#include <sys/stat.h>
#include <sys/thread.h>
#include <sys/proc.h>
#include <sys/modctl.h>
#include <sys/map.h>
#include <vm/seg_vn.h>
#include <sys/seg_drv.h>
#include <sys/graphics/lightpenreg.h>
#include <sys/pr_planegroups.h>
#include <sys/memvar.h>
#include <sys/pte.h>
#include <vm/hat.h>
#include <sys/mmu.h>
#include <sys/vmmac.h>

#ifdef	sun4c
#include <vm/hat_sunm.h>
#endif	/* sun4c */
#ifdef	sun4m
#include <vm/hat_srmmu.h>
#endif	/* sun4m */
/* ADDINC (ADD INCLUDES) XXX */

#include <sys/graphics/gtreg.h>
#include <sys/graphics/gtseg.h>
#include <sys/graphics/gtmcb.h>
#include <sys/graphics/gtvar.h>

#ifdef	NOTDEF
#include <sys/debug.h>
#include <sys/time.h>
#include <sys/buf.h>
#include <sys/systm.h>
#include <sys/file.h>
#include <sys/uio.h>
#include <sys/ioctl.h>
#include <sys/user.h>
#include <sys/vmmac.h>
#include <sys/mman.h>
#include <sys/cred.h>
#include <sys/open.h>
#include <sys/stat.h>
#include <sys/vnode.h>
#include <sys/mmu.h>
#include <sys/enable.h>
#include <sys/eeprom.h>
#include <vm/as.h>

#endif	NOTDEF

#ifdef	GT_DEBUG_ON
void	prom_printf(char *fmt, ...);

#ifdef	USE_CMN_ERR
#define DEBUGT(trace_id, args) _STMT( \
		if (gt_tracelvl & (trace_id)) \
			gt_debug_msg args; )
#else	USE_CMN_ERR
#define DEBUGT(trace_id, args) _STMT( \
		if (gt_tracelvl & (trace_id)) \
			prom_printf args; )
#endif	USE_CMN_ERR
#else	GT_DEBUG_ON
#define DEBUGT(trace_id, args) /* nothing */
#endif /* GT_DEBUG_ON */

#ifdef	GT_DEBUG_ON

/*
 * Single trace specifiers for gt_tracelvl:
 */
/* Global Events		  XX        */
#define	TRACE_ERROR		0x80000000
#define	TRACE_STATS		0x40000000
#define	TRACE_MODLOAD		0x20000000
#define	TRACE_INIT		0x10000000
#define	TRACE_KMEM		0x08000000
#define	TRACE_MUTEX		0x04000000
#define	TRACE_CV		0x02000000
#define	TRACE_FINI		0x01000000

/* Initialization/Shutdown	    XX      */
#define	TRACE_gt_identify	0x00800000
#define	TRACE_gt_probe		0x00800000
#define	TRACE_gt_reset		0x00800000
#define	TRACE_gt_attach		0x00400000
#define	TRACE_gt_detach		0x00400000
#define	TRACE_gt_driver_init	0x00400000

/*				      XX    */
#define	TRACE_gt_poll		0x00008000
#define	TRACE_gt_loadkmcb	0x00004000
#define	TRACE_gt_scheduler	0x00002000
#define	TRACE_gt_pagedaemon	0x00001000
#define	TRACE_gt_hat		0x00000800

/*				        XX  */
#define	TRACE_mutex_recursion	0x00000010
#define	TRACE_gt_open		0x00000008
#define	TRACE_gt_close		0x00000004
#define	TRACE_gt_info		0x00000002
#define	TRACE_getsoftc_p	0x00000001

#define	TRACE_gt_ioctl		0x00010000
#define	TRACE_gt_debug		0x00020000
#define	TRACE_gt_pixrct		0x00040000

/* ADDTRACE XXX fix values above */

/*
 * Group specifiers for gt_tracelvl: (may add new combinations)
 */
#define	TRACE_ALL		0xffffffff
#define	TRACE_DEFAULT		0

u_int gt_tracelvl = TRACE_DEFAULT;	/* pokeable global, init to default */

#endif /* GT_DEBUG_ON */

#ifdef	GT_MT_SAFE
#ifdef	GT_DEBUG_ON
#define	GT_GLOBAL_MUTEX_ENTER	gt_mutex_enter(&gt_global_mutex, \
				  &gt_global_mutex_trace, __LINE__)
#define	GT_GLOBAL_MUTEX_EXIT	gt_mutex_exit(&gt_global_mutex, \
				  &gt_global_mutex_trace, __LINE__)
#else	GT_DEBUG_ON
#define	GT_GLOBAL_MUTEX_ENTER	mutex_enter(&gt_global_mutex)
#define	GT_GLOBAL_MUTEX_EXIT	mutex_exit(&gt_global_mutex)
#endif	GT_DEBUG_ON
#else	GT_MT_SAFE
#define	GT_GLOBAL_MUTEX_ENTER	/* nothing */
#define	GT_GLOBAL_MUTEX_EXIT	/* nothing */
#endif	GT_MT_SAFE

#ifdef	GT_ERROR_MSG_ON
#define	GT_ERROR(trace_id, args) _STMT( gt_error_msg args; )
#else	GT_ERROR_MSG_ON
#define GT_ERROR(trace_id, args) /* nothing */
#endif	GT_ERROR_MSG_ON

#ifdef GT_DEBUG_ON
u_int gt_debug = 0;		/* pokeable global, init to default */

#define	DEBUGF(level, args)	_STMT(if (gt_debug >= (level)) prom_printf args;)
#define ASSERT2(e)		_STMT(if(!(e)) \
  prom_printf("gt: assertion failed \"%s\", line %d\n",#e,__LINE__);)
#define	DEBUG	1
#else
#define	DEBUGF(level, args)
#define ASSERT2(e)
#endif


/********************************************************************/
/********************************************************************/
/*******************                              *******************/
/*******************      DEBUGGING FACILITY      *******************/
/*******************                              *******************/
/********************************************************************/
/********************************************************************/



/* memory-leak testing */

#ifdef GT_DEBUG_ON
static	int	total_memory = 0 ;

static caddr_t
my_kmem_zalloc(size,flag,line)
	int	size, flag, line ;
{
	caddr_t rval ;
	total_memory += size ;
	rval = kmem_zalloc(size,flag) ;
	DEBUGT(TRACE_KMEM, ("zalloc line %d, %d bytes at %x, total=%d\n",
		line, size, rval, total_memory));
	return rval ;
}

static caddr_t
my_kmem_alloc(size,flag, line)
	int	size, flag, line ;
{
	caddr_t rval ;
	total_memory += size ;
	rval = kmem_alloc(size,flag) ;
	DEBUGT(TRACE_KMEM, ("alloc line %d, %d bytes at %x, total=%d\n",
		line, size, rval, total_memory));
	return rval ;
}

static	void
my_kmem_free(ptr,size,line)
	caddr_t	ptr ;
	int	size, line ;
{
	total_memory -= size ;
	DEBUGT(TRACE_KMEM, ("free line %d, %d bytes at %x, total=%d\n",
		line, size, ptr, total_memory));
	kmem_free(ptr, size) ;
}

#define	kmem_zalloc(size,flag)	my_kmem_zalloc(size, flag, __LINE__)
#define	kmem_alloc(size, flag)	my_kmem_alloc(size, flag, __LINE__)
#define	kmem_free(ptr,size)	my_kmem_free(ptr, size, __LINE__)



/* mutex testing */


static	int	last_enter ;
static	int	last_exit ;

static void
my_mutex_enter(mp,line)
	kmutex_t	*mp ;
	int	line ;
{
	DEBUGT(TRACE_MUTEX, ("entering mutex %x at %d\n",mp, line));

#ifdef GT_RECURSIVE_MUTEX_PROT
	if (MUTEX_HELD(mp) && mutex_owned(mp))
	    {
	    if (gt_tracelvl & TRACE_mutex_recursion) /* was TRACE_MUTEX */
	    prom_printf(
	      "gt: mutex %x already held at %d, last entered at %d\n",
	      mp, line, last_enter);
	    }
	else
#endif
	    mutex_enter(mp) ;
	last_enter = line ;
}

static void
my_mutex_exit(mp, line)
	kmutex_t	*mp ;
	int	line ;
{
	DEBUGT(TRACE_MUTEX, ("exiting mutex %x at %d\n",mp, line));
#ifdef GT_RECURSIVE_MUTEX_PROT
	if (!(MUTEX_HELD(mp) && mutex_owned(mp)))
	    {
	    if (gt_tracelvl & TRACE_mutex_recursion) /* was TRACE_MUTEX */
		prom_printf("gt: mutex %x not held at %d, last exited at %d\n", mp, line, last_exit);
	    }
	else
#endif
	    mutex_exit(mp) ;
	last_exit = line ;
}

static void
my_mutex_init(mp, desc, type, weight, line)
kmutex_t	*mp;
char		*desc;
kmutex_type_t	type;
void		*weight;
int		line;
{
	DEBUGT(TRACE_MUTEX, ("initializing %s mutex %x at %d\n",desc, mp, line));
	mutex_init(mp,desc,type,weight);
}

static void
my_mutex_destroy(mp, line)
	kmutex_t	*mp ;
	int	line ;
{
	DEBUGT(TRACE_MUTEX, ("destroying mutex %x at %d\n",mp, line));
	mutex_destroy(mp);
}



/* condition variable testing */


static void
my_cv_init(cvp, name, type, arg, line)
kcondvar_t	*cvp;
char		*name;
kcv_type_t	type;
void		*arg;
int		line;
{
	DEBUGT(TRACE_CV, ("initializing %s cv %x at %d\n", name, cvp, line));
	cv_init(cvp,name,type,arg);
}

static kcondvar_t *
my_cv_alloc(name, type, arg, line)
char		*name;
kcv_type_t	type;
void		*arg;
int		line;
{
	register kcondvar_t	*cvp;

	cvp = cv_alloc(name,type,arg);
	DEBUGT(TRACE_CV, ("alloc,init %s cv %x at %d\n", name, cvp, line));
	return(cvp);
}

static void
my_cv_destroy(cvp, line)
kcondvar_t	*cvp;
int		line;
{
	DEBUGT(TRACE_CV, ("destroying cv %x at %d\n", cvp, line));
	cv_destroy(cvp);
}

static void
my_cv_free(cvp, line)
kcondvar_t	*cvp;
int		line;
{
	DEBUGT(TRACE_CV, ("destroy,free cv %x at %d\n", cvp, line));
	cv_free(cvp);
}

static void
my_cv_signal(cvp, line)
kcondvar_t	*cvp;
int		line;
{
	DEBUGT(TRACE_CV, ("signaling cv %x at %d\n", cvp, line));
	cv_signal(cvp);
}

static void
my_cv_wait(cvp, lp, line)
kcondvar_t	*cvp;
kmutex_t	*lp;
int		line;
{
	int	we_got_mutex_for_caller = 0;

	DEBUGT(TRACE_CV, ("waiting on cv %x with mutex %x at %d\n", cvp, lp, line));
#ifdef GT_RECURSIVE_MUTEX_PROT
	if (!(MUTEX_HELD(lp) && mutex_owned(lp))) {
	    we_got_mutex_for_caller = 1;
	    mutex_enter(lp) ;
	}
#endif
	cv_wait(cvp,lp);

	DEBUGT(TRACE_CV, ("awakened by cv %x with mutex %x at %d\n", cvp, lp, line));
#ifdef GT_RECURSIVE_MUTEX_PROT
	if (we_got_mutex_for_caller)
	    mutex_exit(lp) ;
#endif
}

static int
my_cv_wait_sig(cvp, lp, line)
kcondvar_t	*cvp;
kmutex_t	*lp;
int		line;
{
	int	we_got_mutex_for_caller = 0;
	int	rc;

	DEBUGT(TRACE_CV, ("waiting on cv %x with mutex %x at %d\n", cvp, lp, line));
#ifdef GT_RECURSIVE_MUTEX_PROT
	if (!(MUTEX_HELD(lp) && mutex_owned(lp))) {
	    we_got_mutex_for_caller = 1;
	    mutex_enter(lp) ;
	}
#endif
	rc = cv_wait_sig(cvp,lp);

	DEBUGT(TRACE_CV, ("awakened%s by cv %x with mutex %x at %d\n",
			    rc == 0 ? " (by signal)":"", cvp, lp, line));
#ifdef GT_RECURSIVE_MUTEX_PROT
	if (we_got_mutex_for_caller)
	    mutex_exit(lp) ;
#endif

	return(rc);
}

#define	mutex_enter(mp)	my_mutex_enter(mp,__LINE__)
#define	mutex_exit(mp)	my_mutex_exit(mp,__LINE__)
#define	mutex_init(mp,desc,type,weight)	\
	my_mutex_init(mp,desc,type,weight,__LINE__)
#define	mutex_destroy(mp)	my_mutex_destroy(mp,__LINE__)

#define	cv_init(cvp, name, type, arg)	my_cv_init(cvp, name, type,arg,__LINE__)
#define	cv_alloc(name, type, arg)	my_cv_alloc(name, type, arg,__LINE__)
#define	cv_destroy(cvp)			my_cv_destroy(cvp,__LINE__)
#define	cv_free(cvp)			my_cv_free(cvp,__LINE__)
#define	cv_signal(cvp)			my_cv_signal(cvp,__LINE__)
#define	cv_wait(cvp, lp)		my_cv_wait(cvp, lp,__LINE__)
#define	cv_wait_sig(cvp, lp)		my_cv_wait_sig(cvp, lp,__LINE__)

#endif /* GT_DEBUG_ON */

#ifdef	GT_DEBUG_ON
/*
 * gt_debug_msg() - modeled after cmn_err()
 */
static void
gt_debug_msg(char *fmt, ...)
{
	va_list adx;

#ifndef	LOCKNEST
	va_start(adx, fmt);
	vcmn_err(CE_CONT, fmt, adx);
	va_end(adx);
#endif	LOCKNEST
}
#endif	/* GT_DEBUG_ON */


#ifdef	GT_ERROR_MSG_ON
/*
 * gt_error_msg() - modeled after cmn_err()
 *
 * Poke the global variable gt_panic_on_err to a non zero
 * value to create a panic on any error.
 */
u_char	gt_panic_on_err = 0;	/* default is don't panic */
static void
gt_error_msg(char *fmt, ...)
{
	va_list adx;

#ifndef	LOCKNEST
	va_start(adx, fmt);
	if (gt_panic_on_err)
	{
		vcmn_err(CE_PANIC, fmt, adx);
	}
	else
	{
		vcmn_err(CE_WARN, fmt, adx);
	}
	va_end(adx);
#endif	LOCKNEST
}
#endif	/* GT_ERROR_MSG_ON */

#ifdef GT_DEBUG_ON
/*
 * Mutex tracing: Locate double entry or exit points.
 */
struct mutex_trace {
	char	*mutex_name;	/* name for use in error messages   */
	u_short	last_enter;	/* will hold source file line number*/
	u_short	last_exit;	/* will hold source file line number*/
};

static struct mutex_trace	gt_global_mutex_trace = {
	"gt_global_mutex",	/* initialize */
	0,			/* initialize */
	0			/* initialize */
};

/*
 * gt_mutex_enter() - debugging - track for multiple mutex entry
 *
 * INPUT:	mutex_p - pointer to the mutex structure
 *		mutex_trace_p - pointer to the tracing structure
 *		line_no - the line number as inserted by cpp
 *
 * OUTPUT:	Diagnostic messages if multiple entry to the
 *		same mutex without interviening exit.
 *
 * RETURN:	None
 */
static void
gt_mutex_enter(
	kmutex_t		*mutex_p,
	struct mutex_trace	*mutex_trace_p,
	u_short			line_no)
{
	DEBUGT(TRACE_MUTEX, ("entering %s at gt.c line%d\n", 
				mutex_trace_p->mutex_name, line_no));

#ifdef GT_RECURSIVE_MUTEX_PROT
	if ( MUTEX_HELD(mutex_p)  &&  mutex_owned(mutex_p) )
	{
		/* first was GT_ERROR(), then was TRACE_MUTEX */
		DEBUGT(TRACE_mutex_recursion,
		  ("gt_mutex_enter: %s reentry at %d, entry at %d\n",
			mutex_trace_p->mutex_name, line_no,
			mutex_trace_p->last_enter));
	}
	else
#endif
	{
		mutex_enter(mutex_p);
		mutex_trace_p->last_enter = line_no;
	}
}

/*
 * gt_mutex_exit() - debugging - track for multiple mutex exit
 *
 * INPUT:	mutex_p - pointer to the mutex structure
 *		mutex_trace_p - pointer to the tracing structure
 *		line_no - the line number as inserted by cpp
 *
 * OUTPUT:	Diagnostic messages if multiple exit from the
 *		same mutex without interviening entry.
 *
 * RETURN:	None
 */
static void
gt_mutex_exit(
	kmutex_t		*mutex_p,
	struct mutex_trace	*mutex_trace_p,
	u_short			line_no)
{
	DEBUGT(TRACE_MUTEX, ("exiting %s at gt.c line%d\n", 
				mutex_trace_p->mutex_name, line_no));

#ifdef GT_RECURSIVE_MUTEX_PROT
	if (!(MUTEX_HELD(mutex_p) && mutex_owned(mutex_p)))
	{
		/* first was GT_ERROR, then was TRACE_MUTEX */
		DEBUGT(TRACE_mutex_recursion,
		  ("gt_mutex_exit: %s reexit at %d, exit at %d\n",
			mutex_trace_p->mutex_name, line_no,
			mutex_trace_p->last_enter));
	}
	else
#endif
	{
		mutex_exit(mutex_p);
		mutex_trace_p->last_exit = line_no;
	}
}

#endif GT_DEBUG_ON


/********************************************************************/
/********************************************************************/
/*******************                              *******************/
/*******************   LIST MANAGEMENT FACILITY   *******************/
/*******************                              *******************/
/********************************************************************/
/********************************************************************/

/*
 * This is the (new) linked list management facility.
 * While the previous facility remains, it is renamed to "gtolist".
 *
 * General:
 *	Each node to be placed on a gt style list must include
 *	as a structure member one struct gt_list for each linked
 *	list that the node can be on at the same time.
 */
struct gt_list {
	struct gt_list  *l_next;	/* ptr to next node on list */
	struct gt_list  *l_prev;	/* ptr to last node of list */
	struct gt_list  *l_head;	/* ptr to the head of list  */
	unsigned long	l_offset;	/* byte offset of gt_list   */
					/* struct into active nodes */
};

/*
 * Private data usage:
 *	l_next and l_prev point to the struct gt_list within adjacent
 *	nodes on the list. Both may point to the address of the head.
 *	l_head always points to the head, which consists of just a 
 *	struct gt_list, not a full node.
 *
 *	l_offset is the number of bytes from the address
 *	of a node on the list to the struct gt_list within that node.
 *
 * Finding the head:
 *	Given a pointer to any node, the list management macros can 
 *	find the head as node_p->l_head.
 *	We can test for the head with just a pointer to the struct
 *	gt_list member within any node by checking for equality of 
 *	node_p->l_head with node_p.
 *
 * Initialization of the list head:
 *	l_next, l_prev, and l_head all point to the head of the list,
 *	which is NOT an active node.
 *	l_offset is initialized to the offset of the struct gt_list 
 *	within nodes on this list. This is the state of an EMPTY list.
 *	If the nodes can be on two or more lists simultaneously. then
 *	the value of l_offset will be different in each list head.
 *
 * Finding nodes:
 *	By subtracting l_offset from the value of a l_next or l_prev
 *	pointer, the address of the desired node is calculated. this 
 *	of course is not valid for the head.
 *
 * Adding nodes:
 *	l_next and l_prev point to adjacent nodes on the list, both
 *	of which may be the head. l_head always points to the head, 
 *	so we can test for the head with just a pointer to any node.
 *	l_offset is copied from the head into each added node.
 *
 * Deleting nodes:
 *	Any node other than the head may be deleted by unlinking it
 *	from the adjacent nodes, and linking the adjacent nodes 
 *	together. The head may never be deleted.
 *
 * LIST OPERATIONS:
 * 
 *   GT_LIST_HEAD_INIT     Initialize a list head
 *   GT_LIST_PREV          Obtain the starting addr of the prev node
 *   GT_LIST_NEXT          Obtain the starting addr of the next node
 *   GT_LIST_INSERT_PREV   Insert a newnode before node
 *   GT_LIST_INSERT_NEXT   Insert a newnode after node
 *   GT_LIST_PREPEND	   Insert newnode at front of list(after head)
 *   GT_LIST_APPEND	   Insert newnode at end of list (before head)
 *   GT_LIST_REMOVE        Remove a node from a list (never the head)
 *   GT_TRAVERSE_LIST	   Traverse the list starting at the first
 *			   node after the head, and continuing around
 *				to the last node before the head
 */

#define OFFSETOF(struct_type, member)				     \
	((unsigned) &((struct struct_type *) 0)->member)

/*
 * Head_p is the address of the list head, (a struct gt_list).
 * List_member is the name of the the struct gt_list member of 
 * struct struct_type for nodes that will be on the list other 
 * than the head.
 */
#define GT_LIST_HEAD_INIT(head_p, struct_type, list_member)	     \
	(head_p)->l_next = (head_p)->l_prev = 			     \
	(head_p)->l_head = (head_p); 				     \
	(head_p)->l_offset = OFFSETOF(struct_type, list_member)

/*
 * Nodes on the list other than the head are of struct struct_type.
 * List_p is the address of the list member of struct_type.
 *
 * WARNING: GT_LIST_NEXT and GT_LIST_PREV do not test for the head.
 * Their value will be bogus when the node moved to is the head.
 */
#define GT_LIST_PREV(list_p, struct_type)			     \
	((struct struct_type *)					     \
	(((char *)((list_p)->l_prev)) - ((list_p)->l_offset)))

#define GT_LIST_NEXT(list_p, struct_type)			     \
	((struct struct_type *)					     \
	(((char *)((list_p)->l_next)) - ((list_p)->l_offset)))

/*
 * List_p is the address of the list member for the node already 
 * on the list. Newnode_p is the starting address of the new node
 * to put on the list.
 */
#define GT_LIST_INSERT_PREV(list_p, newnode_p)			     \
	{	struct gt_list	*new_list_p;			     \
		new_list_p = (struct gt_list *)			     \
			(((char *)(newnode_p))+((list_p)->l_offset));\
		new_list_p->l_next = (list_p);			     \
		new_list_p->l_prev = (list_p)->l_prev;		     \
		((list_p)->l_prev)->l_next = new_list_p;	     \
		(list_p)->l_prev = new_list_p;			     \
		new_list_p->l_offset = (list_p)->l_offset;	     \
		new_list_p->l_head = (list_p)->l_head;		     \
	}

#define GT_LIST_INSERT_NEXT(list_p, newnode_p)			     \
	{	struct gt_list	*new_list_p;			     \
		new_list_p = (struct gt_list *)			     \
			(((char *)(newnode_p))+((list_p)->l_offset));\
		new_list_p->l_prev = (list_p);			     \
		new_list_p->l_next = (list_p)->l_next;		     \
		((list_p)->l_next)->l_prev = new_list_p;	     \
		(list_p)->l_next = new_list_p;			     \
		new_list_p->l_offset = (list_p)->l_offset;	     \
		new_list_p->l_head = (list_p)->l_head;		     \
	}

#define GT_LIST_PREPEND(list_p, newnode_p)			     \
	GT_LIST_INSERT_NEXT(((list_p)->l_head), newnode_p)

#define GT_LIST_APPEND(list_p, newnode_p)			     \
	GT_LIST_INSERT_PREV(((list_p)->l_head), newnode_p)

#define GT_LIST_REMOVE(list_p)					     \
	((list_p)->l_prev)->l_next = (list_p)->l_next;		     \
	((list_p)->l_next)->l_prev = (list_p)->l_prev

/*
 * The variable list_p (struct gt_list *) traverses the list structs,
 * and holds our place in the list. The variable node_p is assigned
 * the address of the start of each node in turn. It can be thought 
 * of as traversing the nodes pointing to structs of type struct_type.
 * In the event that the list is empty, the value of node_p will not
 * be altered, and the body of the for loop will not be executed.
 * Head_p is the address of the list head, (a struct gt_list).
 *
 * Example:
 *
 *	node_pv = NULL;
 *	GT_TRAVERSE_LIST(list_pv, node_pv, struct_type, head_p)
 *	{
 *		printf("node at 0x%x\n", node_pv);
 *	}
 *
 *	if (node_pv == NULL)
 *	{
 *		printf("list is empty");
 *	}
 */
#define GT_TRAVERSE_LIST(list_pv, node_pv, struct_type, head_p)	     \
	for ( (list_pv) = (head_p)->l_next ;			     \
	      ((list_pv) != (list_pv)->l_head) && 		     \
	      (node_pv = 					     \
		    GT_LIST_NEXT((list_pv)->l_prev, struct_type)) ;  \
	      (list_pv) = (list_pv)->l_next			     )

/*
 * The old list manager code...
 *
 * The old lists are doubly-linked with heads. The heads are full
 * fledged though unused members of the lists and must be present
 * even when the  list is empty (we need to change this).
 *
 * list operations:
 *
 *   GT_OLIST_HEAD_INIT		Initialize a list head
 *   GT_OLIST_PREV		Obtain the address of the prev node
 *   GT_OLIST_NEXT		Obtain the address of the next node
 *   GT_OLIST_INSERT_PREV	Insert a newnode before node
 *   GT_OLIST_INSERT_NEXT	Insert a newnode after node
 *   GT_OLIST_REMOVE		Remove a node from a list
 */
struct gtolist {
	struct gtolist	*l_next;
	struct gtolist	*l_prev;
};

#define OFFSETOF(type, member)					     \
	((unsigned) &((struct type *) 0)->member)

/* since a cast does not work with lvalue in ANSI-C */
/* took out (struct gtolist *) on front of 2nd line */
#define GT_OLIST_HEAD_INIT(node, type, list)			     \
	((struct type *) (node))->list.l_next =			     \
	((struct type *) (node))->list.l_prev =			     \
	(struct gtolist *) &(((struct type *) (node))->list)

#define GT_OLIST_NEXT(node, type, list)				     \
	((struct type *)					     \
	((char *) (((struct type *) (node))->list.l_next) -	     \
	OFFSETOF(type, list)))

#define GT_OLIST_PREV(node, type, list)				     \
	((struct type *)					     \
	((char *) (((struct type *) (node))->list.l_prev) -	     \
	OFFSETOF(type, list)))

#define GT_OLIST_INSERT_NEXT(node, newnode, type, list)		     \
	gtolistinsert_next(					     \
	(struct gtolist *) &(((struct type *) (node))->list),	     \
	(struct gtolist *) &(((struct type *) (newnode))->list) )

#define GT_OLIST_INSERT_PREV(node, newnode, type, list)		     \
	gtolistinsert_prev(					     \
	(struct gtolist *) &(((struct type *) (node))->list),	     \
	(struct gtolist *) &(((struct type *) (newnode))->list) )

#define GT_OLIST_REMOVE(node, type, list)			     \
	gtolistremove(						     \
	(struct gtolist *) &(((struct type *) (node))->list) )


/*
 * Insert a list element to right of node
 */
static void
gtolistinsert_next(node, newnode)
	struct gtolist 	*node;
	struct gtolist	*newnode;
{
	newnode->l_prev		= node;
	newnode->l_next		= node->l_next;
	(node->l_next)->l_prev	= newnode;
	node->l_next		= newnode;
}


/*
 * Insert a list element to left of node
 */
static void
gtolistinsert_prev(node, newnode)
	struct gtolist 	*node;
	struct gtolist	*newnode;
{
	newnode->l_next		= node;
	newnode->l_prev		= node->l_prev;
	(node->l_prev)->l_next	= newnode;
	node->l_prev		= newnode;
}


/*
 * Remove node from its list
 */
static void
gtolistremove(node)
	struct gtolist *node;
{
	(node->l_prev)->l_next = node->l_next;
	(node->l_next)->l_prev = node->l_prev;
}


/********************************************************************/
/********************************************************************/
/*******************                              *******************/
/******************* DATA STRUCTURES AND DEFINES  *******************/
/*******************                              *******************/
/********************************************************************/
/********************************************************************/

/*
 * Standardize NULL and define its cousins:
 */
#undef	NULL
#define	NULL			((char *)0)
#define	NULL_void_p		((void *)0)
#define	NULL_caddr_t		((caddr_t)0)
#define	NULL_softc_p		((struct gt_softc *)0)
#define	NULL_fe_ctrl_sp_ptr	((struct fe_ctrl_sp *)0)
#define	NULL_at_proc_p		((struct at_proc *)0)
#define	NULL_proc_p		((struct proc *)0)
#define	NULL_pp			((struct page *)0)
#define	NULL_kthread_p		((kthread_id_t)0)
#define	NULL_proc_list_p	((struct proc_linkedlist *)0)
#define	NULL_sh_resource_p	((struct shared_resource *)0)
#define	NULL_seggt_data		((struct seggt_data *)0)
#define	NULL_gt_cntxt		((struct gt_cntxt *)0)
#define	NULL_seg_p		((struct seg *)0)
#define	NULL_at_proc_p		((struct at_proc *)0)
/* ADDNULL */
/* XXX fix this */
#define	NULL_XXX		0

/*
 * Mutex Nesting Hierarchy
 *
 * Nested mutexs must be aquired in the following order.  You may
 * acquire any mutex initially but any nested mutexes must be a mutex
 * lower down in the hierarchy.
 *
 *	----MUTEX----		--- DESCRIPTION ---
 *	gt_global_mutex		protects generic global variables
 *	softc->pixrect_mutex	to protect kernel pixrect data
 *	gt_paged_lock		pagedaemon lock - protects at_proc queues
 *	softc->pf_lock		to protect pixel formatters (see check_pfbusy)
 *	gt_sched_lock		scheduler lock - protects kmcb queues
 *	gt_dvma_lock		protects global dvma variables
 *	softc->hdw_lock		hardware lock
 *	softc->softc_lock	protects softc variables
 */

/* used when must have conditional mutex acquisition by subroutine */
#define	GT_GET_MUTEX	0
#define	GT_HAVE_MUTEX	1

#define DUMP_MIA_REGS	0x1
#define DUMP_RP_REGS	0x2
#define DUMP_GT_REGS	(DUMP_MIA_REGS | DUMP_RP_REGS)

#define GT_PF_BUSY	0x00000040

#define GT_SPIN_LUT	(200 * 1000)	/* lut copy spin: 200 msec  */
#define	GT_SPIN_PFBUSY	(500 * 1000)	/* pf busy spin: 500 msec   */


/* FBO defines */
#define FBO_ENABLE_ALL_INTERLEAVE	0x00000050
#define FBO_ENABLE_COPY_REQUEST		0x00000001

/*
 * Window Lookup Table masks
 */
#define HK_WLUT_MASK_IMAGE		0x01
#define HK_WLUT_MASK_OVERLAY		0x02
#define HK_WLUT_MASK_PLANE_GROUP	0x04
#define HK_WLUT_MASK_CLUT		0x08
#define HK_WLUT_MASK_FCS		0x10
#define HKFBO_WLUT_ENTRY_OFFSET		   4	/* offset to next   */
						/* entry            */

/*
 * Window Lookup Table entry definitions
 */
#define HKFBO_WLUT_MASK		0x00007FFF
#define HKFBO_WLUT_ALPHA_MODE   0x00006000	/* Alpha mode	    */
#define HKFBO_WLUT_INDEX_STEREO 0x00001000	/* Indexed stereo   */
#define HKFBO_WLUT_FCS_SELECT   0x00000E00	/* Fast clear set   */
						/* select           */
#define HKFBO_WLUT_FCS_SEL_SHIFT	 9
#define HKFBO_WLUT_CLUT_SELECT  0x000001E0	/* CLUT select	    */
#define HKFBO_WLUT_CLUT_SEL_SHIFT	 5
#define HKFBO_WLUT_OV_BUFFER    0x00000010	/* Overlay buf(1=B) */
#define HKFBO_WLUT_IMAGE_BUFFER 0x00000008	/* Image buf (1=B)  */
#define HKFBO_WLUT_COLOR_MODE   0x00000007	/* Color mode field */
#define HKFBO_WLUT_CM_8OVERLAY  0x00000000	/* Color mode values*/
#define HKFBO_WLUT_CM_8BLUE     0x00000001
#define HKFBO_WLUT_CM_8GREEN    0x00000002
#define HKFBO_WLUT_CM_8RED      0x00000003
#define HKFBO_WLUT_CM_12LOW     0x00000004
#define HKFBO_WLUT_CM_12HIGH    0x00000005
#define HKFBO_WLUT_CM_24BIT     0x00000006

#define HK_8BIT_RED		0
#define HK_8BIT_GREEN		1
#define HK_8BIT_BLUE		2
#define HK_8BIT_OVERLAY		3
#define HK_12BIT_LOWER		4
#define HK_12BIT_UPPER		5
#define HK_24BIT		6

/*
 * gt mapping structure
 */
#define GTM_K	0x0001			/* provide kernel mapping   */
#define GTM_P	0x0002			/* privileged mapping	    */
#define GTM_KP	(GTM_K | GTM_P)

struct gt_map {
	u_int	vaddr;		/* virtual (mmap offset) address    */
	u_int	poffset;	/* physical offset	            */
	u_int	size;		/* size in bytes		    */
	u_short	flags;		/* superuser only protection flag   */
} gt_map_array[] = {
    {RP_BOOT_PROM_VA,	RP_BOOT_PROM_OF,  RP_BOOT_PROM_SZ,  GTM_P},
#ifndef GT_STATISTICS_ON
    {RP_FE_CTRL_VA,	RP_FE_CTRL_OF,	  RP_FE_CTRL_SZ,    0},
#else GT_STATISTICS_ON
    {RP_FE_CTRL_VA,	RP_FE_CTRL_OF,	  RP_FE_CTRL_SZ,    GTM_K},
#endif GT_STATISTICS_ON
    {RP_SU_RAM_VA,	RP_SU_RAM_OF,	  RP_SU_RAM_SZ,     0},
    {RP_HOST_CTRL_VA,	RP_HOST_CTRL_OF,  RP_HOST_CTRL_SZ,  GTM_K},
    {FBI_PFGO_VA,	FBI_PFGO_OF,	  FBI_PFGO_SZ,	    GTM_K},
    {FBI_REG_VA,	FBI_REG_OF,	  FBI_REG_SZ,	    GTM_K},
    {FBO_CLUT_CTRL_VA,	FBO_CLUT_CTRL_OF, FBO_CLUT_CTRL_SZ, GTM_KP},
    {FBO_CLUT_MAP_VA,	FBO_CLUT_MAP_OF,  FBO_CLUT_MAP_SZ,  GTM_KP},
    {FBO_WLUT_CTRL_VA,	FBO_WLUT_CTRL_OF, FBO_WLUT_CTRL_SZ, GTM_KP},
    {FBO_WLUT_MAP_VA,	FBO_WLUT_MAP_OF,  FBO_WLUT_MAP_SZ,  GTM_KP},
    {FBO_SCREEN_CTRL_VA,FBO_SCREEN_CTRL_OF,FBO_SCREEN_CTRL_SZ,GTM_KP},
    {FBO_RAMDAC_CTRL_VA,FBO_RAMDAC_CTRL_OF,FBO_RAMDAC_CTRL_SZ,GTM_KP},
    {FE_CTRL_VA,	FE_CTRL_OF,	  FE_CTRL_SZ,	    GTM_KP},
    {FE_HFLAG1_VA,	FE_HFLAG1_OF,	  FE_HFLAG1_SZ,     GTM_K},
    {FE_HFLAG2_VA,	FE_HFLAG2_OF,	  FE_HFLAG2_SZ,     GTM_K},
    {FE_HFLAG3_VA,	FE_HFLAG3_OF,	  FE_HFLAG3_SZ,     GTM_KP},
    {FE_I860_VA,	FE_I860_OF,	  FE_I860_SZ,	    GTM_K},
    {FB_VA,		FB_OF,		  FB_SZ,	    0},
    {FB_CD_VA,		FB_CD_OF,	  FB_CD_SZ,	    GTM_K},
    {FB_CE_VA,		FB_CE_OF,	  FB_CE_SZ,	    GTM_K},
};

/*
 * kernel mapping indexes
 *
 * Note: These must be kept in agreement with the gt_map_array
 * array of gt_map structs above.
 */
#define MAP_RP_BOOT_PROM	 0
#define MAP_RP_FE_CTRL		 1
#define MAP_RP_SU_RAM		 2
#define	MAP_RP_HOST_CTRL	 3
#define	MAP_FBI_PFGO		 4
#define	MAP_FBI_REG		 5
#define	MAP_FBO_CLUT_CTRL	 6
#define	MAP_FBO_CLUT_MAP	 7
#define	MAP_FBO_WLUT_CTRL	 8
#define	MAP_FBO_WLUT_MAP	 9
#define	MAP_FBO_SCREEN_CTRL	10
#define	MAP_FBO_RAMDAC_CTRL	11
#define	MAP_FE_CTRL		12
#define	MAP_FE_HFLAG1		13
#define	MAP_FE_HFLAG2		14
#define MAP_FE_HFLAG3		15
#define	MAP_FE_I860		16
#define MAP_FB			17
#define	MAP_FB_CD		18
#define	MAP_FB_CE		19

#define	MAP_NMAP (sizeof (gt_map_array) / sizeof (gt_map_array[0]))

/*
 * graphics context
 */
typedef struct gt_cntxt {
	unsigned gc_fe_hold;

	unsigned gc_rp_host_csr;
	unsigned gc_rp_host_as;

	unsigned gc_fbi_vwclp_x;
	unsigned gc_fbi_vwclp_y;
	unsigned gc_fbi_fb_width;
	unsigned gc_fbi_buf_sel;
	unsigned gc_fbi_stereo_cl;
	unsigned gc_fbi_cur_wid;
	unsigned gc_fbi_wid_ctrl;
	unsigned gc_fbi_wbc;
	unsigned gc_fbi_con_z;
	unsigned gc_fbi_z_ctrl;
	unsigned gc_fbi_i_wmask;
	unsigned gc_fbi_w_wmask;
	unsigned gc_fbi_b_mode;
	unsigned gc_fbi_b_wmask;
	unsigned gc_fbi_rop;
	unsigned gc_fbi_mpg;
	unsigned gc_fbi_s_mask;
	unsigned gc_fbi_fg_col;
	unsigned gc_fbi_bg_col;
	unsigned gc_fbi_s_trans;
	unsigned gc_fbi_dir_size;
	unsigned gc_fbi_copy_src;
} gt_cntxt;


/*
 * Shared resource types
 */
enum resource_type {
	RT_CLUT8,			/* 8-bit CLUT		*/
	RT_OWID,			/* overlay WID		*/
	RT_IWID,			/* image WID		*/
	RT_FCS				/* fast-clear set	*/
};

struct  shared_resource {
	enum resource_type	shr_type;
	int			shr_base;
	u_int			shr_count;
	struct shared_resource	*shr_next;
};

typedef struct	table_type {
	u_int	tt_flags;
	u_int	tt_refcount;
} table_type;

#define TT_USED	0x1


struct	proc_linkedlist {
	short			 	pll_pid;
	struct shared_resource 		*pll_sr;
	struct proc_linkedlist		*pll_next;
	struct proc_linkedlist		*pll_prev;
};


#define NWID		1024
#define NCLUT		  16
#define NCLUT_8		  14
#define NFCS		   4
#define GT_CMAP_SIZE	 256

#define CLUT_REDMASK	0x000000ff
#define CLUT_GREENMASK	0x0000ff00
#define CLUT_BLUEMASK	0x00ff0000

#define NWIDPOST	16	/* max nbr of WID entries per post  */

#define MAX_DIAG_PROC    8

#define NWID_BITS	10
int	gt_power_table[NWID_BITS+1] =
		{1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024};


#ifdef BELOW_TOP_32M_HACK
/*
 * The GT printbuffer is set to HKKVS_PRINT_STRING_SIZE unless the
 * symbol GT_DIAG is defined.  In that case the printbuffer will
 * set to 132 Kbytes.
 */
#ifndef GT_DIAG
#define GT_PRINT_BUF_SIZE	(HKKVS_PRINT_STRING_SIZE)
#else GT_DIAG
#define	GT_PRINT_BUF_SIZE	(0x21000)
#endif GT_DIAG
#endif /* BELOW_TOP_32M_HACK */


/*
 * wait channels
 */
#define WCHAN_VRT	0	/* waiting for vertical retrace	    */
#define WCHAN_CLUT	1	/* waiting for CLUT post	    */
#define WCHAN_WLUT	2	/* waiting for WLUT post	    */
#define WCHAN_VCR	3	/* segfault waiting to access a VCR */
#define WCHAN_SUSPEND	4	/* waiting for accel to suspend     */
#define	WCHAN_THAW	5	/* waiting for ATU to thaw	    */
#define	WCHAN_ASLOCK	6	/* waiting for as_fault to complete */

#define TOTAL_WCHANS	7


/*
 * driver per-unit data
 */
struct gt_softc {
    unsigned		flags;		/* internal flags	    */
    struct gt_list	softc_list;	/* doubly linked list       */
    u_int		unit_no;	/* unit number		    */
    char		unit_name[7];	/* unit name (i.e. gt0, gt1)*/
    char		unit_init_done;	/* this unit is initialized */
    dev_info_t		*devinfo_p;	/* pointer to dev_info node */
    kmutex_t		softc_lock;	/* protect updates to softc */
    kmutex_t		hdw_lock;	/* protect updates to hdw   */
    ddi_iblock_cookie_t	iblkc;		/* info to block interrupts */
    ddi_idevice_cookie_t idevc;		/* interrupt priority,vector */
    int			schedkmcb_tid;	/* timeout id for schedkmcb */
    u_int		monitor_width;	/* horizontal resolution    */
    u_int		monitor_height;	/* vertical resolution	    */
    int			monitor_type;	/* type of monitor	    */
    caddr_t		gt_promrev;	/* OBP rev level string	    */
    int			gt_promrevlen;	/* OBP rev level strlen	    */
    u_long		baseaddr;	/* physical base address    */
    struct at_proc	*at_head;	/* accel threads list head  */
    struct at_proc	*at_curr;	/* current accel thread	    */
    struct seg	*uvcrseg;		/* current uvcr seg ptr	    */
    struct seg	*svcrseg;		/* current svcr seg ptr	    */
    caddr_t	mapped_va[MAP_NMAP];	/* mapped in devices	    */
    struct seg	*curcntxt;
    struct seggt_data	*shared_list;
    struct gt_cntxt	shared_context;
    fe_ctrl_sp	*fe_ctrl_sp_ptr;	/* pointer to FE ctrl space */
    Hkvc_kmcb	kmcb;			/* host to GT communication */
    short	gt_grabber;		/* pid of grabbing process  */
    short	server_proc;		/* server process id	    */
    short	diag_proc;		/* diag process count	    */
    short	diag_proc_table[MAX_DIAG_PROC];
					/* diag process id	    */
    u_int	wlut_wid_part;		/* sunview overlay wid index*/
    u_int	wid_overlay_cnt;	/* # of overlay wids	    */
    u_int	wid_image_cnt;		/* # of image wids	    */
    short	clut_part_total;	/* # of server cluts	    */
    short	clut_part_used;		/* # of server cluts in use */
    struct proc_linkedlist *proc_list;	/* linked list of process   */
					/* that own a GT resource   */
    u_int	light_pen_enable;	/* lightpen enable/disable  */
    u_int	light_pen_distance;	/* X+Y delta before return  */
					/* lightpen info	    */
    u_int	light_pen_time;		/* nbr of frames before     */
					/* next light pen info	    */
    table_type	wid_otable[NWID]; 	/* overlay wid table	    */
    table_type	wid_itable[NWID]; 	/* image wid table	    */
    table_type	clut_table[NCLUT_8];	/* CLUT table		    */
    table_type	fcs_table[NFCS];	/* FCS table		    */
    u_int	shadow_owlut[NWID];	/* shadow of overlay WLUT   */
    u_int	shadow_iwlut[NWID];	/* shadow of image WLUT     */
    u_char	shadow_cursor[3][2];	/* shadow of CLUTs	    */
    u_int	*printbuf;		/* gt print buffer	    */
#ifdef GT_USE_COND_VAR
    kcondvar_t	wchan[TOTAL_WCHANS];	/* wait condition vars	    */
    char	wchan_name[TOTAL_WCHANS][16]; /* labels for them    */
#else
    char	wchan[TOTAL_WCHANS];	/* wait channels	    */
#endif
    unsigned	gt_user_colors[GT_CMAP_SIZE];
					/* kmcb cmap (user)	    */
    unsigned	gt_sys_colors[GT_CMAP_SIZE];
					/* kmcb cmap (kernel)	    */
    u_char	gamma[GT_CMAP_SIZE];	/* gamma table		    */
    u_char	degamma[GT_CMAP_SIZE];	/* degamma table	    */
    float	gammavalue;		/* gamma value		    */
    Gt_clut_update kernel_clut_post;	/* CLUT post info (kernel)  */
    Gt_clut_update user_clut_post;	/* CLUT post info (user)    */
    Gt_kernel_wlut_update wlut_post;	/* WLUT POST info	    */
    Gt_wlut_update gt_wlut_update[NWIDPOST];
					/* wlut entries		    */
    gt_cntxt	cntxt;			/* initial gfx context	    */
    struct fbgattr      gt_attr;	/* current attr settings    */
    struct fbgattr *gattr;		/* bw2 emulation: attributes*/
    struct proc	   *owner;		/*                owner	    */
    struct gt_version gt_version;	/* ucode version numbers    */
#ifndef NO_SUNVIEW
    Pixrect		pr;		/* for kernel pixrects, for */
    struct gt_data	gtd;		/* sunview bin compatibility*/
    kmutex_t		pixrect_mutex;	/* mutex for pixrect operations */
#endif /* NO_SUNVIEW */
    kmutex_t		pf_lock;	/* make sure pf is not busy */
#ifdef BELOW_TOP_32M_HACK
    u_int               gt_printbuffer[GT_PRINT_BUF_SIZE / sizeof(int)];
#endif
};

/*
 * softc flags
 */
#define	F_VRT_RETRACE		0x00000001
#define	F_DIRECTOPEN		0x00000002
#define	F_ACCELOPEN		0x00000004
#define F_GAMMALOADED		0x00000010
#define F_DEGAMMALOADED		0x00000020
#define	F_GAMMASET		0x00000040
#define	F_VASCO			0x00000080
#define F_WLUT_PEND		0x00000100
#define F_CLUT_PEND		0x00000200
#define F_CLUT_HOLD		0x00001000
#define F_WLUT_HOLD		0x00002000
#define F_GRAB_HOLD		0x00004000
#define F_FREEZE_LDROOT		0x00010000
#define F_FREEZE_UNLOAD		0x00020000
#define F_FREEZE_TLB		0x00040000
#define F_FREEZE_LVL1		0x00080000
#define F_FREEZE_SIG		0x00100000
#define F_PULSED		0x02000000
#define F_LVL1_MISS		0x04000000
#define F_ATU_FAULTING		0x08000000
#define F_SUSPEND		0x10000000
#define F_THREAD_RUNNING	0x20000000
#define F_UCODE_STOPPED		0x40000000
#define F_UCODE_RUNNING		0x80000000

#define F_DONTSCHEDULE	( F_CLUT_HOLD | \
			  F_WLUT_HOLD | \
			  F_GRAB_HOLD )

#define F_ATU_FROZEN	( F_FREEZE_LVL1		| \
			  F_FREEZE_TLB		| \
			  F_FREEZE_UNLOAD	| \
			  F_FREEZE_LDROOT	| \
			  F_FREEZE_SIG		)

#define F_GTOPEN	(F_DIRECTOPEN | F_ACCELOPEN)

/*
 * Should be used when the softc_lock is already held by the caller
 */
#define gt_clear_flags_nlock(softc, ptr, flags)	*ptr &= ~(flags)
#define gt_set_flags_nlock(softc, ptr, flags)	*ptr |= (flags)

#ifndef NO_SUNVIEW
extern int gt_prioctl(Pixrect *pr, int cmd, caddr_t data);

struct pixrectops  ops_v = {
	gt_rop,
	gt_putcolormap,
	gt_putattributes,
#ifdef _PR_IOCTL_KERNEL_DEFINED
	gt_prioctl
#endif
};
#endif /* NO_SUNVIEW */


#define GT_DEFAULT_OWID_COUNT		32	/* 5 bits */
#define	GT_DEFAULT_IWID_COUNT		32	/* 5 bits */
#define GT_DEFAULT_SUNVIEW_CLUT8 	0
#define	GT_DEFAULT_SUNVIEW_OWID_INDEX	1
#define	GT_DEFAULT_SUNVIEW_IWID_INDEX	0
#define GT_DEFAULT_SERVER_CLUT_PART	8

#define GT_QUANTUM	(hz/10)		/* scheduler wakeup freq.   */
#define GT_KMCBTIMEOUT	(hz*30)		/* kmcb timeout: 30 seconds */
#define GT_PULSERATE	(30)		/* frontend pulse: 30 seconds */
#define	GT_PROBESIZE	(NBPG)
#define	GT_DAEMON_DIE_TIME 50		/* this is # of GT_QUANTUM's to wait */
					/* (5 seconds with default quantum */

int gt_quantum = 0;			/* to allow tunability	    */
unsigned long  gt_pulse;
u_int gt_sync;				/* used to drain write buffers	*/
u_int gt_test_mp = 0;

/*
 * kmcb request queue
 */
static struct gt_kmcblist {
#ifdef GT_USE_COND_VAR
	kcondvar_t	   wchan;
#else
	int		   wchan;
#endif
	unsigned	   q_flags;
	struct gtolist	   q_list;
	struct gt_softc	  *q_softc;
	struct Hkvc_kmcb   q_mcb;
} gt_kmcbhead;

/*
 * flags
 */
#define KQ_POSTED	0x00000001
#define KQ_BLOCK	0x00000002


#define MEG		(1024*1024)
#define GTA_PREMAP	3		/* default premap count	    */

#define GT_HASHTBLSIZE	256
#define GT_HASHMASK	((GT_HASHTBLSIZE-1)*PAGESIZE)
#define GT_HASH(a)	(((unsigned)a & GT_HASHMASK)>>PAGESHIFT)

#define GTDVMASZ	(4*MEG + MEG/2)		/* default gt dvmasize   */
#define GTLOCKSIZE	(8*MEG)			/* default pagelock size */

#ifdef sun4c
caddr_t		gta_dvmaspace;			/* GT DVMA: base address*/
struct seg gtdvmaseg;
#endif sun4c
u_int		gta_dvmasize = GTDVMASZ;	/* size			*/
u_int		gta_locksize = GTLOCKSIZE;


struct gta_dvmamap {
	struct gtolist		 gtm_list;	/* active/free links*/
	struct gta_dvmamap	*gtm_hashnext;	/* hash link	    */
	struct as		*gtm_as;	/* mapped addr space*/
	caddr_t			 gtm_addr;	/* mapped virt addr */
	struct page		*gtm_pp;
};


int	gta_dvmaents;			/* nbr of lockpage entries */
int	gta_premap   = GTA_PREMAP;	/* nbr premapped pages  */

static struct gta_dvmamap *gta_dvmamapbase; /* ptr to GT dvma maps  */
static struct gta_dvmamap gta_dvmafree;     /* the map's free list, */
static struct gta_dvmamap gta_dvmabusy;     /* the in-use list,	    */
static struct gta_dvmamap **gta_dvmahash;   /* and the hash table   */

static struct gt_lvl1	  *gta_dummylvl1;   /* to abort GT faults   */

#ifdef GT_USE_COND_VAR
static kmutex_t   gt_dvma_lock;	   /* to protect global dvma struct */
#endif


/*
 * accelerator thread data
 */
struct at_proc {
    struct gtolist	 ap_list;	/* links		    */
    struct gt_softc	*ap_softc;	/* softc pointer	    */
    struct proc		*ap_proc;	/* proc pointer		    */
    struct as		*ap_as;		/* address space pointer    */
    struct gt_lvl1	*ap_lvl1;	/* level 1 page table	    */
    struct Hkvc_umcb	*ap_umcb;	/* user mcb pointer	    */
    unsigned		*ap_uvcr;	/* user vcr address	    */
    unsigned		*ap_svcr;	/* user signal vcr address  */
    unsigned		 ap_flags;	/* thread control	    */
    caddr_t		 ap_lastfault;	/* addr last faulted by GT  */
    int			 ap_lockcount;	/* gt aslock reference count*/
    short		 ap_pid;	/* process's pid	    */
};

/*
 * ap_flags
 */
#define GTA_CONNECT	0x00000001	/* thread is connected		*/
#define GTA_SWLOCK	0x00000002	/* swlock on process		*/
#define GTA_VIRGIN	0x00000004	/* thread hasn't run yet	*/
#define GTA_STOP	0x00000010	/* thread is stopped		*/
#define GTA_SUSPEND	0x00000020	/* thread is suspended		*/
#define	GTA_EXIT	0x00000040	/* thread is exiting		*/
#define	GTA_DONTRUN	0x00000080	/* thread is not runnable	*/
#define GTA_GTLOCK	0x00000100	/* thread is GT as_locked	*/
#define GTA_HOSTLOCK	0x00000200	/* thread is HOST as_locked	*/
#define GTA_UVCR	0x00001000	/* thread's user vcr bit	*/
#define GTA_SVCR	0x00002000	/* thread's signal vcr bit	*/
#define GTA_GTUVCR      0x00004000      /* thread's GT->user vcr bit	*/
#define GTA_GTSVCR      0x00008000      /* thread's GT->signal vcr bit	*/
#define GTA_SIGNAL	0x00010000	/* signal the host process	*/
#define GTA_ABORT	0x10000000	/* thread being aborted		*/

#define GTA_BLOCKED		(GTA_VIRGIN	| \
				 GTA_SUSPEND	| \
				 GTA_EXIT	| \
				 GTA_DONTRUN	| \
				 GTA_ABORT	  \
				)

#define GTA_VCRMASK     (GTA_UVCR       | \
                         GTA_SVCR       | \
                         GTA_GTUVCR     | \
                         GTA_GTSVCR       \
                        )


/*
 * Addresses and indexes associated with a GT mapping
 */
struct gt_mapping {
	struct gt_pte	*gtm_pte_p;
	struct gt_lvl1	*gtm_lvl1_p;
	struct gt_lvl2	*gtm_lvl2_p;
	int		 gtm_index1;
	int		 gtm_index2;
};


enum mia_ops {
	MIA_LOADROOT,			/* load root pointer	    */
	MIA_CLEARROOT			/* clear root pointer	    */
};


/*
 * Reasons for aborting a page fault
 */
enum abort_types {
	GT_ABORT_LVL1,		/* level 1 unexpected		    */
	GT_ABORT_TLB,		/* tlb miss: exit or unexpected	    */
	GT_ABORT_BADADDR,	/* tlb miss: bad address	    */
	GT_ABORT_FAULTERR	/* error from as_fault		    */
};


#define	GTA_DEV		0x80000000	/* see Kludge Alert in gt_connect  */


/*
 * Monitor-specific data.  This array must be kept in the order
 * specified by the gtreg.h define constants GT_1280_76, ...
 *
 * 1:    type           h      w  depth cms     size
 * 2:    fbwidth
 */
static struct gt_monitor {
	struct fbtype gtm_fbtype;
	int gtm_fbwidth;
} gt_monitor[] =  {
    { {FBTYPE_SUNGT,  1024,  1280,  8,  256,  0xa00000}, /* 1280_76 */
    GT_MONITOR_TYPE_STANDARD},

    { {FBTYPE_SUNGT,  1024,  1280,  8,  256,  0xa00000}, /* 1280_67 */
    GT_MONITOR_TYPE_STANDARD},

    { {FBTYPE_SUNGT,   900,  1152,  8,  256,  0xa00000}, /* 1152_66 */
    GT_MONITOR_TYPE_STANDARD},

    { {FBTYPE_SUNGT,   680,   960,  8,  256,   0xa0000}, /* stereo  */
    GT_MONITOR_TYPE_STEREO},

    { {FBTYPE_SUNGT,  1035,  1920,  8,  256,  0xf2a000}, /* hdtv    */
    GT_MONITOR_TYPE_HDTV},

    { {FBTYPE_SUNGT,   480,   640,  8,  256,   0xa0000}, /* ntsc    */
    GT_MONITOR_TYPE_STANDARD},

    { {FBTYPE_SUNGT,   575,   765,  8,  256,   0xa0000}, /* pal     */
    GT_MONITOR_TYPE_STANDARD},
};

#define NGT_MONITORS (sizeof (gt_monitor) / sizeof (gt_monitor[0]))

kmutex_t	 gt_paged_lock;		/* protect gt_fault updates */
struct gt_fault {
	u_int		 gf_type;	/* common data		    */
	struct gt_softc *gf_softc;
	struct at_proc	*gf_at;
	short		 gf_pid;

	caddr_t		 gf_addr;	/* data used for invalid pte */

	struct gt_lvl1	*gf_lvl1;	/* data used for invalid ptp */
	struct gt_ptp	*gf_ptp;
	int		 gf_index;
} gt_fault;

/*
 * gt_fault flags
 */
#define GF_LVL1_FAULT	0x00000001
#define GF_LVL2_FAULT	0x00000002
#define	GF_SENDSIGNAL	0x00000004
#define	GF_BOGUS	0x00000010


/*
 * The pagein daemon and the scheduler flags are not in softc.
 * These kernel threads serve all GTs.
 */
#ifdef GT_USE_COND_VAR
static kmutex_t   gt_sched_lock;	/* mutex held when scheduler awake  */
static kcondvar_t gt_scheduler_flag;	/* scheduler cv_waits on this       */
static kcondvar_t gt_pagedaemon_flag;	/* The pagedaemon cv_waits on this  */
#else
static u_char	gt_scheduler_flag;  /* scheduler sleeps here	     */
static u_char	gt_pagedaemon_flag; /* The pagedaemon sleeps on this */
				    /* address awaiting work to do.  */
#endif

static kthread_id_t	gt_pagedaemon_thrd = 0;	/* thread id of pagedaemon  */
static u_int		gt_exit_pagedaemon = 0;	/* tell pagedaemon to die   */
static kthread_id_t	gt_scheduler_thrd = 0;	/* thread id of scheduler   */
static int		gt_scheduler_tid = 0;	/* timeout id for scheduler */
static u_int		gt_exit_scheduler = 0;	/* tell scheduler to die    */

#ifdef BELOW_TOP_32M_HACK
static const u_int gt_printbuffer_size = GT_PRINT_BUF_SIZE;
#else
extern u_int gt_printbuffer[];     /* GT printbuffer                */
extern u_int gt_printbuffer_size;
#endif


#ifdef GT_STATISTICS_ON
/*
 * GT statistics
 */
struct gtstat {
	u_int	gs_ioctl;		/* ioctl count		    */
	u_int	gs_pollerrs;		/* errors reading hisr	    */

	u_int	gs_intr;		/* interrupt count	    */
	u_int	gs_intr_kvcr;		/* kvcr interrupt count	    */
	u_int	gs_intr_uvcr;		/* uvcr interrupt count	    */
	u_int	gs_intr_lvl1;		/* lvl1 interrupt count	    */
	u_int	gs_intr_tlb;		/* tlb interrupt count	    */
	u_int	gs_intr_lightpen;	/* lightpen interrupts	    */

	u_int	gs_widpost;		/* WID posts		    */
	u_int	gs_clutpost;		/* CLUT posts		    */
	u_int	gs_freemap;		/* dvma freemap operations  */
	u_int	gs_suspend;		/* suspend count	    */
	u_int	gs_grabhw;		/* grab accelerator count   */

	u_int	gs_seggt_fault;		/* seggt faults		    */
	u_int	gs_seggtx_fault;	/* seggtx  faults	    */
	u_int	gs_seggta_fault;	/* seggta  faults	    */

	u_int	gs_cntxsave;		/* graphics context saves   */
	u_int	gs_cntxrestore;		/* graphics context restores*/

	u_int	gs_mapsteal;		/* dvma map steals	    */
	u_int	gs_scheduler;		/* scheduler wakeups	    */
	u_int	gs_threadswitch;	/* scheduler thread switches*/
	u_int	gs_kmcb_cmd;		/* kernel kmcb cmd count    */
	u_int	gs_freeze_atu;		/* freeze atu count	    */
} gtstat;
#endif GT_STATISTICS_ON

/*
 * Miscellaneous transformations:
 */
#define GT_ADDR(a)			(softc->baseaddr + btop(a))

#if defined(sun4c)
#define	GT_KVTOP(x)  (x)
#elif defined(sun4m)
#define GT_KVTOP(x)						     \
	((hat_getkpfnum((caddr_t)x)<<MMU_PAGESHIFT) | (MMU_PAGEOFFSET&(x)))
#endif	/* sun4c */

/* macros so ANSI-C is satisfied with arguments to copyin/copyout */
#define BZERO(d,c)	bzero((caddr_t) (d), (u_int) (c))
#define COPY(f,s,d,c)	(f((caddr_t) (s), (caddr_t) (d), (u_int) (c)))
#define BCOPY(s,d,c)	COPY(bcopy,(s),(d),(c))
#define COPYIN(s,d,c)	COPY(copyin,(s),(d),(c))
#define COPYOUT(s,d,c)	COPY(copyout,(s),(d),(c))

/* macros to make ddi functions easier to use */
#define getprop(devi, name, def)			\
		ddi_getprop(DDI_DEV_T_ANY, (devi),	\
		DDI_PROP_DONTPASS, (name), (def))
#define getproplen(devi, name, ptr)			\
		ddi_getproplen(DDI_DEV_T_ANY, (devi),	\
		DDI_PROP_DONTPASS, (name), (ptr))
#define getlongprop(devi, name, retbuf, retlen)		\
		ddi_getlongprop(DDI_DEV_T_ANY, (devi),	\
		DDI_PROP_DONTPASS, (name), (retbuf), (retlen))

#ifdef GT_USE_COND_VAR
#define	wakeup(wchannel)	cv_signal(wchannel)
#define	dontsleep(wchannel, prio)	cv_wait(wchannel, &softc->softc_lock)
#endif


/********************************************************************/
/********************************************************************/
/*******************                              *******************/
/*******************    STATIC DATA STRUCTURES    *******************/
/*******************                              *******************/
/********************************************************************/
/********************************************************************/

/*
 * The gt_map_array is statically allocated and initialized in the
 * DATA STRUCTURES AND DEFINES section above.
 */

#ifdef GT_USE_DDI_SOFT_STATE
/* opaque handle where all the state hangs */
static void		*gt_state;
#define getsoftc(unit)	\
		((struct gt_softc *)ddi_get_soft_state(gt_state, ((unit) & ~1)))
#else
/*
 * Head of the doubly linked list of gt_softc (unit) structures.
 */
static struct gt_list	gt_softc_list_head;
struct gt_softc	*gt_softc = NULL_softc_p;
#define getsoftc(unit)	getsoftc_p((unit) & ~1)
#endif /* GT_USE_DDI_SOFT_STATE */

/*
 * 1 = initialization done
 */
static u_char	gt_driver_init_done = 0;	/* very basic stuff */
static u_char	gt_shared_init_done = 0;	/* shared resources */
static u_char	gt_daemons_started = 0;		/* shared daemons   */

/* pokeable variables */
static short	gt_disable_ucode_clutpost = 0;
static short	gt_disable_ucode_widpost = 0;
static short	gt_disable_ucode_setwpart = 0;

#ifdef	GT_MT_SAFE
static kmutex_t	gt_global_mutex;   /* driver mutex lock for mt safe */
static u_char   gt_global_mutex_init_done = 0; /* 1 = initialized   */
#endif	GT_MT_SAFE

static const struct fbgattr gt_attrdefault = {
	FBTYPE_SUNGT,			/* real type */
	0,				/* owner */
	/* fbtype struct init */
	{
		FBTYPE_SUNGT,
		1024,
		1280,
		8,
		256,
		0xa00000
	},
	/* fbsattr struct init */
	{
		0,			/* flags */
		-1,			/*emu type */
		/* dev_specific */
		{
		  0,
		  0,
		  0,
		  0, 
		  0,
		  0,
	 	  0,
		  0
		}
	},
	/* emu_types */
	{
	  FBTYPE_SUNGT,
	  FBTYPE_SUN2BW,
	  -1,
	  -1
	}
};


/********************************************************************/
/********************************************************************/
/*******************                              *******************/
/*******************     FUNCTION PROTOTYPES      *******************/
/*******************                              *******************/
/********************************************************************/
/********************************************************************/

/*
 * Device driver cb entry points:
 */
int     gt_open(dev_t *, int, int, cred_t *);
int     gt_close(dev_t, int, int, cred_t *);
int	gt_ioctl(dev_t, int, int, int, cred_t *, int *);
int	gt_mmap(dev_t, off_t, int);
int     gt_segmap(dev_t, off_t, struct as *, caddr_t *, off_t,
		u_int, u_int, u_int, cred_t *);

/*
 * Device driver dev_ops entry points:
 */
static int gt_info(dev_info_t *, ddi_info_cmd_t, void *, void **);
static int gt_identify(dev_info_t *);
static int gt_probe(dev_info_t *);
static int gt_attach(dev_info_t *, ddi_attach_cmd_t);
static int gt_detach(dev_info_t *, ddi_detach_cmd_t);
static int gt_reset(dev_info_t *, ddi_reset_cmd_t);


/*
 * Device driver callback entry points:
 */
static u_int gt_poll(caddr_t);


/*
 * GT Segment driver entry points:
 */
static int seggt_create(struct seg *seg, caddr_t argsp);
static void seggt_freeres(struct seg *seg);


/*
 * GTX Segment driver entry points:
 */


/*
 * GTA Segment driver entry points:
 */


/*
 * MMU driver (hat layer) entry points:
 */


/*
 * Kernel thread "daemons":
 */
static void	gt_pagedaemon(struct gt_softc *softc);
static void	gt_scheduler(struct gt_softc *softc);
static void	gt_timeout(kcondvar_t *wchan);
static void	gt_kmcbtimeout(caddr_t arg);


/*
 * Kernel vm support routines:
 */
void    *kmem_getpages(int, int);
void	kmem_freepages(void *addr, int npages);
int	kcopy();
void	map_addr(caddr_t *addrp, u_int len, off_t off, int align);
int	segkmem_create(struct seg *seg, caddr_t argsp);


/*
 * Other kernel support routines:
 */
void	on_enablereg(u_char bit);
void	usec_delay(int n);
void	delay(long ticks);


/*
 * gt_ioctl support routines:
 */
static gt_fbioputcmap(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_fbiogetcmap(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_fbiogtype(struct gt_softc *softc, caddr_t data, int (*copyoutfun)());
#ifndef NO_SUNVIEW
static gt_fbiogpixrect(dev_t dev, struct gt_softc *softc, caddr_t data);
#endif /* NO_SUNVIEW */
static gt_fbiosvideo(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_fbiogvideo(struct gt_softc *softc, caddr_t data, int (*copyoutfun)());
static gt_fbiovertical(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_widalloc(struct gt_softc *softc, caddr_t data, int (*copyinfun)(), int (*copyoutfun)());
static gt_widfree(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_widread(struct gt_softc *softc, caddr_t data);
static gt_widpost(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_clutalloc(struct gt_softc *softc, caddr_t data, int (*copyinfun)(), int (*copyoutfun)());
static gt_clutfree(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_clutread(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_clutpost(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_fcsalloc(struct gt_softc *softc, caddr_t data, int (*copyinfun)(), int (*copyoutfun)());
static gt_fcsfree(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_setserver(struct gt_softc *softc);
static gt_setdiagmode(struct gt_softc *softc);
static gt_setwpart(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_getwpart(struct gt_softc *softc, caddr_t data, int (*copyoutfun)());
static gt_setmonitor(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_getmonitor(struct gt_softc *softc, caddr_t data, int (*copyoutfun)());
static gt_loadkmcb(struct gt_softc *softc);
static gt_connect(struct gt_softc *softc, caddr_t data, dev_t dev, int (*copyinfun)(), int (*copyoutfun)());
static gt_disconnect(struct gt_softc *softc);
static gt_grabhw(struct gt_softc *softc, caddr_t data, int (*copyoutfun)());
static gt_ungrabhw(struct gt_softc *softc);
static gt_setclutpart(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_getclutpart(struct gt_softc *softc, caddr_t data, int (*copyoutfun)());
static gt_lightpenenable(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_setlightpenparam(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_getlightpenparam(struct gt_softc *softc, caddr_t data, int (*copyoutfun)());
static gt_setgamma(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_getgamma(struct gt_softc *softc, caddr_t data, int (*copyoutfun)());
static gt_fbiosattr(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_fbiogattr(struct gt_softc *softc, caddr_t data, int (*copyoutfun)());
static gt_sgversion(struct gt_softc *softc, caddr_t data, int flag, int (*copyinfun)(), int (*copyoutfun)());
static gt_sgversion(struct gt_softc *softc, caddr_t data, int flag, int (*copyinfun)(), int (*copyoutfun)());


/*
 * Private support routines:
 */
static struct gt_softc *	getsoftc_p(int);
static struct gt_pte *		get_gt_mapping(struct at_proc *,
					caddr_t, struct gt_mapping *);

static void	gt_daemons_start();
static void	gt_unit_init(struct gt_softc *, u_int);
static int	gt_shared_init();
static void	gt_set_gattr_fbtype();
static void	gt_link_detach();
static void	gt_link_attach();
static void	gt_setnocache();
static void	gt_intr(struct gt_softc *, u_int);
static void	gt_server_free(struct gt_softc *);
static void	gt_diag_free(struct gt_softc *);
static void	gt_init_kmcb(struct gt_softc *);
static void	gta_exit(struct at_proc *);
static void	gt_freept(struct at_proc *);
static void	gt_freemap(struct gta_dvmamap *);
static void	gta_reset_accelerator(struct gt_softc *);
static void	gt_clean_kmcb(void);
static struct at_proc *gta_findas();
static struct at_proc *gta_findproc(struct gt_softc *);
static struct proc_linkedlist *gt_find_proc_link(struct proc_linkedlist *, int);
static void gt_alloc_sr(struct gt_softc *, int , enum resource_type , int , u_int);
static void gt_init_sr(struct proc_linkedlist *, enum resource_type , int , u_int);
static void gt_decrement_refcount(struct gt_softc *, enum resource_type , int , u_int);
static void gt_aslock(struct as *);
static void gt_asunlock(struct as *);
static void gta_unload(struct as *, caddr_t , u_int);
static void gt_cntxsave(struct gt_softc *, struct gt_cntxt *);
static void gt_cntxrestore(struct gt_softc *, struct gt_cntxt *);
static void gt_lvl1fault(void);
static void gt_pagefault(void);
static void gta_abortfault(struct at_proc *, enum abort_types);
static void gt_mmuload(struct at_proc *, caddr_t , struct page *, struct seg *, int);
static u_int gta_dvmasetup(struct seg *, caddr_t , struct page *, int);
static struct gt_pte *gta_getmmudata(struct at_proc *ap, caddr_t addr, struct gt_mapping *gtu);
static void gt_schedkmcb(struct gt_softc *);
static void gta_idle(struct gt_softc *, unsigned);
static void gta_run(struct gt_softc *, unsigned);
static void gta_stop(struct gt_softc *);
static void gta_start(struct gt_softc *, struct at_proc *);
static void gta_kmcbwait(struct gt_softc *);
static void gta_loadroot(struct gt_softc *, struct gt_lvl1 *, enum mia_ops);
static void gta_hash_insert(struct gta_dvmamap *);
static void gta_hash_delete(struct gta_dvmamap *);
static struct gta_dvmamap *gta_hash_find(caddr_t , struct as *);
static void gt_daemon_init(char *);
static void gt_enable_intr(struct gt_softc *, unsigned);
static void gt_freeze_atu(struct gt_softc *, unsigned);
static void gt_thaw_atu(struct gt_softc *, unsigned);
static void gt_wait_for_thaw(struct gt_softc *);
static void gt_set_flags(struct gt_softc *, unsigned *, unsigned);
static void gt_clear_flags(struct gt_softc *, unsigned *, unsigned);
static void gt_status_dump(struct gt_softc *, unsigned);
static struct proc *gt_pfind(int pid);
static void gt_daemons_start(struct gt_softc *softc);
static void gt_daemons_stop(struct gt_softc *softc);
static gt_diag_check(struct gt_softc *softc);
static gt_server_check(struct gt_softc *softc);
static void gt_intr_lvl1(struct gt_softc *softc);
static void gt_intr_tlb(struct gt_softc *softc);
static void gt_intr_kmcb(struct gt_softc *softc);
static gt_validthread(struct gt_softc *softc, struct at_proc *thread);
static gt_check_pf_busy(struct gt_softc *softc);
static gt_post_command(struct gt_softc *softc, u_int cmd, Hkvc_kmcb *proto);
static gt_calc_wid(struct gt_softc *softc, u_int type, u_int count);
static gt_calc_power(u_int count);
static gt_direct_wlut_update(struct gt_softc *softc, Gt_wlut_update *wu, int flag);
static gt_vmctl(struct gt_softc *softc, caddr_t data, int (*copyinfun)());
static gt_gamma_clutpost(struct gt_softc *softc, struct fb_clut *clutp);
static gt_cursor_clutpost(struct gt_softc *softc, struct fb_clut *clutp);
static gt_load_degamma(struct gt_softc *softc, struct fb_clut *vasco);
static gta_suspend(struct gt_softc *softc);
static gta_resume(struct gt_softc *softc);
static gt_badfault(void);

/* ADDPROTO XXX */

/*=========================== TO DO (down) =========================*/
#ifdef	NOTDEF

static gt_vmback();
static gt_vmunback();

static void gt_insert_link();

static gt_faultcheck();

static void gt_daemon_init();

static void gtolistinsert_next();
static void gtolistinsert_prev();
static void gtolistremove();

#endif	NOTDEF
/*=========================== TO DO ( up ) =========================*/


static int		seggta_dup(struct seg *, struct seg *);
static int		seggta_unmap(struct seg *, caddr_t, u_int);
static void		seggta_free(struct seg *);
static faultcode_t	seggta_fault(struct hat *, struct seg *,
				caddr_t, u_int, enum fault_type,
				enum seg_rw);
static faultcode_t	seggta_faulta(struct seg *, caddr_t);
static int		seggta_setprot(struct seg *, caddr_t, u_int,
				u_int);
static int		seggta_checkprot(struct seg *, caddr_t,
				u_int, u_int);
static int		seggta_kluster(struct seg *, caddr_t, int);
static u_int		seggta_swapout(struct seg *);
static int		seggta_sync(struct seg *, caddr_t, u_int,
				int, u_int);
static int		seggta_incore(struct seg *, caddr_t, u_int,
				char *);
static int		seggta_lockop(struct seg *, caddr_t, u_int,
				int, int, ulong *, size_t);
static int		seggta_getprot(struct seg *, caddr_t, u_int,
				u_int *);
static off_t		seggta_getoffset(struct seg *, caddr_t);
static int		seggta_gettype(struct seg *, caddr_t);
static int		seggta_getvp(struct seg *, caddr_t,
				struct vnode **);
static int		seggta_advise(struct seg *, caddr_t, u_int,
				int);
static void		seggta_dump(struct seg *);
static int		seggta_badop();

extern struct hatops    sunm_hatops;
extern struct hatsw	*hattab;
extern struct  as	kas;
static void		gt_hat_init(void);
static void		gt_hat_alloc(struct hat *, struct as *);

struct as		*gt_hat_setup(struct as *, int);
static void		gt_hat_free(struct hat *, struct as *);
static void		gt_hat_swapin(struct as *);
static void		gt_hat_swapout(struct hat *, struct as *);
static int		gt_hat_dup(struct hat *, struct as *, struct as *);

static void		gt_hat_memload(struct hat *, struct as *, caddr_t,
				struct page *, u_int, int);
static void		gt_hat_devload(struct hat *, struct as *, caddr_t,
				devpage_t *, int, u_int, int);
void			gt_hat_unlock(struct hat *, struct as *, caddr_t);
static 	faultcode_t	gt_hat_fault(struct hat *, caddr_t);

void			gt_hat_chgprot(struct as *, caddr_t, u_int, u_int);
void			gt_hat_unload(struct as *, caddr_t, u_int);
static void		gt_hat_sync();

static void		gt_hat_pageunload(struct page *, struct hment *);
static void		gt_hat_pagesync(struct page *, struct hment *, u_int);
static void		gt_hat_pagecachectl(struct page *, struct hment *,
				u_int);

static u_int		gt_hat_getkpfnum(caddr_t);
static u_int		gt_hat_getpfnum(struct as *, caddr_t);

static void		gt_hat_map();
#ifdef	GT_USE_HAT_PROBE
static int		gt_hat_probe(struct hat *, struct as *, caddr_t);
#endif

struct hatops gt_hatops = {
	gt_hat_init,
	gt_hat_alloc,
	gt_hat_setup,
	gt_hat_free,
	gt_hat_dup,
	gt_hat_swapin,
	gt_hat_swapout,
	gt_hat_memload,
	gt_hat_devload,
	gt_hat_unlock,
	gt_hat_fault,
	gt_hat_chgprot,
	gt_hat_unload,
	gt_hat_sync,
	gt_hat_pageunload,
	gt_hat_pagesync,
	gt_hat_pagecachectl,
	gt_hat_getkpfnum,
	gt_hat_getpfnum,
#ifndef	GT_USE_HAT_PROBE
	gt_hat_map
#else
	gt_hat_map,
	gt_hat_probe		/* hat entry point new in alpha3.2  */
#endif
};


#ifdef GT_VIRT_VIRT
struct seg_ops seggta_ops = {
#ifdef	NOTDEF
	seggta_dup,		/* dup		*/
	seggta_unmap,		/* unmap	*/
	seggta_free,		/* free		*/
	seggta_fault,		/* fault	*/
	seggta_faulta,		/* faulta	*/
	seggta_setprot,		/* setprot	*/
	seggta_checkprot,	/* checkprot	*/
	seggta_kluster,		/* kluster	*/
	seggta_swapout,		/* swapout	*/
	seggta_sync,		/* sync		*/
	seggta_incore,		/* incore	*/
	seggta_lockop,		/* lockop	*/
	seggta_getprot,		/* getprot	*/
	seggta_getoffset,	/* getoffset	*/
	seggta_gettype,		/* gettype	*/
	seggta_getvp,		/* getvp	*/
	seggta_advise,		/* advise	*/
	seggta_dump,		/* dump		*/
#else	NOTDEF
	seggta_badop,		/* dup		*/
	seggta_badop,		/* unmap	*/
	(void (*)(struct seg *))seggta_badop,		/* free		*/
	seggta_badop,		/* fault	*/
	seggta_badop,		/* faulta	*/
	seggta_badop,		/* setprot	*/
	seggta_badop,		/* checkprot	*/
	seggta_badop,		/* kluster	*/
	(u_int (*)(struct seg *))seggta_badop,		/* swapout	*/
	seggta_badop,		/* sync		*/
	seggta_badop,		/* incore	*/
	seggta_badop,		/* lockop	*/
	seggta_badop,		/* getprot	*/
	(off_t (*)(struct seg *, caddr_t))seggta_badop,	/* getoffset	*/
	seggta_badop,		/* gettype	*/
	seggta_badop,		/* getvp	*/
	seggta_badop,		/* advise	*/
	(void (*)(struct seg *))seggta_badop,		/* dump		*/
#endif	NOTDEF
};
#endif /* GT_VIRT_VIRT */


static int		seggtx_create(struct seg *, caddr_t);
static int		seggtx_badop();

static int		seggtx_dup(struct seg *, struct seg *);
static int		seggtx_unmap(struct seg *, caddr_t, u_int);
static void		seggtx_free(struct seg *);
static faultcode_t	seggtx_fault(struct hat *, struct seg *,
				caddr_t, u_int, enum fault_type,
				enum seg_rw);
static faultcode_t	seggtx_faulta(struct seg *, caddr_t);
static int		seggtx_setprot(struct seg *, caddr_t, u_int,
				u_int);
static int		seggtx_checkprot(struct seg *, caddr_t,
				u_int, u_int);
static int		seggtx_kluster(struct seg *, caddr_t, int);
static u_int		seggtx_swapout(struct seg *);
static int		seggtx_sync(struct seg *, caddr_t, u_int,
				int, u_int);
static int		seggtx_incore(struct seg *, caddr_t, u_int,
				char *);
static int		seggtx_lockop(struct seg *, caddr_t, u_int,
				int, int, ulong *, size_t);
static int		seggtx_getprot(struct seg *, caddr_t, u_int,
				u_int *);
static off_t		seggtx_getoffset(struct seg *, caddr_t);
static int		seggtx_gettype(struct seg *, caddr_t);
static int		seggtx_getvp(struct seg *, caddr_t,
				struct vnode **);
static int		seggtx_advise(struct seg *, caddr_t, u_int,
				int);
static void		seggtx_dump(struct seg *);

/*
 * XXX some of these will become seggtx_badop()
 */
#ifdef GT_VIRT_VIRT
struct seg_ops seggtx_ops = {
#ifdef	NOTDEF
	seggtx_dup,		/* dup		*/
	seggtx_unmap,		/* unmap	*/
	seggtx_free,		/* free		*/
	seggtx_fault,		/* fault	*/
	seggtx_faulta,		/* faulta	*/
	seggtx_setprot,		/* setprot	*/
	seggtx_checkprot,	/* checkprot	*/
	seggtx_kluster,		/* kluster	*/
	seggtx_swapout,		/* swapout	*/
	seggtx_sync,		/* sync		*/
	seggtx_incore,		/* incore	*/
	seggtx_lockop,		/* lockop	*/
	seggtx_getprot,		/* getprot	*/
	seggtx_getoffset,	/* getoffset	*/
	seggtx_gettype,		/* gettype	*/
	seggtx_getvp,		/* getvp	*/
	seggtx_advise,		/* advise	*/
	seggtx_dump,		/* dump		*/
#else	NOTDEF
	seggtx_badop,		/* dup		*/
	seggtx_badop,		/* unmap	*/
	(void (*)(struct seg *))seggtx_badop,		/* free		*/
	seggtx_badop,		/* fault	*/
	seggtx_badop,		/* faulta	*/
	seggtx_badop,		/* setprot	*/
	seggtx_badop,		/* checkprot	*/
	seggtx_badop,		/* kluster	*/
	(u_int (*)(struct seg *))seggtx_badop,		/* swapout	*/
	seggtx_badop,		/* sync		*/
	seggtx_badop,		/* incore	*/
	seggtx_badop,		/* lockop	*/
	seggtx_badop,		/* getprot	*/
	(off_t (*)(struct seg *, caddr_t))seggtx_badop,	/* getoffset	*/
	seggtx_badop,		/* gettype	*/
	seggtx_badop,		/* getvp	*/
	seggtx_badop,		/* advise	*/
	(void (*)(struct seg *))seggtx_badop,		/* dump		*/
#endif	NOTDEF
};
#endif /* GT_VIRT_VIRT */



/********************************************************************/
/********************************************************************/
/*******************                              *******************/
/*******************     THE GT DEVICE DRIVER     *******************/
/*******************                              *******************/
/********************************************************************/
/********************************************************************/

/*
 * gt_info() - information server to the framework
 *
 * INPUT:	dev_info_p - pointer to a dev_info node (dev_info_t)
 *			NOTE: dev_info_p may be NULL!
 *		info_cmd - the DDI command to be executed
 *		cmd_arg - possible argument to the specific command 
 *		result_p_p - address of a pointer to the results area
 *
 * OUTPUT:	Specific command is executed if possible. The 
 *		following commands are presently supported:
 *
 *		DDI_INFO_DEVT2DEVINFO:
 *			convert a major/minor device number pair to
 *			a pointer to dev_info node
 *			(the dev_info_p is not passed in).
 *
 *		DDI_INFO_DEVT2INSTANCE:
 *			convert a major/minor device number pair to
 *			the unit (instance) number
 *			(the dev_info_p is not passed in).
 *
 * RETURN:	DDI_SUCCESS on success, DDI_FAILURE on failure.
 */
static int
gt_info(
	dev_info_t	*dev_info_p,	/* ptr to dev_info struct   */
	ddi_info_cmd_t	info_cmd,	/* the DDI command          */
	void		*cmd_arg,	/* argument to the DDI cmd  */
	void		**result_p_p)	/* ptr to ptr to ret. data  */
{
	struct gt_softc		*softc;
	int 			retval = DDI_FAILURE;

	mutex_enter(&gt_global_mutex);

	DEBUGT(TRACE_gt_info, ("gt_info: entering\n"));

	switch (info_cmd) 
	{
	case DDI_INFO_DEVT2DEVINFO:
		/*
		 * Given a device number, locate the dev_info node:
		 * (cmd_arg is the device number)
		 */
		softc = getsoftc(getminor( (dev_t)cmd_arg ));
		if (softc != NULL_softc_p)
		{
			*result_p_p = (void *)softc->devinfo_p;
			retval = DDI_SUCCESS;
		}
		break;

	case DDI_INFO_DEVT2INSTANCE:
		/*
		 * Given a device number, locate the instance number:
		 * (cmd_arg is the device number)
		 */
		*result_p_p = (void *)
			(getminor((dev_t)cmd_arg) & ~GT_ACCEL_PORT);
		retval = DDI_SUCCESS;
#ifdef	GT_DEBUG_ON
		/*
		 * Add some error checking...
		 */
		softc = getsoftc(getminor( (dev_t)cmd_arg ));
		if (softc == NULL_softc_p)
		{
			retval = DDI_FAILURE;
			break;
		}
		if (*result_p_p != (void *)softc->unit_no)
		{
			GT_ERROR(TRACE_gt_info,
				("gt_info: unit_no is wrong!\n"));
			retval = DDI_FAILURE;
		}
#endif	GT_DEBUG_ON
		break;

	default:
		GT_ERROR(TRACE_gt_info,
			("gt_info: unknown info_cmd: %d\n",
							info_cmd));
	}

	DEBUGT(TRACE_gt_info, ("gt_info: returning: retval: %d\n",
							retval));
	mutex_exit(&gt_global_mutex);
	return (retval);
}



/*
 * gt_identify() - Accept or reject a dev_info node as mine.
 *
 * INPUT:	dev_info_p - pointer to a dev_info node (dev_info_t)
 *
 * OUTPUT:	None.
 *
 * RETURN:	DDI_IDENTIFIED if the device is accepted as mine.
 *		DDI_NOT_IDENTIFIED if not accepted as mine.
 */
static int
gt_identify(dev_info_t *dev_info_p)
{
	char	*name_p = NULL;

	DEBUGT(TRACE_gt_identify | TRACE_INIT,
					("gt_identify: entering\n"));

	name_p = ddi_get_name(dev_info_p);
	if (name_p == NULL)
	{
		GT_ERROR(TRACE_gt_identify | TRACE_INIT,
			("gt_identify: ddi_get_name() ret NULL\n"));
		return DDI_NOT_IDENTIFIED;
	}

	if (strcmp(name_p, "SUNW,gt") == 0 ||
					strcmp(name_p, "gt") == 0)
	{
		DEBUGT(TRACE_gt_identify | TRACE_INIT,
			("gt_identify:  ** ACCEPTED ** 	( %s )  \n",
							name_p));
		return DDI_IDENTIFIED;
	}
	else
	{
		DEBUGT(TRACE_gt_identify | TRACE_INIT,
			("gt_identify: rejected: 	( %s )  \n",
							name_p));
		return DDI_NOT_IDENTIFIED;
	}
}

/*
 * gt_probe() - No definition available, so this one does nothing.
 *
 * INPUT:	dev_info_p - pointer to a dev_info node (dev_info_t)
 *
 * OUTPUT:	None at present.
 *
 * RETURN:	DDI_PROBE_FAILURE	on failure.
 *		DDI_PROBE_DONTCARE	on ? XXX
 *		DDI_PROBE_PARTIAL	on ? XXX
 *		DDI_PROBE_SUCCESS	on success.
 */
static int
gt_probe(dev_info_t 	*dev_info_p)		/* ptr to dev_info  */
{
	DEBUGT(TRACE_gt_probe | TRACE_INIT, ("gt_probe: entering\n"));

	DEBUGT(TRACE_gt_probe | TRACE_INIT, ("gt_probe: leaving\n"));
	return DDI_PROBE_SUCCESS;
}


#ifdef BELOW_TOP_32M_HACK

/***************************************************************************
 *									   *
 *    This little bit of fluf is a really rude hack  to  get  around  a    *
 *    hardware  limitation  of the GT.  Basically the GT front end can     *
 *    only make SBus accesses for addresses in the range                   *
 *                                                                         * 
 *        0 <= address < (4GB - 32MB)  i.e.,                               *
 *        0 <= address < 0xfdffffff                                        *
 *                                                                         * 
 *    Since  the normal  kmem_zalloc()  typically returns  addresses in    *
 *    in  the  top 16M of the address space (in the range of 0xff000000    *
 *    to 0xffffffff), we have to repeatedly call  kmem_zalloc until  we    *
 *    get an address we find suitable.   Then we free all the memory we    *
 *    don't really  need and  keep  the  one  piece  with  the suitable    *
 *    address.   							   *
 *									   *
 *    This code is used to allocate the softc structure, which contains    *
 *    all the communications areas with the GT front end, including the    *
 *    print buffer.							   *
 *									   *
 ***************************************************************************/

#define	LT_FE_HACK_CHUNK	(1024*1024)
#define	LT_FE_HACK_LIMIT	(LT_FE_HACK_CHUNK >> 4)
#define	WHICH_16M(addr)		(((unsigned int) addr) >> 24)

static void        *
gt_alloc_lt_fe_hack(unsigned int memsize, unsigned int chunksize)
{
    void               *big_memarea, *ok_memarea;

    /* allocate a big chunk to see if can get something below 0xfe000000 */
    big_memarea = (void *) kmem_zalloc(chunksize, KM_NOSLEEP);

    /* if we ran out of memory, give up and percolate error */
    if (big_memarea == NULL)
	return (NULL);

    /* check if got an ok addr yet */
    if (WHICH_16M(big_memarea) < 0xfe) {
	/* we're there, so get a chunk the right size now */
	if (memsize != chunksize)
	    ok_memarea = gt_alloc_lt_fe_hack(memsize, memsize);
	else
	    return (big_memarea);
    } else {
	/* we didn't get there yet, so invoke ourselves again till we get it */
	ok_memarea = gt_alloc_lt_fe_hack(memsize, chunksize);
    }

    /* returning from recursion, free the big chunk we allocated earlier */
    kmem_free(big_memarea, chunksize);

    /* keep on passing the ok address back up to the caller */
    return (ok_memarea);
}
#endif /* BELOW_TOP_32M_HACK */

/*
 * gt_attach() - attach a unit identified by a dev_info node to the
 *		system.
 *
 * INPUT:	dev_info_p - pointer to a dev_info node (dev_info_t)
 *		attach_cmd - currently only DDI_ATTACH is valid.
 *
 * OUTPUT:	The unit attached is made ready for operation.
 *		A softc is allocated and initialized.
 *		Further initialization will take place in gt_open().
 *		XXX Add more info.
 *
 * RETURN:	0 on success, -1 on failure.
 */
static int
gt_attach(
	dev_info_t 		*dev_info_p,	/* ptr to dev_info  */
	ddi_attach_cmd_t	attach_cmd)	/* the DDI command  */
{
	struct gt_softc *softc;
	int		retval;
	caddr_t		kvbaseaddr;
	caddr_t		*vaddr_p;
	struct gt_map	*gt_map_p;
	struct gt_map   *gt_map_array_end = &gt_map_array[MAP_NMAP];
	struct fbi_reg	*fbi_reg_p;
	struct rp_host	*rp_host_p;
	u_int		host_state_is_set;
	int		unit = ddi_get_instance(dev_info_p);
	char            tmp_buf[16];

	DEBUGT(TRACE_gt_attach | TRACE_INIT,
					("gt_attach: entering\n"));
	mutex_enter(&gt_global_mutex);
	
	switch (attach_cmd)
	{
	default:
		/*
		 * Other values of 'cmd' are reserved and may be
		 * extended in future releases.
		 */
		GT_ERROR(TRACE_gt_attach | TRACE_INIT,
			("gt_attach: attach_cmd: 0x%x\n", 
							attach_cmd));
		goto early_error_out;
		/*NOTREACHED*/
		break;

	case DDI_ATTACH:
		goto ddi_attach;	/* the main code stream */
		/*NOTREACHED*/
		break;
	}
	/* should never get here! */

ddi_attach:			/* this is the main code stream */

	/*
	 * Allocate a gt_softc for this unit.
	 */
#ifdef GT_USE_DDI_SOFT_STATE
	if (ddi_soft_state_zalloc(gt_state, unit) != 0) {
		GT_ERROR(TRACE_gt_attach | TRACE_INIT,
			("gt_attach: couldn't alloc softc?\n"));
		goto early_error_out;
	}
	softc = getsoftc(unit);
#else
#ifdef	BELOW_TOP_32M_HACK
	{
	    register int chunksize = LT_FE_HACK_CHUNK;

	    do {
		softc = (struct gt_softc *) gt_alloc_lt_fe_hack(
		    (unsigned int) sizeof(struct gt_softc), chunksize);
		chunksize >>= 1;
	    } while (softc == NULL_softc_p && chunksize > LT_FE_HACK_LIMIT);
	}
#else
	softc = (struct gt_softc *) kmem_zalloc(
		(size_t) sizeof(struct gt_softc), KM_SLEEP);
#endif
	if (softc == NULL_softc_p)
	{
		GT_ERROR(TRACE_gt_attach | TRACE_INIT,
			("gt_attach: fatal error - couldn't alloc softc\n"));
		goto early_error_out;
	}

	GT_LIST_APPEND(&gt_softc_list_head, softc);
#ifndef DWP
	if (gt_softc != NULL_softc_p)
	    gt_softc = softc;
#endif /* DWP */
#endif

	/*
	 * Link the gt_softc into the list, and initialize
	 * some values that will never change in this softc.
	 */
	softc->unit_no	 = unit;
	softc->devinfo_p = dev_info_p;
	sprintf(softc->unit_name, "gt%d", softc->unit_no);

	/*
	 * Initialize our condition variables and mutexes
	 * This *must* be done before there is any chance
	 * of calling gt_detach (via the error_out exit).
	 */
#ifdef GT_USE_COND_VAR
	{
	    register int i;

	    for (i=0; i<TOTAL_WCHANS; i++) {
		sprintf(&softc->wchan_name[i][0],"gt wchan[%d]",i);
		cv_init(&softc->wchan[i], &softc->wchan_name[i][0],
		    CV_DRIVER, softc->iblkc);
	    }
	}
#endif
	mutex_init(&softc->softc_lock, "gt softc", MUTEX_DRIVER, (void *)0);
	mutex_init(&softc->hdw_lock, "gt hardware", MUTEX_DRIVER, (void *)0);
	mutex_init(&softc->pf_lock, "gt pf_busy", MUTEX_DRIVER, (void *)0);

#ifndef	NO_SUNVIEW
	mutex_init(&softc->pixrect_mutex, "gt pixrect", MUTEX_DRIVER,(void *)0);
#endif	/* NO_SUNVIEW */

	/*
	 * Set the address of the softc for this unit in its
	 * dev_info node so that we can get it from a dev_info_p.
	 */
	ddi_set_driver_private(dev_info_p, (caddr_t) softc);

	/*
	 * If the system is a sparcstation 2, set the MICRO_TLB bit
	 * in the system enable register.  This is a workaround for
	 * bug 1045662.
	 */
	if (ddi_getprop(DDI_DEV_T_ANY, dev_info_p, 0, "sun4c-micro-tlb", 0))
	    on_enablereg(1);

	/*
	 * Get the properties from the GT OpenBoot PROM
	 */
	softc->monitor_width	= getprop(dev_info_p, "width", 1280);
	softc->monitor_height	= getprop(dev_info_p, "height", 1024);
	getlongprop(dev_info_p, "promrev", &softc->gt_promrev,
	    (caddr_t) &softc->gt_promrevlen);

	/*
	 * Map in the PROM section (1 page) to calculate the
  	 * physical base address (baseaddr) of the device and
	 * unmap it when done. XXX Is there a better way?
	 */
	retval = ddi_map_regs(dev_info_p, /* reg set */ 0,
			&kvbaseaddr , /* offset */ 0, (off_t) NBPG);
	if (retval != 0)
	{
		GT_ERROR(TRACE_gt_attach | TRACE_INIT,
			("gt_attach: ddi_map_regs returned %d\n",
							retval));
		goto error_out;
	}

	softc->baseaddr = (u_long) hat_getkpfnum(kvbaseaddr);

	DEBUGT(TRACE_gt_attach | TRACE_INIT,
		("gt_attach: physical base address of gt%d: 0x%x\n",
			softc->unit_no, softc->baseaddr));

	ddi_unmap_regs(dev_info_p, /* reg set */ 0,
			&kvbaseaddr , /* offset */ 0, (off_t) NBPG);
	if (kvbaseaddr != (caddr_t)0)
	{
		GT_ERROR(TRACE_gt_attach | TRACE_INIT,
			("gt_attach: ddi_unmap_regs failed?\n"));
	}

	/*
	 * Establish kernel mappings to the various GT sections.
	 */
	for (gt_map_p = gt_map_array, vaddr_p = softc->mapped_va ;
		gt_map_p < gt_map_array_end ; gt_map_p++, vaddr_p++)
	{
		if (! (gt_map_p->flags & GTM_K) )
		{
			continue;	/* nothing to do here */
		}

		retval = ddi_map_regs(dev_info_p, /* reg set */ 0,
			vaddr_p , gt_map_p->poffset, gt_map_p->size);

		if (retval != 0)
		{
			GT_ERROR( TRACE_gt_attach | TRACE_INIT,
			   ("gt_attach: ddi_map_regs ret %d\n",
							retval));
			goto error_out;
		}

		if (*vaddr_p == NULL_caddr_t)
		{
			GT_ERROR( TRACE_gt_attach | TRACE_INIT,
			   ("gt_attach: mapped_va[%d] NULL?\n",
				vaddr_p - softc->mapped_va));
			goto error_out;
		}

		DEBUGT(TRACE_gt_attach | TRACE_INIT,
			("gt_attach: mapped gt_map_array[%d]: 0x%x\n",
			vaddr_p - softc->mapped_va, *vaddr_p));
	}

	/*
	 * Register the interrupt handler for this unit.
	 * XXX Change softc to the unit number?
	 * XXX Change gt_poll to gt_intr?
	 */
	retval = ddi_add_intr(dev_info_p, /* inumber */ 0,
		&softc->iblkc, &softc->idevc,
		/* handler */ gt_poll, /* arg */ (caddr_t) softc);

	if (retval != DDI_SUCCESS)
	{
		GT_ERROR( TRACE_gt_attach | TRACE_INIT,
			("gt_attach: ddi_add_intr ret %d\n",
							retval));
		goto error_out;
	}

	/*
	 * We'll depend on this to know to unregister the handler.
	 */
	if (softc->iblkc == NULL_void_p)
	{
		GT_ERROR( TRACE_gt_attach | TRACE_INIT,
		    ("gt_attach: softc->iblkc is NULL?\n"));
		goto error_out;
	}

	/*
	 * Initialize the control space pointer
	 */
	softc->fe_ctrl_sp_ptr =
		(fe_ctrl_sp *)softc->mapped_va[MAP_FE_CTRL];
	if (softc->fe_ctrl_sp_ptr == NULL_fe_ctrl_sp_ptr)
	{
		GT_ERROR( TRACE_gt_attach | TRACE_INIT,
			("gt_attach: fe_ctrl_sp_ptr NULL!\n"));
		goto error_out;
	}

	/*
	 * XXX Consider calling this on first open of any unit.
	 *
	 * Initialize the resources shared by all units.
	 */
	if (! gt_shared_init_done)
	{
	    if (!gt_shared_init())
		goto error_out;
	}

	/*
	 * Initialize this unit's softc flags.
	 */
	gt_unit_init(softc, /* flags_keepmask */(u_int)0);

	mutex_enter(&softc->hdw_lock);
	mutex_enter(&softc->softc_lock);

	/*
	 * Initialize the softc monitor variable
	 *
	 * XXX Not sure why rp_host_csr_reg must be set while
	 *     we read fbi_reg_fb_width.
	 */
	fbi_reg_p = (fbi_reg *)softc->mapped_va[MAP_FBI_REG];
	rp_host_p = (rp_host *)softc->mapped_va[MAP_RP_HOST_CTRL];

	host_state_is_set = rp_host_p->rp_host_csr_reg & 0x1;

	rp_host_p->rp_host_csr_reg |= 1;
	softc->monitor_type = fbi_reg_p->fbi_reg_fb_width & 0x3;
	if (host_state_is_set == 0)
	{
		rp_host_p->rp_host_csr_reg &= ~0x1;
	}

	/*
	 * Save context for reuse when window system shuts down.
	 * This is pretty ugly, but we need to turn off the fe_hold
	 * bit in the saved context.
	 */
	gt_cntxsave(softc, &softc->cntxt);
	softc->cntxt.gc_fe_hold = 0;			/* yuck	*/

	mutex_exit(&softc->hdw_lock);
	mutex_exit(&softc->softc_lock);

#ifdef sun4m
	/*
         * sun4m:
         *
	 *    Set the IOMMU Bypass bit in the SBus Slot Configuration
	 *    register.  This is more properly done in the device's OpenBoot
	 *    PROM but the GT predated sun4m.  If/when the GT OpenBoot PROM
	 *    is revved, this function should migrate to there.
	 *
	 *    Set 32-byte burst transfer in, of all places, the HSA's
	 *    diagnostic register.  This seems *essential* for healthy
	 *    running on Viking platforms.
	 */
	{
		u_int	slot, reg, val, configbits;
		u_int  *regp;
		extern u_int gt_ldsbusreg();
		extern void  gt_stsbusreg();
		struct regspec *rp;

#define BY	0x00000001	/* IOMMU Bypass				*/
#define CP	0x00008000	/* Cacheable				*/
 
#define HSA_OF	0x0084f000	/* HSA Diagnostic register		*/
#define HSA_32B	0x30002		/* Enable 32-byte burst read/write	*/

#if 0
		slot = (u_int)(dev_info_p->dev_info_p_reg[0].reg_addr) >> 28;
#else
		rp = ddi_rnumber_to_regspec(dev_info_p, 0);

		if (rp == (struct regspec *) 0) {
			printf("gt_attach: cannot get regspec\n");
			goto error_out;
		}

		slot = rp->regspec_bustype;

		DEBUGT(TRACE_gt_attach | TRACE_INIT,
					("gt_attach: slot:%x\n", slot));
#endif /* 0 */

		configbits = CP|BY;
 
		reg = 0xe0001010 + 4*slot;

		val  = gt_ldsbusreg(reg);
		val |= configbits;
		(void) gt_stsbusreg(reg, val);

#ifdef NOTDEF
		if (ddi_map_regs(dev_info_p,0, &vaddr_p, HSA_OF, (u_int)NBPG)) {
			printf("gt_attach: cannot map HSA diag register\n");
			goto error_out;
		}

		regp = (u_int *)vaddr_p;

		*regp |= HSA_32B;

		ddi_unmap_regs(dev_info_p, 0, vaddr_p, HSA_OF, (u_int) NBPG);
#endif /* NOTDEF */
	}
#endif /* sun4m */

	/*
	 * Make the child dev_info node for this unit,
	 * with the side effect of arranging for character
	 * special device nodes to be created in the filesystem,
	 * presumably at attach time.
	 */
	retval = ddi_create_minor_node(dev_info_p, softc->unit_name,
		/* character special */ S_IFCHR, softc->unit_no,
		DDI_NT_DISPLAY, /* is_clone */ 0);
	sprintf(tmp_buf, "gta%d", softc->unit_no);
	retval |= ddi_create_minor_node(dev_info_p, tmp_buf,
		/* character special */ S_IFCHR, softc->unit_no+1,
		DDI_NT_DISPLAY, /* is_clone */ 0);
	if (retval != DDI_SUCCESS)
	{
		GT_ERROR( TRACE_gt_attach | TRACE_INIT,
			("gt_attach: ddi_create_minor_node ret %d\n",
							retval));
		goto error_out;
	}

	ddi_report_dev(dev_info_p);
	DEBUGT(TRACE_gt_attach | TRACE_INIT,
			("gt_attach: returning DDI_SUCCESS\n"));
	mutex_exit(&gt_global_mutex);
	return DDI_SUCCESS;

early_error_out:
	/*
	 * If we had an error before the softc was allocated and
	 * put on the linked list, we take this exit because there
	 * is nothing for gt_detach() to do.
	 */
	DEBUGT(TRACE_gt_attach | TRACE_INIT,
		("gt_attach: early_error_out: ret DDI_FAILURE\n"));
	mutex_exit(&gt_global_mutex);
	return DDI_FAILURE;

error_out:
	/*
	 * Try to undo everything done in attach, that is unattach
	 * as needed and deallocate all resources allocated above.
	 */
	DEBUGT(TRACE_gt_attach | TRACE_INIT,
		("gt_attach: error_out: calling gt_detach()\n"));
	(void) gt_detach(dev_info_p, DDI_DETACH);
	mutex_exit(&gt_global_mutex);
	DEBUGT(TRACE_gt_attach | TRACE_INIT,
		("gt_attach: error_out: returning DDI_FAILURE\n"));
	return DDI_FAILURE;
}


/*
 * gt_detach() - Separate the unit identified by a dev_info node
 * from the system. If possible, the unit will be left in a quiescent
 * state, no longer able to interrupt. all resources dedicated to 
 * this unit are released. All state for this unit is undefined.
 *
 * INPUT:	dev_info_p - pointer to a dev_info node (dev_info_t)
 *		detach_cmd - XXX no published definition.
 *
 * OUTPUT:	A successful detach quiets the device and releases
 *		all resources dedicated to that unit of the driver.
 *
 * RETURN:	DDI_SUCCESS on success, DDI_FAILURE on failure.
 */
static int
gt_detach(
	dev_info_t 		*dev_info_p,	/* ptr to dev_info  */
	ddi_detach_cmd_t	detach_cmd)	/* the DDI command  */
{
	struct gt_softc *softc;
	caddr_t		*vaddr_p;
	struct gt_map	*gt_map_p;
	struct gt_map   *gt_map_array_end = &gt_map_array[MAP_NMAP];
	char            tmp_buf[16];
	register int	i;

	/* we only support one command */
	if (detach_cmd != DDI_DETACH) {
	    GT_ERROR(TRACE_gt_detach | TRACE_FINI,
		("gt_detach: unknown detach_cmd: 0x%x\n", detach_cmd));
	    return (DDI_FAILURE);
	}

	ASSERT2(MUTEX_HELD(&gt_global_mutex) && mutex_owned(&gt_global_mutex));

	/*
	 * Get and validate the softc pointer.
	 * (better have a good pointer to free resources)
	 */
	softc = (struct gt_softc *)
				ddi_get_driver_private(dev_info_p);
	if (softc == NULL_softc_p ||
		softc->unit_no != ddi_get_instance(dev_info_p))
	{
		GT_ERROR(TRACE_gt_detach | TRACE_FINI,
			("gt_detach: BAD softc: 0x%x\n", softc));
		goto error_out;
	}

	DEBUGT(TRACE_gt_detach | TRACE_FINI,
		("gt_detach: (%s) entering\n", softc->unit_name));

	/*
	 * XXX Shut down the front end (no more master mode accesses).
	 */

	/*
	 * XXX Shut off video.
	 */

	/*
	 * XXX Disable interrupts.
	 */
	gt_enable_intr(softc, 0);

	/* 
	 * remove all accelerator threads
	 */
	gta_reset_accelerator(softc);

	/*
	 * Make sure scheduler and pagedaemon threads are shutdown
	 */
	gt_daemons_stop(softc);

#ifdef GT_USE_COND_VAR
	/*
	 * Make sure nothing waiting on our cv's
	 */
	for (i=0; i<TOTAL_WCHANS; i++)
	    cv_broadcast(&softc->wchan[i]);

	delay((gt_quantum ? gt_quantum:GT_QUANTUM)*2);
#endif

	/*
	 * If a minor node exists for this unit, remove it.
	 * The softc is allocated zeroed, so softc->unit_name
	 * should have no ill effects if not set.
	 */
	ddi_remove_minor_node(dev_info_p, softc->unit_name);
	sprintf(tmp_buf, "gta%d", softc->unit_no);
	ddi_remove_minor_node(dev_info_p, tmp_buf);
	kmem_free(softc->gt_promrev, softc->gt_promrevlen);

	/*
	 * Null out the control space pointer so we can't use it.
	 */
	softc->fe_ctrl_sp_ptr = NULL_fe_ctrl_sp_ptr;

	/*
	 * Unregister the interrupt handler for this unit if one
	 * was successfully registered.
	 */
	if (softc->iblkc != NULL_void_p)
	{
		ddi_remove_intr(dev_info_p, /* inumber */ 0,
					&softc->iblkc);
	}

	/*
	 * Unmap anything already mapped.
	 */
	for (gt_map_p = gt_map_array, vaddr_p = softc->mapped_va ;
		gt_map_p < gt_map_array_end ; gt_map_p++, vaddr_p++)
	{
		if (*vaddr_p == NULL_caddr_t)
		{
			continue;	/* nothing to do here */
		}

		ddi_unmap_regs(dev_info_p, /* reg set */ 0,
			vaddr_p , gt_map_p->poffset, gt_map_p->size);

		if (*vaddr_p != NULL_caddr_t)
		{
			GT_ERROR(TRACE_gt_detach | TRACE_FINI,
			  ("gt_detach: ddi_unmap_regs[%d] failed?\n",
				vaddr_p - softc->mapped_va));
			continue;
		}

		DEBUGT(TRACE_gt_detach | TRACE_FINI,
			("gt_detach: unmapped gt_map_array[%d]\n",
			vaddr_p - softc->mapped_va));
	}

	/*
	 * Free space allocated for accelerator-thread list head and GT DVMA
	 * should we be freeing more stuff from gt_shared_init ??? DWP
	 */
	if (softc->at_head != NULL_XXX) {
	    kmem_free((caddr_t)softc->at_head, sizeof (struct at_proc));
	    softc->at_head = NULL_XXX;
	}
	if (gta_dvmahash != NULL_XXX) {
	    kmem_free((caddr_t)gta_dvmahash,
		sizeof (struct gta_map *) * GT_HASHTBLSIZE);
	    gta_dvmahash = NULL_XXX;
	}
	if (gta_dvmamapbase != NULL_XXX) {
	    kmem_free((caddr_t)gta_dvmamapbase,
		sizeof(struct gta_dvmamap) * gta_dvmaents);
	    gta_dvmamapbase = NULL_XXX;
	}

	/*
	 * Unregister the private data pointer.
	 */
	ddi_set_driver_private(dev_info_p, (caddr_t)NULL_softc_p);

	/*
	 * Destroy our condition variables
	 */
#ifdef GT_USE_COND_VAR
	for (i=0; i<TOTAL_WCHANS; i++)
	    cv_destroy(&softc->wchan[i]);
#endif

	/*
	 * Destroy our mutexes
	 */
	mutex_destroy(&softc->softc_lock);
	mutex_destroy(&softc->hdw_lock);
	mutex_destroy(&softc->pf_lock);
#ifndef NO_SUNVIEW
	mutex_destroy(&softc->pixrect_mutex);
#endif	/* NO_SUNVIEW */

#ifndef GT_USE_DDI_SOFT_STATE
	/*
	 * Unlink the gt_softc from the list.
	 */
	GT_LIST_REMOVE(&softc->softc_list);
#endif

	/*
	 * Free the softc.
	 */
#ifdef GT_USE_DDI_SOFT_STATE
	ddi_soft_state_free(gt_state, softc->unit_no);
#else
	kmem_free((caddr_t)softc, (size_t)sizeof(struct gt_softc));
#endif

	DEBUGT(TRACE_gt_detach | TRACE_FINI,
		("gt_detach: returning DDI_SUCCESS\n"));
	return DDI_SUCCESS;

error_out:
	DEBUGT(TRACE_gt_detach | TRACE_FINI,
		("gt_detach: returning DDI_FAILURE\n"));
	return DDI_FAILURE;
}


/*
 * gt_reset() - No definition. XXX
 *		gt_reset seems to get called after a system crash
 *		before an automatic reboot. The driver may not 
 *		always be loaded.
 *
 * INPUT:	dev_info_p - pointer to a dev_info node (dev_info_t)
 *		reset_cmd - XXX no published definition.
 *
 * OUTPUT:	For now, none. XXX
 *
 * RETURN:	DDI_SUCCESS on success, DDI_FAILURE on failure.
 */
static int
gt_reset(
	dev_info_t		*dev_info_p,	/* ptr to dev_info  */
	ddi_reset_cmd_t		reset_cmd)	/* the DDI command  */
{
	DEBUGT(TRACE_gt_reset | TRACE_FINI, ("gt_reset: entering\n"));

#ifdef	NOTDEF
	struct gt_softc	*softc;

	mutex_enter(&gt_global_mutex);

	/*
	 * Get and validate the softc pointer.
	 */
	softc = (struct gt_softc *)
				ddi_get_driver_private(dev_info_p);
	if (softc == NULL_softc_p ||
		softc->unit_no != ddi_get_instance(dev_info_p))
	{
		GT_ERROR(TRACE_gt_reset | TRACE_FINI,
			("gt_reset: BAD softc: 0x%x\n", softc));
		goto error_out;
	}

	DEBUGT(TRACE_gt_reset | TRACE_FINI,
		("gt_reset: (%s) entering\n", softc->unit_name));

	switch (reset_cmd)
	{
	default:
		GT_ERROR(TRACE_gt_reset | TRACE_FINI,
			("gt_reset: unknown reset_cmd: 0x%x\n",
							reset_cmd));
		goto error_out;
		/*NOTREACHED*/
		break;

	case DDI_RESET_FORCE:
		goto ddi_reset;	/* the main code stream */
		/*NOTREACHED*/
		break;
	}
	/* should never get here! */

ddi_reset:			/* this is the main code stream */

	/*
	 * XXX body goes here when we have further definition.
	 */

	DEBUGT(TRACE_gt_reset | TRACE_FINI,
		("gt_reset: returning DDI_SUCCESS\n"));
	mutex_exit(&gt_global_mutex);
	return DDI_SUCCESS;

error_out:
	DEBUGT(TRACE_gt_reset | TRACE_FINI,
		("gt_reset: returning DDI_FAILURE\n"));
	mutex_exit(&gt_global_mutex);
	return DDI_FAILURE;
#else
	return DDI_SUCCESS;
#endif	NOTDEF
}


/*
 * gt_open() - gain access to the device.
 *
 * INPUT:	See args below.
 *
 * OUTPUT:	The gt device is open for use, or error returned.
 *		The gt driver is initialized if this is first open.
 *
 * RETURN:	0 for success, or an errno.
 */
/*ARGSUSED*/
int
gt_open(
	dev_t	*dev_p,		/* pointer to a device number       */
	int	flag,		/* open mode flags from file.h      */
	int	otyp,		/* type of open from open.h         */
	cred_t	*cred_p)	/* pointer to the user cred struct. */
{
	struct gt_softc *softc;

	DEBUGT(TRACE_gt_open, ("gt_open: entering\n"));

	mutex_enter(&gt_global_mutex);

	/*
	 * Set the softc pointer, and validate it along with unit_no.
	 */
	softc = getsoftc(getminor(*dev_p));
	if (!softc)
		goto error_out;

	/*
	 * Accelerated ports have the odd numbered minor dev numbers.
	 * Set the appropriate flag in the softc to indicate
	 * F_ACCELOPEN or F_DIRECTOPEN.
	 */
	if (getminor(*dev_p) & GT_ACCEL_PORT)
	{
		DEBUGT(TRACE_gt_open | TRACE_INIT, 
		    ("gt_open: accel unit# %d, softc validated\n",
		    softc->unit_no));

		gt_set_flags(softc, &softc->flags, F_ACCELOPEN);
	}
	else
	{
		DEBUGT(TRACE_gt_open | TRACE_INIT, 
		    ("gt_open: direct unit# %d, softc validated\n",
		    softc->unit_no));

		gt_set_flags(softc, &softc->flags, F_DIRECTOPEN);
	}

	/*
	 * XXX This may go away if called at attach time.
	 *
	 * If this is the first open of any unit,
	 * call gt_shared_init().
	 */
	if (! gt_shared_init_done)
	{
	    if (!gt_shared_init())
		goto error_out;
	}

	/*
	 * XXX This may go away if called at attach time.
	 * 
	 * If this is the first open of any unit,
	 *	start the gt pagedaemon,
	 *	start the gt scheduler daemon.
	 * else
	 *	make sure the scheduler has a timeout to
	 *	wake it up.
	 */
	if (! gt_daemons_started)
	{
		gt_daemons_start(softc);
	}
	else {
		mutex_enter(&gt_sched_lock);
		untimeout(softc->schedkmcb_tid);
 		untimeout(gt_scheduler_tid);
		gt_scheduler_tid = timeout((void (*)())gt_timeout,
			(caddr_t) &gt_scheduler_flag,
			gt_quantum ? gt_quantum:GT_QUANTUM);
		mutex_exit(&gt_sched_lock);
	}
	

out:
	mutex_exit(&gt_global_mutex);
	DEBUGT(TRACE_gt_open, ("gt_open: leaving via out:\n"));
	return (0);

error_out:
	mutex_exit(&gt_global_mutex);
	DEBUGT(TRACE_gt_open, ("gt_open: leaving via error_out:\n"));
	return (ENXIO);
}


/*
 * gt_close() - notify device that it is out of service.
 *
 * INPUT:	See args below.
 *
 * OUTPUT:	The identified gt device is marked as out of service.
 *		If both the direct device and the accelerated device
 *		are closed, then most resources are released.
 *
 * RETURN:	0 for success, or an errno.
 */
/*ARGSUSED*/
gt_close(
	dev_t	dev,		/* device number                    */
	int	flag,		/* open mode flags from file.h      */
	int	otyp,		/* type of open from open.h         */
	cred_t	*cred_p)	/* pointer to the user cred struct. */
{
	struct gt_softc *softc;

	DEBUGT(TRACE_gt_close, ("gt_close: entering\n"));

	mutex_enter(&gt_global_mutex);

	/*
	 * Set the softc pointer, and validate it along with unit_no.
	 */
	softc = getsoftc(getminor(dev));
	if(!softc)
		goto error_out;

	/*
	 * Accelerated ports have the odd numbered minor dev numbers.
	 * Reset the appropriate flag in the softc to indicate
	 * a closed status on F_ACCELOPEN or F_DIRECTOPEN.
	 */
	if (getminor(dev) & GT_ACCEL_PORT)
	{
		DEBUGT(TRACE_gt_close,
		    ("gt_close: accel unit# %d, softc validated\n",
						softc->unit_no));
		gt_clear_flags(softc, &softc->flags, F_ACCELOPEN);
	}
	else
	{
		DEBUGT(TRACE_gt_close,
		    ("gt_close: direct unit# %d, softc validated\n",
						softc->unit_no));
		gt_clear_flags(softc, &softc->flags, F_DIRECTOPEN);
	}

	/*
	 * If either the accelerated or the direct device of this
	 * unit is still open, this is a close of only one of the 
	 * sub devices and there is no more to do.
	 */
	if (softc->flags & F_GTOPEN) 
		goto out;

	/*
	 * If we got here, this whole unit (direct and accelerated)
	 * is being closed. Deallocate unneeded resources, and 
	 * reinitialize the unit structure (softc) in preparation
	 * for the next open. Note that not all flags are reset.
	 * The gt hardware and software is NOT reset or reinitialized.
	 */

#ifdef NOTDEF
	/* remove all accelerator threads */
	gta_reset_accelerator(softc);

	/* shutdown scheduler first before we reinit all it's queues */
	gt_daemons_stop(softc);
#endif /* NOTDEF */

	DEBUGT(TRACE_gt_close | TRACE_FINI,
		("gt_close: unit# %d, calling gt_unit_init()\n",
						softc->unit_no));
	gt_unit_init(softc, (u_int)(F_UCODE_RUNNING |
		F_VRT_RETRACE | F_GAMMALOADED | F_DEGAMMALOADED |
		F_GAMMASET    | F_VASCO) );

	/*
	 * Restore the original graphics context.
	 */
	DEBUGT(TRACE_gt_close | TRACE_FINI,
	 ("gt_close: unit# %d, restoring ORIGINAL graphics context\n",
						softc->unit_no));
	mutex_enter(&softc->hdw_lock);
	mutex_enter(&softc->softc_lock);
	gt_cntxrestore(softc, &softc->cntxt);
	mutex_exit(&softc->softc_lock);
	mutex_exit(&softc->hdw_lock);

	/*
	 * The GT daemons serve all gt units, so they are not 
	 * disturbed. We have no mechanism at present for removing
	 * them from the system or deactivating the gt driver.
	 * The gt driver is NOT unloadable after the first attach.
	 * Once attached, the softc structures are permanently 
	 * allocated, as (XXX) do the level 1 page tables at present.
	 *
	 * XXX   At this point it is not unloadable at all!
	 */

out:
	mutex_exit(&gt_global_mutex);
	DEBUGT(TRACE_gt_close, ("gt_close: leaving via out:\n"));
	return 0;

error_out:
	mutex_exit(&gt_global_mutex);
	DEBUGT(TRACE_gt_close,
			("gt_close: leaving via error_out:\n"));
	return EIO;
}


/*ARGSUSED*/
int
gt_mmap(dev_t dev, off_t off, int prot)
{
	struct gt_softc *softc;
	struct gt_map   *gt_map_p;

	softc = getsoftc(getminor(dev));

	/*
	 * Mapping requests for a diagnostic process don't
	 * require protection checking or offset translation.
	 */
	if (gt_diag_check(softc))
		return (GT_ADDR(off));

	/*
	 * bwtwo emulation mode?
	 */
	if (softc->gattr->sattr.emu_type == FBTYPE_SUN2BW) {
		/*
		 * resolve only for cursor data plane
		 */
		return (GT_ADDR(off+FB_CD_OF));
	}
		
		
	/*
	 * All other requests are validated and translated.
	 */
	for (gt_map_p=gt_map_array; gt_map_p < &gt_map_array[MAP_NMAP]; gt_map_p++) {

		if (off >= (off_t)gt_map_p->vaddr &&
		    off < (off_t)(gt_map_p->vaddr+gt_map_p->size)) {

			if ((gt_map_p->flags & GTM_P) &&
			    !(suser(CRED()) || gt_server_check(softc))) {
				return (-1);
			}

			return (GT_ADDR(gt_map_p->poffset + (off - gt_map_p->vaddr)));
		}
	}

	return (-1);
}


/*ARGSUSED*/
int
gt_ioctl(dev_t dev, int cmd, int arg, int mode, cred_t *credp, int *rvalp)
{
	register caddr_t	data = (caddr_t) arg;	/* stupid prototype */
	struct gt_softc *softc = getsoftc(getminor(dev));
	int	(*cpin)(), (*cpout)();

#ifdef GT_STATISTICS_ON
	gtstat.gs_ioctl++;
#endif GT_STATISTICS_ON

	cpin  = mode & FKIOCTL ? kcopy : copyin;
	cpout = mode & FKIOCTL ? kcopy : copyout;

	switch (cmd) {

	case FBIOPUTCMAP:	return (gt_fbioputcmap(softc, data, cpin));
	case FBIOGETCMAP:	return (gt_fbiogetcmap(softc, data, cpin));

	case FBIOGTYPE:		return (gt_fbiogtype(softc, data, cpout));

#ifndef NO_SUNVIEW
	case FBIOGPIXRECT:
	    if ((mode & FKIOCTL) != FKIOCTL)		/* for kernel only ! */
		return (ENOTTY);
	    return (gt_fbiogpixrect(dev, softc, data));
#endif /* NO_SUNVIEW */

	case FBIOSVIDEO:	return (gt_fbiosvideo(softc, data, cpin));
	case FBIOGVIDEO:	return (gt_fbiogvideo(softc, data, cpout));

	case FBIOVERTICAL:	return (gt_fbiovertical(softc, data, cpin));

	case FBIO_WID_ALLOC:	return (gt_widalloc(softc, data, cpin, cpout));
	case FBIO_WID_FREE:	return (gt_widfree(softc, data, cpin));

	case FBIO_WID_GET:	return (gt_widread(softc, data));
	case FBIO_WID_PUT:	return (gt_widpost(softc, data, cpin));

	case FB_CLUTALLOC:	return (gt_clutalloc(softc, data, cpin, cpout));
	case FB_CLUTFREE:	return (gt_clutfree(softc, data, cpin));

	case FB_CLUTREAD:	return (gt_clutread(softc, data, cpin));
	case FB_CLUTPOST:	return (gt_clutpost(softc, data, cpin));

	case FB_FCSALLOC:	return (gt_fcsalloc(softc, data, cpin, cpout));
	case FB_FCSFREE:	return (gt_fcsfree(softc, data, cpin));

	case FB_SETSERVER:	return (gt_setserver(softc));
	case FB_SETDIAGMODE:	return (gt_setdiagmode(softc));
	case FB_SETWPART:	return (gt_setwpart(softc, data, cpin));
	case FB_GETWPART:	return (gt_getwpart(softc, data, cpout));

	case FB_SETMONITOR:	return (gt_setmonitor(softc, data, cpin));
	case FB_GETMONITOR:	return (gt_getmonitor(softc, data, cpout));

	case FB_LOADKMCB:	return (gt_loadkmcb(softc));

	case FB_CONNECT:	return (gt_connect(softc,data,dev,cpin,cpout));
	case FB_DISCONNECT:	return (gt_disconnect(softc));

	case FB_GRABHW:		return (gt_grabhw(softc, data, cpout));
	case FB_UNGRABHW:	return (gt_ungrabhw(softc));

#ifdef GT_VIRT_VIRT
	case FB_VMBACK:		return (gt_vmback(softc, data, cpin));
	case FB_VMUNBACK:	return (gt_vmunback(softc, data, cpin));
#endif /* GT_VIRT_VIRT */

	case FB_SETCLUTPART:	return (gt_setclutpart(softc, data, cpin));
	case FB_GETCLUTPART:	return (gt_getclutpart(softc, data, cpout));

	case FB_LIGHTPENENABLE:   return (gt_lightpenenable(softc, data, cpin));
	case FB_SETLIGHTPENPARAM: return (gt_setlightpenparam(softc,data,cpin));
	case FB_GETLIGHTPENPARAM: return (gt_getlightpenparam(softc,data,cpout));

	case FB_VMCTL:		return (gt_vmctl(softc, data, cpin));

	case FB_SETGAMMA:	return (gt_setgamma(softc, data, cpin));
	case FB_GETGAMMA:	return (gt_getgamma(softc, data, cpout));

	case FBIOSATTR:		return (gt_fbiosattr(softc, data, cpin));
	case FBIOGATTR:		return (gt_fbiogattr(softc, data, cpout));

	case FB_GT_SETVERSION:	return (gt_sgversion(softc,data,0,cpin,cpout));
	case FB_GT_GETVERSION:	return (gt_sgversion(softc,data,1,cpin,cpout));

	default:		return (ENOTTY);

	}
}


/*
 * Called from the level 1 interrupt handler.
 *
 * The stuff about peeking at the HISR rather than simply reading
 * it outright is because the GT may be unresponsive to bus requests
 * and we want to avoid kernel bus timeouts.
 * XXX: Remove the peek kludgery if/when it is outdated.
 */
#define MAXPEEKS	5	/* try peeking at HISR this many times	*/
#define PEEKINTERVAL	1000	/* spin loop 1 msec between peeks	*/

static u_int
gt_poll(caddr_t int_handler_arg)
{
	struct gt_softc *softc = (struct gt_softc *) int_handler_arg;
	fe_ctrl_sp	*fep;
	fe_i860_sp	*fe;
	unsigned	intr_type, lcount;
	int		serviced = DDI_INTR_UNCLAIMED;

	DEBUGT(TRACE_gt_poll, ("Entered gt_poll(0x%x)\n", softc));

	fep = softc->fe_ctrl_sp_ptr;
	fe  = (fe_i860_sp *)softc->mapped_va[MAP_FE_I860];

	if (fep) {

		/*
		 * Is this device interrupting?
		 */
		mutex_enter(&softc->hdw_lock);
		for (lcount=0;;) {
			if (ddi_peekl(softc->devinfo_p, (long *) &fep->fe_hisr,
			    (long *) &intr_type) == 0)
				break;

#ifdef GT_STATISTICS_ON
			gtstat.gs_pollerrs++;
#endif GT_STATISTICS_ON

			if (++lcount == MAXPEEKS) {
				panic("gt_poll: can't rd hisr");
			}

			DELAY(PEEKINTERVAL);
		}
		mutex_exit(&softc->hdw_lock);

		intr_type = intr_type & HISR_INTMASK;

		if (intr_type || (fe->hoint_stat & FE_LBTO)) {
			gt_intr(softc, intr_type);
			serviced = DDI_INTR_CLAIMED;
		}
	}

	DEBUGT(TRACE_gt_poll, ("Exited gt_poll(0x%x) serviced=0x%x\n", softc, serviced));

	return (serviced);
}


/*
 *  Handles a GT hardware interrupt on the GT pointed to by softc.
 *
 *      Called by: 	gt_poll
 *      Calls    : 	gt_freeze_atu gt_intr_kmcb gt_intr_lvl1
 *			gt_intr_tlb gt_status_dump
 */

static void
gt_intr(softc, intr_type)
	struct gt_softc *softc;
	u_int intr_type;
{
	fe_ctrl_sp	*fep = softc->fe_ctrl_sp_ptr;
	fe_i860_sp	*fe  = (fe_i860_sp *)softc->mapped_va[MAP_FE_I860];
	fe_page_1	*fp1 = (fe_page_1 *) softc->mapped_va[MAP_FE_HFLAG1];
	struct gt_fault	*gfp = &gt_fault;

#ifdef GT_STATISTICS_ON
	gtstat.gs_intr++;
#endif GT_STATISTICS_ON

	DEBUGT(TRACE_gt_poll, ("Entered gt_intr(0x%x, 0x%x)\n", softc, intr_type));

	/*
	 * Bus-related error?
	 */
	if (intr_type & (HISR_MSTO|HISR_BERR|HISR_SIZE)) {

		if (intr_type & HISR_MSTO) {		/* XXX: needs work */
			gt_status_dump(softc, DUMP_GT_REGS);
			printf("gt_intr: master timeout, par = 0x%X\n",
			    fep->fe_par);
		}

		if (intr_type & HISR_BERR) {		/* XXX: needs work */
			printf("gt_intr: master bus error, par = 0x%X\n",
			    fep->fe_par);
			gt_status_dump(softc, DUMP_GT_REGS);
/*			panic("gt master bus error"); */
		}

		if (intr_type & HISR_SIZE) {		/* XXX: needs work */
			printf("gt interrupt: slave size error\n");
		}

		mutex_enter(&softc->hdw_lock);
		fep->fe_hisr &= ~(HISR_MSTO|HISR_BERR|HISR_SIZE);
		gt_sync = fep->fe_hisr;
		mutex_exit(&softc->hdw_lock);
	}

	/*
	 * How about a local-bus error?
	 * XXX: find a better way to handle this
	 */
	if (fe->hoint_stat & FE_LBTO) {
		printf("gt_intr: local bus timeout error, lb_err_addr: 0x%X\n",
		    fe->lb_err_addr);

		gt_status_dump(softc, DUMP_GT_REGS);

		mutex_enter(&softc->hdw_lock);
		fe->hoint_msk = 0; 
		mutex_exit(&softc->hdw_lock);

/*		panic("gt_intr: local bus timeout error"); */
	}
	
#ifdef sun4m
        /*  
         * Force any buffered DVMA writes to complete
         */
        flush_writebuffers();
#endif sun4m

	/*
	 * ATU interrupt
	 */
	if (intr_type & HISR_ATU) {

		if (intr_type & HISR_ROOT_INV) {

			gt_status_dump(softc, DUMP_MIA_REGS);
			panic("gt_intr invalid root ptr");

		}
		else if (intr_type & HISR_LVL1_INV) {
			gt_intr_lvl1(softc);

		} else if (intr_type & HISR_TLB_MISS) {
			gt_intr_tlb(softc);
		}
	}

	/*
	 * kernel VCR interrupt:  handle the interrupt and
	 * clear the GT's kernel VCR and interrupt condition.
	 */
	if (intr_type & HISR_KVCR) {
		u_int status;

		mutex_enter(&gt_sched_lock);

		if (fep->fe_dflag_0 == 0) {
#ifdef GT_STATISTICS_ON
			printf("gt_intr: spurious kvcr interrupt\n");
#endif GT_STATISTICS_ON
			mutex_enter(&softc->hdw_lock);
			fep->fe_hisr &= ~HISR_KVCR;
			gt_sync = fep->fe_hisr;
			mutex_exit(&softc->hdw_lock);
		} else {
#ifdef GT_STATISTICS_ON
			gtstat.gs_intr_kvcr++;
#endif GT_STATISTICS_ON

			gt_intr_kmcb(softc);

			status = softc->kmcb.status;

			mutex_enter(&softc->hdw_lock);
			fep->fe_dflag_0  =  0;
			fep->fe_hisr    &= ~HISR_KVCR;
			gt_sync = fep->fe_hisr;
			mutex_exit(&softc->hdw_lock);

			if (status & HKKVS_DONE_WITH_REQUEST)
				wakeup(&gt_scheduler_flag);
		}

		mutex_exit(&gt_sched_lock);
	}

	/*
	 * User VCR interrupt:  Clear GT's user VCR and the interrupt
	 * condition, and ask the pagein daemon to signal the user.
	 */
	if (intr_type & HISR_UVCR) {
		mutex_enter(&gt_paged_lock);
		mutex_enter(&softc->hdw_lock);

		if (fp1->fe_dflag_1 == 0) {
#ifdef GT_STATISTICS_ON
			printf("gt_intr: spurious uvcr interrupt\n");
#endif GT_STATISTICS_ON
			fep->fe_hisr    &= ~HISR_UVCR;
			gt_sync          = fep->fe_hisr;

		} else if (softc->at_curr != softc->at_head) {
#ifdef GT_STATISTICS_ON
			gtstat.gs_intr_uvcr++;
#endif GT_STATISTICS_ON
			gfp->gf_type   |= GF_SENDSIGNAL;
			gfp->gf_softc	= softc;
			gfp->gf_at      = softc->at_curr;
			gfp->gf_pid     = softc->at_curr->ap_proc->p_pid;

			softc->at_curr->ap_flags |= GTA_SIGNAL;

			gt_freeze_atu(softc, F_FREEZE_SIG);

			fp1->fe_dflag_1  =  0;
			fep->fe_hisr    &= ~HISR_UVCR;
			gt_sync          = fep->fe_hisr;

			wakeup(&gt_pagedaemon_flag);
		} else {
			fp1->fe_dflag_1  =  0;
			fep->fe_hisr    &= ~HISR_UVCR;
			gt_sync          = fep->fe_hisr;
		}
		mutex_exit(&softc->hdw_lock);
		mutex_exit(&gt_paged_lock);
	}

	DEBUGT(TRACE_gt_poll, ("Exited gt_intr(0x%x, 0x%x)\n", softc, intr_type));
}


/*
 * This implements a graphical context switch that is transparent to the user.
 *
 * This virtualizes the register file by associating a register
 * save area with each mapping of the device (each  segment).
 *
 * Only one of these mappings is valid at any time; a page fault
 * on one of the invalid mappings:
 *
 *	- saves the current context,
 *	- invalidates the current valid mapping,
 *	- restores the former register contents appropriate
 *	  to the faulting mapping,
 * 	- validates the faulting mapping
 */

#define	getsegdrv_data(segptr)  ((struct segdrv_data *)((segptr)->s_data))
#define	getseggt_data(segptr) \
((struct seggt_data *) getsegdrv_data(segptr)->client)

static	int seggt_dup(struct seg *, struct seg *);
static	int seggt_unmap(struct seg *, caddr_t, u_int);
static	void seggt_free(struct seg *);
static	faultcode_t seggt_fault(struct hat *, struct seg *, caddr_t, u_int, 
			enum fault_type, enum seg_rw);
static	int seggt_gettype(struct seg *, caddr_t);

static	struct seg_ops seggt_ops =  {
	seggt_dup,		/* dup		*/
	seggt_unmap,		/* unmap NULL ?	*/
	seggt_free,		/* free		*/
	seggt_fault,		/* fault	*/
	0,			/* faulta	*/
	0,			/* setprot	*/
	0,			/* checkprot	*/
	0,			/* kluster	*/
	0,			/* swapout	*/
	0,			/* sync		*/
	0,			/* incore	*/
	0,			/* lockop	*/
	0,			/* getprot	*/
	0,			/* getoffset	*/
	seggt_gettype,		/* gettype	*/
	0,			/* getvp	*/
	0,			/* advise	*/
	0			/* dump		*/
};

/*	ANSI style decl - put in sometime  DWP
int
gt_segmap(dev_t dev, off_t offset, struct as * as, caddr_t * addr,
	  off_t len, unsigned int prot, unsigned int maxprot,
	  unsigned int flags, cred_t * credp)
*/

/*
 * This routine is called via the cdevsw[] table to handle mmap() calls
 */
gt_segmap(dev, offset, as, addr, len, prot, maxprot, flags, cred)
	dev_t		 dev;
	off_t	 	 offset;
	struct as	*as;
	caddr_t		*addr;
	off_t	 	 len;
	u_int		 prot;
	u_int		 maxprot;
	u_int		 flags;
	struct cred	*cred;
{
	struct seggt_crargs	crargs;
	struct seggt_crargs	*sdp;
	struct segvn_crargs	crargs_gtx;
	int			(*crfp)();
	caddr_t			argsp;
	int			rc;
	int			i, portflag;
	struct gt_softc		*softc = getsoftc(getminor(dev));

	/*
	 * Check for special flag from gt_connect that
	 * indicates to use accel port dev for mapping.
	 * See the Kludge Alert in gt_connect().
	 */
	if ((getminor(dev) & GT_ACCEL_PORT) == 0) {
	    portflag = (len & GTA_DEV) ? GT_ACCEL_PORT : 0;
	    len &= ~GTA_DEV;
	}

	/*
	 * If bwtwo emulation mode, change len to map in
	 * the entire frame buffer
	 */
	if (softc->gattr->sattr.emu_type == FBTYPE_SUN2BW)
		len = (off_t) 0x2000000;

	/*
	 * If this is a direct-port map ensure that the entire range
	 * is legal and we are not trying to map more than the device
	 * will let us.
	 */
	if ((getminor(dev) & GT_ACCEL_PORT) == 0) {
		for (i=0; i<len; i+=PAGESIZE) {
			if (gt_mmap(dev, offset+i, (int)maxprot) == -1)
				return (ENXIO);
		}
	}

	gt_aslock(as);

	/*
	 * allocate our driver-specific private segment data and 
	 * initialize it
	 */
    
	sdp = (struct seggt_data *)
		kmem_zalloc(sizeof (struct seggt_data), KM_SLEEP);

/* KK	sdp->seg = NULL_seg_p;       */     /* filled in later */

	sdp->flag = 0;
	sdp->cntxtp = NULL_gt_cntxt;
	sdp->link = NULL_seggt_data;
	sdp->dev = dev;

	/*
	 * Create the args and create-function pointer
	 * for the port being mapped.
	 */
	if ((getminor(dev) & GT_ACCEL_PORT) == 0) {
		/*
		 * If this is a shared mapping, link it onto the
		 * shared list;  otherwise, create a private context.
		*/
		if (flags & MAP_SHARED) {
			struct seggt_crargs *a;

			a = softc->shared_list;
			softc->shared_list = sdp;
			sdp->link = a;
			sdp->flag = SEG_SHARED;
			sdp->cntxtp = &softc->shared_context;

		} else if ((u_int)offset == gt_map_array[MAP_FE_HFLAG1].vaddr) {
			sdp->link   = NULL_XXX;
			sdp->flag   = SEG_PRIVATE | SEG_SVCR;
			sdp->cntxtp = NULL_XXX;
			dev |= portflag;

		} else if ((u_int)offset == gt_map_array[MAP_FE_HFLAG2].vaddr) {
			sdp->link   = NULL_XXX;
			sdp->flag   = SEG_PRIVATE | SEG_UVCR;
			sdp->cntxtp = NULL_XXX;
			dev |= portflag;

		} else {
			sdp->link   = NULL_XXX;
			sdp->flag   = SEG_PRIVATE;
			sdp->cntxtp = (struct gt_cntxt *) 
				kmem_zalloc(sizeof(struct gt_cntxt),
							KM_SLEEP);
			/* XXX test result */
		}

		rc = segdrv_segmap(dev, offset, as, addr, len, prot, maxprot,
			flags, cred, (caddr_t)sdp, &seggt_ops, seggt_create) ;

	}
	else {
		/*
		 * Make a GT segment to nail down the address space.
		 */

		if ((flags & MAP_FIXED) == 0) {
			map_addr(addr, len, (off_t)0, 0);
			if (*addr == NULL) {
				gt_asunlock(as);
				return (ENOMEM);
			}
		} else {
			i = (int)as_unmap(as, *addr, len);
		}

		crfp  = segvn_create;;
		argsp = (caddr_t) &crargs_gtx;

		crargs_gtx.vp  	   = (struct vnode *) NULL;
		crargs_gtx.offset  = offset;
		crargs_gtx.cred	   = cred;
		crargs_gtx.type	   = flags & MAP_TYPE;
		crargs_gtx.prot	   = prot;
		crargs_gtx.maxprot = maxprot;
		crargs_gtx.amp	   = (struct anon_map *) NULL;

		DEBUGT(TRACE_gt_hat, ("hatops:%x\n", as->a_hat->hat_op));
		DEBUGT(TRACE_gt_hat, ("gt_hatops:%x\n", &gt_hatops));

		as->a_hat->hat_op = &gt_hatops;

		rc = as_map(as, *addr, len, crfp, argsp);
	}

	gt_asunlock(as);

	return (rc);
}


/*
 * Create a device segment.  The context is initialized by the create args.
 */
static
int
seggt_create(seg,argsp)
	struct seg *seg;
	caddr_t	   argsp;
{
	struct seggt_data *dp = getseggt_data(seg);
	struct gt_softc *softc = getsoftc(getminor(dp->dev));

	/* if called from unmap, duplicate old seggt_data */
	if (argsp != NULL)
	{
	    dp = (struct seggt_data *)
		kmem_zalloc(sizeof(struct seggt_data), KM_NOSLEEP);

	    if (dp == NULL_seggt_data)
		return (ENOMEM);

	    *dp = *((struct seggt_data *) argsp);

	    getsegdrv_data(seg)->client = (char *) dp;

	    /* figure out what to do about the new context */

	    if (dp->flag & SEG_SHARED) {
		register struct seggt_data *a;

		mutex_enter(&softc->softc_lock);

		a = softc->shared_list;
		softc->shared_list = dp;
		dp->link = a;

		mutex_exit(&softc->softc_lock);
	    }
	    else if (dp->cntxtp != NULL_gt_cntxt) {
		register struct gt_cntxt *cntxtp;

		cntxtp = (struct gt_cntxt *)
		    kmem_zalloc(sizeof(struct gt_cntxt), KM_NOSLEEP);

		if (cntxtp == NULL_gt_cntxt)
		    return (ENOMEM);

		*cntxtp = *dp->cntxtp;

		dp->cntxtp = cntxtp;
	    }
	}

/*	dp->seg = seg;		*/	/* set back pointer to segment */

	return (SEGDRV_CONTINUE);
}


/*
 * Duplicate seg and return new segment in newsegp.  Copy original context.
 */
static int
seggt_dup(seg, newseg)
	struct seg *seg, *newseg;
{
	struct seggt_data *sdp, *ndp;
	int		  error;

	sdp = getseggt_data(seg);

	if ((error = seggt_create(newseg, (void *) sdp)) != 0)
		return (error);

	ndp = getseggt_data(newseg);

	if (sdp->flag & SEG_SHARED) {
		struct seggt_crargs *a;
		struct gt_softc *softc = getsoftc(getminor(sdp->dev));

		mutex_enter(&softc->softc_lock);
		a = softc->shared_list;
		softc->shared_list = ndp;
		ndp->link = a;
		mutex_exit(&softc->softc_lock);

	} else if (sdp->flag & SEG_VCR) {
		ndp->cntxtp = NULL_XXX;
	} else {
		/* ZZZ */
		ndp->cntxtp = (struct gt_cntxt *)
			kmem_zalloc(sizeof (struct gt_cntxt), KM_SLEEP);
			/* XXX test result */
		*ndp->cntxtp = *sdp->cntxtp;
	}

	return (SEGDRV_CONTINUE);
}

static int
seggt_unmap(seg, addr, len)
	struct seg *seg;
	caddr_t addr;
	u_int len;
{
 
	return (SEGDRV_CONTINUE);
}

/*
 * free a segment and clean up its context.
 */
static void
seggt_free(seg)
	struct seg *seg;
{
	struct seggt_data *sdp = getseggt_data(seg);
	struct gt_softc *softc = getsoftc(getminor(sdp->dev));

	seggt_freeres(seg);

	if (seg == softc->curcntxt) {
		mutex_enter(&softc->softc_lock);
		softc->curcntxt = NULL_XXX;
		mutex_exit(&softc->softc_lock);
	}

	if ((sdp->flag & SEG_SHARED) == 0 && (sdp->cntxtp != NULL_XXX))
		kmem_free((caddr_t)sdp->cntxtp, sizeof (struct gt_cntxt));

	kmem_free((caddr_t)sdp, sizeof (*sdp));
}


/*
 * Reclaim driver resources used by this process
 */
static void
seggt_freeres(seg)
	struct seg *seg;
{
	struct seggt_data	*sdp   = getseggt_data(seg);
	struct gt_softc		*softc = getsoftc(getminor(sdp->dev));
	struct proc_linkedlist	*found = NULL_XXX;
	struct shared_resource	*srptr = NULL_XXX;
	struct at_proc		*ap;

	if (curthread->t_flag & LWPEXIT) {
#ifdef NOTDEF
		ap = gta_findas(seg->s_as);
		if (ap != NULL_at_proc_p && !(ap->ap_flags & GTA_EXIT)) {
			mutex_enter(&gt_sched_lock);
			gta_exit(ap);
			mutex_exit(&gt_sched_lock);
		}
#endif /* NOTDEF */
	} else if (sdp->flag & SEG_VCR) {
		mutex_enter(&softc->softc_lock);

		if (seg == softc->uvcrseg)
			softc->uvcrseg = (struct seg *)NULL_XXX;
		if (seg == softc->svcrseg)
			softc->svcrseg = (struct seg *)NULL_XXX;

		mutex_exit(&softc->softc_lock);

		return;
	}


	/*
	 * Free the shared resources that this process was using.
	 */
	if ((softc->proc_list != NULL_XXX) && (!(sdp->flag & SEG_LOCK) ||
	    (curproc->p_pid != softc->server_proc))) {

		found = gt_find_proc_link(softc->proc_list, curproc->p_pid);

		if (found != NULL_XXX) {

			/*
			 * This process was using some shared resources
			 */
			while (found->pll_sr != NULL_XXX) {
				srptr = found->pll_sr;
				found->pll_sr = srptr->shr_next;
				gt_decrement_refcount(softc,
				    srptr->shr_type,
				    srptr->shr_base,
				    srptr->shr_count);
				kmem_free((caddr_t)srptr, sizeof (*srptr));
			}

			gt_link_detach(found);

			if (found == softc->proc_list) {
				mutex_enter(&softc->softc_lock);

				/* first element is being deleted */
				if (found == found->pll_next &&
				    found == found->pll_prev) {
					softc->proc_list = NULL_XXX;
				} else {
					softc->proc_list = found->pll_next;
				}
				mutex_exit(&softc->softc_lock);
			}
			kmem_free((caddr_t)found, sizeof (*found));
		}
	}

	/*
	 * Release diagnostic and/or server privilege if appropriate.
	 */
	mutex_enter(&softc->softc_lock);

	if (gt_diag_check(softc))
		gt_diag_free(softc);

	if (gt_server_check(softc)) {
		if (!(sdp->flag & SEG_LOCK))
			gt_server_free(softc);

		softc->clut_part_used = 0;
	}

	mutex_exit(&softc->softc_lock);
}



/*
 * Handle a fault on a segment.  The only tricky part is that only one
 * valid mapping at a time is allowed.  Whenever a new mapping is called
 * for, the current values of the state set 0 registers in the old context
 * are saved away, and the old values in the new context are restored.
 */
/*ARGSUSED*/
static faultcode_t
seggt_fault(hat, seg, addr, len, type, rw)
	struct hat *hat;
	struct seg *seg;
	caddr_t	addr;
	u_int	len;
	enum	fault_type type;
	enum	seg_rw	   rw;
{
	struct seggt_data *old;
	struct seggt_data *current;
	struct gt_softc   *softc;
	caddr_t	adr;
	int	pf, s;

#ifdef GT_STATISTICS_ON
	gtstat.gs_seggt_fault++;
#endif GT_STATISTICS_ON

	if (type != F_INVAL)
		return (FC_MAKE_ERR(EFAULT));

	current = getseggt_data(seg);
	softc = getsoftc(getminor(current->dev));

	/*
	 * VCR access?
	 */
	if (current->flag & SEG_VCR) {
		struct at_proc *ap;
		kcondvar_t *wchan = &softc->wchan[WCHAN_VCR];

		ap = gta_findproc(softc);

		if (ap == NULL_at_proc_p)
			return (FC_MAKE_ERR(EFAULT));

		mutex_enter(&softc->hdw_lock);
		mutex_enter(&softc->softc_lock);

		gt_clear_flags_nlock(softc, &ap->ap_flags, GTA_VIRGIN);

		while (((softc->at_curr != ap) ||(ap->ap_flags & GTA_STOP)) &&
		    gt_validthread(softc, ap)) {
#ifdef GT_USE_COND_VAR
			mutex_exit(&softc->softc_lock);
			(void) cv_wait(wchan, &softc->hdw_lock);
			mutex_enter(&softc->softc_lock);
#else
			(void) sleep(wchan, PZERO-1);
#endif
		}

		if (!gt_validthread(softc, ap)) {
			mutex_exit(&softc->softc_lock);
			mutex_exit(&softc->hdw_lock);
			return (FC_MAKE_ERR(EFAULT));
		}

		/*
		 * Either this process has the accelerator or no
		 * one does.  Record and grant the translation.
		 */

		if (current->flag & SEG_UVCR)
			softc->uvcrseg = seg;
		else
			softc->svcrseg = seg;

		mutex_exit(&softc->softc_lock);
		mutex_exit(&softc->hdw_lock);

	} else {

		mutex_enter(&softc->pf_lock);
		mutex_enter(&softc->hdw_lock);
		mutex_enter(&softc->softc_lock);

		/*
		 * Need to switch contexts?
		 */
		if (current->cntxtp && softc->curcntxt != seg) {

			if (softc->curcntxt != NULL_XXX) {
				old = getseggt_data(softc->curcntxt);

				/*
				 * wipe out old valid mapping.
				 *
				 * TODO: Figure out the PF busy is cleared &
				 *       if rp_stalled then put the current
				 * 	 process to sleep with timeout
				 */

				hat_unload(softc->curcntxt->s_as,
				    softc->curcntxt->s_base,
				    softc->curcntxt->s_size);

				/*
				 * Check for PF not busy
				 */
				if (gt_check_pf_busy(softc)) {
					mutex_exit(&softc->softc_lock);
					mutex_exit(&softc->hdw_lock);
					mutex_exit(&softc->pf_lock);

					return (FC_HWERR);
				}
/*
				hat_unload(softc->curcntxt->s_as,
				    softc->curcntxt->s_base,
				    softc->curcntxt->s_size);
 */

				/*
				 * switch hardware contexts
				 *
				 * If the old and new contexts are shared
				 * then no need to save and restore contexts
				 */
				if (!(current->flag == SEG_SHARED &&
				    old->flag == SEG_SHARED)) {

					gt_cntxsave(softc, old->cntxtp);
					gt_cntxrestore(softc, current->cntxtp);
				}
			} else {
				if (current->flag & SEG_PRIVATE) {
					/*
					 * Check for PF not busy
					 */
					if (gt_check_pf_busy(softc)) {
						mutex_exit(&softc->softc_lock);
						mutex_exit(&softc->hdw_lock);
						mutex_exit(&softc->pf_lock);

						return (FC_HWERR);
					}
					gt_cntxrestore(softc, current->cntxtp);
				}
			}

			/*
			 * switch software context
			 */
			softc->curcntxt = seg;
		}

		mutex_exit(&softc->softc_lock);
		mutex_exit(&softc->hdw_lock);
		mutex_exit(&softc->pf_lock);
	}

	return (SEGDRV_CONTINUE);
}


/*ARGSUSED*/
STATIC int
seggt_gettype(seg, addr)
	register struct seg *seg;
	caddr_t addr;
{
	register struct seggt_data *sdp = getseggt_data(seg);

	return ((sdp->flag == SEG_SHARED) ? MAP_SHARED : MAP_PRIVATE);
}




/*
 */
void
gt_hat_init(void)
{
	register struct ctx	*ctx;
	register struct pmgrp	*pmg;
	register int i;

/*	ASSERT(MUTEX_HELD(&hat_mutex));

	mutex_exit(&hat_mutex);
	sunm_initdata();
	mutex_enter(&hat_mutex);
*/
#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_init)();
#else
	(sunm_hatops.h_init)();
#endif
}

static void
gt_hat_alloc(struct hat *hat, struct as *as)
{
#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_alloc)(hat, as);
#else
	(sunm_hatops.h_alloc)(hat, as);
#endif
}


/*
 *
 */
static void
gt_hat_free(hat, as)
	register struct hat *hat;
	register struct as *as;
{
	register struct ctx *ctx;
	register struct sunm *sunm;
	u_int		ommuctx;
	struct at_proc	*ap;

	ASSERT2(MUTEX_HELD(&hat_mutex));

	gt_aslock(as);

	ap = gta_findas(as);

	if (ap != (struct at_proc *)NULL) {
		/* KK needs work */
		if (ap->ap_proc->p_tlist->t_flag & LWPEXIT) {
			mutex_exit(&hat_mutex);
			mutex_enter(&gt_sched_lock);
			gta_exit(ap);
			mutex_exit(&gt_sched_lock);
			mutex_enter(&hat_mutex);
/* KK
		} else {
			mutex_exit(&hat_mutex);
			gta_unload(as, seg->s_base, seg->s_size);
			mutex_enter(&hat_mutex);
*/
		}
	}
	
#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_free)(hat, as);
#else
	(sunm_hatops.h_free)(hat, as);
#endif

	gt_asunlock(as);
}


static int
gt_hat_dup(struct hat *hat, struct as *as, struct as *newas)
{
	int	rc;

#ifdef GT_USE_HAT_OPS
	rc = (kas.a_hat->hat_op->h_dup)(hat, as, newas);
#else
	rc = (sunm_hatops.h_dup)(hat, as, newas);
#endif
	return (rc);
}


/*
 */
static void
gt_hat_swapin(as)
	struct as *as;
{
#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_swapin)(as);
#else
	(sunm_hatops.h_swapin)(as);
#endif
}


/*
 */
static void
gt_hat_swapout(hat, as)
	struct hat *hat;
	struct as *as;
{
/*
	ASSERT(MUTEX_HELD(&hat_mutex));
	gt_hat_free(hat, as);
*/
#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_swapout)(hat, as);
#else
	(sunm_hatops.h_swapout)(hat, as);
#endif
}


/*
 */
void
gt_hat_memload(
	struct hat	*hat,
	struct as	*as,
	caddr_t		addr,
	struct page	*pp,
	u_int		prot,
	int		flags)
{
	struct pte pte;

/*
	ASSERT(curthread->t_mmuctx == 0);

*/
	/* KK */
#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_memload)(hat, as, addr, pp, prot, flags);
#else
	(sunm_hatops.h_memload)(hat, as, addr, pp, prot, flags);
#endif
}


/*
 */
void
gt_hat_devload(hat, as, addr, dp, pf, prot, flags)
	struct hat *hat;
	struct as *as;
	caddr_t addr;
	devpage_t *dp;
	int pf;
	u_int prot;
	int flags;
{
	union {
		struct pte u_pte;
		int u_pf;
	} apte;

	/* KK */
#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_devload)(hat, as, addr, dp, pf, prot, flags);
#else
	(sunm_hatops.h_devload)(hat, as, addr, dp, pf, prot, flags);
#endif
}


/*
 */
void
gt_hat_unlock(hat, as, addr)
	struct hat *hat;
	struct as *as;
	caddr_t addr;
{
	register struct pmgrp	*pmg;
	struct as		*oas;
	u_int			ommuctx;

/*
	ASSERT(MUTEX_HELD(&hat_mutex));
*/
#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_unlock)(hat, as, addr);
#else
	(sunm_hatops.h_unlock)(hat, as, addr);
#endif

}

/*
 *
 *
 */
static faultcode_t
gt_hat_fault(hat, addr)
	struct hat	*hat;
	caddr_t		addr;
{
	struct pmgrp	*pmg;
	struct as	*as;
	faultcode_t retval = 0;

/*
	ASSERT(MUTEX_HELD(&hat_mutex));

*/
/*	gt_aslock(as); 		KK  */

#ifdef GT_USE_HAT_OPS
	retval = (kas.a_hat->hat_op->h_fault)(hat, addr);
#else
	retval = (sunm_hatops.h_fault)(hat, addr);
#endif

/*	gt_asunlock(as); 		KK  */
	return (retval);
}

/*
 */
void
gt_hat_chgprot(as, addr, len, vprot)
	struct as	*as;
	caddr_t		addr;
	u_int		len;
	u_int		vprot;		/* virtual page protections */
{
	register caddr_t	a, ea;
/*	register struct pmgrp	*pmg = NULL; */
	register u_int		pprot;	/* physical page protections */
	register int		newprot;
	struct as		*oas;
	struct pte		pte;
	struct pte		*ppte;

/*
	ASSERT(MUTEX_HELD(&hat_mutex));
	ASSERT(curthread->t_mmuctx == 0);
*/
#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_chgprot)(as, addr, len, vprot);
#else
	(sunm_hatops.h_chgprot)(as, addr, len, vprot);
#endif

}

/*
 */
void
gt_hat_unload(as, addr, len)
	struct as	*as;
	caddr_t		addr;
	u_int		len;
{
	register caddr_t	a;
	register struct hment	*hme;
/*	register struct pmgrp	*pmg = NULL; */
	register struct sunm	*sunm;
	struct as		*oas;
	caddr_t			ea;
	u_int			ommuctx;

	ASSERT2(MUTEX_HELD(&hat_mutex));

	gt_aslock(as);		/* KK */

	mutex_exit(&hat_mutex);
	mutex_enter(&gt_dvma_lock);
	gta_unload(as, addr, len);
	mutex_exit(&gt_dvma_lock);
	mutex_enter(&hat_mutex);

#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_unload)(as, addr, len);
#else
	(sunm_hatops.h_unload)(as, addr, len);
#endif

	gt_asunlock(as);	/* KK */
}

/*
 */
static void
gt_hat_sync(as, addr, len, flag)
	struct as	*as;
	caddr_t		addr;
	u_int		len;
	u_int 		flag;
{
	register caddr_t	a;
	register struct hment	*hme;
/*	register struct pmgrp	*pmg = NULL; */
	register struct sunm	*sunm;
	struct as		*oas;
	caddr_t			ea;
	u_int			ommuctx;


/*
	ASSERT(MUTEX_HELD(&hat_mutex));

*/
	/* KK */
#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_sync)(as, addr, len, flag);
#else
	(sunm_hatops.h_sync)(as, addr, len, flag);
#endif
}

/*
 * Unload a the hardware translation (hme) that maps page `pp'.
 */
static void
gt_hat_pageunload(pp, hme)
	register struct page *pp;
	register struct hment *hme;
{
	register struct pmgrp *pmg;

/*
	ASSERT(se_assert(&pp->p_selock));
	ASSERT(MUTEX_HELD(&hat_mutex));
*/
	/* KK */
#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_pageunload)(pp, hme);
#else
	(sunm_hatops.h_pageunload)(pp, hme);
#endif
}

/*
 * Get all the hardware dependent attributes for a page struct
 */
static void
gt_hat_pagesync(pp, hme, clearflag)
	struct page *pp;
	struct hment *hme;
	u_int clearflag;
{
	register struct pmgrp *pmg;

/*
	ASSERT(MUTEX_HELD(&hat_mutex));
*/
	/* KK */
#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_pagesync)(pp, hme, clearflag);
#else
	(sunm_hatops.h_pagesync)(pp, hme, clearflag);
#endif
}

/*
 * Make a mapping non-cached.
 * hat should be locked, only called when cache conflicts are found.
 */
static void
gt_hat_pagecachectl(pp, hme, flag)
	page_t	*pp;
	struct	hment *hme;
	u_int	flag;
{
	struct pmgrp *pmg;

/*
	ASSERT(se_assert(&pp->p_selock));
	ASSERT(MUTEX_HELD(&hat_mutex));
*/
#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_pagecachectl)(pp, hme, flag);
#else
	(sunm_hatops.h_pagecachectl)(pp, hme, flag);
#endif
}


/*
 *
 */
static u_int
gt_hat_getkpfnum(addr)
	caddr_t	addr;
{
	u_int	rc;	
	struct pte pte;

/*
	ASSERT(MUTEX_HELD(&hat_mutex));
*/
#ifdef GT_USE_HAT_OPS
	rc = (kas.a_hat->hat_op->h_getkpfnum)(addr);
#else
	rc = (sunm_hatops.h_getkpfnum)(addr);
#endif
	return (rc);

}

/*
 */
static u_int
gt_hat_getpfnum(as, addr)
	struct as *as;
	caddr_t	addr;
{
	struct pte pte;
	struct as *oas;
	u_int	rc;	

/*
	ASSERT(MUTEX_HELD(&hat_mutex));
	ASSERT(curthread->t_mmuctx == 0);
*/
#ifdef GT_USE_HAT_OPS
	rc = (kas.a_hat->hat_op->h_getpfnum)(as, addr);
#else
	rc = (sunm_hatops.h_getpfnum)(as, addr);
#endif
	return (rc);
}


/*
 */

struct as *
gt_hat_setup(as, allocflag)
	struct as *as;
	int allocflag;
{
	register struct ctx *ctx;
	register struct as *oas;
	/* extern u_short ctx_time; */

/*
	ASSERT(MUTEX_HELD(&hat_mutex));
	ASSERT(as->a_hat != NULL);
	ASSERT(as->a_hat->hat_op != NULL);
	ASSERT(as->a_hat->hat_op == sys_hatops);

*/
#ifdef GT_USE_HAT_OPS
	oas = (kas.a_hat->hat_op->h_setup)(as, allocflag);
#else
	oas = (sunm_hatops.h_setup)(as, allocflag);
#endif
	return (oas);
	
}

static void
gt_hat_map(hat, as, addr)
	struct hat *hat;
	struct as *as;
	caddr_t addr;
{
#ifdef GT_USE_HAT_OPS
	(kas.a_hat->hat_op->h_map)(hat, as, addr);
#else
	(sunm_hatops.h_map)(hat, as, addr);
#endif
}



#ifdef	GT_USE_HAT_PROBE	/* new hat entry point in alpha3.2  */
static int
gt_hat_probe(hat, as, addr)
	struct hat *hat;
	struct as *as;
	caddr_t addr;
{
	struct at_proc     *ap = NULL_at_proc_p;
	struct gt_mapping   gtm;

	/*
	 * See if this address is a GT address.
	 * If not, pass it on to system hat_probe().
	 */
	if (hat->hat_op != &gt_hatops || as->a_hat->hat_op != &gt_hatops)
	    goto system_hatprobe;
	if ((ap = gta_findas(as)) == NULL_at_proc_p)
	    goto system_hatprobe;

	(void) gta_getmmudata(ap, addr, &gtm);

	if (gtm.gtm_lvl2_p != (struct gt_lvl2 *)0 &&
	    gtm.gtm_pte_p != (struct gt_pte *)0)
	    return (gtm.gtm_pte_p->pte_v);

system_hatprobe:;

#ifdef GT_USE_HAT_OPS
	return ((kas.a_hat->hat_op->h_probe) (hat, as, addr));
#else
	return ((sunm_hatops.h_probe) (hat, as, addr));
#endif

}
#endif /* GT_USE_HAT_PROBE */


/********************************************************************/
/********************************************************************/
/*******************                              *******************/
/*******************   PRIVATE SUPPORT ROUTINES   *******************/
/*******************                              *******************/
/********************************************************************/
/********************************************************************/

#ifdef	GT_MT_SAFE
/*
 * gt_global_mutex_init() - Initialize the global mutex. This routine
 *		is called from _init() in the modload case as well
 *		as from gt_attach(XXX). It keeps track of whether the
 *		global mutex is already initialized.
 *
 * INPUT:	None
 *
 * OUTPUT:	The global mutex is guaranteed to be initialized.
 *
 * RETURN:	None
 */
static void
gt_global_mutex_init()
{
    if (gt_global_mutex_init_done)
	return;

    DEBUGT(TRACE_MUTEX, ("gt_global_mutex_init: creating\n"));
    mutex_init(&gt_global_mutex, "gt global mutex", MUTEX_DRIVER, NULL_void_p);
    mutex_init(&gt_paged_lock, "gt pagedaemon lock", MUTEX_DRIVER, NULL_void_p);
    mutex_init(&gt_sched_lock, "gt scheduler lock", MUTEX_DRIVER, NULL_void_p);
    mutex_init(&gt_dvma_lock, "gt dvma lock", MUTEX_DRIVER, NULL_void_p);
    gt_global_mutex_init_done = 1;
}
#endif	GT_MT_SAFE

#ifdef	GT_MT_SAFE
/*
 * gt_global_mutex_destroy() - Destroy the global mutex. This routine
 *		is called from _init() in the modload case as well
 *		as from _fini(XXX) for unload. It knows whether the
 *		global mutex is currently initialized.
 *
 * INPUT:	None
 *
 * OUTPUT:	The global mutex is guaranteed to be destroyed.
 *
 * RETURN:	None
 */
static void
gt_global_mutex_destroy()
{
    if (!gt_global_mutex_init_done)
    {
	GT_ERROR(TRACE_MUTEX, ("gt_global_mutex_destroy: NOT initialized?\n"));
	return;
    }

    DEBUGT(TRACE_MUTEX, ("gt_global_mutex_destroy: destroying\n"));
    mutex_destroy(&gt_global_mutex);
    mutex_destroy(&gt_paged_lock);
    mutex_destroy(&gt_sched_lock);
    mutex_destroy(&gt_dvma_lock);
    gt_global_mutex_init_done = 0;
}
#endif	GT_MT_SAFE


/*
 * gt_daemons_start() - Start up the gt daemon threads.
 *
 * INPUT:	None
 *
 * OUTPUT:	The gt_pagedaemon and gt_scheduler threads are 
 *		started. The gt_daemons_started flag is set so
 *		that this routine will not be called again.
 *
 * RETURN:	None
 */
static void
gt_daemons_start(softc)
	struct gt_softc *softc;
{
	DEBUGT(TRACE_INIT, ("entering gt_daemons_start\n"));

	ASSERT2(MUTEX_HELD(&gt_global_mutex) && mutex_owned(&gt_global_mutex));

	mutex_enter(&gt_paged_lock);
	mutex_enter(&gt_sched_lock);

	if (gt_pagedaemon_thrd != NULL_kthread_p)
	{
		GT_ERROR(TRACE_gt_pagedaemon,
		("gt_daemons_start: gt_pagedaemon_thrd not NULL\n"));
	}

	gt_pagedaemon_thrd = thread_create(/* stack */ NULL,
		/* stacksize */ 0, gt_pagedaemon, /* arg */(caddr_t) softc,
		/* len */ 0, &p0, /* state */ TS_RUN, /* pri */ 60);

	if (gt_pagedaemon_thrd == NULL_kthread_p)
	{
		GT_ERROR(TRACE_gt_pagedaemon,
		("gt_daemons_start: cannot start gt_pagedaemon\n"));
	}

	if (gt_scheduler_thrd != NULL_kthread_p)
	{
		GT_ERROR(TRACE_gt_scheduler,
		("gt_daemons_start: gt_scheduler_thrd not NULL\n"));
	}

	gt_scheduler_thrd = thread_create(/* stack */ NULL,
		/* stacksize */ 0, gt_scheduler, /* arg */ (caddr_t) softc,
		/* len */ 0, &p0, /* state */ TS_RUN, /* pri */ 60);

	if (gt_scheduler_thrd == NULL_kthread_p)
	{
		GT_ERROR(TRACE_gt_scheduler,
		("gt_daemons_start: cannot start gt_scheduler\n"));
	}

	gt_daemons_started = 1;

	mutex_exit(&gt_sched_lock);
	mutex_exit(&gt_paged_lock);

	DEBUGT(TRACE_INIT, ("leaving gt_daemons_start\n"));
}


/*
 * gt_daemons_stop() - stop up the gt daemon threads.
 *
 * INPUT:	None
 *
 * OUTPUT:	The gt_pagedaemon and gt_scheduler threads are 
 *		stopped. The gt_daemons_started flag is cleared
 *		so that this routine will not be called again.
 *
 * RETURN:	None
 */
static void
gt_daemons_stop(softc)
	struct gt_softc *softc;
{
	int wait_counter = 0;

	DEBUGT(TRACE_INIT, ("entering gt_daemons_stop\n"));

	ASSERT2(MUTEX_HELD(&gt_global_mutex) && mutex_owned(&gt_global_mutex));

	mutex_enter(&gt_paged_lock);
	mutex_enter(&gt_sched_lock);

	if (gt_pagedaemon_thrd != NULL_kthread_p) {
	    gt_exit_pagedaemon = 1;
	    wakeup(&gt_pagedaemon_flag);
	}

	if (gt_scheduler_thrd != NULL_kthread_p) {
	    gt_exit_scheduler = 1;
	    wakeup(&gt_scheduler_flag);
	}

	mutex_exit(&gt_sched_lock);
	mutex_exit(&gt_paged_lock);

#if !defined(WARLOCK) && !defined(LOCKNEST)

	/* wait for them to die */
	for(wait_counter = 0; gt_pagedaemon_thrd != NULL_kthread_p &&
	      gt_scheduler_thrd != NULL_kthread_p; wait_counter++)
	{
	    if (wait_counter > GT_DAEMON_DIE_TIME) {
		GT_ERROR(TRACE_FINI,
		    ("gt_daemons_stop: GT daemons %s %s will not die!\n",
		    gt_pagedaemon_thrd != NULL_kthread_p ? "pagedaemon" : "",
		    gt_scheduler_thrd != NULL_kthread_p ? "scheduler" : "")
		);
		break;
	    }
	    delay((gt_quantum ? gt_quantum:GT_QUANTUM)*2);
	}

	/* make sure no callouts hanging around to bug us */
	untimeout(softc->schedkmcb_tid);
	untimeout(gt_scheduler_tid);

#endif

	gt_daemons_started = 0;

	DEBUGT(TRACE_INIT, ("leaving gt_daemons_stop\n"));
}


/*
 * gt_unit_init() - Initialize the unit on open from a closed state.
 *
 * INPUT:	softc - pointer to the unit's state structure.
 *		flags_keepmask - mask of flags NOT to reset (or set).
 *
 * OUTPUT:	The following data structures are initialized:
 *			WID tables, CLUT tables, FCS CLUT table,
 *			shadow tables, message control block lists.
 *		Resources from a previous open are freed. These
 *		include proc_list structs and shared resource structs.
 *		Some flags are reset to a default state. Attributes
 *		are set to default.
 *
 * RETURN:	None
 */
static void
gt_unit_init(
	struct gt_softc	*softc,
	u_int		flags_keepmask)
{
	struct proc_linkedlist	*procll_p;
	struct shared_resource	*resource_p;
	u_int 			count_i;
	u_int 			count_j;
	u_char 			*printbuf_start;
	u_char 			*printbuf_end;
	u_char 			*char_p;

	/*
	 * Initialize the WID tables:
	 */
	for (count_i = 0 ; count_i < NWID ; count_i++)
	{
		softc->wid_otable[count_i].tt_flags	 = 0;
		softc->wid_otable[count_i].tt_refcount = 0;

		softc->wid_itable[count_i].tt_flags	 = 0;
		softc->wid_itable[count_i].tt_refcount = 0;
	}

	/*
	 * Initialize the 8 Bit CLUT table:
	 */
	for (count_i = 0 ; count_i < NCLUT_8 ; count_i++) 
	{
		softc->clut_table[count_i].tt_flags	 = 0;
		softc->clut_table[count_i].tt_refcount = 0;
	}

	/*
	 * Initialize the FCS CLUT table:
	 */
	for (count_i = 0 ; count_i < NFCS ; count_i++) 
	{
		softc->fcs_table[count_i].tt_flags	= 0;
		softc->fcs_table[count_i].tt_refcount = 0;
	}

	/* 
	 * Free up any proc list elements left:
	 */
	if (softc->proc_list != NULL_proc_list_p)
	{
		while (softc->proc_list->pll_next !=
						softc->proc_list)
		{
			procll_p = softc->proc_list->pll_next;
			gt_link_detach(softc->proc_list->pll_next);

			/*
			 * Now deallocate if any shared resource
			 * struct is attached to this proc struct.
			 */
			while (procll_p->pll_sr != NULL_sh_resource_p)
			{
				resource_p = procll_p->pll_sr;
				procll_p->pll_sr = 
						resource_p->shr_next;
				kmem_free((caddr_t)resource_p,
						sizeof(*resource_p));
			}
			kmem_free((caddr_t)procll_p, 
						sizeof (*procll_p));
		}

		/*
		 * Now deallocate any shared resource structs
		 * attached to this proc struct:
		 */
		while (softc->proc_list->pll_sr != 
						NULL_sh_resource_p)
		{
			resource_p = softc->proc_list->pll_sr;
			softc->proc_list->pll_sr = 
						resource_p->shr_next;
			kmem_free((caddr_t)resource_p,
						sizeof (*resource_p));
		}

		/* 
		 * Now deallocate the first element also:
		 */
		kmem_free((caddr_t)softc->proc_list,
				    sizeof (struct proc_linkedlist));
		softc->proc_list = NULL_proc_list_p;
	}

	/*
	 * Set up all the default values in the softc struct
	 */
	softc->flags	     &= flags_keepmask;
	softc->server_proc  = (short) 0;
	softc->diag_proc    = (short) 0;

	for (count_i = 0 ; count_i < MAX_DIAG_PROC ; count_i++)
	{
		softc->diag_proc_table[count_i] = 0;
	}

	softc->wid_overlay_cnt 	= GT_DEFAULT_OWID_COUNT;
	softc->wid_image_cnt 		= GT_DEFAULT_IWID_COUNT;

	softc->clut_part_total	= GT_DEFAULT_SERVER_CLUT_PART;
	softc->clut_part_used 	= 0;

	softc->light_pen_enable	= 0;
	softc->light_pen_distance	= 0;
	softc->light_pen_time		= 0;

	/* Initialize all the shadow tables */
	for (count_i = 0 ; count_i < NWID ; count_i++)
	{
		softc->shadow_owlut[count_i] = 0;
		softc->shadow_iwlut[count_i] = 0;
	}

	for (count_i = 0 ; count_i < 2 ; count_i++) 
	{
		for (count_j = 0 ; count_j < 3 ; count_j++)
		{
			softc->shadow_cursor[count_i][count_j] = 0;
		}
	}

	/*
	 * initialize the kmcb queue and the accelerator-thread list
	 */
	mutex_enter(&gt_sched_lock);
	GT_OLIST_HEAD_INIT(&gt_kmcbhead, gt_kmcblist, q_list);
	mutex_exit(&gt_sched_lock);

	if (softc->at_head == NULL_at_proc_p) 
	{
		softc->at_head = (struct at_proc *)
		    kmem_zalloc(sizeof (struct at_proc), KM_SLEEP);
			/* XXX test result */

		GT_OLIST_HEAD_INIT(softc->at_head, at_proc, 
							ap_list);

		softc->at_curr = softc->at_head;
		softc->at_head->ap_flags |= GTA_VIRGIN;
	}

	/*
	 * Initialize the kmcb printbuf pointer. This is only done
	 * when flags_keepmask is zero, indicating that we are
	 * starting up the system, rather than cleaning up after a
	 * close. This distinction is necessary because at close time
	 * the process in which this code is being run may have
	 * already lost its address space and the gt_setnocache()
	 * call would then panic the kernel.
	 */
	if (flags_keepmask == (u_int)0)
	{
#ifdef BELOW_TOP_32M_HACK
		softc->printbuf = softc->gt_printbuffer;
#else
		softc->printbuf = gt_printbuffer;
#endif

		/*
		 * Disable caching for the GT print buffer
		 */
		printbuf_start = (u_char *)softc->printbuf;
		printbuf_end   = (u_char *)
			    (printbuf_start + gt_printbuffer_size);

		mutex_enter(&hat_mutex);
		for (char_p=printbuf_start ; char_p < printbuf_end ;
					char_p += MMU_PAGESIZE)
		{
#if !defined(WARLOCK) && !defined(LOCKNEST)
			gt_setnocache((caddr_t)char_p, GT_HAVE_MUTEX);
#endif
		}
		mutex_exit(&hat_mutex);
	}

	/* 
	 * Initialize the default attributes 
	 */
	mutex_enter(&softc->softc_lock);
	gt_set_gattr_fbtype(softc);
	mutex_exit(&softc->softc_lock);
	softc->owner = NULL_proc_p;
}


/*
 * gt_shared_init() - initialize resources shared by all units.
 * This routine executes once upon the first open of any unit of
 * the driver. It will never be called again on behalf of this 
 * or any other unit.
 *
 * INPUT:	None
 *
 * OUTPUT:	The gt hat layer is initialized.
 *		The global data structures that are associated
 *		with shared resource management are initialized.
 *
 * RETURN:	None
 */
static int
gt_shared_init()
{
	struct gta_dvmamap 	*nextmap;
	struct gt_lvl1      	*lvl1;
	struct gt_lvl2      	*lvl2;
	caddr_t		     	pp;
	u_int  		 	nbytes;
	int			i;
	ulong_t	kmx;
	void (*hat_reserve)(struct as *as, caddr_t addr, u_int len);

#ifdef sun4c
	/*
	 * first see if we can get address of hat's reserve routine
	 */
	hat_reserve = (void (*)()) modgetsymvalue("sunm_reserve", 0);
	if (hat_reserve == (void (*)())0) {
	    GT_ERROR(TRACE_INIT,
		("gta_init: cannot find hat_reserve routine for GT DVMA"));
	    return(0);	/* indicate failure */
	}
	/* DEBUGT(TRACE_INIT,
	    ("hat_reserve addr = 0x%x, sunm_reserve=0x%x\n",
	    (int) hat_reserve, (int) &sunm_reserve)); DWP */

	/*
	 * XXX: pretty crufty allocation of kernel address space
	 */
retry:
	kmx = rmalloc(kernelmap, (size_t)btoc(gta_dvmasize));
	if (kmx == (ulong_t) 0) {
		gta_dvmasize -= 1*MEG;
		if (gta_dvmasize <= 1*MEG) {
			GT_ERROR(TRACE_INIT,
			    ("gta_init: cannot allocate space for GT DVMA"));
			return(0);	/* indicate failure */
		}
		goto retry;
	}

	gta_dvmaspace = (caddr_t) kmxtob(kmx);

	/* does gtdvmaseg ever get freed at detach time ??? DWP */
	rw_enter(&kas.a_lock, RW_WRITER);
	(void) seg_attach(&kas, gta_dvmaspace, gta_dvmasize, &gtdvmaseg);
	(void) segkmem_create(&gtdvmaseg, NULL_caddr_t);
	rw_exit(&kas.a_lock);

	/* sunm_reserve(&kas, gta_dvmaspace, gta_dvmasize); */
	(*hat_reserve)(&kas, gta_dvmaspace, gta_dvmasize);

	gta_dvmaents  = btoc(gta_dvmasize);
#else
	if (gta_dvmasize > gta_locksize)
		gta_locksize = gta_dvmasize;

	gta_dvmaents = btoc(gta_locksize);
#endif	/* sun4c */


	/*
	 * Allocate and initialize the GT DVMA map
	 */
	GT_OLIST_HEAD_INIT(&gta_dvmabusy, gta_dvmamap, gtm_list);
	GT_OLIST_HEAD_INIT(&gta_dvmafree, gta_dvmamap, gtm_list);

	nbytes = sizeof(struct gta_dvmamap) * gta_dvmaents;
	gta_dvmamapbase = (struct gta_dvmamap *) kmem_alloc(nbytes, KM_NOSLEEP);
	if (gta_dvmamapbase == NULL_XXX) {
	    /* DWP - see if we should undo anything */
	    GT_ERROR(TRACE_INIT, ("gt_shared_init: no memory"));
	    return(0);	/* indicate failure */
	}

	nextmap = gta_dvmamapbase;

	for (i=0; i<gta_dvmaents; i++) {

		GT_OLIST_INSERT_NEXT(&gta_dvmafree, nextmap++,
		    gta_dvmamap, gtm_list);
	}

	/*
	 * Allocate and initialize the GT DVMA hash table
	 */
	nbytes = sizeof (struct gta_map *) * GT_HASHTBLSIZE;
	gta_dvmahash =
	    (struct gta_dvmamap **) kmem_zalloc(nbytes, KM_NOSLEEP);
	if (gta_dvmahash == NULL_XXX) {
	    /* DWP - see if we should undo anything */
	    GT_ERROR(TRACE_INIT, ("gt_shared_init: no memory"));
	    return(0);	/* indicate failure */
	}


	/*
	 * Set up a dummy set of page tables in which every address
	 * maps to a dummy page.  These are used when we need to
	 * abort an in-progress GT pagefault.
	 *
	 * These are set up so that every entry in the level 1 table
	 * refers to the same level 2 table, and every entry in the
	 * level 2 table refers to the same page.  The dummy page
	 * itself is uninitialized.
	 *
	 * XXX: can anyone think of a better approach?
	 */
	lvl1 = (struct gt_lvl1 *)
		kmem_getpages(btopr(sizeof (struct gt_lvl1)), KM_SLEEP);

	lvl2 = (struct gt_lvl2 *)
		kmem_getpages(btopr(sizeof (struct gt_lvl2)), KM_SLEEP);

	pp = (caddr_t) kmem_getpages(1, KM_SLEEP);

	gt_setnocache((caddr_t)lvl1, GT_GET_MUTEX);
	gt_setnocache((caddr_t)lvl2, GT_GET_MUTEX);

	gta_dummylvl1 = lvl1;

	for (i=0; i < GT_ENTRIES_PER_LVL1; i++) {
		lvl1->gt_ptp[i].ptp_base = GT_KVTOP((int)lvl2) >> GT_PAGESHIFT;
		lvl1->gt_ptp[i].ptp_v    = 1;
		lvl1->gt_ptp[i].ptp_cnt  = GT_ENTRIES_PER_LVL2;
	}

	for (i=0; i < GT_ENTRIES_PER_LVL2; i++) {
		lvl2->gt_pte[i].pte_ppn = GT_KVTOP((int)pp) >> GT_PAGESHIFT;
		lvl2->gt_pte[i].pte_m   = 0;
		lvl2->gt_pte[i].pte_r   = 0;
		lvl2->gt_pte[i].pte_v   = 1;
	}

	gt_shared_init_done = 1;

	return(1);		/* indicate success */
}
/*
 * gt_driver_init() - Initialize structures global to the driver.
 *
 * INPUT:	None
 *
 * OUTPUT:	Mutexen, list heads, etc. that must be initialized
 *		very early on are initialized here.
 *
 * RETURN:	None
 */
static void
gt_driver_init()
{
	DEBUGT(TRACE_gt_driver_init | TRACE_INIT,
				("gt_driver_init: entering\n"));
#ifdef	GT_MT_SAFE
	/*
	 * Initialize the global mutex at the earliest possible time.
	 * Grab the mutex.
	 */
	gt_global_mutex_init();
	mutex_enter(&gt_global_mutex);
#endif	GT_MT_SAFE

#ifndef GT_USE_DDI_SOFT_STATE
	/*
	 * Initialize static list heads:
	 */
	GT_LIST_HEAD_INIT(&gt_softc_list_head, gt_softc, softc_list);
#endif

	gt_driver_init_done = 1;
	mutex_exit(&gt_global_mutex);

	DEBUGT(TRACE_gt_driver_init | TRACE_INIT,
				("gt_driver_init: leaving\n"));
}


#ifndef GT_USE_DDI_SOFT_STATE
/*
 * getsoftc_p() - get the pointer to the unit (gt_softc) structure
 *
 * INPUT:	the device number (dev_t)
 *
 * OUTPUT:	unit number is extracted and the softc pointer is
 *		generated if a gt_softc struct exists for this unit.
 *
 * RETURN:	pointer to gt_softc for this unit on success.
 *		NULL_softc_p on failure.
 */
static struct gt_softc *
getsoftc_p(int   dev)		/* pointer to a device number    */
{
	int		unit_no;
	struct gt_softc	*softc;		/* node_p */
	struct gt_list	*list_p;		/* list_p */

	/*
	 * Each physical GT device occupies two minor-device slots.
	 * Find out the unit number.
	 */
	unit_no = dev;
	DEBUGT(TRACE_getsoftc_p,
		("getsoftc_p: entering: unit_no: %d\n", unit_no));

	/*
	 * Find the softc that belongs to this unit number on the
	 * linked list of gt_softc structs.
	 */
	softc = NULL_softc_p;
	GT_TRAVERSE_LIST(list_p, softc, gt_softc, &gt_softc_list_head)
	{
		if (softc->unit_no == unit_no)
		{
			break;			/* found it */
		}
		else
		{
			softc = NULL_softc_p;	/* invalidate it */
			continue;		/* look at next node*/
		}
	}

	if (softc == NULL_softc_p)
	{
		GT_ERROR(TRACE_getsoftc_p,
			("getsoftc_p: no softc for unit_no: %d\n",
							unit_no));
	}

	DEBUGT(TRACE_getsoftc_p,
		("getsoftc_p: leaving: softc: 0x%x\n", softc));

	return softc;
}
#endif /* !GT_USE_DDI_SOFT_STATE */




/*
 * A level 1 page table invalid condition can only legitimately
 * occur if the appropriate level 2 page table hasn't yet been
 * been allocated.
 */
static void
gt_intr_lvl1(softc)
	struct gt_softc *softc;
{
	fe_ctrl_sp	*fep = softc->fe_ctrl_sp_ptr;
	fe_page_1	*fp1 = (fe_page_1 *)softc->mapped_va[MAP_FE_HFLAG1];
	struct gt_fault	*gfp = &gt_fault;

#ifdef GT_STATISTICS_ON
	gtstat.gs_intr_lvl1++;
#endif GT_STATISTICS_ON

	/*
	 * Freeze the GT's ATU
	 */
	mutex_enter(&softc->hdw_lock);
	gt_freeze_atu(softc, F_FREEZE_LVL1);
	mutex_exit(&softc->hdw_lock);

	/*
	 * Form the index into the level 1 page table and the
	 * pointers to the PTP and its virtual address.
	 */
	mutex_enter(&gt_paged_lock);
	if (!(softc->flags & F_THREAD_RUNNING)) {
		gfp->gf_type |= (GF_LVL1_FAULT | GF_BOGUS);
	} else {
		gfp->gf_type  |= GF_LVL1_FAULT;
		gfp->gf_softc  = softc;
		gfp->gf_at     = softc->at_curr;
		gfp->gf_pid    = softc->at_curr->ap_proc->p_pid;

		gfp->gf_lvl1   = (struct gt_lvl1 *)softc->at_curr->ap_lvl1;
		gfp->gf_index  = (fp1->fe_rootindex & INDX1_MASK) >> 2;
		gfp->gf_ptp    = &(gfp->gf_lvl1->gt_ptp[gfp->gf_index]);
	}
	mutex_exit(&gt_paged_lock);

	mutex_enter(&softc->hdw_lock);
	mutex_enter(&softc->softc_lock);

	/*
	 * Clear the interrupt condition and wake the pagein daemon.
	 */
	softc->flags |= F_LVL1_MISS;
	fep->fe_hisr &= ~(HISR_ATU|HISR_LVL1_INV|HISR_TLB_MISS);
	gt_sync = fep->fe_hisr;

	mutex_exit(&softc->softc_lock);
	mutex_exit(&softc->hdw_lock);

	wakeup(&gt_pagedaemon_flag);
}


static void
gt_intr_tlb(softc)
	struct gt_softc *softc;
{
	fe_ctrl_sp	*fep = softc->fe_ctrl_sp_ptr;
	fe_page_1	*fp1 = (fe_page_1 *)softc->mapped_va[MAP_FE_HFLAG1];
	struct gt_fault	*gfp = &gt_fault;
	caddr_t		 vaddr;

#ifdef GT_STATISTICS_ON
	gtstat.gs_intr_tlb++;
#endif GT_STATISTICS_ON

	/*
	 * Freeze the GT's ATU.  The thaw will be done by the pagein daemon.
	 */
	mutex_enter(&softc->hdw_lock);
	gt_freeze_atu(softc, F_FREEZE_TLB);
	mutex_exit(&softc->hdw_lock);

	/*
	 * Reconstruct the virtual address.
	 */
	vaddr = (caddr_t)
	    ((fp1->fe_rootindex & INDX1_MASK) << INDX1_SHIFT |
	     (fep->fe_lvl1index & INDX2_MASK) << INDX2_SHIFT |
	     (fep->fe_par & PGOFF_MASK));


	mutex_enter(&gt_paged_lock);

	if (!(softc->flags & F_THREAD_RUNNING)) {
		gfp->gf_type |= (GF_LVL2_FAULT | GF_BOGUS);
	} else {
		gfp->gf_type  |= GF_LVL2_FAULT;
		gfp->gf_softc  = softc;
		gfp->gf_at     = softc->at_curr;
		gfp->gf_pid    = softc->at_curr->ap_proc->p_pid;

		gfp->gf_addr   = vaddr;
	}

	mutex_exit(&gt_paged_lock);

	mutex_enter(&softc->hdw_lock);
	mutex_enter(&softc->softc_lock);

	/*
	 * Clear the interrupt condition and wake the pagein daemon.
	 * XXX:  Here we could use the access type, currently unavailable
	 */
	softc->flags |= F_ATU_FAULTING;
	fep->fe_hisr &= ~(HISR_ATU|HISR_TLB_MISS);
	gt_sync = fep->fe_hisr;

	mutex_exit(&softc->softc_lock);
	mutex_exit(&softc->hdw_lock);

	wakeup(&gt_pagedaemon_flag);
}


u_int	prev_button_state = 0xffffffff;
int 	prev_x_loc     = -1;
int	prev_y_loc     = -1;

static void
gt_intr_kmcb(softc)
	struct gt_softc *softc;
{
	Hkvc_kmcb *kmcb = &softc->kmcb;

	if (kmcb->status & HKKVS_INSTRUCTION_TRAP) {	/* XXX: */
		printf("gt_intr: unexpected trap to kernel\n");
	}

	if (kmcb->status & HKKVS_ERROR_CONDITION) {	/* XXX:	*/
		printf("gt_intr: gt error %d\n", kmcb->errorcode);
	}


	if (kmcb->status & HKKVS_PRINT_STRING) {
		static int  partial_line = 0;
		char       *printbuf     = (char *)softc->printbuf;

		if (partial_line == 0)
			printf("%s: ", softc->unit_name);

		partial_line = (printbuf[strlen(printbuf)-1] == '\n') ? 0:1;

		printf("%s", softc->printbuf);
	}


#ifdef LIGHTPEN_IN_USE
	if (kmcb->status &
	    (HKKVS_LIGHT_PEN_NO_HIT		|
	     HKKVS_LIGHT_PEN_BUTTON_UP		|
	     HKKVS_LIGHT_PEN_BUTTON_DOWN	|
	     HKKVS_LIGHT_PEN_HIT
	    )) {
		u_int	lightpen_value = 0;
		u_int	current_button_state = prev_button_state;
		int 	current_x_loc	     = prev_x_loc;
		int	current_y_loc	     = prev_y_loc;
#ifdef GT_STATISTICS_ON
		gtstat.gs_intr_lightpen++;
#endif GT_STATISTICS_ON
		if (kmcb->status & HKKVS_LIGHT_PEN_BUTTON_DOWN)
			current_button_state = LIGHTPEN_BUTTON_DOWN;

		if (kmcb->status & HKKVS_LIGHT_PEN_BUTTON_UP)
			current_button_state = LIGHTPEN_BUTTON_UP;

		if (kmcb->status & HKKVS_LIGHT_PEN_HIT) {
			current_x_loc = kmcb->light_pen_hit_x;
			current_y_loc = kmcb->light_pen_hit_y;
		}
		if (current_button_state  == prev_button_state) {
			/* Button State is same */
			if (current_button_state == LIGHTPEN_BUTTON_UP){
				if ((prev_x_loc != current_x_loc) ||
				    (prev_y_loc != current_y_loc)) {
					
					lightpen_value = (LIGHTPEN_BUTTON_UP <<
					    LIGHTPEN_SHIFT_BUTTON) |
					    (current_y_loc << 
					    LIGHTPEN_SHIFT_Y) |
					    current_x_loc;

					(void) store_lightpen_events(softc,
					    LIGHTPEN_MOVE, lightpen_value);
				} 
			} else {	
				if ((prev_x_loc != current_x_loc) ||
					(prev_y_loc != current_y_loc)) {
					
					lightpen_value = (LIGHTPEN_BUTTON_DOWN <<
					    LIGHTPEN_SHIFT_BUTTON) |
					    (current_y_loc << 
					    LIGHTPEN_SHIFT_Y) |
					    current_x_loc;

					(void) store_lightpen_events(softc,
					    LIGHTPEN_DRAG, lightpen_value);
				} 
			}
		} else {
			/* Button State is not equal */
			(void) store_lightpen_events(softc, LIGHTPEN_BUTTON,
			    current_button_state);

			if ((prev_x_loc != current_x_loc) ||
			    (prev_y_loc != current_y_loc)) {
				if (current_button_state == LIGHTPEN_BUTTON_UP){
					lightpen_value = (LIGHTPEN_BUTTON_UP <<
					    LIGHTPEN_SHIFT_BUTTON) |
					    (current_y_loc << 
					    LIGHTPEN_SHIFT_Y) |
					    current_x_loc;

					(void) store_lightpen_events(softc,
					    LIGHTPEN_MOVE, lightpen_value);
				} else {	
					lightpen_value = (LIGHTPEN_BUTTON_DOWN
					 << LIGHTPEN_SHIFT_BUTTON) |
					    (current_y_loc << 
					    LIGHTPEN_SHIFT_Y) |
					    current_x_loc;

					(void) store_lightpen_events(softc,
					    LIGHTPEN_DRAG, lightpen_value);
				} 
			}
		}

		prev_button_state = current_button_state;
		prev_x_loc = current_x_loc;
		prev_y_loc = current_y_loc;

		/* Check for lightpen NO HIT for a few frames */
		if (kmcb->status & HKKVS_LIGHT_PEN_NO_HIT)
			(void) store_lightpen_events(softc,LIGHTPEN_UNDETECT,0);
	}
#endif /* LIGHTPEN_IN_USE */

	if (kmcb->status & HKKVS_VERTICAL_RETRACE) {
		if (softc->flags & F_VRT_RETRACE) {
			softc->flags &= ~F_VRT_RETRACE;
			wakeup(&softc->wchan[WCHAN_VRT]);
		}
	}
}


/*
 * Check for server privilege.
 */
static
gt_server_check(softc)
	struct gt_softc *softc;
{
	if (curproc->p_pid == softc->server_proc)
		return (1);
	else	return (0);
}


/*
 * Check for diagnostic privilege.
 */
static
gt_diag_check(softc)
	struct gt_softc *softc;
{
	int i;

	if (softc->diag_proc) {
		for (i = 0; i < MAX_DIAG_PROC; i++) {
			if (softc->diag_proc_table[i] == curproc->p_pid)
				return (1);
		}
		return (0);
	}

	return (0);
}


/*
 * Copy the user data into a fb_clut structure and
 * call gt_clutpost() to do the real work.
 *
 * Provided for backwards compatibility.
 */
static
gt_fbioputcmap(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
{
	struct fbcmap	cmap;
	struct fb_clut	mcmap;
	int error =	0;

	if (error = COPY(copyinfun, data, &cmap, sizeof(struct fbcmap)))
		return(error);

	mcmap.index  = 0;		/* For backward compatibility */
	mcmap.offset = cmap.index;
	mcmap.count  = cmap.count;
	mcmap.red    = cmap.red;
	mcmap.green  = cmap.green;
	mcmap.blue   = cmap.blue;

	return (gt_clutpost(softc, (caddr_t) &mcmap, copyinfun));
}


/*
 * Copy the user data into a  fb_clut structure and
 * call gt_clutread() to do the job.
 *
 * Provided for backwards compatibility.
 */
static
gt_fbiogetcmap(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
{
	struct fbcmap	cmap;
	struct fb_clut	mcmap;
	int error =	0;

	if (error = COPY(copyinfun, data, &cmap, sizeof(struct fbcmap)))
		return(error);

	mcmap.index  = 0;		/* For backward compatibility */
	mcmap.offset = cmap.index;
	mcmap.count  = cmap.count;
	mcmap.red    = cmap.red;
	mcmap.green  = cmap.green;
	mcmap.blue   = cmap.blue;

	return (gt_clutread(softc, (caddr_t) &mcmap, copyinfun));
}



static
gt_fbiogtype(softc, data, copyoutfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyoutfun)();
{
	struct fbtype fb;
	int error = 0;

	DEBUGT(TRACE_gt_ioctl, ("gt_fbiogtype:\n"));

	mutex_enter(&softc->softc_lock);

	/* set owner if not owned or if prev, owner is dead */
	if (softc->owner == NULL_XXX || softc->owner->p_stat == NULL_XXX ||
	    (int) softc->owner->p_pid != softc->gattr->owner) {
		gt_set_gattr_fbtype(softc);
	}

	mutex_exit(&softc->softc_lock);

	if (softc->gattr->sattr.emu_type == FBTYPE_SUN2BW){
		fb.fb_type = FBTYPE_SUN2BW;
		fb.fb_height = softc->monitor_height;
		fb.fb_width = 2048;
		fb.fb_depth = 1;
		fb.fb_size = (softc->monitor_height * 2048) / 8;
		fb.fb_cmsize = 2;
	} else 
		fb = gt_monitor[softc->monitor_type].gtm_fbtype;

	error = COPY(copyoutfun, &fb, data, sizeof(struct fbtype));

	return (error);
}


#ifndef NO_SUNVIEW
static
gt_fbiogpixrect(dev, softc, data)
	dev_t	dev;
	struct gt_softc *softc;
	caddr_t data;
{
	struct  fbpixrect  fbpix;
	struct  gt_fb	   *fbp;
	Pixrect		   *kerpr;
	static int	    i;
	static u_int	    pmask;
	static u_char	    red[2], green[2], blue[2];
	struct fb_clut	    fbclut;
	int error;

	static int group[] = {
		PIXPG_24BIT_COLOR,
		PIXPG_WID,
		PIXPG_CURSOR,
		PIXPG_CURSOR_ENABLE,
		PIXPG_8BIT_COLOR,
		PIXPG_ZBUF
	};

	static int fdepth[] =  {
		GT_DEPTH_24,
		GT_DEPTH_WID,
		GT_DEPTH_1,
		GT_DEPTH_1,
		GT_DEPTH_8,
		GT_DEPTH_24
	};

	DEBUGT(TRACE_gt_pixrct, ("gt_fbiogpixrect:\n"));

	if (error = COPY(kcopy, data, &fbpix, sizeof(struct fbpixrect)))
		return (error);

	mutex_enter(&softc->pixrect_mutex);

	/*
	 * Populate the pixrect
	 */
	fbpix.fbpr_pixrect = &softc->pr;
	softc->pr.pr_size.x = softc->monitor_width;
	softc->pr.pr_size.y = softc->monitor_height;
	softc->pr.pr_ops = &ops_v;

	softc->pr.pr_data = (caddr_t) & softc->gtd;

	for (fbp = softc->gtd.fb, i = 0; i < GT_NFBS; i++, fbp++) {
		fbp->group = group[i];
		fbp->depth = fdepth[i];
		fbp->mprp.mpr.md_linebytes = mpr_linebytes (2048, fdepth[i]);
		fbp->mprp.mpr.md_offset.x = 0;
		fbp->mprp.mpr.md_offset.y = 0;
		fbp->mprp.mpr.md_primary = 0;

		if (fdepth[i] == GT_DEPTH_24)
			fbp->mprp.planes = 0x00ffffff;
		else
			fbp->mprp.planes = (1 << fbp->depth) - 1;

		fbp->mprp.mpr.md_flags = fbp->mprp.planes != 0 ?
		    MP_DISPLAY | MP_PLANEMASK : MP_DISPLAY;
	}

	softc->gtd.fd	      = getminor(dev) & ~GT_ACCEL_PORT;
	softc->gtd.flag       = 0;
	softc->gtd.gt_rp      = (H_rp*)softc->mapped_va[MAP_RP_HOST_CTRL];
	softc->gtd.gt_fbi     = (H_fbi *)softc->mapped_va[MAP_FBI_REG];
	softc->gtd.gt_fbi_go  = (H_fbi_go *)softc->mapped_va[MAP_FBI_PFGO];
	softc->gtd.gt_fe_h    = (H_fe_hold *)softc->mapped_va[MAP_FE_I860];

	/*
	 * NULL_XXX all pointers to fb except cursor planes .RIGHT? ROP?
	 */
	kerpr = &softc->pr;

#ifdef FBIOGPIXRECT_PLANEGROUP_INIT
	/*
	 * XXX - Even though this is a *pixrect* call, it seems to be
	 * invoked by OpenWindows, hence this test.
	 *
	 * Set the WID partition if we aren't running the OW server.
	 */
	if (softc->server_proc == (short)0) {
		pmask = 5;		/* set the wid partition to 5-5 */

		if (gt_setwpart(softc, (caddr_t) &pmask, kcopy))
			printf("gt_fbiogpixrect: Error in set wid partition\n");
	}
#endif

	gt_d(kerpr)->wid_part = 5;

	/*
	 * Set up the cursor colormap - only done once
	 */
	red[0] = 255; green[0] = 255; blue[0] = 255;
	red[1] =   0; green[1] =   0; blue[1] =   0;

	fbclut.flags |= FB_KERNEL;
	fbclut.count  = 2;
	fbclut.offset = 0;
	fbclut.red    = red;
	fbclut.green  = green;
	fbclut.blue   = blue;
	fbclut.index  =  GT_CLUT_INDEX_CURSOR;

	if (gt_clutpost(softc, (caddr_t) &fbclut, kcopy))
		printf("gt_fbiogpixrect: Error in cursor clut post\n");

	mutex_exit(&softc->pixrect_mutex);

	/*
	 * Set up frame buffer pointers
	 */
	pmask = PIX_GROUP(PIXPG_24BIT_COLOR) | 0x00ffffff;
	(void) gt_putattributes(kerpr, &pmask);
	gt_d(kerpr)->fb[0].mprp.mpr.md_image = (short *)0;

	pmask = PIX_GROUP(PIXPG_WID);
	(void) gt_putattributes(kerpr, &pmask);
	gt_d(kerpr)->fb[1].mprp.mpr.md_image = (short *)0;

	pmask = PIX_GROUP(PIXPG_8BIT_COLOR);
	(void) gt_putattributes(kerpr, &pmask);
	gt_d(kerpr)->fb[4].mprp.mpr.md_image = (short *)0;

	pmask = PIX_GROUP(PIXPG_ZBUF) | 0x00ffffff;
	(void) gt_putattributes(kerpr, &pmask);
	gt_d(kerpr)->fb[5].mprp.mpr.md_image = (short *)0;

	pmask = PIX_GROUP(PIXPG_CURSOR_ENABLE);
	(void) gt_putattributes(kerpr, &pmask);
	gt_d(kerpr)->fb[3].mprp.mpr.md_image =
	    gt_d(kerpr)->mprp.mpr.md_image = (short *)softc->mapped_va[MAP_FB_CE];

#ifdef FBIOGPIXRECT_PLANEGROUP_INIT
	if (softc->gattr->sattr.emu_type != FBTYPE_SUN2BW){
		(void) gt_rop(kerpr, 0, 0, softc->pr.pr_size.x, 
			softc->pr.pr_size.y,
	    		PIX_CLR, (Pixrect *)0, 0, 0);
	}
#endif

	pmask = PIX_GROUP(PIXPG_CURSOR);
	(void) gt_putattributes(kerpr, &pmask);
	gt_d(kerpr)->fb[2].mprp.mpr.md_image =
	    gt_d(kerpr)->mprp.mpr.md_image = (short *)softc->mapped_va[MAP_FB_CD];

#ifdef FBIOGPIXRECT_PLANEGROUP_INIT
	if (softc->gattr->sattr.emu_type != FBTYPE_SUN2BW){
		(void) gt_rop(kerpr, 0, 0 ,softc->pr.pr_size.x, 
		softc->pr.pr_size.y,
	    	PIX_CLR, (Pixrect *)0, 0, 0);
	}
#endif

	error = COPY(kcopy, &fbpix, data, sizeof(struct fbpixrect));

	return (error);
}
#endif /* NO_SUNVIEW */


static
gt_fbiogvideo(softc, data, copyoutfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyoutfun)();
{
	int user_ptr;
	fbo_screen_ctrl *fbo_regs;
	int error;

	DEBUGT(TRACE_gt_ioctl, ("gt_fbiogvideo:\n"));

	fbo_regs  = (fbo_screen_ctrl *) softc->mapped_va[MAP_FBO_SCREEN_CTRL];

	mutex_enter(&softc->pf_lock);

	if (!gt_check_pf_busy(softc)) {
		if (fbo_regs->fbo_videomode_0 & VIDEO_ENABLE)
			user_ptr = FBVIDEO_ON;
		else
			user_ptr = FBVIDEO_OFF;

		error = COPY(copyoutfun, &user_ptr, data, sizeof(int));

		mutex_exit(&softc->pf_lock);

		return (error);

	} else {
		mutex_exit(&softc->pf_lock);

		return (EFAULT);
	}
}


static
gt_fbiosvideo(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
{
	fbo_screen_ctrl *fbo_regs = (fbo_screen_ctrl *)
	    softc->mapped_va[MAP_FBO_SCREEN_CTRL];
	int on;
	int error = 0;

	DEBUGT(TRACE_gt_ioctl, ("gt_fbiosvideo:\n"));

	if (error = COPY(copyinfun, data, &on, sizeof(int)))
		return (error);

	mutex_enter(&softc->pf_lock);

	if (!gt_check_pf_busy(softc)) {
		mutex_enter(&softc->softc_lock);

		switch (on) {

		case FBVIDEO_ON:
			fbo_regs->fbo_videomode_0 |= VIDEO_ENABLE;
			break;
		case FBVIDEO_OFF:
			fbo_regs->fbo_videomode_0 &= ~VIDEO_ENABLE;
			break;
		default:
			mutex_exit(&softc->softc_lock);
			mutex_exit(&softc->pf_lock);

			return (EINVAL);
		}
		
		mutex_exit(&softc->softc_lock);
		mutex_exit(&softc->pf_lock);

		return (0);
	} else {
		mutex_exit(&softc->pf_lock);
		return (EFAULT);
	}
}


/*
 * If this is a sleep-until request, check to see that vertical
 * retrace interrupts are enabled, enabling them if necessary,
 * and go to sleep.  Otherwise, disable vertical retrace interrupts.
 */
static
gt_fbiovertical(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
{
	u_int cmd;
	int vint;
	int err = 0;

	DEBUGT(TRACE_gt_ioctl, ("gt_fbiovertical:\n"));

	if (err = COPY(copyinfun, data, &vint, sizeof(int)))
		return (err);

	if (vint == 1) {

		if ((softc->flags&F_VRT_RETRACE) == 0) {
			gt_set_flags(softc, &softc->flags, F_VRT_RETRACE);
			cmd = HKKVC_ENABLE_VRT_INTERRUPT;

			if (gt_post_command(softc, cmd, (Hkvc_kmcb *)0))
				return (EINVAL);
		}

#ifdef GT_USE_COND_VAR
		mutex_enter(&softc->softc_lock);
		err = cv_wait_sig(&softc->wchan[WCHAN_VRT], &softc->softc_lock);
		mutex_exit(&softc->softc_lock);
		if (err == 0)
		    return(EINTR);	/* caught signal */
#else
		(void) sleep(&softc->wchan[WCHAN_VRT], PZERO+1);
#endif

		return (0);

	} else if (vint == 0) {
		gt_clear_flags(softc, &softc->flags, F_VRT_RETRACE);
		cmd = HKKVC_DISABLE_VRT_INTERRUPT;

		if (gt_post_command(softc, cmd, (Hkvc_kmcb *)0))
			return (EINVAL);
		else
			return (0);
	} else
		return (EINVAL);
}


/*
 * allocate wids
 */
static
gt_widalloc(softc, data, copyinfun, copyoutfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
	int	(*copyoutfun)();

{
	struct fb_wid_alloc wptr;
	u_int	type;
	u_int	count;
	int	base, i, j, ret;
	int	error = 0;

	DEBUGT(TRACE_gt_ioctl, ("gt_widalloc:\n"));

	if (error = COPY(copyinfun, data, &wptr, sizeof(struct fb_wid_alloc)))
		return (error);

	type = wptr.wa_type;
	count = wptr.wa_count;

	mutex_enter(&softc->softc_lock);

	switch (type) {

	case FB_WID_SHARED_8:
		base = GT_DEFAULT_SUNVIEW_OWID_INDEX;
		softc->wid_otable[base].tt_flags |= TT_USED;
		softc->wid_otable[base].tt_refcount++;
		gt_alloc_sr(softc, curproc->p_pid, RT_OWID, base, 1);
		break;

	case FB_WID_SHARED_24:
		base = GT_DEFAULT_SUNVIEW_IWID_INDEX;
		softc->wid_itable[base].tt_flags |= TT_USED;
		softc->wid_itable[base].tt_refcount++;
		gt_alloc_sr(softc, curproc->p_pid, RT_IWID, base, 1);
		break;

	case FB_WID_DBL_8:
		base = gt_calc_wid(softc, FB_WID_DBL_8, count);
		if (base == -1) {
			ret =  EINVAL;
			goto wid_alloc_copyout;
		}

		for (j=0,i=base; j<count; i++,j++) {
			softc->wid_otable[i].tt_flags |= TT_USED;
			softc->wid_otable[i].tt_refcount++;
		}

		gt_alloc_sr(softc, curproc->p_pid, RT_OWID, base, count);
		break;

	case FB_WID_DBL_24:
		base = gt_calc_wid(softc, FB_WID_DBL_24, count);
		if (base == -1) {
			ret =  EINVAL;
			goto wid_alloc_copyout;
		}

		for (j=0,i=base; j<count; i++,j++) {
			softc->wid_itable[i].tt_flags |= TT_USED;
			softc->wid_itable[i].tt_refcount++;
		}

		gt_alloc_sr(softc, curproc->p_pid, RT_IWID, base, count);
		break;

	default:
		ret =  EINVAL;
		goto wid_alloc_copyout;
	}

	ret =  0;
	wptr.wa_index = base;

wid_alloc_copyout:;

	mutex_exit(&softc->softc_lock);

	if (error =  COPY(copyoutfun, &wptr, data, sizeof(struct fb_wid_alloc)))
		return (error);

	return (ret);
}


static
gt_calc_wid(softc, type, count)
	struct	gt_softc *softc;
	u_int	type;
	u_int	count;
{
	int i, j, k, found, power_val;

	switch (type) {

	case FB_WID_DBL_8:
		if (count > softc->wid_overlay_cnt)
			return (-1);

		if ((power_val = gt_calc_power(count)) == -1) {
			return (-1);
		} else {
			for (k=1; k < softc->wid_overlay_cnt; k += power_val) {
				found = 1;

				for (j=0,i=k; j<count; j++,i++) {
					if (softc->wid_otable[i].tt_flags &
					    TT_USED) {
						found = 0;
						break;
					}
				}
				if (found) {
					return (k);
				}
			}
		}
		return (-1);

	case FB_WID_DBL_24:
		if (count > softc->wid_image_cnt)
			return (-1);

		if ((power_val = gt_calc_power(count)) == -1) {
			return (-1);
		} else {
			for (k=0; k < softc->wid_image_cnt; k += power_val) {
				found = 1;
				for (j=0,i=k; j<count; j++,i++) {
					if (softc->wid_itable[i].tt_flags &
					    TT_USED) {
						found = 0;
						break;
					}
				}
				if (found) {
					return (k);
				}
			}
		}
		return (-1);

	default:
		return (-1);
	}
}


static
gt_calc_power(count)
	u_int	count;
{
	int i;

	for (i=0; i<NWID_BITS; i++)
		if (gt_power_table[i] >= count)
			return (gt_power_table[i]);
	return (-1);
}


/*
 * Free specified wids
 */
static
gt_widfree(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
{
	struct fb_wid_alloc	wlutp;
	int			index;
	u_int			type;
	u_int			count;
	u_int			sr_found = 0;
	struct shared_resource	*srptr, *prev;
	struct proc_linkedlist	*found;
	enum resource_type	rtype;
	int error;

	DEBUGT(TRACE_gt_ioctl, ("gt_widfree:\n"));

	if (error = COPY(copyinfun, data, &wlutp, sizeof(struct fb_wid_alloc)))
		return (error);

	type = wlutp.wa_type;
	count = wlutp.wa_count;
	index = wlutp.wa_index;

	switch (type) {

	case FB_WID_SHARED_8:
	case FB_WID_DBL_8:
		if (index < 0 || index > (int)softc->wid_overlay_cnt)
			return (EINVAL);

		rtype = RT_OWID;
		break;

	case FB_WID_SHARED_24:
	case FB_WID_DBL_24:
		if (index < 0 || index > (int)softc->wid_image_cnt)
			return (EINVAL);

		rtype = RT_IWID;
		break;

	default:
		return (EINVAL);
	}

	found = gt_find_proc_link(softc->proc_list, curproc->p_pid);

	if (found == NULL_XXX)
		return (EINVAL);

	prev = srptr = found->pll_sr;

	while (srptr != NULL_XXX && !(sr_found)) {
		if (srptr->shr_type == rtype &&
		    srptr->shr_base == index)
			sr_found = 1;
		else {
			prev = srptr;
			srptr = srptr->shr_next;
		}
	}

	if (!sr_found)
		return (EINVAL);

	if (count == srptr->shr_count) {
		gt_decrement_refcount(softc, rtype, index, count);

		if (srptr == found->pll_sr)
			found->pll_sr = srptr->shr_next;
		else
			prev->shr_next = srptr->shr_next;
		kmem_free((caddr_t)srptr, sizeof (*srptr));
	} else {
		/* XXX: Handle this case later
		 * For now we should not come here
		 * We cannot delete the sr struct now because there
		 * is more in that struct
		 */
		printf("Inside gt_widfree wrong number of counts \n");
	}

	return (0);
}


/*
 * Read a wid
 */
/*ARGSUSED*/
static
gt_widread(softc, data)
	struct gt_softc *softc;
	caddr_t data;
{
	/*
	 * GT Front-end Microcode does not provide a mechanism to read
	 * the WLUT's, therefore this ioctl is not implemented. So far
	 * all the application programs that need this ioctl have a
	 * workaround for this ioctl.
	 *
	 * XXX: When the Front-end Microcode provides the mechanism then
 	 * this ioctl has to be implemented.
	 */
	return (ENOTTY);
}


/*
 * Wake processes sleeping on one of the GT wchans
 */
static void
gt_timeout(wchan)
	kcondvar_t *wchan;
{
	wakeup(wchan);
}


/*
 * A kmcb post hasn't completed.  We interpret this as indicating
 * that the GT frontend has stopped responding.  We'll dequeue all
 * outstanding kmcb requests and reset the frontend.
 */
static void
gt_kmcbtimeout(arg)
	caddr_t arg;
{
	struct gt_softc *softc = (struct gt_softc *)arg;

	printf("the GT's accelerator port is unresponsive\n");
	printf("and is being shut down.\n");

	mutex_enter(&softc->hdw_lock);
	mutex_enter(&softc->softc_lock);

	softc->fe_ctrl_sp_ptr->fe_hcr  = FE_RESET;
	softc->fe_ctrl_sp_ptr->fe_hcr &= ~FE_RESET;
	gt_sync = softc->fe_ctrl_sp_ptr->fe_hcr;

	gt_set_flags_nlock(softc, &softc->flags, F_UCODE_STOPPED);
 	gt_clear_flags_nlock(softc, &softc->flags, F_ATU_FROZEN);

	mutex_exit(&softc->softc_lock);
	mutex_exit(&softc->hdw_lock);

	wakeup(&gt_scheduler_flag);
	wakeup(&softc->wchan[WCHAN_THAW]);
}


/*
 * Posts wids
 */
static
gt_widpost(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
{
	struct fb_wid_list	 pwl;
	struct Gt_kernel_wlut_update *wlut_post = &(softc->wlut_post);
	struct Gt_wlut_update	*pwu;
	struct fb_wid_item	*pwi, *tmp;
	struct Hkvc_kmcb	 proto_kmcb;
	u_int			 nbytes;
	int			 i, count, ret_code, error;
	unsigned		 widtype;
	u_int			 cmd;

#ifdef GT_STATISTICS_ON
	gtstat.gs_widpost++;
#endif	 /* STATISTICS_ON */

	DEBUGT(TRACE_gt_ioctl, ("gt_widpost:\n"));

	if (error = COPY(copyinfun, data, &pwl, sizeof(struct fb_wid_list)))
		return (error);

	/*
	 * Validate the request.  Kernel WLUT updates are not supported.
	 */
	if (pwl.wl_count==0 || !pwl.wl_list || pwl.wl_count>NWIDPOST ||
	    (pwl.wl_flags&FB_KERNEL))
		return (EINVAL);

	nbytes   = pwl.wl_count * sizeof (struct fb_wid_item);
	ret_code = 0;

	mutex_enter(&softc->softc_lock);

	/*
	 * Block if there is a WLUT post in progress
	 */
	while (softc->flags & F_WLUT_PEND) {
#ifdef GT_USE_COND_VAR
	    if (!cv_wait_sig(&softc->wchan[WCHAN_WLUT], &softc->softc_lock)) {
		mutex_exit(&softc->softc_lock);
		return(EINTR);	/* caught signal */
	    }
#else
	    (void) sleep(&softc->wchan[WCHAN_WLUT], PZERO+1);
#endif
	}

	gt_set_flags_nlock(softc, &softc->flags, F_WLUT_PEND);


	tmp = (struct fb_wid_item *) kmem_zalloc(nbytes, KM_SLEEP);
			/* XXX test result */

	if (error = COPY(copyinfun, pwl.wl_list, (caddr_t) tmp, nbytes)) {
		kmem_free((caddr_t)tmp, nbytes);
		ret_code = error;
		mutex_exit(&softc->softc_lock);
		goto out_nopf;
	}

	/*
	 * Now construct a table
	 */

	widtype = tmp->wi_type;
	pwu	= softc->gt_wlut_update;
	pwi	= tmp;

	for (count = 0; count < pwl.wl_count; count++) {

		if (widtype != pwi->wi_type) {
			kmem_free((caddr_t)tmp, nbytes);
			ret_code = EINVAL;
			mutex_exit(&softc->softc_lock);
			goto out_nopf;
		}

		pwu->entry	    = (int)		pwi->wi_index;
		pwu->mask	    = (int)		pwi->wi_attrs;

		pwu->image_buffer   = (Gt_buffer)	pwi->wi_values[0];
		pwu->overlay_buffer = (Gt_buffer)	pwi->wi_values[1];
		pwu->plane_group    = (Gt_plane_group)	pwi->wi_values[2];
		pwu->clut	    = (int)		pwi->wi_values[3];
		pwu->fast_clear_set = (int)		pwi->wi_values[4];
	}

	/* Done with the temporary buffer */
	kmem_free((caddr_t)tmp, nbytes);


	if (widtype==FB_WID_SHARED_8 || widtype==FB_WID_DBL_8)
		wlut_post->table = 1;
	else
		wlut_post->table = 0;

	wlut_post->num_entries = pwl.wl_count;
	wlut_post->upd = (Gt_wlut_update *)GT_KVTOP((int)softc->gt_wlut_update);

	mutex_exit(&softc->softc_lock);

	mutex_enter(&softc->pf_lock);

	/*
	 * Use the RP to post WLUT entries if we can.  Otherwise
	 * we'll have to post the entries directly into the FB,
	 * taking a performance hit along the way.
	 */
	if (softc->flags & F_UCODE_RUNNING && !gt_disable_ucode_widpost) {

		cmd = HKKVC_UPDATE_WLUT | HKKVC_PAUSE_WITH_INTERRUPT;

		proto_kmcb.wlut_info =
		    (Gt_kernel_wlut_update *)GT_KVTOP((int) wlut_post);

		if (gt_post_command(softc, cmd, &proto_kmcb)) {
			ret_code = EINVAL;
			goto out;
		}

		/*
		 * Does the caller want to block until the post completes?
		 * We can synchronize by flushing the RP, via gta_idle(),
		 * and when we get the interrupt indicating completion of
		 * the RP flush, we can poll for the COPY_REQUEST bit to
		 * be reset.
		 */
		if (pwl.wl_flags & FB_BLOCK) {

			fbo_wlut_ctrl *fbo_csr = (fbo_wlut_ctrl *)
			    softc->mapped_va[MAP_FBO_WLUT_CTRL];

			/*
			 * Idle the accelerator
			 */
			gta_idle(softc, F_WLUT_HOLD);

			/*
			 * Check for PF not busy
			 */
			if (gt_check_pf_busy(softc)) {
				ret_code = EFAULT;
				goto out;
			}

			/* wait for the previous wlut post to finish */

			CDELAY(!((fbo_csr->wlut_csr0 &
			    FBO_ENABLE_COPY_REQUEST) ||
			    (fbo_csr->wlut_csr1 & FBO_ENABLE_COPY_REQUEST)),
			    GT_SPIN_LUT);

			if ((fbo_csr->wlut_csr0 & FBO_ENABLE_COPY_REQUEST) ||
			    (fbo_csr->wlut_csr1 & FBO_ENABLE_COPY_REQUEST)) {
				printf("WLUT_CSR is BUSY reset hardware\n");
				ret_code = EFAULT;
				goto out;
			}

			gt_clear_flags(softc, &softc->flags, F_WLUT_HOLD);
			wakeup(&gt_scheduler_flag);
		}
	} else {
		/*
		 * Can't use the RP for the post.  Do it directly.
		 */
		struct  Gt_wlut_update *wu;
		fbo_wlut_ctrl *fbo_csr = (fbo_wlut_ctrl *)
		    softc->mapped_va[MAP_FBO_WLUT_CTRL];

		/*
		 * Check for PF not busy
		 */
		if (gt_check_pf_busy(softc)) {
			ret_code = EFAULT;
			goto out;
		}

		/* wait for the previous wlut post to finish */

		CDELAY(!((fbo_csr->wlut_csr0 & FBO_ENABLE_COPY_REQUEST) ||
		    (fbo_csr->wlut_csr1 & FBO_ENABLE_COPY_REQUEST)),
		    GT_SPIN_LUT);

		if ((fbo_csr->wlut_csr0 & FBO_ENABLE_COPY_REQUEST) ||
		    (fbo_csr->wlut_csr1 & FBO_ENABLE_COPY_REQUEST)) {
			printf("WLUT_CSR is BUSY reset hardware\n");
			ret_code = EINVAL;
			goto out;
		}

		/* First copy the entries to shadow */
		wu = softc->gt_wlut_update;
		for (i=0; i<pwl.wl_count; i++, wu++) {
			ret_code =
			    gt_direct_wlut_update(softc, wu, wlut_post->table);
			if (ret_code)
				goto out;
		}

		/* Now post it to hardware */
		mutex_enter(&softc->softc_lock);

		fbo_csr->wlut_csr0 |= FBO_ENABLE_COPY_REQUEST |
		    FBO_ENABLE_ALL_INTERLEAVE;
		gt_sync = fbo_csr->wlut_csr0;

		mutex_exit(&softc->softc_lock);

		if (pwl.wl_flags & FB_BLOCK) {
			/* process wants to sleep until this happens */

			/* wait for the previous wlut post to finish */
			DELAY(100);
			/*
			 * Check for PF not busy
			 */
			if (gt_check_pf_busy(softc)) {
				ret_code = EFAULT;
				goto out;
			}

			CDELAY(!((fbo_csr->wlut_csr0 &
			    FBO_ENABLE_COPY_REQUEST) ||
			    (fbo_csr->wlut_csr1 & FBO_ENABLE_COPY_REQUEST)),
			    GT_SPIN_LUT);

			if ((fbo_csr->wlut_csr0 & FBO_ENABLE_COPY_REQUEST) ||
		   	 (fbo_csr->wlut_csr1 & FBO_ENABLE_COPY_REQUEST)) {
				printf("WLUT_CSR is BUSY reset hardware\n");
				ret_code = EINVAL;
			}
		}
	}

out:

	mutex_exit(&softc->pf_lock);

out_nopf:
	/*
	 * Wakeup processes waiting for posting WLUTs
	 */
	gta_run(softc, F_WLUT_HOLD);

	gt_clear_flags(softc, &softc->flags, F_WLUT_PEND);
	wakeup(&softc->wchan[WCHAN_WLUT]);


	return (ret_code);
}


/*
 * Post a WLUT entry directly to the FB.
 * This is only used if the GT FE has died.
 */
static
gt_direct_wlut_update(softc, wu, flag)
	struct gt_softc *softc;
	Gt_wlut_update  *wu;
	int	flag;
{
	u_int table_entry, *wlut_addr, i;
	u_char	*temp_wlut_addr;

	if (!(wu->mask & (HK_WLUT_MASK_IMAGE | HK_WLUT_MASK_OVERLAY |
	    HK_WLUT_MASK_PLANE_GROUP | HK_WLUT_MASK_CLUT |
	    HK_WLUT_MASK_FCS))) {

		gt_clear_flags(softc, &softc->flags, F_WLUT_PEND);
		wakeup(&softc->wchan[WCHAN_WLUT]);

		return (EINVAL);
	}

	if (flag)
		table_entry = softc->shadow_owlut[wu->entry];
	else
		table_entry = softc->shadow_iwlut[wu->entry];

	if (wu->mask & HK_WLUT_MASK_IMAGE) {
		table_entry &= ~HKFBO_WLUT_IMAGE_BUFFER;
		if (wu->image_buffer !=0)
			table_entry |= HKFBO_WLUT_IMAGE_BUFFER;
	}

	if (wu->mask & HK_WLUT_MASK_OVERLAY) {
		table_entry &= ~HKFBO_WLUT_OV_BUFFER;
		if (wu->overlay_buffer != 0)
			table_entry |= HKFBO_WLUT_OV_BUFFER;
	}

	if (wu->mask & HK_WLUT_MASK_PLANE_GROUP) {
		table_entry &= ~HKFBO_WLUT_COLOR_MODE;

		switch (wu->plane_group) {

		case HK_8BIT_RED:
			table_entry |= HKFBO_WLUT_CM_8RED;
			break;

		case HK_8BIT_GREEN:
			table_entry |= HKFBO_WLUT_CM_8GREEN;
			break;

		case HK_8BIT_BLUE:
			table_entry |= HKFBO_WLUT_CM_8BLUE;
			break;

		case HK_8BIT_OVERLAY:
			table_entry |= HKFBO_WLUT_CM_8OVERLAY;
			break;

		case HK_12BIT_LOWER:
			table_entry |= HKFBO_WLUT_CM_12LOW;
			break;

		case HK_12BIT_UPPER:
			table_entry |= HKFBO_WLUT_CM_12HIGH;
			break;

		case HK_24BIT:
			table_entry |= HKFBO_WLUT_CM_24BIT;
			break;

		default:
			break;
		}
	}

	if (wu->mask & HK_WLUT_MASK_CLUT) {
		table_entry &= ~HKFBO_WLUT_CLUT_SELECT;
		table_entry |= (wu->clut << HKFBO_WLUT_CLUT_SEL_SHIFT)
		    & HKFBO_WLUT_CLUT_SELECT;
    	}

	if (wu->mask & HK_WLUT_MASK_FCS) {
		table_entry &= ~HKFBO_WLUT_FCS_SELECT;
		table_entry |= (wu->fast_clear_set <<
		    HKFBO_WLUT_FCS_SEL_SHIFT) & HKFBO_WLUT_FCS_SELECT;
	}


	mutex_enter(&softc->softc_lock);

	if (flag) {
		/* overlay */
		/* Note: No HDTV alternate WLUT yet XXX */
		softc->shadow_owlut[wu->entry] = table_entry;
		temp_wlut_addr = (u_char *) softc->mapped_va[MAP_FBO_WLUT_MAP] +
		    (wu->entry * HKFBO_WLUT_ENTRY_OFFSET * softc->wid_image_cnt);
		wlut_addr = (u_int *) temp_wlut_addr;

		for (i=0; i<softc->wid_image_cnt; i++, wlut_addr++)
			*wlut_addr = table_entry;
	} else {
		/* image */
		softc->shadow_iwlut[wu->entry] = table_entry;
		temp_wlut_addr = (u_char *) softc->mapped_va[MAP_FBO_WLUT_MAP] +
		    (wu->entry * HKFBO_WLUT_ENTRY_OFFSET);
		wlut_addr  = (u_int *)temp_wlut_addr;
		*wlut_addr = table_entry;
	}

	mutex_exit(&softc->softc_lock);

	return (0);
}


/*
 * Allocate CLUTs
 */
static
gt_clutalloc(softc, data, copyinfun, copyoutfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
	int	(*copyoutfun)();
{
	struct fb_clutalloc clutp;
	int	flags;
	int	clutindex;
	int	index	  = -1;
	int	i;
	int	error;

	DEBUGT(TRACE_gt_ioctl, ("gt_clutalloc:\n"));

	if (error = COPY(copyinfun, data, &clutp, sizeof(struct fb_clutalloc)))
		return (error);

	flags = clutp.flags;
	clutindex = clutp.clutindex;

	mutex_enter(&softc->softc_lock);

	switch (flags) {

	case CLUT_8BIT:
		if (gt_server_check(softc)) {
			if (softc->clut_part_used == softc->clut_part_total) {
				mutex_exit(&softc->softc_lock);
				return (ENOMEM);
			}

			softc->clut_part_used++;
			i = GT_DEFAULT_SUNVIEW_CLUT8;
		} else
			i = GT_DEFAULT_SUNVIEW_CLUT8 + 1;

		for (; i< NCLUT_8; i++) {
			if (softc->clut_table[i].tt_flags & TT_USED)
				continue;
			else {
				index = i;
				break;
			}
		}

		if (index == -1) {
			mutex_exit(&softc->softc_lock);
			return (ENOMEM);
		}

		/*
		 * Found a CLUT that we can use.  Mark it used
		 * and return its index to the user.
		 */
		softc->clut_table[index].tt_flags |= TT_USED;
		softc->clut_table[index].tt_refcount++;
		gt_alloc_sr(softc, curproc->p_pid, RT_CLUT8, index, 1);

		clutp.index = index;
		break;

	case CLUT_SHARED:
		if (clutindex < 0 || clutindex > NCLUT_8 -1) {
			mutex_exit(&softc->softc_lock);
			return (EINVAL);
		}

		if (softc->clut_table[clutindex].tt_flags & TT_USED) {
			softc->clut_table[clutindex].tt_refcount++;

			gt_alloc_sr(softc, curproc->p_pid, RT_CLUT8,
			    clutindex, 1);
		} else {
			softc->clut_table[clutindex].tt_flags |= TT_USED;
			softc->clut_table[clutindex].tt_refcount++;

			gt_alloc_sr(softc, curproc->p_pid, RT_CLUT8,
			    clutindex, 1);
		}

		/*
		 * return the index to the user
		 */
		clutp.index = clutindex;
		break;

	default:
		mutex_exit(&softc->softc_lock);
		return (EINVAL);
	}

	mutex_exit(&softc->softc_lock);

	error = COPY(copyoutfun, &clutp, data, sizeof(struct fb_clutalloc));

	return (error);
}


/*
 * Free CLUTs
 */
static
gt_clutfree(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int     (*copyinfun)();
{
	struct fb_clutalloc	clutp;
	int			index;
	u_int			sr_found = 0;
	struct shared_resource	*srptr, *prev;
	struct proc_linkedlist	*found;
	int error;

	DEBUGT(TRACE_gt_ioctl, ("gt_clutfree:\n"));

	if (error = COPY(copyinfun, data, &clutp, sizeof(struct fb_clutalloc)))
		return (error);

	index = (int) clutp.index;

	found = gt_find_proc_link(softc->proc_list, curproc->p_pid);

	if (found == NULL_XXX)
		return (EINVAL);

	prev = srptr = found->pll_sr;

	while (srptr != NULL_XXX && !(sr_found)) {
		if (srptr->shr_type == RT_CLUT8 && srptr->shr_base == index) {
			sr_found = 1;
		} else {
			prev = srptr;
			srptr = srptr->shr_next;
		}
	}

	if (!sr_found)
		return (EINVAL);

	gt_decrement_refcount(softc, RT_CLUT8, index, 1);

	if (gt_server_check(softc)) {
		mutex_enter(&softc->softc_lock);
		softc->clut_part_used--;
		mutex_exit(&softc->softc_lock);
	}

	if (srptr == found->pll_sr)
		found->pll_sr = srptr->shr_next;
	else
		prev->shr_next = srptr->shr_next;

	kmem_free((caddr_t)srptr, sizeof (*srptr));

	return (0);
}


/*
 * Read CLUTs
 */
static
gt_clutread(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
{
	fbo_clut_ctrl  *fbo_csr = (fbo_clut_ctrl *)softc->mapped_va[MAP_FBO_CLUT_CTRL];
	fbo_clut_map   *fbo_map = (fbo_clut_map *)softc->mapped_va[MAP_FBO_CLUT_MAP];
	struct fb_clut	clutp;
	u_int	count;
	u_int	offset;
	u_int	flags;
	int	clut_id;
	u_int	regamma  = 0;
	u_int	ret_code = 0;
	u_char	red, green, blue;
	u_int	i, limit, color, *colorp;
	u_char	tmp[3][GT_CMAP_SIZE];
	int error = 0;

	DEBUGT(TRACE_gt_ioctl, ("gt_clutread:\n"));

	if (error =  COPY(copyinfun, data, &clutp, sizeof(struct fb_clut)))
		return (error);

	count	 = (u_int)clutp.count;
	offset	 = (u_int)clutp.offset;
	flags	 = (u_int)clutp.flags;
	clut_id  = (u_int)clutp.index;

	if (!clutp.red || !clutp.green || !clutp.blue)
		return (EINVAL);

	if (clut_id < 0 || clut_id > NCLUT)
		return (EINVAL);

	limit = count + offset;
	if (clut_id <= GT_CLUT_INDEX_24BIT && (limit==0) || (limit>CLUT24_SIZE))
		return (EINVAL);

	if (softc->flags & F_UCODE_RUNNING) {
		/*
		 * Idle the accelerator.
		 * Flush the RP then read the shadow CLUT directly
		 */
		gta_idle(softc, F_CLUT_HOLD);
	}

	mutex_enter(&softc->pf_lock);

	/*
	 * Check for PF not busy
	 */
	if (gt_check_pf_busy(softc)) {
		ret_code = EFAULT;
		goto out;
	}

	/* wait for the previous clut post to finish */

	CDELAY(!((fbo_csr->clut_csr0 & FBO_ENABLE_COPY_REQUEST) ||
	    (fbo_csr->clut_csr1 & FBO_ENABLE_COPY_REQUEST)), GT_SPIN_LUT);

	if ((fbo_csr->clut_csr0 & FBO_ENABLE_COPY_REQUEST) ||
	    (fbo_csr->clut_csr1 & FBO_ENABLE_COPY_REQUEST)) {
		printf("CLUT_CSR is BUSY reset hardware\n");
		ret_code = EFAULT;
		goto out;
	}


	/*
	 * Copy the current info from the shadow CLUTs.  8-bit indexed
	 * colormaps are conditionally regammified, depending upon the
	 * requestor's preference or the global state.
	 */
	if (clut_id <= GT_CLUT_INDEX_24BIT) {

		if (clut_id == GT_CLUT_INDEX_24BIT)
			colorp = &fbo_map->fbo_clut24.clut24_map[offset];
		else {
			colorp = &fbo_map->fbo_clut8[clut_id].clut8_map[offset];

			if (softc->flags&F_DEGAMMALOADED) {

				if (flags & FB_DEGAMMA)
					regamma = 1;

				else if (flags & FB_NO_DEGAMMA)
					regamma = 0;

				else
					regamma = (softc->flags&F_VASCO) ? 1:0;
			} else
				regamma = 0;
		}

		for (i=0; i<count; i++) {
			color = *colorp++;

			red   = (color & CLUT_REDMASK);
			green = (color & CLUT_GREENMASK) >>  8;
			blue  = (color & CLUT_BLUEMASK)  >> 16;

			if (regamma) {
				red   = softc->gamma[red];
				green = softc->gamma[green];
				blue  = softc->gamma[blue];
			}

			tmp[0][i] = red;
			tmp[1][i] = green;
			tmp[2][i] = blue;
		}
	} else {
		/*
		 * XXX: If any user wants read back Cursor or Gamma
		 * lookup tables, that code has to go here
		 */
		ret_code = EINVAL;
		goto out;
	}

	/* Now copy it to the user space */
	if (copyout((caddr_t)tmp[0], (caddr_t)clutp.red,   count) ||
	    copyout((caddr_t)tmp[1], (caddr_t)clutp.green, count) ||
	    copyout((caddr_t)tmp[2], (caddr_t)clutp.blue,  count)) {
		ret_code = EFAULT;
		goto out;
	}
out:

	mutex_exit(&softc->pf_lock);

	gta_run(softc, F_CLUT_HOLD);

	return (ret_code);
}


/*
 * Post CLUTs
 */
static
gt_clutpost(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
{
	struct fb_clut	clutp;
	u_int	count;
	u_int	offset;
	u_int	flags;
	int	clut_id;
	struct Gt_clut_update *clut_post;
	Hkvc_kmcb proto_kmcb;
	unsigned *cmap, *color;
	u_int	  cmd, limit, i, j;
	int	  degamma  = 0;
	int	  ret_code = 0;
	u_char	tmp[3][GT_CMAP_SIZE];
	int error;

	DEBUGT(TRACE_gt_ioctl, ("gt_clutpost:\n"));

	if (error = COPY(copyinfun, data, &clutp, sizeof(struct fb_clut)))
		return (error);

	count    = (u_int)clutp.count;
	offset   = (u_int)clutp.offset;
	flags    = (u_int)clutp.flags;
	clut_id  = (u_int)clutp.index;

#ifdef GT_STATISTICS_ON
	gtstat.gs_clutpost++;
#endif	/* GT_STATISTICS_ON */

	/*
	 * if kernel is posting a CLUT then we don't have to check for lock.
	 */
	switch (clut_id) {
		case GT_CLUT_INDEX_FCS:		/* disallow FCS   CLUT posts */
		case GT_CLUT_INDEX_12BIT:	/* disallow 12bit CLUT posts */
			return (EINVAL);

		case GT_CLUT_INDEX_GAMMA:
			return (gt_gamma_clutpost(softc, &clutp)); /* XXX */

		case GT_CLUT_INDEX_CURSOR:
			return (gt_cursor_clutpost(softc, &clutp)); /* XXX */

		case GT_CLUT_INDEX_DEGAMMA:
			return (gt_load_degamma(softc, &clutp)); /* XXX */

		default:			/* 8-bit or truecolor CLUT    */
			break;
	}

	if (!clutp.red || !clutp.green || !clutp.blue || clut_id < 0 ||
	    clut_id > NCLUT)
		return (EINVAL);

	/*
	 * By the time we reach here, the clut post is to one of the
	 * 256-entry CLUTs.  Time for another sanity check.
	 */
	limit = offset + count;
	if (limit == 0 || limit > CLUT8_SIZE)
		return (EINVAL);


	/*
	 * Block until there are no in-progress CLUT posts
	 */
	if (!(flags & FB_KERNEL)) {
	    mutex_enter(&softc->softc_lock);
	    while (softc->flags & F_CLUT_PEND)
#ifdef GT_USE_COND_VAR
		if (!cv_wait_sig(&softc->wchan[WCHAN_CLUT], &softc->softc_lock))
		{
		    mutex_exit(&softc->softc_lock);
		    return(EINTR);	/* caught signal */
		}
#else
		(void) sleep(&softc->wchan[WCHAN_CLUT], PZERO+1);
#endif

	    gt_set_flags_nlock(softc, &softc->flags, F_CLUT_PEND);
	    mutex_exit(&softc->softc_lock);
	}

	/*
	 * Copy the cmap from userspace or kernelspace to local buffer,
	 * and then to the appropriate softc color map table.
	 */
	if (flags & FB_KERNEL) {
		cmap	  =  softc->gt_sys_colors;
		clut_post = &softc->kernel_clut_post;

		bcopy((caddr_t) clutp.red,   (caddr_t) tmp[0], count);
		bcopy((caddr_t) clutp.green, (caddr_t) tmp[1], count);
		bcopy((caddr_t) clutp.blue,  (caddr_t) tmp[2], count);

	} else {
		cmap	  =  softc->gt_user_colors;
		clut_post = &softc->user_clut_post;

		if (copyin((caddr_t) clutp.red,   (caddr_t) tmp[0], count) ||
		    copyin((caddr_t) clutp.green, (caddr_t) tmp[1], count) ||
		    copyin((caddr_t) clutp.blue,  (caddr_t) tmp[2], count)) {
			ret_code = EFAULT;
			goto out_nopf;
		}
	}


	/*
	 * Is this an 8-bit indexed color map requesting degammifcation?
	 */
	if ((clut_id<GT_CLUT_INDEX_24BIT) && (softc->flags&F_DEGAMMALOADED)) {

		if (flags & FB_DEGAMMA)
			degamma = 1;

		else if (flags & FB_NO_DEGAMMA)
			degamma = 0;
		else
			degamma = (softc->flags&F_VASCO) ? 1:0;
	} else
		degamma = 0;


	color = cmap;
	for (i=0; i<count; i++) {
		if (degamma == 0) {
			*color++ = tmp[2][i] << 16 |
				   tmp[1][i] <<  8 |
				   tmp[0][i];
		} else {
			*color++ = softc->degamma[tmp[2][i]] << 16 |
				   softc->degamma[tmp[1][i]] <<  8 |
				   softc->degamma[tmp[0][i]];
		}
	}

	mutex_enter(&softc->pf_lock);

	if (softc->flags & F_UCODE_RUNNING && !gt_disable_ucode_clutpost) {

		clut_post->start_entry	= offset;
		clut_post->num_entries	= count;
		clut_post->colors	= (u_int *) GT_KVTOP((int) cmap);
		clut_post->table	= clut_id;

		if (flags & FB_KERNEL)
			cmd = HKKVC_UPDATE_CLUT;
		else
			cmd = HKKVC_UPDATE_CLUT | HKKVC_PAUSE_WITH_INTERRUPT;

		proto_kmcb.clut_info =
		    (Gt_clut_update *)GT_KVTOP((int) clut_post);

		if (gt_post_command(softc, cmd, &proto_kmcb)) {
			ret_code = EINVAL;
			goto out;
		}

		if ((!(flags & FB_KERNEL)) && (flags & FB_BLOCK)) {

			fbo_clut_ctrl *fbo_csr =
			    (fbo_clut_ctrl *)softc->mapped_va[MAP_FBO_CLUT_CTRL];

			/*
			 * The process wants to block until the update
			 * completes.
			 */
			gta_idle(softc, F_CLUT_HOLD);

			/*
			 * Check for PF not busy
			 */
			if (gt_check_pf_busy(softc)) {
				ret_code = EFAULT;
				goto out;
			}

			/* wait for the previous clut post to finish */
			CDELAY(!((fbo_csr->clut_csr0 & FBO_ENABLE_COPY_REQUEST)
				 || (fbo_csr->clut_csr1 &
				FBO_ENABLE_COPY_REQUEST)), GT_SPIN_LUT);

			if ((fbo_csr->clut_csr0 & FBO_ENABLE_COPY_REQUEST) ||
			    (fbo_csr->clut_csr1 & FBO_ENABLE_COPY_REQUEST)) {
				printf("CLUT_CSR is BUSY reset hardware\n");
				ret_code = EFAULT;
				goto out;
			}

			gt_clear_flags(softc, &softc->flags, F_CLUT_HOLD);
			wakeup(&gt_scheduler_flag);
		}
	} else {
		/*
		 * FE microcode is not running so
		 * kernel has to post this CLUT
		 */
		fbo_clut_ctrl *fbo_csr =
		    (fbo_clut_ctrl *)softc->mapped_va[MAP_FBO_CLUT_CTRL];

		fbo_clut_map *fbo_map =
		    (fbo_clut_map *)softc->mapped_va[MAP_FBO_CLUT_MAP];

		/*
		 * Check for PF not busy
		 */
		if (gt_check_pf_busy(softc)) {
			ret_code = EFAULT;
			goto out;
		}

		/* wait for the previous clut post to finish */

		CDELAY(!((fbo_csr->clut_csr0 & FBO_ENABLE_COPY_REQUEST) ||
		    (fbo_csr->clut_csr1 & FBO_ENABLE_COPY_REQUEST)),
		    GT_SPIN_LUT);

		if ((fbo_csr->clut_csr0 & FBO_ENABLE_COPY_REQUEST) ||
		    (fbo_csr->clut_csr1 & FBO_ENABLE_COPY_REQUEST)) {
			printf("CLUT_CSR is BUSY reset hardware\n");
			ret_code = EINVAL;
			goto out;
		}

		/* copy all the info to the shadow table */
		if (clut_id < 14) {

			/* overlay clut */
			for (i=0,j=offset; i< count; i++,j++)
				if (flags & FB_KERNEL)
				    fbo_map->fbo_clut8[clut_id].clut8_map[j] =
					softc->gt_sys_colors[i];
				else
				    fbo_map->fbo_clut8[clut_id].clut8_map[j] =
					softc->gt_user_colors[i];
		} else {
			for (i=0,j=offset; i < count; i++,j++)
				if (flags & FB_KERNEL)
					fbo_map->fbo_clut24.clut24_map[j] =
					   softc->gt_sys_colors[i];
				else
					fbo_map->fbo_clut24.clut24_map[j] =
					    softc->gt_user_colors[i];
		}
		fbo_csr->clut_csr0 |=
		    (FBO_ENABLE_COPY_REQUEST | FBO_ENABLE_ALL_INTERLEAVE);
		gt_sync = fbo_csr->clut_csr0;


		if (flags & FB_BLOCK) {

			/* wait for the previous clut post to finish */
			DELAY(100);

			/*
			 * Check for PF not busy
			 */
			if (gt_check_pf_busy(softc)) {
				ret_code = EFAULT;
				goto out;
			}

			CDELAY(!((fbo_csr->clut_csr0 &
			    FBO_ENABLE_COPY_REQUEST) ||
			    (fbo_csr->clut_csr1 & FBO_ENABLE_COPY_REQUEST)),
			    GT_SPIN_LUT);

			if ((fbo_csr->clut_csr0 & FBO_ENABLE_COPY_REQUEST) ||
			    (fbo_csr->clut_csr1 & FBO_ENABLE_COPY_REQUEST)) {
				printf("CLUT_CSR is BUSY reset hardware\n");
				ret_code = EINVAL;
				goto out;
			}

		}
	}

out:
	mutex_exit(&softc->pf_lock);

out_nopf:
	/*
	 * Wake processes that are waiting for posting CLUTs
	 */
	if (!(flags & FB_KERNEL)) {
		gta_run(softc, F_CLUT_HOLD);

		gt_clear_flags(softc, &softc->flags, F_CLUT_PEND);
		wakeup(&softc->wchan[WCHAN_CLUT]);
	}

	return (ret_code);
}


/*
 * Post the gamma palette
 */
static
gt_gamma_clutpost(softc, clutp)
	struct gt_softc *softc;
	struct fb_clut *clutp;
{
	u_int	count	= (u_int)clutp->count;
	u_int	offset	= (u_int)clutp->offset;
	u_int	flags	= (u_int)clutp->flags;
	u_char	tmp[3][GT_CMAP_SIZE];
	u_int	i, j;
	fbo_ramdac_map	*ramdac =
	    (fbo_ramdac_map *)softc->mapped_va[MAP_FBO_RAMDAC_CTRL];


	DEBUGT(TRACE_gt_ioctl, ("gt_gamma_clutpost:\n"));

	if (count < 1 || count > 256)
		return (EINVAL);

	if (flags & FB_KERNEL) {
		bcopy((caddr_t) clutp->red,   (caddr_t) tmp[0], count);
		bcopy((caddr_t) clutp->green, (caddr_t) tmp[1], count);
		bcopy((caddr_t) clutp->blue,  (caddr_t) tmp[2], count);
	} else {
		if (copyin((caddr_t) clutp->red,   (caddr_t) tmp[0], count) ||
		    copyin((caddr_t) clutp->green, (caddr_t) tmp[1], count) ||
		    copyin((caddr_t) clutp->blue,  (caddr_t) tmp[2], count))
			 return (EFAULT);
	}

	mutex_enter(&softc->pf_lock);

	if (gt_check_pf_busy(softc)) {
		mutex_exit(&softc->pf_lock);
		return (EINVAL);
	}

	/* Change  addr ptr to the starting  offset */
	ramdac->ramdac_addr_reg = offset;
	for (i=0; i < count; i++) {
		for (j=0; j < 3; j++)
			ramdac->ramdac_gamma_data_reg = tmp[j][i];
	}

	/*
	 * Keep a (sigh) shadow of the gamma table so that we can
	 * regamma degamma'd tables.  Here we just collapse the 
	 * three channels into one, assuming them all to be identical.
	 */
	if ((count == GT_CMAP_SIZE) &&
	    gt_server_check(softc) || gt_diag_check(softc)) {
		bcopy((caddr_t)tmp[0], (caddr_t)softc->gamma,
		    (u_int)GT_CMAP_SIZE);
		gt_set_flags(softc, &softc->flags, F_GAMMALOADED);
	}

	mutex_exit(&softc->pf_lock);

	return (0);
}


/*
 * Load a de-gamma table from the red colormap specified.  We just
 * as easily could have taken the green or the blue;  they should 
 * all be identical.
 */
static
gt_load_degamma(softc, vasco)
	struct gt_softc *softc;
	struct fb_clut *vasco;
{

	DEBUGT(TRACE_gt_ioctl, ("gt_load_degamma:\n"));

	if (!gt_server_check(softc) && !gt_diag_check(softc))
		return (EACCES);

	if (copyin((caddr_t)vasco->red, (caddr_t)softc->degamma, GT_CMAP_SIZE))
		return (EFAULT);
	else {
		gt_set_flags(softc, &softc->flags, F_DEGAMMALOADED);
		return (0);
	}
}


/*
 * Post the cursor palette
 */
static
gt_cursor_clutpost(softc, clutp)
	struct gt_softc *softc;
	struct fb_clut *clutp;
{
	u_int	count	= (u_int)clutp->count;
	u_int	offset	= (u_int)clutp->offset;
	u_int	flags	= (u_int)clutp->flags;
	u_char	tmp[3][GT_CMAP_SIZE];
	u_int	i, j;
	fbo_ramdac_map	*ramdac =
	    (fbo_ramdac_map *) softc->mapped_va[MAP_FBO_RAMDAC_CTRL];


	DEBUGT(TRACE_gt_ioctl, ("gt_cursor_clutpost:\n"));

	if (offset != 0 && offset != 1)
		return (EINVAL);

	if (count < 1 || count > 2)
		return (EINVAL);

	if (flags & FB_KERNEL) {
		bcopy((caddr_t) clutp->red,   (caddr_t) tmp[0], count);
		bcopy((caddr_t) clutp->green, (caddr_t) tmp[1], count);
		bcopy((caddr_t) clutp->blue,  (caddr_t) tmp[2], count);
	} else {
		if (copyin((caddr_t) clutp->red,   (caddr_t) tmp[0], count) ||
		    copyin((caddr_t) clutp->green, (caddr_t) tmp[1], count) ||
		    copyin((caddr_t) clutp->blue,  (caddr_t) tmp[2], count))
			 return (EFAULT);
	}

	/* copy into shadow */

	mutex_enter(&softc->pf_lock);

	mutex_enter(&softc->softc_lock);

	if (count == 2) {
		/* Posting both bg/fg */
		for (i=0; i < 2; i++) {
			for (j=0; j < 3; j++)
				softc->shadow_cursor[j][i] = tmp[j][i];
			}
	} else {
		if (offset) {
			/* Only fg color */
			for (j=0; j < 3; j++)
				softc->shadow_cursor[j][1] = tmp[j][0];
		} else {
			/* Only bg color */
			for (j=0; j < 3; j++)
				softc->shadow_cursor[j][0] = tmp[j][0];
		}
	}

	mutex_exit(&softc->softc_lock);

	/*
	 * The process wants to block until the update
	 * completes.
	 */
	gta_idle(softc, F_CLUT_HOLD);

	if (gt_check_pf_busy(softc)) {
		mutex_exit(&softc->pf_lock);
		return (EINVAL);
	}

	mutex_enter(&softc->softc_lock);

	/*
	 * zero the addr ptr offset. always write all of the
	 * cursor palette registers
	 */

	if (!gt_test_mp) {

	    ramdac->ramdac_addr_reg = 0;

	    /* zero out the transparent regs */
	    for (i=0; i < 6; i++)
		    ramdac->ramdac_cursor_data_reg = 0;

	    /* Load the cursor bg/fg color */
	    for (i=0; i < 2; i++) {
		    for (j=0; j < 3; j++) {
			    ramdac->ramdac_cursor_data_reg =
				softc->shadow_cursor[j][i];
		    }
	    }
	}

	mutex_exit(&softc->softc_lock);

/*	gt_clear_flags(softc, &softc->flags, F_CLUT_HOLD); */

	gta_run(softc, F_CLUT_HOLD);

	mutex_exit(&softc->pf_lock);

	return (0);
}


/*
 * Post commands to the GT
 */
static
gt_post_command(softc, cmd, proto)
	struct gt_softc *softc;
	u_int		 cmd;
	Hkvc_kmcb	*proto;
{
	struct gt_kmcblist *qptr;
	struct Hkvc_kmcb   *kptr;

	/*
	 * Allocate a kmcb request element
	 */
	qptr = (struct gt_kmcblist *)kmem_zalloc(sizeof (*qptr),
	    KM_SLEEP);
			/* XXX test result */
	cv_init(&qptr->wchan, "kmcblist cv", CV_DRIVER, softc->iblkc);

	kptr = &qptr->q_mcb;

	/*
	 * Transfer data from the prototype kmcb to the request element.
	 */
	kptr->command = cmd;

	if (cmd & (HKKVC_SET_IMAGE_WLUT_BITS	|
	    HKKVC_UPDATE_WLUT			|
	    HKKVC_UPDATE_CLUT			|
	    HKKVC_LOAD_USER_MCB			|
	    HKKVC_SET_FB_SIZE			|
	    HKKVC_SET_LIGHT_PEN_PARAMETERS	|
	    HKKVC_LOAD_CONTEXT)) {

		if (proto == (Hkvc_kmcb *) NULL_XXX) {
			printf("gt post kmcb:  missing data\n");
			kmem_free((caddr_t)qptr, sizeof (*qptr));
			return (1);
		}

		kptr->wlut_image_bits	 = proto->wlut_image_bits;
		kptr->wlut_info		 = proto->wlut_info;
		kptr->clut_info		 = proto->clut_info;
		kptr->fb_width		 = proto->fb_width;
		kptr->screen_width	 = proto->screen_width;
		kptr->screen_height	 = proto->screen_height;
		kptr->light_pen_enable	 = proto->light_pen_enable;
		kptr->light_pen_distance = proto->light_pen_distance;
		kptr->light_pen_time	 = proto->light_pen_time;
	}

	mutex_enter(&gt_sched_lock);

	/*
	 * Enqueue the new request at the *end* of the queue
	 * and wakeup the GT command daemon.
	 */
	GT_OLIST_INSERT_PREV(&gt_kmcbhead, qptr, gt_kmcblist, q_list);

	wakeup(&gt_scheduler_flag);

	if (cmd & HKKVC_PAUSE_WITH_INTERRUPT) {
		qptr->q_flags |= KQ_BLOCK;
#ifdef GT_USE_COND_VAR
		cv_wait(&qptr->wchan, &gt_sched_lock);
#else
		(void) sleep((caddr_t)qptr, PZERO-1);
#endif
	}

	mutex_exit(&gt_sched_lock);

	return (0);
}


/*
 * Allocate the FCS
 */
static
gt_fcsalloc(softc, data, copyinfun, copyoutfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
	int	(*copyoutfun)();
{
	struct fb_fcsalloc  fcsptr;
	struct table_type  *tp     = softc->fcs_table;
	int index;
	int error;

	DEBUGT(TRACE_gt_ioctl, ("gt_fcsalloc:\n"));

	if (error = COPY(copyinfun, data, &fcsptr, sizeof(struct fb_fcsalloc)))
	    return (error);

	for (index=0; index<NFCS; index++, tp++) {
		if (!(tp->tt_flags & TT_USED))
			break;
	}

	if (index == NFCS)
		return (ENOMEM);

	mutex_enter(&softc->softc_lock);

	tp->tt_flags |= TT_USED;
	tp->tt_refcount++;

	gt_alloc_sr(softc, curproc->p_pid, RT_FCS, index, 1);

	mutex_exit(&softc->softc_lock);

	fcsptr.index = index;

	error = COPY(copyoutfun, &fcsptr, data, sizeof(struct fb_fcsalloc));

	return (error);
}


/*
 * Deallocate the FCS
 */
static
gt_fcsfree(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
{
	struct fb_fcsalloc   *fcsptr   = (struct fb_fcsalloc *) data;
	int		      index    = (int) fcsptr->index;
	u_int		      sr_found = 0;
	struct 	proc_linkedlist *found;
	struct shared_resource *srptr, *prev;
	int		      error;

	DEBUGT(TRACE_gt_ioctl, ("gt_fcsfree:\n"));

	if (error = COPY(copyinfun, data, &fcsptr, sizeof(struct fb_fcsalloc)))
		return (error);

	found = gt_find_proc_link(softc->proc_list, curproc->p_pid);
	if (found == NULL_XXX)
		return (EINVAL);

	prev = srptr = found->pll_sr;
	while (srptr != NULL_XXX && !(sr_found)) {
		if ((srptr->shr_type==RT_FCS) && (srptr->shr_base==index)) {
			sr_found = 1;
		} else {
			prev  = srptr;
			srptr = srptr->shr_next;
		}
	}

	if (!sr_found)
		return (EINVAL);

	gt_decrement_refcount(softc, RT_FCS, index, 1);

	if (srptr == found->pll_sr)
		found->pll_sr = srptr->shr_next;
	else
		prev->shr_next = srptr->shr_next;

	kmem_free((caddr_t)srptr, sizeof (*srptr));

	return (0);
}


/*
 * Give server-process privilege to the current process
 *
 * XXX: see security hole comment with gt_setdiagmode.
 */
static
gt_setserver(softc)
	struct gt_softc *softc;
{
	if (softc->server_proc != (short) 0)
		return (EINVAL);

	DEBUGT(TRACE_gt_ioctl, ("gt_setserver:\n"));

	mutex_enter(&softc->softc_lock);

	softc->server_proc = curproc->p_pid;

	mutex_exit(&softc->softc_lock);

	return (0);
}


static void
gt_server_free(softc)
	struct gt_softc *softc;
{
	DEBUGT(TRACE_gt_ioctl, ("gt_server_free:\n"));

	softc->server_proc = (short) 0;
}


/*
 * Give the current process the GT diagnostic privilege.
 *
 * XXX: There is a bit of a security hole here:  we identify the current
 * process as having diagnostic privilege by entering its pid in a table.
 * We clear that table entry when any address space segments that have been
 * set up by the GT segment driver are torn down.  If the current process
 * exits without ever having set up any GT memory type 1 segments, its
 * pid won't be cleared from the table.  The next process that gets assigned
 * that pid gets diagnostic privilege without even asking.
 *
 * The same type of hole exists for server privilege.
 */
static
gt_setdiagmode(softc)
	struct gt_softc *softc;
{
	int   got_avail = 0;
	int   i, avail_index;
	short pid;

	DEBUGT(TRACE_gt_ioctl, ("gt_setdiagmode:\n"));

	for (i=0; i < MAX_DIAG_PROC; i++) {
		pid = softc->diag_proc_table[i];

		if (pid == (short)0) {
			got_avail   = 1;
			avail_index = i;

		} else if (pid == curproc->p_pid) {
			return (0);
		}
	}


	if (got_avail) {
			mutex_enter(&softc->softc_lock);
			softc->diag_proc_table[avail_index] = curproc->p_pid;
			softc->diag_proc++;
			mutex_exit(&softc->softc_lock);
			return (0);
	} else
		return (EINVAL);
}


static void
gt_diag_free(softc)
	struct gt_softc *softc;
{
	int i;

	DEBUGT(TRACE_gt_ioctl, ("gt_diag_free:\n"));

	for (i=0; i < MAX_DIAG_PROC; i++) {
		if (softc->diag_proc_table[i] == curproc->p_pid) {
			softc->diag_proc_table[i] = (short)0;
			softc->diag_proc--;
		}
	}
}


/*
 * Initialize the WID partition register
 */
static
gt_setwpart(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
{
	u_int		no_of_bits;
	Hkvc_kmcb	proto_kmcb;
	u_int		cmd;
	int		error;

	DEBUGT(TRACE_gt_ioctl, ("gt_setwpart:\n"));

	if (error = COPY(copyinfun, data, &no_of_bits, sizeof(int)))
		return (error);

	if (softc->server_proc == (short) 0 || gt_server_check(softc)) {
		if (no_of_bits > NWID_BITS)
			return (EINVAL);

		mutex_enter(&softc->softc_lock);

		softc->wlut_wid_part = no_of_bits;
		softc->wid_overlay_cnt =
			gt_power_table[NWID_BITS - no_of_bits];
		softc->wid_image_cnt = gt_power_table[no_of_bits];

		mutex_exit(&softc->softc_lock);
		/*
		 * Tell the FE about the new WID partition
		 */
		if (softc->flags & F_UCODE_RUNNING && !gt_disable_ucode_setwpart) {
			cmd = HKKVC_SET_IMAGE_WLUT_BITS |
			      HKKVC_PAUSE_WITH_INTERRUPT;

			proto_kmcb.wlut_image_bits = no_of_bits;

			if (gt_post_command(softc, cmd, &proto_kmcb))
				return (EINVAL);
		} else
			return (EINVAL);
	} else
		return (EINVAL);

	return (0);
}


/*
 * Returns the value in the WID partition register
 */
static
gt_getwpart(softc, data, copyoutfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyoutfun)();
{
	int error;

	DEBUGT(TRACE_gt_ioctl, ("gt_getwpart:\n"));

	error = COPY(copyoutfun, &softc->wlut_wid_part, data, sizeof(int));

	return (error);
}


/*
 * Initialize the overlay clut partition
 */
static
gt_setclutpart(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
{
	u_int	no_of_cluts;
	int	error;

	DEBUGT(TRACE_gt_ioctl, ("gt_setclutpart:\n"));

	if (error = COPY(copyinfun, data, &no_of_cluts, sizeof(u_int)))
	    return (error);

	if (!(gt_diag_check(softc)))
		return (EACCES);

	if (no_of_cluts>NCLUT_8)
		return (EINVAL);

	mutex_enter(&softc->softc_lock);

	softc->clut_part_total = no_of_cluts;

	mutex_exit(&softc->softc_lock);

	return (0);
}


/*
 * Read back the overlay clut partition
 */
static
gt_getclutpart(softc, data, copyoutfun)
	struct gt_softc *softc;
	caddr_t data;
	int (*copyoutfun)();
{
	u_int	result;
	int	error;

	DEBUGT(TRACE_gt_ioctl, ("gt_getclutpart:\n"));

	if (!(gt_server_check(softc)))
		return (EACCES);

	result = softc->clut_part_total;
	if (error = COPY(copyoutfun, &result, data, sizeof(u_int)))
	    return (error);

	return (0);
}


/*
 * Enable/Disable lightpen
 */
static
gt_lightpenenable(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
{
	int	  enable;
	u_int	  cmd;
	Hkvc_kmcb proto_kmcb;
	int	  error;

	if (error = COPY(copyinfun, data, &enable, sizeof(int)))
	    return (error);

	if (enable)
		softc->light_pen_enable = 1;
	else
		softc->light_pen_enable = 0;

	proto_kmcb.light_pen_enable   = softc->light_pen_enable;
	proto_kmcb.light_pen_distance = softc->light_pen_distance;
	proto_kmcb.light_pen_time     = softc->light_pen_time;

	cmd = HKKVC_SET_LIGHT_PEN_PARAMETERS | HKKVC_PAUSE_WITH_INTERRUPT;

	if (gt_post_command(softc, cmd, &proto_kmcb))
		return (EFAULT);

	return (0);
}


/*
 * Initialize the lightpen parameters
 */
static
gt_setlightpenparam(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t		data;
	int	(*copyinfun)();
{
	struct fb_lightpenparam	param;
	Hkvc_kmcb proto_kmcb;
	u_int	  cmd;
	int	  error;

	if (error = COPY(copyinfun, data, &param,
		    sizeof(struct fb_lightpenparam)))
	    return (error);

	if (param.pen_distance)
		softc->light_pen_distance = param.pen_distance;

	if (param.pen_time)
		softc->light_pen_time = param.pen_time;

	proto_kmcb.light_pen_enable = softc->light_pen_enable;
	proto_kmcb.light_pen_distance = softc->light_pen_distance;
	proto_kmcb.light_pen_time     = softc->light_pen_time;

	cmd = HKKVC_SET_LIGHT_PEN_PARAMETERS | HKKVC_PAUSE_WITH_INTERRUPT;

	if (gt_post_command(softc, cmd, &proto_kmcb))
		return (EFAULT);

	return (0);
}


/*
 * Readback the lightpen parameters
 */
static
gt_getlightpenparam(softc, data, copyoutfun)
	struct gt_softc *softc;
	caddr_t data;
	int (*copyoutfun)();
{
	struct fb_lightpenparam	param;
	int	error;

	param.pen_distance = softc->light_pen_distance;
	param.pen_time	   = softc->light_pen_time;

	if (error = COPY(copyoutfun, &param, data,
		    sizeof(struct fb_lightpenparam)))
	    return (error);

	return (0);
}


/*
 * Register the monitor-specific width, height and frame-buffer
 * width register value with the GT frontend.
 */
static
gt_setmonitor(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int	(*copyinfun)();
{

	fbi_reg	 *fbi_reg_p	= (fbi_reg *)softc->mapped_va[MAP_FBI_REG];
	rp_host  *rp_host_p	= (rp_host *)softc->mapped_va[MAP_RP_HOST_CTRL];
	int       type;
	u_int	  cmd;
	Hkvc_kmcb proto_kmcb;
	int	  error;

	DEBUGT(TRACE_gt_ioctl, ("gt_setmonitor:\n"));

	if (!gt_diag_check(softc))
		return (EACCES);

	if (error = COPY(copyinfun, data, &type, sizeof(int)))
	    return (error);

	if (type >= NGT_MONITORS)
		return (EINVAL);

	mutex_enter(&softc->pf_lock);

	/*
	 * ioctl overrides OpenBoot PROM's values
	 */
	if (type != -1) {
		struct gt_monitor *mp = &gt_monitor[type];
		u_int host_state_is_set;

		mutex_enter(&softc->hdw_lock);
		mutex_enter(&softc->softc_lock);

  		softc->monitor_width = mp->gtm_fbtype.fb_width;
		softc->monitor_height = mp->gtm_fbtype.fb_height;
		softc->monitor_type = type;

		/*
		 * Store override value into the FB width register
		 */
		host_state_is_set = rp_host_p->rp_host_csr_reg & 0x1;
		rp_host_p->rp_host_csr_reg |= 1;

		mutex_exit(&softc->softc_lock);
		mutex_exit(&softc->hdw_lock);

		if (gt_check_pf_busy(softc)) {
			mutex_exit(&softc->pf_lock);
			return (EFAULT);
		}

		mutex_enter(&softc->hdw_lock);
		mutex_enter(&softc->softc_lock);

		fbi_reg_p->fbi_reg_fb_width = mp->gtm_fbwidth;

		if (host_state_is_set == 0)
			rp_host_p->rp_host_csr_reg &= ~0x1;

		mutex_exit(&softc->softc_lock);
		mutex_exit(&softc->hdw_lock);
	}

	proto_kmcb.screen_width  = softc->monitor_width;
	proto_kmcb.screen_height = softc->monitor_height;
	proto_kmcb.fb_width      = gt_monitor[softc->monitor_type].gtm_fbwidth;

	/*
	 * Now inform the FE microcode.
	 */
	cmd = HKKVC_SET_FB_SIZE | HKKVC_PAUSE_WITH_INTERRUPT;
	if (gt_post_command(softc, cmd, &proto_kmcb)) {
		mutex_exit(&softc->pf_lock);
		return (EINVAL);
	}

	mutex_exit(&softc->pf_lock);
	return (0);
}


/*
 * Fetch the monitor-type from the FB_WIDTH register in PP
 */
static
gt_getmonitor(softc, data, copyoutfun)
	struct gt_softc *softc;
	caddr_t data;
	int (*copyoutfun)();
{
	u_int	result;
	int	error;

	DEBUGT(TRACE_gt_ioctl, ("gt_getmonitor:\n"));

	if (softc->monitor_type >= NGT_MONITORS)
		return (EINVAL);

	result = gt_monitor[softc->monitor_type].gtm_fbwidth;

	if (error = COPY(copyoutfun, &result, data, sizeof(u_int)))
	    return (error);

	return (0);
}


/*
 * Fetch or store the gamma value
 */
static
gt_setgamma(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int (*copyinfun)();
{
	struct fb_setgamma fbs;
	int	error;

	DEBUGT(TRACE_gt_ioctl, ("gt_setgamma:\n"));

	if (error = COPY(copyinfun, data, &fbs, sizeof(struct fb_setgamma)))
	    return (error);

	if (gt_server_check(softc) || gt_diag_check(softc)) {

		mutex_enter(&softc->softc_lock);

		softc->gammavalue = fbs.fbs_gamma;

		gt_set_flags_nlock(softc, &softc->flags, F_GAMMASET);

		if (fbs.fbs_flag & FB_DEGAMMA)
			gt_set_flags_nlock(softc, &softc->flags, F_VASCO);
		else
			gt_clear_flags_nlock(softc, &softc->flags, F_VASCO);

		mutex_exit(&softc->softc_lock);

		return (0);
	} else
		return (EACCES);
}


static
gt_getgamma(softc, data, copyoutfun)
	struct gt_softc *softc;
	caddr_t data;
	int (*copyoutfun)();
{
	struct fb_setgamma fbs;
	int	error, retval;

	DEBUGT(TRACE_gt_ioctl, ("gt_getgamma:\n"));

	if (softc->flags & F_GAMMASET) {
		fbs.fbs_gamma = softc->gammavalue;
		fbs.fbs_flag  = (softc->flags&F_VASCO) ?
		    FB_DEGAMMA:FB_NO_DEGAMMA;

		retval = 0;
	} else {
		fbs.fbs_gamma = (float) 0.0;
		fbs.fbs_flag  = 0;

		retval = EINVAL;
	}

	if (error = COPY(copyoutfun, &fbs, data, sizeof(struct fb_setgamma)))
	    return (error);
	
	return (retval);
}


static
gt_sgversion(softc, data, flag, copyinfun, copyoutfun)
	struct gt_softc *softc;
	caddr_t data;
	int flag;
	int (*copyinfun)();
	int (*copyoutfun)();
{
	struct gt_version gtv;
	int	error;

	DEBUGT(TRACE_gt_ioctl, ("gt_sgversion:\n"));

	if (flag == 0) {
		if (error = COPY(copyinfun, data, &gtv,
			    sizeof(struct gt_version)))
		    return (error);
		if (gt_diag_check(softc) == 0)
			return (EINVAL);
		else {
			mutex_enter(&softc->softc_lock);
			softc->gt_version = gtv;
			mutex_exit(&softc->softc_lock);
		}
	} else {
		if (error = COPY(copyoutfun, &softc->gt_version, data,
			    sizeof(struct gt_version)))
		    return (error);
	}

	return (0);
}


/*
 * Set up bwtwo mode
 */
static
gt_fbiosattr(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t data;
	int (*copyinfun)();
{
	struct fbsattr	sattr;
	int	error;

	DEBUGT(TRACE_gt_ioctl, ("gt_fbiosattr:\n"));

	if (error = COPY(copyinfun, data, &sattr, sizeof(struct fbsattr)))
	    return (error);

	mutex_enter(&softc->softc_lock);

	softc->gattr->sattr.emu_type = sattr.emu_type;
	softc->gattr->sattr.flags = sattr.flags;

	if (softc->gattr->sattr.emu_type == FBTYPE_SUN2BW) {
		softc->gattr->fbtype.fb_type   = FBTYPE_SUN2BW;
		softc->gattr->fbtype.fb_height = softc->monitor_height;
		softc->gattr->fbtype.fb_width  = 2048;
		softc->gattr->fbtype.fb_depth  = 1;
		softc->gattr->fbtype.fb_cmsize = 2;
		softc->gattr->fbtype.fb_size = (softc->monitor_height*2048)/8;
	} else {
		gt_set_gattr_fbtype(softc);
	}
	
	if (sattr.flags & FB_ATTR_DEVSPECIFIC)
		bcopy((char *) sattr.dev_specific,
		     (char *) softc->gattr->sattr.dev_specific,
		     sizeof(sattr.dev_specific));

	/* under new ownership */
	softc->owner = curproc;
	softc->gattr->owner = (int) curproc->p_pid;

	mutex_exit(&softc->softc_lock);

	return (0);
}


/*
 * Return the frame buffer mode
 */
static
gt_fbiogattr(softc, data, copyoutfun)
	struct gt_softc *softc;
	caddr_t data;
	int     (*copyoutfun)();
{
	int	error;
	
	/*
	 * set owner if not owned or if previous owner is dead
	 */


	DEBUGT(TRACE_gt_ioctl, ("gt_fbiogattr:\n"));

	mutex_enter(&softc->softc_lock);

	if (softc->owner == NULL_XXX || softc->owner->p_stat == NULL_XXX ||
	    (int) softc->owner->p_pid != softc->gattr->owner) {
		softc->owner = curproc;
		softc->gattr->owner = (int) curproc->p_pid;
		gt_set_gattr_fbtype(softc);
	}

	mutex_exit(&softc->softc_lock);

	if (error = COPY(copyoutfun, softc->gattr, data,
		    sizeof(struct fbgattr)))
	    return (error);

	return (0);
}


static void
gt_set_gattr_fbtype(softc)
	struct gt_softc *softc;
{
	softc->gt_attr = gt_attrdefault;
	softc->gt_attr.fbtype = gt_monitor[softc->monitor_type].gtm_fbtype;
	softc->gattr = &softc->gt_attr;
}


/*
 * Load the KMCB pointer into FE memory and initialize the FE.
 * Expected to be used only by gtconfig.
 */
static
gt_loadkmcb(softc)
	struct gt_softc *softc;
{
	fe_ctrl_sp	*fep = softc->fe_ctrl_sp_ptr;
	Hkvc_kmcb	*kmcbp = (Hkvc_kmcb *) &softc->kmcb;
	fe_i860_sp	*fe_i860_regs = (fe_i860_sp *) softc->mapped_va[MAP_FE_I860];

	DEBUGT(TRACE_gt_loadkmcb, ("Entered gt_loadkmcb(0x%x)\n", softc));
	/*
	 * restrict this to a diagnostic-mode process
	 */
	if (gt_diag_check(softc) == 0)
		return (EINVAL);

	/*
	 * We may be reloading code on a running system, so we need
	 * to clean up accelerator resources here.
	 */
	gta_reset_accelerator(softc);

	gt_init_kmcb(softc);	/* XXX: move this to general initialization */

	/*
	 * Store the kmcb`s physical address into the test register,
	 * release the FE hold, and assert the FE go bit to start
	 * the frontend executing.
	 */
	mutex_enter(&softc->hdw_lock);
	fep->fe_test_reg	 =  (u_int)GT_KVTOP((int)kmcbp);
	fe_i860_regs->fe_hold	&= ~FE_HOLD;

	if (fe_i860_regs->fe_hold & FE_HLDA) {
		mutex_exit(&softc->hdw_lock);
		printf("gt_loadkmcb error: ~FE_HOLD not acknowledged\n");
		return (EINVAL);
	}

	fep->fe_hcr |= FE_GO;
	mutex_exit(&softc->hdw_lock);

	/*
	 * Enable interrupts
	 */
	gt_enable_intr(softc, HISR_ENABMASK);


	/*
	 * Solicit an interrupt from the frontend microcode.  Having
	 * gotten it, we shall assume that the frontend is initialized
	 * and running.
	 */
	gt_set_flags(softc, &softc->flags, F_UCODE_RUNNING);
	if (gt_post_command(softc, (u_int)HKKVC_PAUSE_WITH_INTERRUPT,
	    (Hkvc_kmcb *)0)) {
		gt_clear_flags(softc, &softc->flags, F_UCODE_RUNNING);
		return (EINVAL);
	}

	DEBUGT(TRACE_gt_loadkmcb, ("Exited gt_loadkmcb(0x%x) = 0\n", softc));
	return (0);
}


/*
 * Initialize the kernel MCB structure.
 * Make the softc struct non-cacheable.
 * XXX: separate these two functions
 */
static void
gt_init_kmcb(softc)
	struct gt_softc *softc;
{
	Hkvc_kmcb *kmcb = (Hkvc_kmcb *) &softc->kmcb;
	u_char    *cp, *lp;

	cp = (u_char *) softc;
	lp = (u_char *) softc + sizeof (struct gt_softc);

	for (; cp < lp; cp += MMU_PAGESIZE)
		gt_setnocache((caddr_t)cp, GT_GET_MUTEX);


#ifndef BELOW_TOP_32M_HACK
	cp = (u_char *) gt_printbuffer;
	lp = (u_char *) gt_printbuffer + gt_printbuffer_size;

	for (; cp < lp; cp += MMU_PAGESIZE)
		gt_setnocache((caddr_t)cp, GT_GET_MUTEX);
#endif

	kmcb->magic   = HK_KMCB_MAGIC;
	kmcb->version = HK_KMCB_VERSION;
	kmcb->print_buffer = (u_int *) GT_KVTOP((int) softc->printbuf);
}


/*
 * Register this process as an accelerator user.
 *
 * Create an at_proc struct for this process.  Record the address
 * of the process's umcb and return the addresses of his uvcr and svcr.
 */
static
gt_connect(softc, data, dev, copyinfun, copyoutfun)
	struct gt_softc *softc;
	caddr_t data;
	dev_t   dev;
	int	(*copyinfun)();
	int	(*copyoutfun)();
{
	struct gt_connect  iop;
	struct at_proc     *ap;
	dev_t  device;
	u_int  vaddr;
	int    error, retval, portflag;

	DEBUGT(TRACE_gt_ioctl, ("gt_connect:\n"));

	/*
	 * Make a portless device number
	 */
	device = makedevice(getmajor(dev), getminor(dev) & ~GT_ACCEL_PORT);
	portflag = (getminor(dev) & GT_ACCEL_PORT) ? GTA_DEV : 0;

	if (!(softc->flags & F_UCODE_RUNNING))
		return (EINVAL);

	/*
	 * Ensure that this process hasn't already registered
	 * itself as an accelerator user.
	 */
	if (gta_findproc(softc) != (struct at_proc *)NULL_XXX)
		return (EINVAL);

	if (error = COPY(copyinfun, data, &iop, sizeof(struct gt_connect)))
	    return (error);

	/*
	 * Create the at_proc struct and hang it on the list
	 * of accelerator processes.
	 */
	ap = (struct at_proc *) kmem_zalloc(sizeof (*ap), KM_SLEEP);
			/* XXX test result */

	ap->ap_softc = softc;
	ap->ap_proc  = curproc;
	ap->ap_pid   = curproc->p_pid;
	ap->ap_as    = curproc->p_as;
	ap->ap_umcb  = iop.gt_pmsgblk;

	GT_OLIST_HEAD_INIT(ap, at_proc, ap_list);

	ap->ap_lvl1  = (struct gt_lvl1 *)
	    kmem_getpages(btopr(sizeof (struct gt_lvl1)), KM_SLEEP);

	gt_setnocache((caddr_t)ap->ap_lvl1, GT_GET_MUTEX);
	bzero((caddr_t)ap->ap_lvl1, sizeof (struct gt_lvl1));

	/*
	 * A little paranoia here.  Make sure the user's mcb
	 * shows the GT as user-stopped.
	 */
	(void) suword((int *) &ap->ap_umcb->gt_stopped, HK_USER_STOPPED);


	/*
	 * Give the caller the virtual addresses of his user and signal
	 * VCRs.  Make sure that he doesn't have loaded translations to
	 * them so that we can detect when he references them.
	 *
	 * Kludge Alert:  we need to transmit the *real* device number
	 * to the segmap driver, but don't have a good way of doing so.
	 * With apologies to the reader, we add the minor device type
	 * to the len argument and strip it out in the segmap driver.
	 */
	if (gt_segmap(device,
	    gt_map_array[MAP_FE_HFLAG2].vaddr,
	    curproc->p_as,
	    (caddr_t *) &vaddr,
	    (sizeof (struct fe_page_2)) | portflag,
	    (u_int) PROT_READ|PROT_WRITE|PROT_USER,
	    (u_int) PROT_READ|PROT_WRITE|PROT_USER,
	    (u_int) MAP_PRIVATE,
	    (struct cred *) NULL_XXX) == -1) {
		retval = EINVAL;
		goto gt_connect_copyout;
	}
	iop.gt_puvcr = ap->ap_uvcr = &((struct fe_page_2 *)vaddr)->fe_hflag_2;
/*	hat_unload(curproc->p_as, (caddr_t) vaddr, sizeof (struct fe_page_2));*/

	if (gt_segmap(device,
	    gt_map_array[MAP_FE_HFLAG1].vaddr,
	    curproc->p_as,
	    (caddr_t *) &vaddr,
	    (sizeof (struct fe_page_1)) | portflag,
	    (u_int) PROT_READ|PROT_WRITE|PROT_USER,
	    (u_int) PROT_READ|PROT_WRITE|PROT_USER,
	    (u_int) MAP_PRIVATE,
	    (struct cred *) NULL_XXX) == -1) {
		retval = EINVAL;
		goto gt_connect_copyout;
	}
	iop.gt_psvcr = ap->ap_svcr = &((struct fe_page_1 *)vaddr)->fe_hflag_1;
/*	hat_unload(curproc->p_as, (caddr_t) vaddr, sizeof (struct fe_page_1));*/

	gt_set_flags(softc, &ap->ap_flags, (GTA_CONNECT | GTA_VIRGIN));
	GT_OLIST_INSERT_NEXT(softc->at_head, ap, at_proc, ap_list);
	retval = 0;

gt_connect_copyout:
	if (error = COPY(copyoutfun, &iop, data, sizeof(struct gt_connect)))
	    return (error);

	return (retval);
}


/*
 * Unregister this process as an accelerator user
 */
static
gt_disconnect(softc)
	struct gt_softc *softc;
{
	struct at_proc *ap;

	DEBUGT(TRACE_gt_ioctl, ("gt_disconnect:\n"));

	ap = gta_findproc(softc);

	if (ap != NULL_at_proc_p && !(ap->ap_flags & GTA_EXIT)) {
		mutex_enter(&gt_sched_lock);
		gta_exit(ap);
		mutex_exit(&gt_sched_lock);
	}

	return (0);
}


/*
 * Terminate the accelerator thread:
 *
 *	- remove the at_proc struct from the accelerator process list.
 *	- unmap the user VCR pages.
 *	- free the page tables.
 *	- free the GT dvmamap elements
 *	- free the at_struct element.
 */
static void
gta_exit(ap)
	struct at_proc *ap;
{
	struct gt_softc    *softc;
	struct seg	   *seg;
	struct gta_dvmamap *map, *maphead, *nxtmap;

	softc = ap->ap_softc;

	DEBUGT(TRACE_gt_debug, ("gta_exit:\n"));

	if (ap->ap_flags & GTA_EXIT)
		return;

	ASSERT2(MUTEX_HELD(&gt_sched_lock) && mutex_owned(&gt_sched_lock));

	gt_set_flags(softc, &ap->ap_flags, GTA_EXIT);

	/*
	 * Ensure that the accelerator isn't running
	 * display lists for this process.
	 */
	while (softc->at_curr == ap) {
	    wakeup(&gt_scheduler_flag);
#ifdef GT_USE_COND_VAR
	    cv_wait(&softc->wchan[WCHAN_SUSPEND],&gt_sched_lock);
#else
	    (void) sleep(&softc->wchan[WCHAN_SUSPEND], PZERO+1);
#endif
	}

	GT_OLIST_REMOVE(ap, at_proc, ap_list);

	seg = as_segat(ap->ap_as, (caddr_t)ap->ap_svcr);
	if (seg != (struct seg *)NULL_XXX) {
		if (seg == softc->svcrseg)
			softc->svcrseg = (struct seg *)NULL_XXX;

		if (gt_validthread(softc, ap) &&
		    /* KK needs work */
		    (!(ap->ap_proc->p_tlist->t_flag & LWPEXIT)))
			(void) seggt_unmap(seg, seg->s_base, seg->s_size);
	}

	seg = as_segat(ap->ap_as, (caddr_t)ap->ap_uvcr);
	if (seg != (struct seg *)NULL_XXX) {
		if (seg == softc->uvcrseg)
			softc->uvcrseg = (struct seg *)NULL_XXX;

		if (gt_validthread(softc, ap) &&
		    /* KK needs work */
		    (!(ap->ap_proc->p_tlist->t_flag & LWPEXIT)))
			(void) seggt_unmap(seg, seg->s_base, seg->s_size);
	}

	mutex_enter(&gt_dvma_lock);

	gt_freept(ap);

	maphead = &gta_dvmabusy;
	nxtmap  = GT_OLIST_NEXT(maphead, gta_dvmamap, gtm_list);

	while (nxtmap != maphead) {
		map = nxtmap;
		nxtmap = GT_OLIST_NEXT(nxtmap, gta_dvmamap, gtm_list);

		if (map->gtm_as == ap->ap_as)
			gt_freemap(map);
	}

	mutex_exit(&gt_dvma_lock);

#ifdef DWP	/* fields no longer exist - figure out what to do about them */
	if (ap->ap_flags & GTA_SWLOCK)
		ap->ap_proc->p_swlocks--;

	ap->ap_as->a_hatcallback = 0;
#endif

	kmem_free((caddr_t)ap, sizeof (*ap));
}


/*
 * Free page tables
 */
static void
gt_freept(ap)
	struct at_proc *ap;
{
	struct gt_lvl1 *lvl1;
	struct gt_lvl2 **lvl2;
	int i;

	lvl1 = ap->ap_lvl1;
	lvl2 = lvl1->gt_lvl2;

	/*
	 * Return any level 2 tables
	 */
	for (i=0; i<GT_ENTRIES_PER_LVL1; i++, lvl2++) {
		if (*lvl2 != (struct gt_lvl2 *)NULL_XXX) {
			kmem_freepages((caddr_t) *lvl2,
			    btopr(sizeof (struct gt_lvl2)));
		}
	}

	/*
	 * And the level 1 table
	 */
	kmem_freepages((caddr_t) lvl1, btopr(sizeof (struct gt_lvl1)));
}


/*
 * Remove a GT dvmamap element from the active lists.
 */
static void
gt_freemap(map)
	struct gta_dvmamap *map;
{
	struct page	 *pp;
#ifndef sun4m
	struct seg	 *seg;
	caddr_t		  addr;
	int		  s;
	struct pte	  pte;
	extern struct as  kas;
	extern struct seg kseg;
#endif	/* sun4m */

#ifdef GT_STATISTICS_ON
	gtstat.gs_freemap++;
#endif GT_STATISTICS_ON

	/*
	 * Remove it from the hash table and from the busy list.
	 */
	gta_hash_delete(map);
	GT_OLIST_REMOVE(map, gta_dvmamap, gtm_list);

	pp = map->gtm_pp;

#ifdef GT_USE_HAT_MUTEX
	mutex_enter(&hat_mutex);
#else
	/* s = splvm(); */
#endif

	/*
	 * Release the kernel mapping
	 */
#ifndef sun4m
	addr = gta_dvmaspace +((int)(map-gta_dvmamapbase) << MMU_PAGESHIFT);
	seg  = &kseg;

	mmu_getpte(addr, &pte);
	pp = page_numtopp_nolock(pte.pg_pfnum);

#ifdef GT_USE_HAT_MUTEX
	HATOP_UNLOCK(kas.a_hat, &kas, addr);
	HATOP_UNLOAD(kas.a_hat, &kas, addr, MMU_PAGESIZE);
#else
 	hat_unlock(kas.a_hat, &kas, addr);
 	hat_unload(&kas, addr, MMU_PAGESIZE);
#endif
#endif	/* !sun4m */

	page_pp_unlock(pp, 0, 0);

#ifdef GT_USE_HAT_MUTEX
	mutex_exit(&hat_mutex);
#else
	/* (void) splx(s); */
#endif

	/*
	 * Add the GT dvmamap element to the free list.
	 */
	GT_OLIST_INSERT_PREV(&gta_dvmafree, map, gta_dvmamap, gtm_list);
}


static
gt_vmctl(softc, data, copyinfun)
	struct gt_softc *softc;
	caddr_t		 data;
	int		(*copyinfun)();
{
	struct fb_vmctl fbv;
	int rc;

	DEBUGT(TRACE_gt_ioctl, ("gt_vmctl:\n"));

	if (rc = COPY(copyinfun, data, &fbv, sizeof(struct fb_vmctl)))
	    return (rc);

	switch (fbv.vc_function) {

	case FBV_SUSPEND:
		rc = gta_suspend(softc);
		break;

	case FBV_RESUME:
		rc = gta_resume(softc);
		break;

	default:
		rc = EINVAL;
		break;
	}

	return (rc);
}


static
gta_suspend(softc)
	struct gt_softc *softc;
{
	struct at_proc *ap;

#ifdef GT_STATISTICS_ON
	gtstat.gs_suspend++;
#endif GT_STATISTICS_ON

	DEBUGT(TRACE_gt_debug, ("gta_suspend:\n"));

	ap = gta_findproc(softc);
	if (ap == (struct at_proc *)NULL_XXX)
		return (EINVAL);

	mutex_enter(&softc->softc_lock);

	gt_set_flags_nlock(softc, &ap->ap_flags,   GTA_SUSPEND);

	/*
	 * If this thread is currently running, we need to deschedule it.
	 */
	while (ap == (struct at_proc *)softc->at_curr) {
	    gt_set_flags_nlock(softc, &softc->flags, F_SUSPEND);

	    wakeup(&gt_scheduler_flag);
#ifdef GT_USE_COND_VAR
	    if (!cv_wait_sig(&softc->wchan[WCHAN_SUSPEND],&softc->softc_lock)) {
		mutex_exit(&softc->softc_lock);
		return(EINTR);	/* caught signal */
	    }
#else
	    (void) sleep(&softc->wchan[WCHAN_SUSPEND], PZERO+1);
#endif
	}

	mutex_exit(&softc->softc_lock);

	return (0);
}


static
gta_resume(softc)
	struct gt_softc *softc;
{
	struct at_proc *ap;

	DEBUGT(TRACE_gt_debug, ("gta_resume:\n"));

	ap = gta_findproc(softc);
	if (ap == (struct at_proc *)NULL_XXX)
		return (EINVAL);

	gt_clear_flags(softc, &ap->ap_flags, GTA_SUSPEND);

	return (0);
}

/*
 * Allow processes to grab the accelerator hardware.
 *
 * Inform the scheduler not schedule any accelerator threads until
 * the lock is released and stop the current accelerator thread.
 *
 * gt_grabtype specifies variations on the grab/ungrab theme
 *
 * gt_grabtype		action
 *
 *	0		business as usual
 *	1		lazy accelerator scheduling following ungrab
 */

int gt_grabtype = 0;

static
gt_grabhw(softc, data, copyoutfun)
	struct gt_softc *softc;
	caddr_t		  data;
	int		(*copyoutfun)();
{
	u_int	result;
	int	error;

#ifdef GT_STATISTICS_ON
	gtstat.gs_grabhw++;
#endif GT_STATISTICS_ON

	DEBUGT(TRACE_gt_ioctl, ("gt_grabhw:\n"));

	if (softc->flags & F_UCODE_RUNNING) {

		mutex_enter(&softc->softc_lock);

		softc->gt_grabber = curproc->p_pid;

		gt_set_flags_nlock(softc, &softc->flags, F_GRAB_HOLD);

		mutex_exit(&softc->softc_lock);

		/*
		 * Deschedule the current thread
		 */
		while (softc->flags & F_THREAD_RUNNING) {
			mutex_enter(&softc->softc_lock);
			gt_set_flags_nlock(softc, &softc->flags, F_SUSPEND);

			wakeup(&gt_scheduler_flag);
#ifdef GT_USE_COND_VAR
			error = cv_wait_sig(&softc->wchan[WCHAN_SUSPEND],
					    &softc->softc_lock);
			if (error == 0) {
			    mutex_exit(&softc->softc_lock);
			    return(EINTR);	/* caught signal */
			}
#else
			(void) sleep(&softc->wchan[WCHAN_SUSPEND], PZERO+1);
#endif
			mutex_exit(&softc->softc_lock);
		}

		result = 1;

	} else {
		result = 0;
	}

	if (error = COPY(copyoutfun, &result, data, sizeof(u_int)))
	    return (error);

	return (0);
}


/*
 * Allow processes to release the accelerator hardware.
 */
static
gt_ungrabhw(softc)
	struct gt_softc *softc;
{
	DEBUGT(TRACE_gt_ioctl, ("gt_ungrabhw:\n"));

	if (gt_grabtype == 1) {
		gt_clear_flags(softc, &softc->flags, F_GRAB_HOLD);
	} else {
		gta_run(softc, F_GRAB_HOLD);
	}

	mutex_enter(&softc->softc_lock);
	softc->gt_grabber = (short)0;
	mutex_exit(&softc->softc_lock);

	return (0);
}


static void
gta_reset_accelerator(softc)
	struct gt_softc *softc;
{
	struct at_proc *ap, *ap_head, *ap_next;
	int s;

	/*
	 * Lock out both daemons and interrupts while
	 * we're cleaning up the accelerator threads
	 */
#ifdef GT_USE_COND_VAR
	mutex_enter(&gt_paged_lock);
	mutex_enter(&gt_sched_lock);
#else
	s = splr(gt_priority);
#endif

	DEBUGT(TRACE_gt_debug, ("gta_rst_acc:\n"));

	/*
	 * Signal any processes using the accelerator
	 */
	ap_head = softc->at_head;
	ap = GT_OLIST_NEXT(ap_head, at_proc, ap_list);

	while (ap != ap_head) {
		ap_next = GT_OLIST_NEXT(ap, at_proc, ap_list);

		if (gt_validthread(softc, ap)) {
			/* KK needs work */
			if (!(ap->ap_proc->p_tlist->t_flag & LWPEXIT))
				psignal(ap->ap_proc, SIGTERM);

			gta_exit(ap);
		}

		ap = ap_next;
	}

	/*
	 * Clean up the kmcb queue
	 */
	gt_clean_kmcb();

	/*
	 * Reset most of the softc flags
	 */
	softc->flags &= (F_VRT_RETRACE | F_GAMMALOADED |
	    F_DEGAMMALOADED | F_GAMMASET | F_VASCO);

	/*
	 * Wakeup processes that may be waiting for accelerator events
	 */
	wakeup(&softc->wchan[WCHAN_VRT]);
	wakeup(&softc->wchan[WCHAN_VCR]);
	wakeup(&softc->wchan[WCHAN_SUSPEND]);
	wakeup(&softc->wchan[WCHAN_THAW]);

#ifdef GT_USE_COND_VAR
	mutex_exit(&gt_sched_lock);
	mutex_exit(&gt_paged_lock);
#else
	(void) splx(s);
#endif
}


static void
gt_clean_kmcb()
{
	struct gt_kmcblist *kptr, *next;

	ASSERT2(MUTEX_HELD(&gt_sched_lock) && mutex_owned(&gt_sched_lock));

	next = GT_OLIST_NEXT(&gt_kmcbhead, gt_kmcblist, q_list);

	while (next != &gt_kmcbhead) {
		kptr = next;
		next = GT_OLIST_NEXT(next, gt_kmcblist, q_list);

		GT_OLIST_REMOVE(kptr, gt_kmcblist, q_list);

		if (kptr->q_flags & KQ_BLOCK)
			cv_broadcast(&kptr->wchan);	/* wake everybody up */

		cv_destroy(&kptr->wchan);
		kmem_free((caddr_t)kptr, sizeof (*kptr));
	}
}


/*
 * Make a page non-cached.
 */
static void
gt_setnocache(base, havelock)
	caddr_t base;
	int havelock;
{
	struct pte pte;

#ifdef sun4m
	return;
#endif

/* XXX NESTED #ifndef sun4m - old billd comment, wtfdim ? */
#ifndef sun4m
	base = (caddr_t)((int)base & MMU_PAGEMASK);

	if (!havelock)
	    mutex_enter(&hat_mutex);

	mmu_getpte(base, &pte);

	if (pte_valid(&pte)) {
#ifndef sun4m
		pte.pg_nc = 1;
#else
		pte.Cacheable = 0;
#endif /* sun4m */
		mmu_setpte(base, pte);
	}

	if (!havelock)
	    mutex_exit(&hat_mutex);
#endif sun4m
}


/*
 * Shared Resource Management
 */

/*
 * Detach a proc list element
 */
static void
gt_link_detach(ptr)
	struct proc_linkedlist *ptr;
{
	ptr->pll_prev->pll_next = ptr->pll_next;
	ptr->pll_next->pll_prev = ptr->pll_prev;
}


/*
 * Attach a proc list element between ptr1 and ptr2
 */
static void
gt_link_attach(ptr1, ptr2, newptr)
	struct proc_linkedlist *ptr1, *ptr2, *newptr;
{
	newptr->pll_next = ptr1->pll_next;
	ptr1->pll_next   = newptr;
	newptr->pll_prev = ptr2->pll_prev;
	ptr2->pll_prev   = newptr;
}


/*
 * Find a proc list element for the specified pid.
 */
static struct proc_linkedlist *
gt_find_proc_link(startptr, pid)
	struct proc_linkedlist *startptr;
	short	pid;
{
	struct proc_linkedlist *tptr      = startptr->pll_next;
	struct proc_linkedlist *found_ptr = NULL_XXX;
	u_int	found = 0;

	if (startptr->pll_pid == pid)
		return (startptr);

	while (!found && tptr != startptr) {
		if (tptr->pll_pid == pid) {
			found_ptr = tptr;
			found = 1;
		} else {
			tptr = tptr->pll_next;
		}
	}

	if (found)
		return (found_ptr);
	else
		return (NULL_XXX);
}


/*
 * Insert a proc list element into the list, in ascending order.
 */
static void
gt_insert_link(softc, startptr, cptr)
	struct gt_softc	*softc;
	struct proc_linkedlist	*startptr;
	struct proc_linkedlist	*cptr;
{
	struct proc_linkedlist *tptr = startptr;

	if (startptr->pll_pid <= cptr->pll_pid) {
		tptr = startptr->pll_next;

		while ((tptr != startptr) && (cptr->pll_pid > tptr->pll_pid))
			tptr = tptr->pll_next;

		gt_link_attach(tptr->pll_prev, tptr, cptr);
	} else {
		/* Insert in the front */
		/* Therefore change startptr */
		gt_link_attach(tptr->pll_prev, tptr, cptr);
		softc->proc_list = cptr;
	}

}


static void
gt_alloc_sr(softc, pid, type, base, count)
	struct gt_softc *softc;
	short		  pid;
	enum resource_type	  type;
	int		  base;
	u_int		  count;
{
	struct proc_linkedlist *found = NULL_XXX;

	if (softc->proc_list != NULL_XXX)
		found = gt_find_proc_link(softc->proc_list, pid);

	if (found == NULL_XXX) {
		found = (struct proc_linkedlist *)
		     kmem_zalloc(sizeof (*found), KM_SLEEP);
			/* XXX test result */
		found->pll_pid = pid;
		found->pll_sr = NULL_XXX;
		if (softc->proc_list != NULL_XXX)
			gt_insert_link(softc, softc->proc_list, found);
		else {
			softc->proc_list = found;
			found->pll_next  = found;
			found->pll_prev  = found;
		}
	}
	gt_init_sr(found, type, base, count);
}


static void
gt_init_sr(found, type, base, count)
	struct proc_linkedlist *found;
	enum resource_type	type;
	int		base;
	u_int		count;
{
	struct	shared_resource *srptr, *newptr, *prevptr;

	newptr = (struct shared_resource *) kmem_zalloc(sizeof (*newptr),
	    KM_SLEEP);
			/* XXX test result */
	newptr->shr_next = NULL_XXX;
	newptr->shr_type = type;
	newptr->shr_base = base;
	newptr->shr_count = count;

	if (found->pll_sr != NULL_XXX) {
		srptr=found->pll_sr;
		prevptr = srptr;
		while (srptr != NULL_XXX) {
			prevptr = srptr;
			srptr   = srptr->shr_next;
		}
		prevptr->shr_next = newptr;
	} else {
		found->pll_sr = newptr;
	}
}


/*
 * Decrement the ref count on different types of shared resource tables
 */
static void
gt_decrement_refcount(softc, type, base, count)
	struct gt_softc *softc;
	enum resource_type	 type;
	int		 base;
	u_int		 count;
{
	u_int i;

	mutex_enter(&softc->softc_lock);

	switch (type) {

	case RT_CLUT8:
		for (i=0; i<count; i++,base++) {
			softc->clut_table[base].tt_refcount--;
			if (softc->clut_table[base].tt_refcount == 0)
				softc->clut_table[base].tt_flags &= ~TT_USED;
		}
		break;

	case RT_OWID:
		for (i=0; i<count; i++,base++) {
			softc->wid_otable[base].tt_refcount--;
			if (softc->wid_otable[base].tt_refcount == 0)
				softc->wid_otable[base].tt_flags &= ~TT_USED;
		}
		break;

	case RT_IWID:
		for (i=0; i<count; i++,base++) {
			softc->wid_itable[base].tt_refcount--;
			if (softc->wid_itable[base].tt_refcount == 0)
				softc->wid_itable[base].tt_flags &= ~TT_USED;
		}
		break;

	case RT_FCS:
		for (i=0; i<count; i++,base++) {
			softc->fcs_table[base].tt_refcount--;
			if (softc->fcs_table[base].tt_refcount == 0)
				softc->fcs_table[base].tt_flags &= ~TT_USED;
		}
		break;

	default:
		panic("gt bad data type");
    }

    mutex_exit(&softc->softc_lock);
}



/*
 * Lock the address space against simultaneous GT/host faults
 */
static void
gt_aslock(as)
	struct as *as;
{
	struct gt_softc *softc;
	struct at_proc  *ap;
	unsigned	mylock, otherlock;
	kcondvar_t	*wchan;

	if ((ap=gta_findas(as)) == (struct at_proc *)NULL_XXX)
		return;

	softc = ap->ap_softc;
	wchan = &softc->wchan[WCHAN_ASLOCK];

	if (curthread == gt_pagedaemon_thrd) {
		mylock    = GTA_GTLOCK;
		otherlock = GTA_HOSTLOCK;
	} else {
		mylock    = GTA_HOSTLOCK;
		otherlock = GTA_GTLOCK;
	}

	/*
	 * Block until there is no (other) GT as lock on this address space.
	 */
	while (ap->ap_flags & otherlock) {
#ifdef GT_USE_COND_VAR
		mutex_enter(&softc->softc_lock);
		(void) cv_wait(wchan, &softc->softc_lock);
		mutex_exit(&softc->softc_lock);
#else
		(void) sleep(wchan, PZERO-1);
#endif

		ap = gta_findas(as);
		if (ap == (struct at_proc *)NULL_XXX) {
			wakeup(&softc->wchan[WCHAN_ASLOCK]);
			return;
		}
	}

	ap->ap_lockcount++;
	gt_set_flags(softc, &ap->ap_flags, mylock);
}


/*
 * Remove the GT aslock if it is present, and wake any blocked processes.
 */
static void
gt_asunlock(as)
	struct as *as;
{
	struct at_proc *ap;
	unsigned	mylock;

	if (curthread == gt_pagedaemon_thrd)
		mylock = GTA_GTLOCK; 
	else
		mylock = GTA_HOSTLOCK; 

	ap = gta_findas(as);
	if (ap != (struct at_proc *)NULL_XXX) {
		if (--ap->ap_lockcount <= 0) {
			gt_clear_flags(ap->ap_softc, &ap->ap_flags, mylock);
			wakeup(&ap->ap_softc->wchan[WCHAN_ASLOCK]);
		}
	}
}



/*
 * Unload all the GT mappings in the range [addr..addr+len).
 *
 * addr and len must be GT_PAGESIZE aligned.
 *
 *    Called by: 	gt_hat_unload gta_dvmasetup
 *    Calls    : 	gt_freemap gt_freeze_atu gt_set_flags gt_thaw_atu
 *			gta_findas gta_getmmudata gta_hash_find
 *			kmem_freepages
 *
 */
static void
gta_unload(as, addr, len)
	struct as *as;
	caddr_t	   addr;
	u_int	   len;
{
	struct gt_mapping gt_mapping;
	struct gt_lvl2  **pp2;
	struct gt_lvl2	 *p2;
	struct gt_ptp	 *ptp;
	struct gt_pte	 *pte = (struct gt_pte *)NULL_XXX;
	struct gt_pte	 *ptelast;
	struct at_proc	 *ap;
	caddr_t	a, lastaddr;
	int	index2;
	struct gta_dvmamap *map;

	ap = gta_findas(as);

	/*
	 * If the user has already issued a gt_disconnect, there
	 * won't be an at_proc struct for this address space.
	 */
	if (ap == (struct at_proc *) NULL_XXX)
		return;

	addr = (caddr_t) ((u_int)addr & PAGEMASK);
	lastaddr = addr + len;

	(void) gta_getmmudata(ap, addr, &gt_mapping);

	/*
	 * pp2: &(level 2 pointer in the level 1 table)
	 * ptp: &(page table pointer in the level 1 table)
	 */
	pp2	= &((gt_mapping.gtm_lvl1_p)->gt_lvl2[gt_mapping.gtm_index1]);
	ptp	= &((gt_mapping.gtm_lvl1_p)->gt_ptp[gt_mapping.gtm_index1]);
	index2	= gt_mapping.gtm_index2;

	/*
	 * Before invalidating the GT PTEs, freeze the ATU and clear
	 * its TLB.  After invalidating the PTEs, thaw the ATU.
	 *
	 * XXX: synchronize the ref/mod bits
	 */
	mutex_enter(&ap->ap_softc->hdw_lock);
	gt_freeze_atu(ap->ap_softc, F_FREEZE_UNLOAD);
	gt_set_flags(ap->ap_softc, &ap->ap_softc->fe_ctrl_sp_ptr->fe_atu_syncr,
	    ATU_CLEAR);
	gt_sync = ap->ap_softc->fe_ctrl_sp_ptr->fe_atu_syncr;
	mutex_exit(&ap->ap_softc->hdw_lock);

	for (a=addr; a<lastaddr; a+=GT_PAGESIZE) {

		/*
		 * If the level 2 pointer is null, bump the address to
		 * avoid processing all the GT PTEs in the address range.
		 */
		if ((p2 = *pp2) == (struct gt_lvl2 *)NULL_XXX) {
			a = (caddr_t) ((u_int)a & ~(GT_LVL2SIZE - 1)) +
			    GT_LVL2SIZE - GT_PAGESIZE;

			pte    = (struct gt_pte *)NULL_XXX;
			index2 = 0;
			pp2++;
			ptp++;

			continue;
		}

		/*
		 * If the PTE pointer is null, initialize it and
		 * the ptelast pointers to address the level 2 table
		 */
		if (pte == (struct gt_pte *)NULL_XXX) {
			pte	= &p2->gt_pte[index2];
			ptelast	= &p2->gt_pte[GT_ENTRIES_PER_LVL2];
		}

		/*
		 * If this is a valid PTE, invalidate it and free
		 * the GT dvma map entry.
		 */
		if (pte->pte_v == 1) {
			pte->pte_v = 0;

			map = gta_hash_find(a, as);
			if (map != (struct gta_dvmamap *) NULL_XXX)
				gt_freemap(map);

			ptp->ptp_cnt--;
			if (ptp->ptp_cnt == 0) {
				ptp->ptp_v    = 0;
				ptp->ptp_base = 0;

				kmem_freepages((caddr_t) p2->gt_pte,
				    btopr(sizeof (struct gt_lvl2)));

				*pp2  = (struct gt_lvl2 *)NULL;

				a = (caddr_t) ((u_int)a & ~(GT_LVL2SIZE-1)) +
				    GT_LVL2SIZE - GT_PAGESIZE;

				pte    = (struct gt_pte *)NULL;
				index2 = 0;
				pp2++;
				ptp++;

				continue;
			}
		}

		/*
		 * If this is the last page in a level 2 table, clear
		 * the pme pointer to cause it to be recalculated.
		 */
		if (++pte == ptelast) {
			pte    = (struct gt_pte *)NULL_XXX;
			index2 = 0;
			pp2++;
			ptp++;
		}
	}

	mutex_enter(&ap->ap_softc->hdw_lock);
	gt_thaw_atu(ap->ap_softc, F_FREEZE_UNLOAD);
	mutex_exit(&ap->ap_softc->hdw_lock);
}


/*
 * Save the state set 0 registers.
 */
static void
gt_cntxsave(softc, save)
	struct gt_softc *softc;
	struct gt_cntxt *save;
{
	struct rp_host	  *rp;
	struct fbi_reg	  *fb;
	struct fe_i860_sp *fe;

#ifdef GT_STATISTICS_ON
	gtstat.gs_cntxsave++;
#endif GT_STATISTICS_ON

	rp = (struct rp_host *)softc->mapped_va[MAP_RP_HOST_CTRL];
	fb = (struct fbi_reg *)softc->mapped_va[MAP_FBI_REG];
	fe = (struct fe_i860_sp *)softc->mapped_va[MAP_FE_I860];

	/*
	 * We need to preserve the notion of host-chokes-frontend
	 * before touching the PF.
	 */
	if (fe->fe_hold & FE_HOLD) {
		while (!(fe->fe_hold & FE_HLDA))
			DELAY(2);
	}
	save->gc_fe_hold	= fe->fe_hold & FE_HOLD;

	/*
	 * First check if current host FB state set is 1. If so then
	 * save it and change the host FB state to 0.
	 */
	save->gc_rp_host_csr	= rp->rp_host_csr_reg;

	if (rp->rp_host_csr_reg & 0x1)
		rp->rp_host_csr_reg &= 0xfffffffe;

	save->gc_rp_host_as	= rp->rp_host_as_reg;

	save->gc_fbi_vwclp_x	= fb->fbi_reg_vwclp_x;
	save->gc_fbi_vwclp_y	= fb->fbi_reg_vwclp_y;
	save->gc_fbi_fb_width	= fb->fbi_reg_fb_width;
	save->gc_fbi_buf_sel	= fb->fbi_reg_buf_sel;
	save->gc_fbi_stereo_cl	= fb->fbi_reg_stereo_cl;
	save->gc_fbi_cur_wid	= fb->fbi_reg_cur_wid;
	save->gc_fbi_wid_ctrl	= fb->fbi_reg_wid_ctrl;
	save->gc_fbi_wbc	= fb->fbi_reg_wbc;
	save->gc_fbi_con_z	= fb->fbi_reg_con_z;
	save->gc_fbi_z_ctrl	= fb->fbi_reg_z_ctrl;
	save->gc_fbi_i_wmask	= fb->fbi_reg_i_wmask;
	save->gc_fbi_w_wmask	= fb->fbi_reg_w_wmask;
	save->gc_fbi_b_mode	= fb->fbi_reg_b_mode;
	save->gc_fbi_b_wmask	= fb->fbi_reg_b_wmask;
	save->gc_fbi_rop	= fb->fbi_reg_rop;
	save->gc_fbi_mpg	= fb->fbi_reg_mpg;
	save->gc_fbi_s_mask	= fb->fbi_reg_s_mask;
	save->gc_fbi_fg_col	= fb->fbi_reg_fg_col;
	save->gc_fbi_bg_col	= fb->fbi_reg_bg_col;
	save->gc_fbi_s_trans	= fb->fbi_reg_s_trans;
	save->gc_fbi_dir_size	= fb->fbi_reg_dir_size;
	save->gc_fbi_copy_src	= fb->fbi_reg_copy_src;
}


/*
 * Restore the state set 0 registers.
 *
 *    Called by: 	gt_close seggt_fault
 */
static void
gt_cntxrestore(softc, save)
	struct gt_softc *softc;
	struct gt_cntxt *save;
{
	struct rp_host	  *rp;
	struct fbi_reg	  *fb;
	struct fe_i860_sp *fe;
	unsigned	  dummy;

#ifdef GT_STATISTICS_ON
	gtstat.gs_cntxrestore++;
#endif GT_STATISTICS_ON

	rp = (struct rp_host *)   softc->mapped_va[MAP_RP_HOST_CTRL];
	fb = (struct fbi_reg *)   softc->mapped_va[MAP_FBI_REG];
	fe = (struct fe_i860_sp *)softc->mapped_va[MAP_FE_I860];

	/*
	 * If the new context had placed a hold on the i860 frontend,
	 * we need to restore that hold and block until it is
	 * acknowledged.
	 */
	fe->fe_hold |= save->gc_fe_hold;

	if (fe->fe_hold & FE_HOLD) {
		while (!(fe->fe_hold & FE_HLDA))
			DELAY(2);
	}

	/*
	 * After restoring the RP HOST CSR, force the state set
	 * to 0 before restoring the remaining registers.  After
	 * restoring these, we re-restore the RP HOST CSR to set
	 * the correct state set.
	 */
	rp->rp_host_csr_reg	= save->gc_rp_host_csr & 0xfffffffe;

	/*
	 * To workaround a bug in the PBM, we do a dummy read of
	 * the PP Image Write Mask register.  If we just restored
	 * the Host Stalling RP bit in the RP CSR, the dummy read
	 * will block until the stall completes.
	 */
	dummy = fb->fbi_reg_i_wmask;
	dummy = dummy+1;		/* makes lint happier with dummy */

	rp->rp_host_as_reg	= save->gc_rp_host_as;

	fb->fbi_reg_vwclp_x	= save->gc_fbi_vwclp_x;
	fb->fbi_reg_vwclp_y	= save->gc_fbi_vwclp_y;
	fb->fbi_reg_fb_width	= save->gc_fbi_fb_width;
	fb->fbi_reg_buf_sel	= save->gc_fbi_buf_sel;
	fb->fbi_reg_stereo_cl	= save->gc_fbi_stereo_cl;
	fb->fbi_reg_cur_wid	= save->gc_fbi_cur_wid;
	fb->fbi_reg_wid_ctrl	= save->gc_fbi_wid_ctrl;
	fb->fbi_reg_wbc		= save->gc_fbi_wbc;
	fb->fbi_reg_con_z	= save->gc_fbi_con_z;
	fb->fbi_reg_z_ctrl	= save->gc_fbi_z_ctrl;
	fb->fbi_reg_i_wmask	= save->gc_fbi_i_wmask;
	fb->fbi_reg_w_wmask	= save->gc_fbi_w_wmask;
	fb->fbi_reg_b_mode	= save->gc_fbi_b_mode;
	fb->fbi_reg_b_wmask	= save->gc_fbi_b_wmask;
	fb->fbi_reg_rop		= save->gc_fbi_rop;
	fb->fbi_reg_mpg		= save->gc_fbi_mpg;
	fb->fbi_reg_s_mask	= save->gc_fbi_s_mask;
	fb->fbi_reg_fg_col	= save->gc_fbi_fg_col;
	fb->fbi_reg_bg_col	= save->gc_fbi_bg_col;
	fb->fbi_reg_s_trans	= save->gc_fbi_s_trans;
	fb->fbi_reg_dir_size	= save->gc_fbi_dir_size;
	fb->fbi_reg_copy_src	= save->gc_fbi_copy_src;
	rp->rp_host_csr_reg     = save->gc_rp_host_csr;

	gt_sync = rp->rp_host_csr_reg;
}


static struct proc *
gt_pfind(pid)
int	pid;
{
	register struct proc *p = (struct proc *) 0;

	if (pid > 0) {
		mutex_enter(&pidlock);
		p = prfind(pid);
		mutex_exit(&pidlock);
	}

	return (p);
}
static struct at_proc *
gta_findproc(softc)
	struct gt_softc *softc;
{
	struct proc    *p;
	struct at_proc *ap, *ap_head;

	p = curproc;

	ap_head = softc->at_head;
	ap = GT_OLIST_NEXT(ap_head, at_proc, ap_list);

	while (ap != ap_head) {

		if ((ap->ap_proc == p) && (ap->ap_pid == p->p_pid))
			return (ap);

		ap = GT_OLIST_NEXT(ap, at_proc, ap_list);
	}

	return (NULL_at_proc_p);
}


static struct at_proc *
gta_findas(as)
	struct as *as;
{
	struct gt_softc	*softc;
	struct gt_list	*list_p;
	struct at_proc  *ap, *ap_head;

	softc = NULL_softc_p;
	GT_TRAVERSE_LIST(list_p, softc, gt_softc, &gt_softc_list_head)
	{

		ap_head = softc->at_head;
		ap = GT_OLIST_NEXT(ap_head, at_proc, ap_list);

		while (ap != ap_head) {

			if ((ap->ap_as == as) &&
			    (ap->ap_proc == gt_pfind(ap->ap_pid)))
				return (ap);

			ap = GT_OLIST_NEXT(ap, at_proc, ap_list);
		}
	}

	return ((struct at_proc *) NULL_XXX);
}


static
gt_validthread(softc, thread)
	struct gt_softc *softc;
	struct at_proc  *thread;
{
	struct at_proc *ap, *ap_head;

	ap_head = softc->at_head;
	ap = GT_OLIST_NEXT(ap_head, at_proc, ap_list);

	while (ap != ap_head) {

		if ((ap == thread) && (ap->ap_proc == gt_pfind(ap->ap_pid)))
			return (1);

		ap = GT_OLIST_NEXT(ap, at_proc, ap_list);
	}

	return (0);
}



/********************************************************************/
/********************************************************************/
/*******************                              *******************/
/*******************       THE GT PAGEDAEMON      *******************/
/*******************                              *******************/
/********************************************************************/
/********************************************************************/

/*
 * The GT pagein daemon, which runs as a kernel process.
 */
static void
gt_pagedaemon(softc)
	struct gt_softc	*softc;
{
	/*
	 * BDBD: gt_fault is a global structure used as a mailbox
	 * between the driver and the GT pagein daemon.
	 */
	struct gt_fault	*gfp = &gt_fault;
	struct gt_softc	*fault_softc;
	fe_ctrl_sp	*fep;
	kcondvar_t	*wchan;

	DEBUGT(TRACE_gt_pagedaemon, ("Entered gt_pagedaemon(0x%x)\n", softc));

	wchan = &gt_pagedaemon_flag;

	/*
	 * Mustn't take GT interrupts whilst the pagein daemon is
	 * running.
	 */
#ifdef GT_USE_COND_VAR
	mutex_enter(&gt_paged_lock);
#else
	(void) splr(softc->idevc.idev_priority);
#endif

	/*
	 * Sleep until woken to resolve a page fault or to allocate
	 * a new level one page table.  We do the page table allocation
	 * in this thread so that getpages() can sleep, if necessary,
	 * and return when the page has been rmalloc'ed.
	 *
	 * Until the request is satisfied the GT MMU is kept frozen.
	 */
	while (gt_exit_pagedaemon == 0) 
	{
		/*
		 * while there is no work to do and no exit request, sleep.
		 */
		while (gfp->gf_type == 0 && gt_exit_pagedaemon == 0) {
#ifdef GT_USE_COND_VAR
			(void) cv_wait(wchan, &gt_paged_lock);
#else
			(void) sleep(wchan, PZERO+1);
#endif
		}
		if (gt_exit_pagedaemon != 0) 
		    break;

		/*
		 * BDBD: When awakened, there is work to do.
		 * Look in the global gt_fault struct (*gfp)
		 * to find out what the mission is.
		 */
		fault_softc = gfp->gf_softc;

		fep   = fault_softc->fe_ctrl_sp_ptr;

		if (gfp->gf_type & GF_LVL1_FAULT) {
			if (gt_badfault())
				gta_abortfault(gfp->gf_at, GT_ABORT_LVL1);
			else
				gt_lvl1fault();
		}

		if (gfp->gf_type & GF_LVL2_FAULT) {
			if (gt_badfault()) {
				gta_abortfault(gfp->gf_at, GT_ABORT_TLB);
			} else {
				gt_pagefault();
			}
		}

		if (gfp->gf_type & GF_SENDSIGNAL) {
			struct at_proc *ap_head, *ap;

			ap_head = fault_softc->at_head;
			ap = GT_OLIST_NEXT(ap_head, at_proc, ap_list);

			while (ap != ap_head) {
				if (ap->ap_flags & GTA_SIGNAL) {
					if (!gt_badfault())
						psignal(ap->ap_proc, SIGXCPU);
					ap->ap_flags &= ~GTA_SIGNAL;
				}

				ap = GT_OLIST_NEXT(ap, at_proc, ap_list);
			}
		}

		/*
		 * Unfreeze the ATU and clear the interrupt condition
		 * XXX: Do we really need to clear the TLB?
		 */
		bzero((caddr_t)gfp, sizeof (*gfp));

		mutex_enter(&fault_softc->hdw_lock);
		mutex_enter(&fault_softc->softc_lock);

		fault_softc->flags &= ~(F_ATU_FAULTING | F_LVL1_MISS);

		fep->fe_atu_syncr |=  ATU_CLEAR;
		gt_sync = fep->fe_atu_syncr;
		mutex_exit(&fault_softc->softc_lock);

		gt_thaw_atu(fault_softc,
		    (F_FREEZE_TLB | F_FREEZE_LVL1 | F_FREEZE_SIG));

		mutex_exit(&fault_softc->hdw_lock);

	}

	gt_exit_pagedaemon = 0;			/* don't exit twice */

	gt_pagedaemon_thrd = NULL_kthread_p;	/* tell world we're gone */

	mutex_exit(&gt_paged_lock);

	DEBUGT(TRACE_gt_pagedaemon, ("Exited gt_pagedaemon(0x%x)\n", softc));

	thread_exit();
}


static
gt_badfault()
{
	struct proc     *p;
	struct at_proc  *ap;
	struct gt_fault *gfp = &gt_fault;

	if ((ap=gfp->gf_at) == (struct at_proc *)NULL_XXX)
		return (1);

	p  = ap->ap_proc;

	if ((gfp->gf_type & GF_BOGUS)    ||
	    (p != gt_pfind(gfp->gf_pid)) ||
	    /* KK needs work */
	    (p->p_tlist->t_flag & LWPEXIT)       ||
	    (ap->ap_flags & GTA_EXIT))
		return (1);
	else
		return (0);
}


static void
gt_lvl1fault()
{
	struct gt_fault *gfp = &gt_fault;
	struct gt_lvl2  *lvl2;

	/*
	 * Allocate a lvl 2 page table.  Make the page table uncached,
	 * and construct its entry in the level 1 table.
	 *
	 * This work is done by the gt_pagedaemon so that kmem_getpages()
	 * can sleep if the kernel memory for the level2 page table 
	 * is not immediately available.
	 */
	lvl2 = (struct gt_lvl2 *)
	    kmem_getpages(btopr(sizeof (struct gt_lvl2)), KM_SLEEP);

	gt_setnocache((caddr_t)lvl2, GT_GET_MUTEX);
	bzero((caddr_t)lvl2, sizeof (struct gt_lvl2));
 
	/* only called from pagedaemon which should be holding gt_paged_lock */
       ASSERT2(MUTEX_HELD(&gt_paged_lock) && mutex_owned(&gt_paged_lock));

	/*
	 * lvl2 is a kernel virtual address as seen through the host mmu.
	 * This is the address that the device driver will need to use.
	 * Store it in the level 1 table for later use by the driver.
	 */
	gfp->gf_lvl1->gt_lvl2[gfp->gf_index] = lvl2;
 
	/*
	 * In the level1 table entry that the gt mmu uses on its table walk,
	 * store the bits of the physical address that point to the level2 
	 * table. Mark the level1 entry valid.
	 */
	gfp->gf_ptp->ptp_base  = GT_KVTOP((int)lvl2) >> GT_PAGESHIFT;
	gfp->gf_ptp->ptp_v     = 1;
}


static void
gt_pagefault()
{
	struct gt_fault	   *gfp = &gt_fault;
	struct at_proc	   *ap;
	struct as	   *as;
	struct seg	   *seg, *sega;
	struct segvn_data  *svd;
	struct page	   *pp;
	struct anon	  **app;
	struct gta_dvmamap *map;
	caddr_t		    a_addr, x_addr;
	faultcode_t	    fault_err;
	int		    i, page, err;
	u_int		    off, dummy, lookahead, faultsize, lvl1, lvla;
	u_int		    pagecnt = 1;
	struct ctx	   *octx;
	int		    prefault;

	ap = gfp->gf_at;
	as = ap->ap_as;

	gt_aslock(as);

#ifdef sun4c
	octx = mmu_getctx();
#else
	octx = ((struct srmmu *)as->a_hat->hat_data[0])->srmmu_ctx;
#endif	/* sun4c */

	hat_setup(as, HAT_ALLOC);	/* KK */

	a_addr = (caddr_t) ((int)(gfp->gf_addr) & PAGEMASK);


	/*
	 * We'll consider prefaulting if the currently-faulted page
	 * is one page higher than the previously-faulted page.
	 */
	if (gta_premap) {
		if (a_addr == ap->ap_lastfault+PAGESIZE)
			prefault = 1;
		else
			prefault = 0;
	} else
		prefault = 0;

	seg = as_segat(as, a_addr);

#ifdef ONLY_SUNOS4X

	/*
	 * Transmogrify a vnode segment for use by the GT accelerator?
	 */
	if (seg && (seg->s_ops == &segvn_ops))
		seg->s_ops = &seggta_ops;

	/*
	 * Is this an unresolvable fault?
	 */
	if (seg == NULL_XXX ||
	    ((seg->s_ops != &seggta_ops) && (seg->s_ops != &seggtx_ops))) {
		gta_abortfault(ap, GT_ABORT_BADADDR);
		goto out;
	}

#endif   /* ONLY_SUNOS4X */

	/*
	 * Shall we prefault?  We constrain the prefault to not
	 * extend beyond the mappings of a GT MMU level 2 table.
	 */
	if (prefault) {
		lookahead = gta_premap * PAGESIZE;
		pagecnt   = gta_premap+1;
		lvl1	  = (u_int)a_addr & ((u_int)INDX1_MASK<<INDX1_SHIFT);

		for (;lookahead; lookahead -= PAGESIZE, pagecnt--) {
			x_addr = a_addr + lookahead;

			sega   = as_segat(as, x_addr);
			lvla   = (u_int)x_addr & ((u_int)INDX1_MASK<<INDX1_SHIFT);

			if ((sega == seg) && (lvla == lvl1))
				break;
		}
	}


	faultsize = pagecnt * PAGESIZE;
	ap->ap_lastfault = a_addr + faultsize - PAGESIZE;

	/*
	 * Let the vnode segfault handler do its thing.
	 */
	fault_err = as_fault(as->a_hat, as, a_addr, faultsize, F_SOFTLOCK, S_OTHER);

	if (fault_err) {
		gta_abortfault(ap, GT_ABORT_FAULTERR);
		goto out;
	}

	x_addr = a_addr;

	for (i=0; i<pagecnt; i++, x_addr += PAGESIZE) {

		seg = as_segat(as, x_addr);

		/*
		 * If this page is already mapped, we just move its
		 * map element to the head of the queue.
		 *
		 * Otherwise, find the pages and make entries in the GT's
		 * page tables.  Its hard to believe that there isn't an
		 * easier way to find the pages that we just as_faulted in.
		 */
		map = gta_hash_find(x_addr, as);
		if (map != (struct gta_dvmamap *)NULL_XXX) {
			mutex_enter(&gt_dvma_lock);
			GT_OLIST_REMOVE(map, gta_dvmamap, gtm_list);
			GT_OLIST_INSERT_NEXT(&gta_dvmabusy, map,
			    gta_dvmamap, gtm_list);
			mutex_exit(&gt_dvma_lock);
		} else {
#ifdef	ONLY_SUNOS4X
			page = seg_page(seg, x_addr);
			svd  = (struct segvn_data *)seg->s_data;
			off  = svd->offset + ((x_addr-seg->s_base) & PAGEMASK);

			if (svd->amp == NULL_XXX) {
				pp = page_find(svd->vp, off);

			} else {
				AMAP_LOCK(svd->amp);
				app = &svd->amp->anon[svd->anon_index + page];

				err = anon_getpage(app, &dummy,
				    (struct page **) NULL_XXX,
				    PAGESIZE, seg, x_addr, S_WRITE, svd->cred);

				if (err) {
					printf("gt_pagedaemon:  err = 0x%X\n",
					    FC_MAKE_ERR(err));
					panic("gt_pagedaeon: anon page");
				}

				pp = (*app)->un.an_page;

				AMAP_UNLOCK(svd->amp);
			}
#else	/* ONLY_SUNOS4X */
			pp = page_numtopp_nolock(hat_getpfnum(as, x_addr));
#endif	/* ONLY_SUNOS4X */
	
			if (pp == (struct page *)NULL_XXX)
				panic("gt_pagedaemon: cannot find page");

			page_pp_lock(pp, 0, 0);

			/*
			 * If our system has a VAC, make the page uncached,
			 * but if we have a PAC, leave it cached.
			 */
#ifdef sun4c
			gt_setnocache(x_addr, GT_GET_MUTEX);
			vac_pageflush(x_addr);
#elif defined (sun4m)
			/* XXX: include the viking/ross tests */
#endif
			gt_mmuload(ap, x_addr, pp, seg, i);
		}
	}

#ifndef sun4m
	/*
	 * Make sure that the process's context isn't clean
	 */
	{
		struct as   *a;
		struct ctx  *c;

		a = ap->ap_proc->p_as;
		if (a != (struct as *)NULL_XXX) {
			c = (struct ctx *)a->a_hat->hat_data[0];
			if (c != (struct ctx *)NULL_XXX) {
				c->c_clean = 0;
			}
		}
	}
#endif sun4m

	/*
	 * If this is the first time a page has been mapped for this 
	 * thread, lock the process against swapping and start the
	 * hat callbacks.  We need the callbacks so that we can tell
	 * if the process is exiting before hitting some nasty
	 * assertion checks at hat_free time.
	 */
#ifdef	ONLY_SUNOS4X
	if (!(ap->ap_flags & GTA_SWLOCK)) {

		gt_set_flags(&ap->ap_flags, GTA_SWLOCK);
		ap->ap_proc->p_swlocks++;

		as->a_hatcallback = 1;
	}

#endif	/* ONLY_SUNOS4X */
	(void) as_fault(as->a_hat,as, a_addr, faultsize, F_SOFTUNLOCK, S_OTHER);

out:
	mmu_setctx(octx);
	gt_asunlock(as);
}


static void
gta_abortfault(ap, reason)
	struct at_proc  *ap;
	enum abort_types reason;
{
	struct gt_softc *softc = ap->ap_softc;
	fe_page_1	*fp1   = (fe_page_1 *)softc->mapped_va[MAP_FE_HFLAG1];
	fe_page_3	*fp3   = (fe_page_3 *)softc->mapped_va[MAP_FE_HFLAG3];

	switch (reason) {

#ifdef GT_DEBUG_ON
	case GT_ABORT_LVL1:
		printf("gt_abortfault: level 1 miss\n");
		break;

	case GT_ABORT_TLB:
		printf("gt_abortfault: tlb miss\n");
		break;

	case GT_ABORT_FAULTERR:
		printf("gt_abortfault: fault error\n");
		break;
#endif GT_DEBUG_ON

	case GT_ABORT_BADADDR:
		printf("gt_abortfault: invalid address: 0x%X\n",
		    gt_fault.gf_addr);
		break;
	}


	if (gt_validthread(softc, ap)) {

		gt_set_flags(softc, &ap->ap_flags, (GTA_ABORT|GTA_DONTRUN));

		if (!(ap->ap_proc->p_tlist->t_flag & LWPEXIT))	/* check up KK */
			psignal(ap->ap_proc, SIGTERM);

		mutex_enter(&gt_sched_lock);
		gta_exit(ap);
		mutex_exit(&gt_sched_lock);
	}

	mutex_enter(&softc->hdw_lock);
	mutex_enter(&softc->softc_lock);

	fp1->fe_rootptp = (u_int)GT_KVTOP((int)gta_dummylvl1) | ROOTVALID;

	gt_clear_flags_nlock(softc, &softc->flags, F_THREAD_RUNNING);
	softc->at_curr = softc->at_head;

	fp3->fe_hflag_3 = 1;
	gt_sync = fp3->fe_hflag_3;

	mutex_exit(&softc->softc_lock);
	mutex_exit(&softc->hdw_lock);
}


static void
gt_mmuload(ap, addr, pp, seg, premapflag)
	struct at_proc	*ap;
	caddr_t		 addr;
	struct page	*pp;
	struct seg	*seg;
	int		 premapflag;
{
	struct gt_pte	   *pte;
	struct gt_ptp	   *ptp;
	struct gt_mapping  gt_mapping;
	u_int		 ppn, gtppn;
	int		 i;
#ifndef sun4m
	int		 s;
	struct ctx      *ctx, *octx;
	struct ctx	*mmu_getctx();
#endif	/* sun4m */

	/*
	 * Sanity checks
	 */
	if ((pp == NULL_XXX) || pp->p_free) {
		/* debug_enter("gt mmuload pp arg invalid \n"); */
		panic("gt mmuload");
	}
	if ((int) ap == -1) {
		/* debug_enter("gt mmuload ap arg invalid \n"); */
		panic("gt mmuload bad ap");
	}

	/*
	 * Find the physical page number, relative to the gt's pagesize.
	 */
	ppn    = page_pptonum(pp);
	gtppn  = ppn * GT_PAGE_RATIO;

	/*
	 * If we are running on a sun4c, we must shunt GT VM accesses
	 * through a context zero window in kernel space.  Set up the
	 * context zero translation, and use the virtual address of the
	 * kernel window in the GT page table in lieu of the physical
	 * address of the page.
	 */
	mutex_enter(&gt_dvma_lock);
	pte = gta_getmmudata(ap, addr, &gt_mapping);
	ptp = &((gt_mapping.gtm_lvl1_p)->gt_ptp[gt_mapping.gtm_index1]);
	mutex_exit(&gt_dvma_lock);

	/*
	 * Increment ptp_cnt before calling gta_locksetup() so
	 * that the target level 2 page table won't be freed
	 * if gta_locksetup() unloads the only current
	 * translation in it.
	 */
	ptp->ptp_cnt += GT_PAGE_RATIO;

#ifdef sun4c
	ppn    = gta_dvmasetup(seg, addr, pp, premapflag);
	gtppn  = ppn * GT_PAGE_RATIO;
#elif defined(sun4m)
	(void) gta_dvmasetup(seg, addr, pp, premapflag);
#endif	/* sun4c */


	/*
	 * Load gt translations for all gt pages spanned by the
	 * corresponding host page.
	 */
	for (i=0; i<GT_PAGE_RATIO; i++) {
		pte->pte_ppn = gtppn;

		pte->pte_r   = 0;
		pte->pte_m   = 0;
		pte->pte_v   = 1;

		pte++;
		gtppn++;
	}
}



/*
 * Allocate a context zero window for GT DVMA, and set up a
 * translation to the specified page through that window.
 */
static u_int
gta_dvmasetup(seg, addr, pp, premapflag)
	struct seg	*seg;
	caddr_t		 addr;
	struct page	*pp;
	int		 premapflag;
{
	struct gta_dvmamap *map;
	struct as *as;
	int	index, i;
	caddr_t xaddr;
	extern struct as kas;

	xaddr = (caddr_t) ((u_int)addr & PAGEMASK);

	mutex_enter(&gt_dvma_lock);

	/*
	 * Allocate a window.  Take one from the free list if possible.
	 * Otherwise reclaim one from the end of the active list to
	 * the free list.
	 */
	for (;;) {
		map = GT_OLIST_NEXT(&gta_dvmafree, gta_dvmamap, gtm_list);

		if (map != &gta_dvmafree) {
			break;
		} else {
			map = GT_OLIST_PREV(&gta_dvmabusy, gta_dvmamap,
			    gtm_list);

			for (i = 0; i < (premapflag-1); i++)
				map = GT_OLIST_PREV(map, gta_dvmamap, gtm_list);

			gta_unload(map->gtm_as, map->gtm_addr, MMU_PAGESIZE);
#ifdef GT_STATISTICS_ON
			gtstat.gs_mapsteal++;
#endif GT_STATISTICS_ON
		}
	}

	/*
	 * At this time, we are guaranteed that this map element
	 * is on the free list.
	 */
	GT_OLIST_REMOVE(map, gta_dvmamap, gtm_list);


	/*
	 * Map the chosen window to the specified physical page.
	 */
	as = seg->s_as;
	map->gtm_as   = as;
	map->gtm_addr = xaddr;
	map->gtm_pp   = pp;

/* KK	pg_setref(pp, 1);	*/
/*	(pp)->p_ref =  1;	*/

#ifdef sun4c
	index = (int)(map-gta_dvmamapbase);
	xaddr = gta_dvmaspace + (index << MMU_PAGESHIFT);

 	hat_memload(kas.a_hat, &kas, xaddr, pp, PROT_READ|PROT_WRITE, HAT_LOCK);

	gt_setnocache(xaddr, GT_GET_MUTEX);
	vac_pageflush(xaddr);
#endif	/* sun4c */

	/*
	 * Insert the element into the hash list and into the
	 * the active list.  If this is a pre-mapped page, we
	 * put it at the end of the active list;  otherwise we
	 * put it at the beginning.
	 */
	gta_hash_insert(map);

	if (premapflag == 0) {
		GT_OLIST_INSERT_NEXT(&gta_dvmabusy, map, gta_dvmamap, gtm_list);
	} else {
		GT_OLIST_INSERT_PREV(&gta_dvmabusy, map, gta_dvmamap, gtm_list);
	}

	mutex_exit(&gt_dvma_lock);

	return ((u_int)xaddr >> MMU_PAGESHIFT);
}


static struct gt_pte *
gta_getmmudata(ap, addr, gtu)
	struct at_proc		*ap;
	caddr_t			 addr;
	struct gt_mapping	*gtu;
{
	/*
	 * Generate the level 1 and level 2 page table indices
	 * and the level 1 and 2 page table addresses.
	 */
	gtu->gtm_index1 = ((u_int)addr >> (INDX1_SHIFT+2)) & 0x3ff;
	gtu->gtm_index2 = ((u_int)addr >> (INDX2_SHIFT+2)) & 0x3ff;

	gtu->gtm_lvl1_p = (struct gt_lvl1 *)ap->ap_lvl1;
	gtu->gtm_lvl2_p = gtu->gtm_lvl1_p->gt_lvl2[gtu->gtm_index1];

	gtu->gtm_pte_p  = &gtu->gtm_lvl2_p->gt_pte[gtu->gtm_index2];

	if (((u_int)addr % MMU_PAGESIZE) >= GT_PAGESIZE)
		gtu->gtm_pte_p--;

	return (gtu->gtm_pte_p);
}



/********************************************************************/
/********************************************************************/
/*******************                              *******************/
/*******************       THE GT SCHEDULER       *******************/
/*******************                              *******************/
/********************************************************************/
/********************************************************************/

/*
 * The GT accelerator's scheduler, which runs as a kernel process
 */
static void
gt_scheduler(softc)
    struct gt_softc *softc;
{
    struct at_proc *ap;
    struct at_proc *cp;
    struct gt_list	*list_p;

    DEBUGT(TRACE_gt_scheduler, ("Entered gt_scheduler(0x%x)\n", softc));

    /*
     * Mustn't take GT interrupts whilst the scheduler daemon is
     * running.
     */
#ifdef GT_USE_COND_VAR
    mutex_enter(&gt_sched_lock);
#else
    (void) splr(softc->iblkc.idev_priority);
#endif

    while (gt_exit_scheduler == 0) {
#ifdef GT_STATISTICS_ON
	gtstat.gs_scheduler++;
#endif GT_STATISTICS_ON


	softc = NULL_softc_p;
	GT_TRAVERSE_LIST(list_p, softc, gt_softc, &gt_softc_list_head)
	{

	    /*
		 * If the GT microcode isn't healthy we may as well
		 * go back to sleep.  If it has just stopped, we
		 * need to reset the accelerator and kill any
		 * accelerator threads.
	     */
	    if ((softc->flags & F_UCODE_STOPPED) ||
		!(softc->flags & F_UCODE_RUNNING)) {

			if (softc->flags & F_UCODE_STOPPED) {
 
				softc->at_curr = softc->at_head;
				mutex_exit(&gt_sched_lock);
				gta_reset_accelerator(softc);
				mutex_enter(&gt_sched_lock);
 
				gt_clear_flags(softc, &softc->flags,
				    (F_UCODE_STOPPED|F_UCODE_RUNNING));
			}

		    continue;
	    }

	    /*
	     * Run through the kmcb request queue.  When we
	     * return from gt_schedkmcb() the kmcb channel
	     * may be either active or idle.
	     */
	    gt_schedkmcb(softc);


	    /*
	     * Suspend the current thread?
	     */
	    if ((softc->flags & F_SUSPEND) ||
		(softc->at_curr->ap_flags & GTA_BLOCKED)) {
		    gta_stop(softc);
	    }

	    if (softc->flags & (F_DONTSCHEDULE|F_ATU_FROZEN))
		    continue;


	    /*
	     * If the current process is runnable, but
	     * stopped, let it proceed.
	     */
	    if (!(softc->at_curr->ap_flags & GTA_BLOCKED) &&
		(softc->kmcb.gt_stopped & HK_KERNEL_STOPPED)) {

		    if (softc->flags & F_THREAD_RUNNING) {

			    softc->kmcb.command = 0;
			    softc->fe_ctrl_sp_ptr->fe_hflag_0  = 1;
			    gt_sync = softc->fe_ctrl_sp_ptr->fe_hflag_0;

		    } else
			    gta_start(softc, softc->at_curr);

		    continue;
	    }



	    /*
	     * Look for the next roundrobin candidate.  If the
	     * next runnable process is not the current process,
	     * stop the current process and start the next one.
	     * If the next runnable process is the current one,
	     * just let it keep running.
	     */
	    cp = softc->at_curr;
	    ap = GT_OLIST_NEXT(cp, at_proc, ap_list);

	    for (; ap!=cp;) {

		    if (!(ap->ap_flags & GTA_BLOCKED)) {
#ifdef GT_STATISTICS_ON
			    gtstat.gs_threadswitch++;
#endif GT_STATISTICS_ON
			    gta_stop(softc);

			    if (gt_validthread(softc, ap)) {
				    gta_start(softc, ap);
				    break;
			    } else
				    ap = softc->at_head;
		    }

		    ap = GT_OLIST_NEXT(ap, at_proc, ap_list);
	    }
	}

	/* skip sleep if about to exit */
	if (gt_exit_scheduler != 0)
		break;

	DEBUGT(TRACE_getsoftc_p, ("gt_scheduler(0x%x) about to sleep\n", softc));
	/*
	 * Until next time...
	 */
	gt_scheduler_tid = timeout((void (*)())gt_timeout,
		(caddr_t) &gt_scheduler_flag,
		gt_quantum ? gt_quantum:GT_QUANTUM);
#ifdef GT_USE_COND_VAR
	(void) cv_wait(&gt_scheduler_flag, &gt_sched_lock);
#else
	(void) sleep(&gt_scheduler_flag, PZERO+1);
#endif

	/*
	 * The scheduler may have been woken by some other means
	 * than by timeout.  The untimeout ensures that we don't
	 * accrue multiple timeouts for the scheduler.
	 */
	untimeout(gt_scheduler_tid);
    }

    untimeout(gt_scheduler_tid);	/* just to make sure */

    gt_exit_scheduler = 0;		/* don't exit twice */

    gt_scheduler_thrd = NULL_kthread_p;	/* tell world we're gone */

    mutex_exit(&gt_sched_lock);

    DEBUGT(TRACE_gt_scheduler, ("Exited gt_scheduler(0x%x)\n", softc));

    thread_exit();
}



static void
gt_schedkmcb(softc)
	struct gt_softc *softc;
{
	struct fe_ctrl_sp  *fep   = softc->fe_ctrl_sp_ptr;
	struct Hkvc_kmcb   *kmcb  = &softc->kmcb;
	struct Hkvc_kmcb   *qmcb;
	struct gt_kmcblist *kptr;
	struct gt_kmcblist *next;
	int	setpulse;
	unsigned long	    seconds;

	DEBUGT(TRACE_getsoftc_p, ("Entered gt_schedkmcb(0x%x)\n", softc));
	ASSERT2(MUTEX_HELD(&gt_sched_lock) && mutex_owned(&gt_sched_lock));

	/*
	 * Is it time to check the frontend's pulse?  We do this
	 * if its been GT_PULSERATE seconds beyond the last time
	 * we've conducted a kmcb transaction with it.
	 */
	if (drv_getparm(TIME, &seconds) == -1) {
		if ((gt_pulse++ & 0xff) == 0) {
			printf("gt_schedkmcb: cannot get time\n");
		}
	} else if ((seconds >= gt_pulse+GT_PULSERATE) &&
	    !(softc->flags & F_PULSED)) {

		kptr = (struct gt_kmcblist *)kmem_zalloc(sizeof (*kptr),
		    KM_SLEEP);

			/* XXX test result */
		cv_init(&kptr->wchan, "kmcblist cv", CV_DRIVER, softc->iblkc);

		qmcb = &kptr->q_mcb;
		qmcb->command = HKKVC_PAUSE_WITH_INTERRUPT;
 
		GT_OLIST_INSERT_PREV(&gt_kmcbhead, kptr, gt_kmcblist, q_list);

		gt_pulse = seconds;
		setpulse = 1;
	} else
		setpulse = 0;


	/*
	 * Run through the kmcb request queue
	 */
	next = GT_OLIST_NEXT(&gt_kmcbhead, gt_kmcblist, q_list);

	while (next != &gt_kmcbhead) {
		kptr = next;
		next = GT_OLIST_NEXT(next, gt_kmcblist, q_list);

		/*
		 * If the kernel-to-hawk VCR is not clear, the GT isn't
		 * finished with the last command, so we try again later.
		 */
		if (fep->fe_hflag_0)
			break;

#ifdef sun4m
		/*
		 * Force any buffered DVMA writes to complete
		 */
		flush_writebuffers();
#endif sun4m
								   
		DEBUGT(TRACE_gt_scheduler,
		    ("gt_schedkmcb kptr=0x%x fe command finished\n", kptr));

		/*
		 * Has this kmcb request already been posted?
		 * If so, its already been acknowledged so we
		 * can free the request element.
		 */
		if (kptr->q_flags & KQ_POSTED) {
			untimeout(softc->schedkmcb_tid);
			gt_clear_flags(softc, &softc->flags, F_PULSED);

			GT_OLIST_REMOVE(kptr, gt_kmcblist, q_list);

			if (kptr->q_flags & KQ_BLOCK)
				cv_broadcast(&kptr->wchan);

			cv_destroy(&kptr->wchan);
			kmem_free((caddr_t)kptr, sizeof (*kptr));

			next = GT_OLIST_NEXT(&gt_kmcbhead, gt_kmcblist, q_list);
			continue;
		}


		/*
		 * Copy the enqueued request to the kmcb
		 */
		qmcb = &kptr->q_mcb;

		kmcb->command		 = qmcb->command;
		kmcb->wlut_image_bits	 = qmcb->wlut_image_bits;
		kmcb->wlut_info		 = qmcb->wlut_info;
		kmcb->clut_info		 = qmcb->clut_info;
		kmcb->fb_width		 = qmcb->fb_width;
		kmcb->screen_width	 = qmcb->screen_width;
		kmcb->screen_height	 = qmcb->screen_height;
		kmcb->light_pen_enable	 = qmcb->light_pen_enable;
		kmcb->light_pen_distance = qmcb->light_pen_distance;
		kmcb->light_pen_time	 = qmcb->light_pen_time;

		/*
		 * Post the request to the GT
		 */
		if ((softc->flags & F_DONTSCHEDULE) ||
		    !(softc->flags & F_THREAD_RUNNING))
			kmcb->command |= HKKVC_PAUSE_WITH_INTERRUPT;

		kptr->q_flags |= KQ_POSTED;
		fep->fe_hflag_0 = 1;
		gt_sync = fep->fe_hflag_0;

		if (drv_getparm(TIME, &seconds) == 0) {
			gt_pulse = seconds;
		}

#ifdef GT_STATISTICS_ON
		gtstat.gs_kmcb_cmd++;
#endif GT_STATISTICS_ON
	}

	if (setpulse) {
		softc->schedkmcb_tid = timeout((void (*)())gt_kmcbtimeout,
		    (caddr_t)softc, GT_KMCBTIMEOUT);
		gt_set_flags(softc, &softc->flags, F_PULSED);
	}

	DEBUGT(TRACE_getsoftc_p, ("Exited gt_schedkmcb(0x%x)\n", softc));
}


/*
 * Idle the accelerator, leaving the current thread, if any, intact.
 */
static void
gta_idle(softc, flag)
	struct gt_softc *softc;
	unsigned flag;
{
	u_int cmd;

	DEBUGT(TRACE_gt_debug, ("gta_idle:\n"));

	if (softc->flags & F_UCODE_RUNNING) {

		gt_set_flags(softc, &softc->flags, flag);

		cmd = HKKVC_FLUSH_RENDERING_PIPE | HKKVC_PAUSE_WITH_INTERRUPT;

		(void) gt_post_command(softc, cmd, (Hkvc_kmcb *)0);
	}
}


/*
 * Let the accelerator continue running.
 */
static void
gta_run(softc, flag)
	struct gt_softc *softc;
	unsigned flag;
{
	DEBUGT(TRACE_gt_debug, ("gta_run:\n"));

	gt_clear_flags(softc, &softc->flags, flag);
	wakeup(&gt_scheduler_flag);
}


/*
 * Stop the current accelerator thread
 */
static void
gta_stop(softc)
	struct gt_softc *softc;
{
	fe_ctrl_sp	*fep = softc->fe_ctrl_sp_ptr;
	fe_page_1	*fp1 = (fe_page_1 *)softc->mapped_va[MAP_FE_HFLAG1];
	fe_page_2	*fp2 = (fe_page_2 *)softc->mapped_va[MAP_FE_HFLAG2];
	struct at_proc	*ap  = softc->at_curr;
	struct seg	*ssp;
	struct seg	*usp;
	int		 exitflag = 0;

	DEBUGT(TRACE_gt_debug, ("gta_stop:\n"));

	if (softc->flags & F_THREAD_RUNNING) {

		if (gt_validthread(softc, ap)) {

			/* KK needs work */
			if ((ap->ap_proc->p_tlist->t_flag & LWPEXIT) ||
			    (ap->ap_flags & GTA_EXIT))
				exitflag = 1;

			gt_set_flags(softc, &ap->ap_flags, GTA_STOP);
		}

		usp = softc->uvcrseg;
		ssp = softc->svcrseg;

		if (!exitflag) {
		    if (usp)
			hat_unload(usp->s_as, usp->s_base, usp->s_size);
		    if (ssp)
			hat_unload(ssp->s_as, ssp->s_base, ssp->s_size);
		}

		softc->uvcrseg = (struct seg *) NULL_XXX;
		softc->svcrseg = (struct seg *) NULL_XXX;

		if (!(ap->ap_flags & GTA_ABORT)) {

			/*
			 * Wait for the kmcb channel to be clear
			 */
			gta_kmcbwait(softc);

			/*
			 * Flush the graphics pipeline, the context if
			 * so requested,  and halt.
			 */
			gt_wait_for_thaw(softc);

			softc->kmcb.command = HKKVC_FLUSH_RENDERING_PIPE |
			    HKKVC_PAUSE_WITH_INTERRUPT;

			exitflag = 0;

			if (gt_validthread(softc, ap)) {
				/* KK needs work */
				if ((ap->ap_proc->p_tlist->t_flag & LWPEXIT) ||
				    (ap->ap_flags & GTA_EXIT))
					exitflag = 1;
			}

			if (!exitflag)
				softc->kmcb.command |= HKKVC_FLUSH_FULL_CONTEXT;

			if (!(softc->flags & F_UCODE_STOPPED))
				fep->fe_hflag_0  = 1;

			gta_kmcbwait(softc);

			/*
			 * Save the user and signal vcr states
			 */

			ap->ap_flags &= ~GTA_VCRMASK;

			if (fp2->fe_hflag_2 & 0x1)
				ap->ap_flags |=  GTA_UVCR;
		
			if (fp2->fe_dflag_2 & 0x1)
				ap->ap_flags |=  GTA_GTUVCR;
		
			if (fp1->fe_hflag_1 & 0x1)
				ap->ap_flags |=  GTA_SVCR;

			if (fp1->fe_dflag_1 & 0x1)
				ap->ap_flags |=  GTA_GTSVCR;

			gt_wait_for_thaw(softc);

			gta_loadroot(softc, (struct gt_lvl1 *)NULL_XXX,
			    MIA_CLEARROOT);

		}

		softc->at_curr =  softc->at_head;
		gt_clear_flags(softc, &softc->flags,
		    (F_THREAD_RUNNING | F_SUSPEND));
		wakeup(&softc->wchan[WCHAN_SUSPEND]);
	}
}


/*
 * Start an accelerator thread
 */
static void
gta_start(softc, ap)
	struct gt_softc *softc;
	struct at_proc *ap;
{
	fe_ctrl_sp *fep = softc->fe_ctrl_sp_ptr;
	fe_page_1  *fp1 = (fe_page_1 *)softc->mapped_va[MAP_FE_HFLAG1];
	fe_page_2  *fp2 = (fe_page_2 *)softc->mapped_va[MAP_FE_HFLAG2];

	gta_kmcbwait(softc);
	gt_wait_for_thaw(softc);

	if (softc->flags & F_UCODE_STOPPED)
		return;


	/*
	 * Make sure that this is still valid.  It may have disconnected
	 * while we were asleep in kmcbwait().
	 */
	if (gt_validthread(softc, ap) && !(ap->ap_flags & GTA_BLOCKED)) {

		/*
		 * Load the root pointer into the GT, and load the
		 * user's mcb pointer and the user's context.
		 */
		gta_loadroot(softc, ap->ap_lvl1, MIA_LOADROOT);

		mutex_enter(&softc->hdw_lock);
		mutex_enter(&softc->softc_lock);

		softc->kmcb.command  = HKKVC_LOAD_USER_MCB | HKKVC_LOAD_CONTEXT;
		softc->kmcb.user_mcb = ap->ap_umcb;
		softc->at_curr       = ap;

		fp2->fe_hflag_2 = (ap->ap_flags & GTA_UVCR) ? 1:0;
		fp2->fe_dflag_2 = (ap->ap_flags & GTA_GTUVCR) ? 1:0;

		fp1->fe_hflag_1 = (ap->ap_flags & GTA_SVCR) ? 1:0;
		fp1->fe_dflag_1 = (ap->ap_flags & GTA_GTSVCR) ? 1:0;

		fep->fe_hflag_0  = 1;
		gt_sync = fep->fe_hflag_0;
		gt_set_flags_nlock(softc, &softc->flags, F_THREAD_RUNNING);
		gt_clear_flags_nlock(softc, &ap->ap_flags, GTA_STOP);

		mutex_exit(&softc->softc_lock);
		mutex_exit(&softc->hdw_lock);
	}

	/*
	 * A process might be sleeping while processing an address
	 * space fault caused by referencing the user VCRs.
	 */
	wakeup(&softc->wchan[WCHAN_VCR]);
}



/*
 * Wait for the kmcb channel to be clear
 */
static void
gta_kmcbwait(softc)
	struct gt_softc *softc;
{
	fe_ctrl_sp *fep		=  softc->fe_ctrl_sp_ptr;
	kcondvar_t *wchan	= &gt_scheduler_flag;
	int	    notfirst	= 0;
	u_int	    pauseflag;

	pauseflag = softc->kmcb.command & HKKVC_PAUSE_WITH_INTERRUPT;

	while (fep->fe_hflag_0) {

	    if (!pauseflag || notfirst)
		gt_scheduler_tid = timeout((void (*)())gt_timeout,
		    (caddr_t) wchan, gt_quantum ? gt_quantum:GT_QUANTUM);

#ifdef GT_USE_COND_VAR
	    /* since we are called by scheduler, we should already hold lock */
	    ASSERT2(MUTEX_HELD(&gt_sched_lock) && mutex_owned(&gt_sched_lock));
	    cv_wait(wchan, &gt_sched_lock);
#else
	    (void) sleep(wchan, PZERO+1);
#endif
	    notfirst = 1;
	}

#ifdef sun4m
        /*
         * Force any buffered DVMA writes to complete
         */
        flush_writebuffers();
#endif sun4m

}


/*
 * Freeze the GT's ATU, invalidate its TLBs,
 * load a new root pointer, and release the ATU.
 */
static void
gta_loadroot(softc, root, fcn)
	struct gt_softc *softc;
	struct gt_lvl1	*root;
	enum   mia_ops   fcn;
{
	fe_ctrl_sp  *fep  = softc->fe_ctrl_sp_ptr;
	fe_page_1   *fp1  = (fe_page_1 *)softc->mapped_va[MAP_FE_HFLAG1];
	u_int rootptp;

	mutex_enter(&softc->hdw_lock);

	gt_freeze_atu(softc, F_FREEZE_LDROOT);

	gt_set_flags(softc, &fep->fe_atu_syncr, ATU_CLEAR);

	switch (fcn) {

	case MIA_LOADROOT:
		rootptp = (u_int)GT_KVTOP((int)root) | ROOTVALID;
		break;

	case MIA_CLEARROOT:
		rootptp = (u_int)NULL_XXX;
		break;

	default:
		gt_thaw_atu(softc, F_FREEZE_LDROOT);
		mutex_exit(&softc->hdw_lock);
		panic("gta_loadroot: bad argument");
		return;
	}

	fp1->fe_rootptp = rootptp;
	gt_sync = fp1->fe_rootptp;

	gt_thaw_atu(softc, F_FREEZE_LDROOT);

	mutex_exit(&softc->hdw_lock);
}




/*
 * GT DVMA hash routines
 */
static void
gta_hash_insert(map)
	struct gta_dvmamap *map;
{
	unsigned hashindex;

	hashindex = GT_HASH(map->gtm_addr);

	map->gtm_hashnext = gta_dvmahash[hashindex];
	gta_dvmahash[hashindex] = map;
}


static void
gta_hash_delete(map)
	struct gta_dvmamap *map;
{
	struct gta_dvmamap *node, *trailnode;
	unsigned hashindex;

	hashindex = GT_HASH(map->gtm_addr);
	node      = gta_dvmahash[hashindex];
	trailnode = (struct gta_dvmamap *)NULL_XXX;

	while (node) {
		if (node == map) {

			if (trailnode)
				trailnode->gtm_hashnext = node->gtm_hashnext;
			else
				gta_dvmahash[hashindex] = node->gtm_hashnext;

			return;
		}
		trailnode = node;
		node = node->gtm_hashnext;
	}
}


static struct gta_dvmamap *
gta_hash_find(addr, as)
	caddr_t addr;
	struct as *as;
{
	unsigned hashindex;
	struct gta_dvmamap *node;

	hashindex = GT_HASH(addr);
	node      = gta_dvmahash[hashindex];

	while (node) {
		if ((node->gtm_addr == addr) && (node->gtm_as == as))
			return (node);

		node = node->gtm_hashnext;
	}

	return (NULL_XXX);
}


/*
 * GT hardware manipulations
 *
 *    - enable/disable interrupts
 *    - freeze/thaw the ATU
 *    - wait for RP CSR PFBUSY to be reset
 */

/*
 * Enable GT interrupts specified x.
 */
static void
gt_enable_intr(softc, x)
	struct gt_softc *softc;
	unsigned x;
{
	struct fe_i860_sp *fe = (struct fe_i860_sp *)softc->mapped_va[MAP_FE_I860];
	u_int intr_reg;

	/*
	 * Enable most of the interrupts
	 */
	mutex_enter(&softc->hdw_lock);
	mutex_enter(&softc->softc_lock);

	intr_reg = softc->fe_ctrl_sp_ptr->fe_hisr;
	softc->fe_ctrl_sp_ptr->fe_hisr = intr_reg | HISR_INTMASK | (x);

	/*
	 * spooky - This is needed, but we don't know why.
	 *
	 * Without the delay, the localbus timeout enable bit does
	 * not set, and the GT starts stuttering -- sending lots
	 * and lots of partial and repeated bits of messages to the
	 * host.
	 */
	DELAY(1000);

/*	fe->hoint_msk = FE_LBTO;  KK */
	fe->hoint_msk = 0; 
	gt_sync = fe->hoint_msk;

	mutex_exit(&softc->softc_lock);
	mutex_exit(&softc->hdw_lock);
}


/*
 * Freeze the GT ATU
 *
 *      Called by: 	gt_intr gt_intr_lvl1 gt_intr_tlb gta_loadroot
 *			gta_unload
 *      Calls    : 	gt_status_dump
 *
 */
#define FREEZE_DELAY	1000		/* 1 millisecond	*/

static void
gt_freeze_atu(softc, cond)
	struct gt_softc *softc;
	unsigned cond;
{
	fe_ctrl_sp	*fep = softc->fe_ctrl_sp_ptr;
	int		s;

	mutex_enter(&softc->softc_lock);

	if ((softc->flags & F_ATU_FROZEN) == 0) {
		int cnt = FREEZE_DELAY;

		/*
		 * We need to re-assert ATU_FREEZE when we don't see
		 * FREEZE_ACK to avoid a race in the frontend.  If
		 * we don't do so, we might assert ATU_FREEZE whilst
		 * the frontend is searching its TLB for a translation
		 * that it doesn't have.  In this event, FREEZE_ACK
		 * will never get asserted.  Re-asserting ATU_FREEZE
		 * clears the condition.
		 */

#ifdef GT_STATISTICS_ON
		gtstat.gs_freeze_atu++;
#endif GT_STATISTICS_ON

		while (--cnt > 0) {
			fep->fe_atu_syncr |= ATU_FREEZE;
			if (fep->fe_hcr & FREEZE_ACK)
				break;

			usec_delay(1);
		}

		if (!(fep->fe_hcr & FREEZE_ACK)) {
			gt_status_dump(softc, DUMP_GT_REGS);
			panic("GT ATU won't freeze");
		}


		/*
		 * Having frozen the ATU, clear any pending ATU
		 * interrupts.  The condition can re-assert the
		 * interrupt after we thaw.
		 */
		fep->fe_hisr &=
		    ~(HISR_ATU|HISR_ROOT_INV|HISR_LVL1_INV|HISR_TLB_MISS);
		gt_sync = fep->fe_hisr;
	}

	softc->flags |= cond;

	mutex_exit(&softc->softc_lock);
}


/*
 * Thaw the GT ATU
 */
static void
gt_thaw_atu(softc, cond)
	struct gt_softc *softc;
	unsigned cond;
{
	fe_ctrl_sp *fep = softc->fe_ctrl_sp_ptr;
	int    s;

	mutex_enter(&softc->softc_lock);

	softc->flags &= ~cond;

	if (!(softc->flags&F_ATU_FROZEN)) {

		fep->fe_atu_syncr &= ~(ATU_FREEZE|ATU_CLEAR);
		gt_sync = fep->fe_atu_syncr;
		wakeup(&softc->wchan[WCHAN_THAW]);
	}

	mutex_exit(&softc->softc_lock);
}


static void
gt_wait_for_thaw(softc)
	struct gt_softc *softc;
{

#ifdef GT_USE_COND_VAR
	mutex_enter(&softc->softc_lock);
	while (softc->flags & F_ATU_FROZEN)
		(void) cv_wait(&softc->wchan[WCHAN_THAW], &softc->softc_lock);
	mutex_exit(&softc->softc_lock);
#else
	while (softc->flags & F_ATU_FROZEN)
		(void) sleep(&softc->wchan[WCHAN_THAW], PZERO+1);
#endif
}


static void
gt_set_flags(softc, ptr, flags)
	struct gt_softc *softc;
	unsigned *ptr;
	unsigned flags;
{
	int s;

	mutex_enter(&softc->softc_lock);

	*ptr |= flags;

	mutex_exit(&softc->softc_lock);
}


static void
gt_clear_flags(softc, ptr, flags)
	struct gt_softc *softc;
	unsigned *ptr;
	unsigned flags;
{
	int s;

	mutex_enter(&softc->softc_lock);

	*ptr &= ~flags;

	mutex_exit(&softc->softc_lock);
}


/*
 * Check whether the PF (pixel formatter) is busy.
 * If so, spin loop a short while for nonbusy.
 * Returns 1 if busy, 0 otherwise.
 *
 * XXX - We need to do something better than printing the
 * persistent busy message
 */
static
gt_check_pf_busy(softc)
	struct gt_softc *softc;
{
	rp_host *rp_host_p = (rp_host *)softc->mapped_va[MAP_RP_HOST_CTRL];

	DEBUGT(TRACE_gt_debug, ("gt_check_pf:\n"));

#ifndef sun4c
	/*
	 * If we may be in an MP environment, we must take the precaution
	 * of removing the current user's mapping to the PFGO page so that
	 * we can preserve the integrity of this check_pf_busy operation.
	 */
	if (softc->curcntxt) {
		hat_unload(softc->curcntxt->s_as,
		    softc->curcntxt->s_base + RP_HOST_CTRL_SZ,
		    2 * GT_PAGESIZE);
	}
#endif sun4c

	CDELAY(!(rp_host_p->rp_host_csr_reg & GT_PF_BUSY), GT_SPIN_PFBUSY);

	if (rp_host_p->rp_host_csr_reg & GT_PF_BUSY) {
		printf("%s: PF persistent busy\n", softc->unit_name);
		gt_status_dump(softc, DUMP_GT_REGS);

		return (1);
	} else
		return (0);
}


/*
 * Print useful registers for the diagnosticians.
 */
static void
gt_status_dump(softc, flags)
	struct gt_softc *softc;
	unsigned flags;
{
	fe_ctrl_sp    *fep = softc->fe_ctrl_sp_ptr;
#ifdef GT_DEBUG_ON
	fe_page_1     *fp1 = (fe_page_1 *)softc->mapped_va[MAP_FE_HFLAG1];
	fe_i860_sp    *fe  = (fe_i860_sp *)softc->mapped_va[MAP_FE_I860];
	rp_host	      *rh = (rp_host *)softc->mapped_va[MAP_RP_HOST_CTRL];
	long  peekval;
	unsigned int   hcr, hisr, atusync, par, rootindex, lvl1index;
	unsigned int   hold, lbdes, lbseg, intstat;
	unsigned int   su_csr, su_idesc, ew_csr, si_csr1;
	unsigned int   si_csr2, fe_asr, fe_csr, host_asr, host_csr;

	struct rp_regs {
		u_int	su_csr,
			    pad0,
			su_input_data,
			    pad1,
			ew_csr,
			si_csr1,
			si_csr2,
			pbm_fe_asr,
			pbm_fe_csr;
	} *rp = (struct rp_regs *)softc->mapped_va[MAP_RP_FE_CTRL];

#if defined(WARLOCK) /* || defined(LOCKNEST) */
	mutex_enter(&softc->hdw_lock);
#endif

	if (flags & DUMP_MIA_REGS) {

		/*
		 * Peek at the first register to be sure that we can read
		 * GT registers.  If we can, we can just read the others.
		 */
		if (ddi_peekl(softc->devinfo_p,
			(long *) &fep->fe_hcr, &peekval) != 0) {
			printf("gt_status:  cannot read FE registers\n");
			return;
		}

		rootindex = fp1->fe_rootindex;
		lvl1index = fep->fe_lvl1index;
		par	  = fep->fe_par;

		hcr	= peekval	    & 0xff00075b;
		hisr  	= fep->fe_hisr	    & 0xef0fa80f;
		atusync = fep->fe_atu_syncr & 0x00000003;
		hold	= fe->fe_hold	    & 0x00000003;
		lbdes	= fe->lbdes	    & 0x0000000f;
		lbseg	= fe->lbseg	    & 0x00000030;
		intstat	= fe->hoint_stat    & 0x00000001;

		printf("gt fe hcr:	0x%X\n", hcr);
		printf("      hisr:	0x%X\n", hisr);
		printf("      atu sync:	0x%X\n", atusync);
		printf("      test reg:	0x%X\n", fep->fe_test_reg);
		printf("      par:	0x%X\n", par);
		printf("      root ptp:	0x%X\n", fp1->fe_rootptp);
		printf("      rootindx:	0x%X\n", rootindex);
		printf("      lvl1:	0x%X\n", fep->fe_lvl1);
		printf("      lvl1indx:	0x%X\n", lvl1index);
		printf("      hold:	0x%X\n", hold);
		printf("      lbdes:    0x%X\n", lbdes);
		printf("      lbseg:    0x%X\n", lbseg);
		printf("      intstat:	0x%X\n", intstat);
		printf("      lbto_err:	0x%X\n\n", fe->lb_err_addr);

		printf("partially decoding these, we find:\n");
		if (hcr & 0xaa000000) {
			printf("    host flags:");
			if (hcr & 0x80000000) printf("  0");
			if (hcr & 0x20000000) printf("  1");
			if (hcr & 0x08000000) printf("  2");
			if (hcr & 0x02000000) printf("  3");
			printf("\n");
		}

		if (hcr & 0x55000000) {
			printf("   gt flags:");
			if (hcr & 0x40000000) printf("  0");
			if (hcr & 0x10000000) printf("  1");
			if (hcr & 0x04000000) printf("  2");
			if (hcr & 0x01000000) printf("  3");
			printf("\n");
		}

		if ((hcr & 0x0000025b) || (atusync & 0x00000003)) {
			printf("    atu state:");
			if (hcr & 0x00000002) printf("  go");
			if (hcr & 0x00000008) printf("  ss");
			if (hcr & 0x00000010) printf("  jam");
			if (hcr & 0x00000040) printf("  gt reset");
			if (hcr & 0x00000001) printf("  fe reset");
			if (atusync & 0x00000001) printf("  atu clear");
			if (atusync & 0x00000002) printf("  atu freeze");
			if (hcr & 0x00000200)     printf("  freeze ack");
			printf("\n");
		}

		if (hold & 0x00000003) {
			printf("    i860 hold:");
			if (hold & 0x00000001) printf("  hold");
			if (hold & 0x00000002) printf("  hlda");
			printf("\n");
		}

		if (hisr & 0xe0000000) {
			printf("    bus-related interrupts:");
			if (hisr & 0x80000000) printf("  mst0");
			if (hisr & 0x40000000) printf("  berr");
			if (hisr & 0x20000000) printf("  size");
			printf("\n");
		}

		if (hisr & 0x0e000000) {
			caddr_t vaddr;

			vaddr = (caddr_t)
			    ((rootindex & INDX1_MASK) << INDX1_SHIFT |
			     (lvl1index & INDX2_MASK) << INDX2_SHIFT |
			     (par & PGOFF_MASK));

			printf("    atu-related interrupts:");
			if (hisr & 0x08000000) printf("  atu");
			if (hisr & 0x04000000) printf("  root invalid");
			if (hisr & 0x02000000) printf("  level 1 invalid");
			if (hisr & 0x01000000) printf("  tlb miss");
			printf("\n    virtual address: 0x%X\n", vaddr);
		}
	}

	if (flags & DUMP_RP_REGS) {
		

		if (ddi_peekl(softc->devinfo_p,
			(long *) &rp->su_csr, &peekval) != 0) {
			printf("gt_status: cannot read RP registers\n");
			return;
		}

		su_csr		= peekval	      & 0xb0ff7edb;
		su_idesc	= rp->su_input_data   & 0x0fff000f;
		ew_csr		= rp->ew_csr	      & 0x40000fff;
		si_csr1		= rp->si_csr1	      & 0x7fffffef;
		si_csr2		= rp->si_csr2	      & 0x8000ffff;
		fe_asr		= rp->pbm_fe_asr      & 0x00000007;
		fe_csr		= rp->pbm_fe_csr      & 0x0000ffff;
		host_asr	= rh->rp_host_as_reg  & 0x00000007;
		host_csr	= rh->rp_host_csr_reg & 0x0000007b;
		
		printf("gt su csr:	0x%X\n", su_csr);
		printf("      inp desc:	0x%X\n", su_idesc);
		printf("   ew csr:	0x%X\n", ew_csr);
		printf("   si csr 1:	0x%X\n", si_csr1);
		printf("      csr 2:	0x%X\n", si_csr2);
		printf("   fb fe asr:	0x%X\n", fe_asr);
		printf("      fe csr:	0x%X\n", fe_csr);
		printf("      host asr: 0x%X\n", host_asr);
		printf("      host csr: 0x%X\n", host_csr);

		printf("Nestled in these registers, we find:\n");

		if ((su_csr & 0x00004200)  || (ew_csr & 0x40000000) ||
		    (si_csr1 & 0x40000000) || (fe_csr & 0x00000804)) {
			printf("    interrupts enabled:");
			if (su_csr&0x00004000) printf("  su input full");
			if (su_csr&0x00000200)
				printf("  dsp input sync error");
			if (ew_csr&0x40000000) printf("  ew input seq err");
			if (si_csr1&0x40000000) printf("  si input seq err");
			if (fe_csr & 0x00002000)  printf("  rp semaphore");
			if (fe_csr & 0x00000800)  printf("  pick/hit");
			if (fe_csr & 0x00000004)  printf("  vrt");
			printf("\n");
		}

		if (su_csr & 0x0000b800) {
			printf("    su:");
                	if (su_csr & 0x00002000) printf("  input not full");
                	if (su_csr & 0x00000800) printf("  input data rdy");
                	if (su_csr & 0x00001000) printf("  output data rdy");
			printf("\n");
		}

		if (su_csr & 0x80000000) printf("    su p wait\n");

		if (!(su_idesc & 0x08000000))
			printf("    input fifo stage 1 full\n");
		if (!(su_idesc & 0x04000000))
			printf("    input fifo stage 2 empty\n");


		printf("    dsp 0:");
		if (su_csr & 0x00000001) printf("  run");
		if (su_csr & 0x00000008) printf("  disable");
		if (su_csr & 0x10000000) printf("  wait");
		if (su_csr & 0x00000040) printf("  input sync err");

		if (!(su_idesc & 0x00800000))
			printf("  input fifo stage 2 almost full");
		if (!(su_idesc & 0x00400000))
			printf("  input fifo stage 2 empty");

		if (!(su_idesc & 0x00040000))
			printf("  output fifo full");
		else if (!(su_idesc & 0x00010000))
			printf("  output fifo empty");
		else if (!(su_idesc & 0x00020000))
			printf("  output fifo almost empty");
		printf("\n");


		printf("    dsp 1:");
		if (su_csr & 0x00000002) printf("  run");
		if (su_csr & 0x00000010) printf("  disable");
		if (su_csr & 0x20000000) printf("  wait");
		if (su_csr & 0x00000080) printf("  input sync err");

		if (!(su_idesc & 0x02000000))
			printf("  input fifo stage 2 almost full");
		if (!(su_idesc & 0x01000000))
			printf("  input fifo stage 2 empty");

		if (!(su_idesc & 0x00200000))
			printf("  output fifo full");
		else if (!(su_idesc & 0x00100000))
			printf("  output fifo almost empty");
		else if (!(su_idesc & 0x00080000))
			printf("  output fifo empty");
		printf("\n");


		if (ew_csr & 0x0000007f) {
			printf("    ew:");
			if (ew_csr & 0x00000040) printf("  inp seq err");
			if (ew_csr & 0x00000020) printf("  accepting data");
			if (ew_csr & 0x00000010) printf("  output data rdy");
			if (ew_csr & 0x00000008) printf("  held\n");
			if (ew_csr & 0x00000004) printf("  reset\n");
			if (ew_csr & 0x00000002) printf("  semaphore flag");
			if (ew_csr & 0x00000001) printf("  antialiasing");
			printf("\n");
		}

		if (si_csr1 & 0x3000006b) {
			printf("    si:");
			if (si_csr1 & 0x20000000)
				printf("  x msip almost full");
			if (si_csr1 & 0x10000000)
				printf("  z msip almost full");
			if (si_csr1 & 0x00000040) printf("  input seq err");
			if (si_csr1 & 0x00000020) printf("  accepting data");
			if (si_csr1 & 0x00000008) printf("  held");
			if (si_csr1 & 0x00000004) printf("  reset");
			if (si_csr1 & 0x00000001) printf("  semaphore flag");
			printf("\n");
		}


		if (fe_csr & 0x000017fa) {
			printf("    fe pbm csr:");
			if (fe_csr&0x00001000)  printf("  rp semaphore");
			if (fe_csr&0x00000400)  printf("  pick/hit");
			if (fe_csr&0x00000200)  printf("  pick pending");
			if (fe_csr&0x00000100)  printf("  si loopback rdy");
			if (fe_csr&0x00000080)  printf("  si loopback");
			if (fe_csr&0x00000040)  printf("  pf busy");
			if (fe_csr&0x00000020)  printf("  pb not busy");
			if (fe_csr&0x00000010)  printf("  fe stalling rp");
			if (fe_csr&0x00000008)  printf("  rp stalled");
			if (fe_csr&0x00000002)  printf("  vert retrace");
			printf("\n");
		}

		if (fe_csr & 0x00000001)  printf("    fe fb stateset 1\n");
		else			  printf("    fe fb stateset 0\n");

		if (host_csr & 0x0000007a) {
			printf("    host pbm csr:");
			if (host_csr&0x00000040) printf("  pf busy");
			if (host_csr&0x00000020) printf("  pb not busy");
			if (host_csr&0x00000010) printf("  host stalling rp");
			if (host_csr&0x00000008) printf("  rp stalled");
			if (host_csr&0x00000002) printf("  vert retrace");
			printf("\n");
		}
		if (host_csr & 0x00000001) printf("    host stateset 1\n");
		else			   printf("    host stateset 0\n");

		if (host_csr & 0x00000008) {
			printf("    rp stalled by:");
			if (fe_csr   & 0x00000010)  printf("  fe");
			if (host_csr & 0x00000010)  printf("  host");
			if (fe_csr   & 0x00001000)  printf("  rp semaphore");
			if (fe_csr   & 0x00000400)  printf("  pick/hit");
			if (fe_csr   & 0x00000200)  printf("  pick pending");
			if (!(fe_csr   & 0x00000010) &&
			    !(host_csr & 0x00000010) &&
			    !(fe_csr   & 0x00001000) &&
			    !(fe_csr   & 0x00000400) &&
			    !(fe_csr   & 0x00000200))
				printf("  wait for vertical");
			printf("\n");
		}
	}

#if defined(WARLOCK) /* || defined(LOCKNEST) */
	mutex_exit(&softc->hdw_lock);
#endif
#else GT_DEBUG_ON

#if defined(WARLOCK) /* || defined(LOCKNEST) */
	mutex_enter(&softc->hdw_lock);
#endif

        gt_sync = fep->fe_hisr;

#if defined(WARLOCK) /* || defined(LOCKNEST) */
	mutex_exit(&softc->hdw_lock);
#endif
#endif GT_DEBUG_ON
}


/*
 * lightpen routines
 */
struct	lightpen_events *lightpen_readbuf   = NULL_XXX;
struct	lightpen_events *lightpen_writebuf  = NULL_XXX;
struct	lightpen_events  lightpen_readbuf_A = {NULL_XXX, 0};
struct	lightpen_events  lightpen_readbuf_B = {NULL_XXX, 0};
int lightpen_opened = 0;

store_lightpen_events(softc, type, val)
	struct gt_softc *softc;
	unsigned type;
	unsigned val;
{
	struct	lightpen_events_data	*datap, *newptr, *pdatap;
	int	s;

	if (!lightpen_opened)
		return (0);

	mutex_enter(&softc->softc_lock);

	/*
	 * Figure out which buffer to write to
	 */
	lightpen_writebuf = &lightpen_readbuf_A;

	/*
	 * switch buffers?
	 */
	if (lightpen_writebuf->flags & LP_READING)
		lightpen_writebuf = &lightpen_readbuf_B;	/* yes */

	/*
	 * Traverse the list
	 */
	if (lightpen_writebuf->event_list == NULL_XXX) {

		/*
		 * found the free pointer
		 */
		 newptr = (struct lightpen_events_data *)
			    kmem_alloc(sizeof (*newptr), KM_NOSLEEP);
		if (newptr == NULL_XXX) 
		{
			mutex_exit(&softc->softc_lock);
			printf("store_lightpen_events: no memory\n");
			return (1);
		}
		else
		{
			newptr->next_event  = NULL_XXX;
			newptr->event_type  = type;
			newptr->event_value = val;
			lightpen_writebuf->event_list = newptr;
			lightpen_writebuf->event_count++;

			if ((lightpen_readbuf == NULL_XXX) ||
			    (!(lightpen_readbuf->flags & LP_READING)))
				lightpen_readbuf = lightpen_writebuf;
			mutex_exit(&softc->softc_lock);
			return (0);
		}
	}

	datap  = lightpen_writebuf->event_list;
	pdatap = datap;

	while (datap != NULL_XXX) {
		pdatap = datap;
		datap = datap->next_event;
	}

	/*
	 * Found a null pointer
	 */
	newptr = (struct lightpen_events_data *)
			    kmem_alloc(sizeof(*newptr), KM_NOSLEEP);
	if (newptr == NULL_XXX)
	{
		mutex_exit(&softc->softc_lock);
		printf("store_lightpen_events: no memory\n");
		return (1);
	} 

	newptr->next_event  = NULL_XXX;
	newptr->event_type  = type;
	newptr->event_value = val;
	pdatap->next_event  = newptr;
	lightpen_writebuf->event_count++;

	if ((lightpen_readbuf == NULL_XXX) ||
	    (!(lightpen_readbuf->flags & LP_READING)))
		lightpen_readbuf = lightpen_writebuf;

	mutex_exit(&softc->softc_lock);
	return (0);
}


/********************************************************************/
/********************************************************************/
/*******************                              *******************/
/*******************    LOADABLE MODULE SUPPORT   *******************/
/*******************                              *******************/
/********************************************************************/
/********************************************************************/

extern struct mod_ops mod_driverops;

static struct cb_ops gt_cb_ops = {
	gt_open,		/* open */
	gt_close,		/* close */
	nodev,			/* strategy	-- not supported */
	nodev,			/* print	-- not supported */
	nodev,			/* dump		-- not supported */
	nodev,			/* read		-- not supported */
	nodev,			/* write	-- not supported */
	gt_ioctl,		/* ioctl */
	nodev,			/* devmap	-- not supported */
	gt_mmap,		/* mmap */
	gt_segmap,		/* segmap */
	nochpoll,		/* poll -- poll(2) not supported */
	ddi_prop_op,		/* cb_prop_op */
	0,			/* streamtab  */
#ifdef GT_USE_COND_VAR
	D_NEW | D_MTSAFE	/* Driver compatibility flag */
#else
	D_NEW			/* Driver compatibility flag */
#endif
};

static struct dev_ops gt_ops = {
	DEVO_REV,		/* devo_rev, */
	0,			/* refcnt  */
	gt_info,		/* info */
	gt_identify,		/* identify */
	gt_probe,		/* probe */
	gt_attach,		/* attach */
	gt_detach,		/* detach */
#ifdef DWP
	gt_reset,		/* reset */
#else
	0,			/* reset */
#endif
	&gt_cb_ops,		/* driver operations */
	(struct bus_ops *)0	/* no bus operations */
};

static	char	_depends_on[] = "misc/seg_drv";

static struct modldrv modldrv = {
	&mod_driverops,		/* Type of module. This is a driver.*/
#ifdef	DEVELOPMENT_ONLY
	__DATE__ ", " __TIME__,	/* module name & vers. for modinfo  */
#else	DEVELOPMENT_ONLY
	"Graphics accel drv gt.c 1.1 'gt'",
				/* module name & vers. for modinfo  */
#endif	DEVELOPMENT_ONLY
	&gt_ops			/* address of ops struct for gt drv */
};

static struct modlinkage modlinkage = {
	MODREV_1,		/* rev. of loadable modules system  */
	(void *)&modldrv,	/* address of the gt linkage struct */
	NULL_void_p		/* terminate list of linkage structs*/
};

/*
 * _init() - Initialize loadable module during modload process.
 *
 * INPUT:	None.
 *
 * OUTPUT:	If successful, any mutexes are initialized.
 *
 * RETURN:	The return value from mod_install(), which is not
 *		part of the driver (definition unknown). XXX
 *		The document "5.0 Boot and Configuration" 
 *		by Joe Provino states that on error an errno
 *		number will be returned (from errno.h).
 */
int
_init(void)
{
	int	retval = 0;

	DEBUGT(TRACE_MODLOAD, ("_init: entering, COMPILED: %s, %s\n",
						__TIME__, __DATE__));
	/*
	 * Initialize global mutexes
	 */
#ifdef	GT_MT_SAFE
	gt_global_mutex_init();
	/* GT_GLOBAL_MUTEX_ENTER; */
#endif	GT_MT_SAFE

	/*
	 * Initialize softc structures
	 */
#ifdef GT_USE_DDI_SOFT_STATE
	retval = ddi_soft_state_init(&gt_state, sizeof (struct gt_softc), 1);
#else
	GT_LIST_HEAD_INIT(&gt_softc_list_head, gt_softc, softc_list);
#endif

	if (retval == 0)
	    retval = mod_install(&modlinkage);

	/* GT_GLOBAL_MUTEX_EXIT; */

	if (retval != 0)
	{
		GT_ERROR(TRACE_MODLOAD,
			("_init: mod_install FAILED, returned %d\n",
							retval));
#ifdef	GT_MT_SAFE
		/*
		 * Deactivate global mutex so that we may unload
		 * the driver (it will be unloaded if we return
		 * from _init() with a non zero value).
		 */
		gt_global_mutex_destroy();
#endif	GT_MT_SAFE
#ifdef GT_USE_DDI_SOFT_STATE
		ddi_soft_state_fini(&gt_state);
#endif
	}

	DEBUGT(TRACE_MODLOAD, ("_init: leaving: returning %d\n",
							retval));
	return retval;
}


/*
 * _fini() - Handle request to unload the gt driver.
 * 		
 *
 * INPUT:	None.
 *
 * OUTPUT:	The driver is not obligated at honor the request
 *		to unload, and should not if any instances are in
 *		use. If the driver decides to honor the request,
 *		any mutexes are deactivated, interrupt vectors are
 *		unregistered, all heap memory is returned, and the
 *		driver module is unloaded.
 *
 * RETURN:	EBUSY if the driver declines to unload.
 *		DDI_FAILURE if mod_remove() is unsuccessful.
 *		DDI_FAILURE if gt_detach() is unsuccessful.
 *		DDI_SUCCESS if the unload is successful.
 *
 *		The document "5.0 Boot and Configuration" 
 *		by Joe Provino states that on error an errno
 *		number will be returned (from errno.h).
 *
 *		According to the document "HowToUnload",
 *		_fini should return the return value from 
 *		mod_remove(). Since I found no definition for
 *		mod_remove(), I did not abide by this suggestion.
 *
 * NOTE: XXX	There are some loose ends here. It is not clear how
 *		a driver is to recover if mod_remove() or gt_detach()
 *		is unsuccessful. We could be left with one or all 
 *		units inaccessible and the driver not unloadable.
 */
int
_fini(void)
{
	struct gt_softc	*softc;		/* node_p */
	struct gt_list	*list_p;		/* list_p */
	int		retval;			/* return value */

	DEBUGT(TRACE_MODLOAD, ("_fini: entering\n"));
	mutex_enter(&gt_global_mutex);

#ifndef GT_USE_DDI_SOFT_STATE
	/*
	 * Check to see if all units are fully closed
	 * (both the direct and the accelerated minor devices).
	 */
	GT_TRAVERSE_LIST(list_p, softc, gt_softc, &gt_softc_list_head)
	{
		if (softc->flags & F_GTOPEN)
		{
			DEBUGT(TRACE_MODLOAD,
			  ("_fini: unit %d busy: softc flags: 0x%x\n",
				softc->unit_no, softc->flags));
			retval = EBUSY;
			goto error_out;
		}
	}

	DEBUGT(TRACE_MODLOAD, ("_fini: no units busy.\n"));
#endif

	/*
	 * If we got here, we are approving the unload. Let's try.
	 */
	retval = mod_remove(&modlinkage);
	if (retval != 0)	/* mod_remove failed */
	{
		GT_ERROR(TRACE_MODLOAD,
			("_fini: mod_remove FAILED, ret: %d\n",
							retval));
		retval = DDI_FAILURE;
		goto error_out;
	}

	DEBUGT(TRACE_MODLOAD, ("_fini: mod_remove SUCCEEDED.\n"));

	/*
	 * Reverse the effects of _init(), if any.
	 */
#ifdef	GT_MT_SAFE
	/*
	 * Release and deactivate global mutex so that
	 * the driver can be unloaded.
	 */
	mutex_exit(&gt_global_mutex);
	gt_global_mutex_destroy();
#endif	GT_MT_SAFE

#ifdef GT_USE_DDI_SOFT_STATE
	if (retval == 0) {
	    ddi_soft_state_fini(&gt_state);
	    retval = DDI_SUCCESS;
	}
#endif

	DEBUGT(TRACE_MODLOAD, ("_fini: leaving, returning %d\n",
							retval));
	return retval;

error_out:
	mutex_exit(&gt_global_mutex);
	DEBUGT(TRACE_MODLOAD, ("_fini: leaving, returning %d\n",
							retval));
	return retval;
}

/*
 * _info() - XXX No definition.
 *
 * INPUT:	modinfop - pointer to struct modinfo. No further
 *		definition available.
 *
 * OUTPUT:	None by the gt driver.
 *		The document "5.0 Boot and Configuration" 
 *		by Joe Provino states that _info should fill in the
 *		struct modinfo.
 *
 * RETURN:	Return value from mod_info().
 */
int
_info(struct modinfo *modinfop)
{
	int	retval;			/* return value */

	DEBUGT(TRACE_MODLOAD, ("_info: entering\n"));
	DEBUGT(TRACE_MODLOAD, ("_info: &modlinkage: 0x%x\n",
						&modlinkage));

	retval = mod_info(&modlinkage, modinfop);

#ifdef	GT_DEBUG_ON
	DEBUGT(TRACE_MODLOAD, ("_info: leaving, returning 0x%x  ",
							retval));
	if ( (struct modlinkage *)retval == &modlinkage)
	{
		DEBUGT(TRACE_MODLOAD, ("(HAPPY)\n"));
	}
	else
	{
		DEBUGT(TRACE_MODLOAD, ("(ERROR CONDITION)\n"));
	}
#endif	GT_DEBUG_ON

	return retval;
}


