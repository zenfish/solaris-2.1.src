/*      @(#)immgr_ic.h 50.12 91/07/12 SMI      */

#ifndef xim_ic_DEFINED
#define xim_ic_DEFINED

#include <xim/immgr.h>

#define	XIMEnable	1
#define	XIMDisable	0

/*
* XIC attributes
*/
#define XNInputStyle         	"XNInputStyle" 
#define XNClientWindow          "XNClientWindow"
#define XNConversion         	"XNConversion"
#define XNExtSun_Conversion     "XNExtSun_Conversion"
#define XNFocusWindow		"XNFocusWindow"
#define XNPreeditStartCallback  "XNPreeditStartCallback"
#define XNPreeditDrawCallback   "XNPreeditDrawCallback"
#define XNPreeditDoneCallback   "XNPreeditDoneCallback"
#define XNPreeditCaretCallback  "XNPreeditCaretCallback"
#define XNStatusStartCallback   "XNStatusStartCallback"
#define XNStatusDrawCallback    "XNStatusDrawCallback"
#define XNStatusDoneCallback    "XNStatusDoneCallback"
#define XNLookupStartCallback   "XNLookupStartCallback"
#define XNLookupDrawCallback    "XNLookupDrawCallback"
#define XNLookupDoneCallback    "XNLookupDoneCallback"
#define XNLookupProcessCallback "XNLookupProcessCallback"
#define XNAuxStartCallback      "XNAuxStartCallback"
#define XNAuxDrawCallback       "XNAuxDrawCallback"
#define XNAuxProcessCallback    "XNAuxProcessCallback"
#define XNAuxDoneCallback       "XNAuxDoneCallback"

/*
 * XIMCallback
 */
typedef struct {
	XPointer	client_data;
	XIMProc		callback;
} XIMCallback;

typedef	XIMValue	XIC;

#endif  ~xim_ic_DEFINED
