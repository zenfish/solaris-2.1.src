#ident "@(#)block.c	1.11 91/07/07 LIBNUCLEUS SMI"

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

#include <sys/types.h>
#include "Core/defs.h"
#include <nucleus/time.h>


typedef struct _BlockHandler {
    void		(*BlockHandler)();
    void		(*WakeupHandler)();
    caddr_t		blockData;
    int			alarm;
    TimeStamp 		wakeupTime;
    TimeStamp		interval;
} BlockHandlerRec, *BlockHandlerPtr;


static BlockHandlerPtr  handlers;
static int              numHandlers;
static int              sizeHandlers;


/*
 * Public data:
 * Points to time of next alarm.
 */
TimeStamp *NextAlarm;


/* 
 * Private interface:
 *	called from the NPSI layer
 */
void
BlockHandler(pTimeout, pReadmask)
    caddr_t pTimeout;	/* DIX doesn't want to know how OS represents time */
    caddr_t pReadmask;	/* nor how it represents the set of descriptors */
{
    register int i;

    for (i = 0; i < numHandlers; i++) {
	if (handlers[i].BlockHandler)
	    (*handlers[i].BlockHandler) (handlers[i].blockData,
			pTimeout, pReadmask);
    }
    return;
}

/*
 * Private Interface:
 *   Determine the next alarm.
 */
static void
FindNextAlarm()
{
    register TimeStamp *t;
    register TimeStamp *smallest;
    register int n;


    for (n = numHandlers, smallest = NULL; --n >= 0; ) {
	t = &handlers[n].wakeupTime;
	if (smallest == NULL || CompareTimeStamps(t, smallest) == EARLIER)
	    smallest = t;
    }

    NextAlarm = smallest;
}




/* 
 * Private interface:
 *	called from the NPSI layer
 */
void
WakeupHandler(result, pReadmask)
    unsigned long   result; /* 32 bits of undefined result from the wait */
    caddr_t pReadmask;      /* the resulting descriptor mask */
{
    register int i;
    TimeStamp now;
    unsigned long t;

    if (numHandlers <= 0)
	return;

    now = GetCurrentTime();
    t = TSTOMILLI(now);

    for (i = numHandlers - 1; i >= 0; i--) {
	if ((CompareTimeStamps(&handlers[i].wakeupTime, &now) != LATER)
	     		&& handlers[i].WakeupHandler)
	    if (handlers[i].alarm) {
		(*handlers[i].WakeupHandler) (handlers[i].blockData, t);
		if (CompareTimeStamps(&handlers[i].interval,&time_0)!=SAMETIME)
		    handlers[i].wakeupTime =
				AddTimeStamps(&now, &handlers[i].interval);
	    } else
		(*handlers[i].WakeupHandler) (handlers[i].blockData,
			result, pReadmask);
    }
    return;
}



static BlockHandlerPtr
newHandler()
{
    BlockHandlerPtr new;

    if (numHandlers >= sizeHandlers) {
	if (handlers)
	    new = (BlockHandlerPtr) prealloc (handlers, (numHandlers + 1) *
                                          sizeof (BlockHandlerRec));
	else
	    new = (BlockHandlerPtr) palloc (handlers, (numHandlers + 1) *
                                          sizeof (BlockHandlerRec));

        if (!new)
            return NULL;
        handlers = new;
        sizeHandlers = numHandlers + 1;
    }
    return &(handlers[numHandlers++]);
}

/*
 * Public interface:
 *	Register block and wakeup handlers MIT style.
 */
int
RegisterBlockAndWakeupHandlers(blockHandler, wakeupHandler, blockData)
    void    (*blockHandler)();
    void    (*wakeupHandler)();
    caddr_t blockData;
{
    BlockHandlerPtr new;

    new = newHandler();
    new->BlockHandler = blockHandler;
    new->WakeupHandler = wakeupHandler;
    new->blockData = blockData;
    new->wakeupTime = time_0;
    new->interval = time_0;
    new->alarm = FALSE;
    FindNextAlarm();
    return TRUE;
}


/*
 * Public interface:
 *	Add alarm handler: Wake up this routine when N ms have passed.
 */
int
RegisterAlarmHandler(wakeupHandler, blockData, timems, intervalms)
    void    (*wakeupHandler)();
    caddr_t blockData;
    TimeStamp  timems;
    TimeStamp  intervalms;
{
    BlockHandlerPtr new;
    TimeStamp now;

    new = newHandler();
    new->BlockHandler = NULL;
    new->WakeupHandler = wakeupHandler;
    new->blockData = blockData;
    now = GetCurrentTime();
    new->wakeupTime = AddTimeStamps(&now, &timems);
    new->interval = intervalms;
    new->alarm = TRUE;
    FindNextAlarm();
    return TRUE;
}



/*
 * Public interface:
 *	Remove block and wakeup handlers MIT style.
 */
void
RemoveBlockAndWakeupHandlers(blockHandler, wakeupHandler, blockData)
    void    (*blockHandler)();
    void    (*wakeupHandler)();
    caddr_t blockData;
{
    register int     i;
    register int     oldnumber;

    /*
     * find the matching handler, and then copy all other forward
     * one slot.
     */
    oldnumber = numHandlers;
    for (i = 0; i < numHandlers; i++) {
        if (handlers[i].BlockHandler == blockHandler &&
            handlers[i].WakeupHandler == wakeupHandler &&
            handlers[i].blockData == blockData &&
	    !handlers[i].alarm)
        {
            for (; i < numHandlers - 1; i++)
                handlers[i] = handlers[i+1];
            numHandlers--;
            break;
        }
    }

    if (oldnumber != numHandlers) {
	FindNextAlarm();
    }

}


/*
 * Public interface:
 *	Remove alarm handler.
 */
void
RemoveAlarmHandler(wakeupHandler, blockData)
    void    (*wakeupHandler)();
    caddr_t blockData;
{
    register int i;
    register int oldnumber;

    /*
     * find the matching handler, and then copy all other forward
     * one slot.
     */
    
    oldnumber = numHandlers;
    for (i = 0; i < numHandlers; i++) {
	if (handlers[i].WakeupHandler == wakeupHandler &&
	    handlers[i].blockData == blockData &&
	    handlers[i].alarm)
	{
            for (; i < numHandlers - 1; i++)
                handlers[i] = handlers[i+1];
            numHandlers--;
            break;
	}
    }
    if (oldnumber != numHandlers) {
	FindNextAlarm();
    }
    return;
}
