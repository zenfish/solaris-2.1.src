/*
 * @(#)Xr4compat.h	1.1 90/10/13 INCLUDE_XEXT SMI

 * Random X11r4 things needed to make xnews extensions work.
 * This file may go away when our server supports more of the X11r4 internals.
 */


typedef struct _OtherClients *OtherClientsPtr;
#include <X11server/dixstruct.h>
#include <X11server/input.h>
#include <cscript/cscript.h>
#include <X11server/inputstr.h>

/*
 * In X11R4, these next few macros are in misc.h, but in xnews, they
 * are in swaprep.c.
 */

/*
 * return the least significant bit in x which is set
 *
 * This works on 1's complement and 2's complement machines.
 * If you care about the extra instruction on 2's complement
 * machines, change to ((x) & (-(x)))
 */
#define lowbit(x) ((x) & (~(x) + 1))

#define cpswapl(src, dst) \
                 ((char *)&(dst))[0] = ((char *) &(src))[3];\
                 ((char *)&(dst))[1] = ((char *) &(src))[2];\
                 ((char *)&(dst))[2] = ((char *) &(src))[1];\
                 ((char *)&(dst))[3] = ((char *) &(src))[0];

/* copy short from src to dst byteswapping on the way */
#define cpswaps(src, dst)\
		 ((char *) &(dst))[0] = ((char *) &(src))[1];\
		 ((char *) &(dst))[1] = ((char *) &(src))[0];

#define LengthRestL(stuff) \
    ((unsigned long)stuff->length  - (sizeof(*stuff) >> 2))

#define SwapRestL(stuff) \
    SwapLongs((long *)(stuff + 1), LengthRestL(stuff))

#define LengthRestS(stuff) \
    (((unsigned long)stuff->length << 1) - (sizeof(*stuff) >> 1))

#define SwapRestS(stuff) \
    SwapShorts((short *)(stuff + 1), LengthRestS(stuff))
