/* @(#)extdev.h 1.1 90/07/31 */
/*
 * Data private to any extension device.
 *	GetEvents, ProcessEvent and DoneEvents have uses similar to the
 *	    keyboard and pointers fields of the same name.
 */
typedef struct extPrivate {
    int	    	fd;	    	    	/* Descriptor to device */
    Firm_event 	*(*GetEvents)(); 	/* Function to read events */
    void    	(*ProcessEvent)();	/* Function to process an event */
    void    	(*DoneEvents)();  	/* When all the events have been */
    pointer    	devPrivate;	    	/* Field private to device */
    int		nEE;			/* Number of events in evBuf */
    Firm_event	*evBuf;			/* Holds the events for this device*/
    int		again;			/* Says if we need to re-read */
    int		(*SetMode)();		/* Set's the mode 		*/
} ExtPrivRec, *ExtPrivPtr;
