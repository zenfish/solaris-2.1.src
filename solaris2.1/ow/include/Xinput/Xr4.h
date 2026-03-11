/* @(#)Xr4.h 1.6 91/05/21 */
/*
	All the stuff that is needed by the input extension as it came
	from r4 beta. This will need to be distributed to various places
	in header files.

	Also xnews input stuff that should be in headers but is in .c files

	*/

/* these needed to be included earlier than they were in original code */

#define MAX_DEVICES     7
#define EXTENSION_EVENT_BASE  64


/* was in X11/X.h */

#define CurrentTime          0L /* special Time */

#include <X11server/dixstruct.h>
#include "cscript/cscript.h"
#include <X11server/input.h>

/* #define RT_NONE         RT_ANY formerly before xnews changed to r4
semantics */

extern int	RT_INPUTCLIENT;

/* was in input.h */

#define NullGrab ((GrabPtr)NULL)

typedef struct _OtherClients *OtherClientsPtr;
typedef struct _InputClients *InputClientsPtr;

typedef struct _InterestRec {
  Mask			mask;
  REF			event;
  struct _InterestRec	*next;
} InterestRec, *InterestPtr;

typedef struct _InputClients {
    InputClientsPtr     next;
    XID                 resource;
    Mask                mask[MAX_DEVICES];
    InterestPtr		interest[MAX_DEVICES];
} InputClients;

typedef struct {
    int         resolution, min_value, max_value;
    int         integer_displayed;
} IntegerCtrl;
typedef struct {
    int         max_symbols, num_symbols_supported;
    int         num_symbols_displayed;
    KeySym      *symbols;
} StringCtrl;
typedef struct {
    int         percent, pitch, duration;
} BellCtrl;
typedef struct {
    Leds        led_values;
} LedCtrl;

typedef struct _KbdFeedbackClassRec {
    void                (*BellProc) ();
    void                (*CtrlProc) ();
    KeybdCtrl           ctrl;
} KbdFeedbackClassRec, *KbdFeedbackPtr;

typedef struct _PtrFeedbackClassRec {
    void        (*CtrlProc) ();
    PtrCtrl      ctrl;
} PtrFeedbackClassRec, *PtrFeedbackPtr;

typedef struct _IntegerFeedbackClassRec {
    void        (*CtrlProc) ();
    IntegerCtrl  ctrl;
} IntegerFeedbackClassRec, *IntegerFeedbackPtr;

typedef struct _StringFeedbackClassRec {
    void        (*CtrlProc) ();
    StringCtrl   ctrl;
} StringFeedbackClassRec, *StringFeedbackPtr;

typedef struct _BellFeedbackClassRec {
    void        (*BellProc) ();
    void        (*CtrlProc) ();
    BellCtrl     ctrl;
} BellFeedbackClassRec, *BellFeedbackPtr;

typedef struct _LedFeedbackClassRec {
    void        (*CtrlProc) ();
    LedCtrl      ctrl;
} LedFeedbackClassRec, *LedFeedbackPtr;


extern TimeStamp currentTime;
extern TimeStamp ClientTimeToServerTime();

#include <X11server/misc.h>
#include <X11server/inputstr.h>

/* was in server/include/cursor.h */

typedef struct _Cursor *CursorPtr;


/* was in server/include/inputstr.h */

#define NOT_GRABBED             0
#define THAWED                  1
#define THAWED_BOTH             2       /* not a real state */
#define FREEZE_NEXT_EVENT       3
#define FREEZE_BOTH_NEXT_EVENT  4
#define FROZEN                  5       /* any state >= has device frozen */
#define FROZEN_NO_EVENT         5
#define FROZEN_WITH_EVENT       6
#define THAW_OTHERS             7

#define EMASKSIZE       MAX_DEVICES

typedef struct _DeviceIntRec *DeviceIntPtr;

typedef struct {
    int                 numDevices;
    DeviceIntPtr        devices;
    DeviceIntPtr        off_devices;
    DeviceIntPtr        keyboard;
    DeviceIntPtr        pointer;
} InputInfo;

typedef struct _OtherInputMasks {
    Mask                deliverableEvents[MAX_DEVICES];
    Mask                inputEvents[MAX_DEVICES];
    Mask                dontPropagateMask[MAX_DEVICES];
    InputClientsPtr     inputClients;
} OtherInputMasks;

typedef struct _KeyClassRec {
    CARD8               down[32];
    KeyCode             *modifierKeyMap;
    KeySymsRec          curKeySyms;
    int                 modifierKeyCount[8];
    CARD8               modifierMap[256];
    CARD8               maxKeysPerModifier;
    unsigned short      state;
} KeyClassRec, *KeyClassPtr;


typedef struct _ButtonClassRec {
    CARD8               numButtons;
    CARD8               buttonsDown;
    unsigned short      state;
    Mask                motionMask;
    CARD8               down[32];
    CARD8               map[256];
} ButtonClassRec, *ButtonClassPtr;

typedef struct _FocusClassRec {
    /* WindowPtr   win; */
    REF		win;
    int         revert;
    TimeStamp   time;
    /* WindowPtr   *trace;*/
    REF		*trace;
    int         traceSize;
    int         traceGood;
} FocusClassRec, *FocusClassPtr;

typedef struct _ProximityClassRec {
    char        pad;
} ProximityClassRec, *ProximityClassPtr;

typedef struct _XAxisInfo {
    int         resolution;
    int         min_value;
    int         max_value;
} XAxisInfo, *XAxisInfoPtr;


typedef struct _ValuatorClassRec {
    int                 (*GetMotionProc) ();
    int                 numMotionEvents;
    /* WindowPtr           motionHintWindow; */
    REF			motionHintWindow;
    XAxisInfoPtr        axes;
    unsigned short      numAxes;
    unsigned short      *axisVal;
    CARD8               mode;
} ValuatorClassRec, *ValuatorClassPtr;


#include <X11server/grabs.h>

typedef struct _DeviceIntRec {
    DeviceRec public;
    DeviceIntPtr next;
    TimeStamp   grabTime;
    Bool        startup;
    DeviceProc  deviceProc;
    Bool        inited;
    GrabPtr     grab;
    struct {   
        Bool            frozen;
        int             state;
        GrabPtr         other;
        xEvent          *event;
        int             evcount;
    } sync;
    Atom                type;
    char                *name;
    CARD8               id;
    CARD8               activatingKey;
    Bool                fromPassiveGrab;
    GrabRec             activeGrab;
    void                (*ActivateGrab)();
    void                (*DeactivateGrab)();
    void		(*Select)();
    KeyClassPtr         key;
    ValuatorClassPtr    valuator;
    ButtonClassPtr      button;
    FocusClassPtr       focus;
    ProximityClassPtr   proximity;
    KbdFeedbackPtr      kbdfeed;
    PtrFeedbackPtr      ptrfeed;
    IntegerFeedbackPtr  intfeed;
    StringFeedbackPtr   stringfeed;
    BellFeedbackPtr     bell;
    LedFeedbackPtr      leds;
} DeviceIntRec;

/* was in server/include/windowstr.h */

#define wOtherInputMasks(win)\
		(( win )->xwindowstuff->optional ? \
		( win )->xwindowstuff->optional->inputMasks : 0 )

#define SameClient(obj,client) \
	(CLIENT_BITS((obj)->resource) == (client)->clientAsMask)
/* from server/nucleus/input.c */

#define ANCESTOR	    0		/*  X event details  */
#define VIRTUAL		    1
#define INFERIOR	    2
#define NONLINEAR	    3
#define NONLINEARVIRTUAL    4
#define POINTER		    5
#define POINTERROOT	    6
#define DETAILNONE	    7
