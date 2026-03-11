/*      @(#)events.h 24.1 90/08/06	*/

/*
 * Mouse and Keyboard events
 */
#define MS_RIGHT                32546
#define MS_MIDDLE               32545
#define MS_LEFT                 32544
#define LOC_MOVE                32512 
#define META_LAST               255
#define INPBUFSIZE      	64
#define IE_NEGEVENT     	0x01   

enum kbd_translation { UNENCODED_KEYBOARD, NORMAL_KEYBOARD };

/*
 * NeWS input event packet
 */
struct  inputevent {
        short   ie_code;                /* input code */
        short   ie_flags;		/* input code is negative? */
        short   ie_shiftmask;           /* input code shift state */
        short   ie_locx, ie_locy;       /* mouse position */
        struct  timeval ie_time;        /* time of event */
};

#define mkevent(se,code,flags,shiftmask,x,y,n)		\
		(se)->ie_code = (code);			\
		(se)->ie_flags = (flags);		\
		(se)->ie_shiftmask = (flags);		\
		(se)->ie_locx = (x);			\
		(se)->ie_locy = (y);			\
		gettimeofday(&((se)->ie_time),0);	\
		(se)++;					\
		(n)++

