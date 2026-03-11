/*      @(#)immgr.h 50.11 91/07/12 SMI      */

#ifndef xim_im_DEFINED
#define xim_im_DEFINED

typedef int (*XIMProc)();
typedef void *XIMValue;
typedef char *XPointer;

typedef	XIMValue	XIM;


/*
 * XmbLookupstring ret_status
 */

#define XBufferOverflow         -1
#define XLookupNone             1
#define XLookupChars            2
#define XLookupKeySym           3
#define XLookupBoth             4


/*
 * XNQueryInputStyle 
 */

#define XNQueryInputStyle	"XNQueryInputStyle"

typedef unsigned long XIMStyle;

/* TAKE OUT FOR UP REV
#define XIMNeedNothing		0L     
*/

#define XIMPreeditArea		0x0001L     
#define XIMPreeditCallbacks	0x0002L     
#define XIMPreeditPosition	0x0004L     
#define XIMPreeditNothing	0x0008L
#define XIMPreeditNone		0x0010L

#define XIMStatusArea		0x0100L     
#define XIMStatusCallbacks	0x0200L     
#define XIMStatusNothing	0x0400L
#define XIMStatusNone		0x0800L

#define XIMLookupCallbacks	0x4000L     
#define XIMAuxCallbacks		0x8000L     

typedef struct {
	unsigned short	count_styles;
	XIMStyle	*supported_styles;
}XIMStyles;

#endif  ~xim_im_DEFINED
