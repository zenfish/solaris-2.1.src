/*     @(#)immgr_cb.h 1.12 91/07/12 SMI      */

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

#ifndef immgr_cb_DEFINED
#define immgr_cb_DEFINED
 

/*
 *  IMTextInfo
 */

/*
 *  IM uses IMTextAttrType to specify different feedback of the text.
 *  (This is not a complete list yet.  I am still waiting for more input.)
 *  For example, a Japanese IM might allow the users to select a segment of
 *  the pre-edit text to be converted at one time, instead of the
 *  entire string of pre-edit text.  Therefore, the pre-edit text 
 *  will need a different feedback.  Like inverse video for the
 *  currently selected text to be converted and underline for the
 *  rest of the pre-edit text.
 *  The actual feedback assoicated with IMPrimary and IMSecondary
 *  is an UI issue.
 *  Although the example is for pre-edit text of Asian IM, it does
 *  not preclude the usage of IMTextAttrType for feedback of other 
 *  non-Asian text.
 */ 

#define XIMPlain	0x0000 /* need to be removed, not in XIM 3.0 spec */

#define XIMReverse 	1L
#define XIMUnderline	(1L<<1)
#define XIMHighlight	(1L<<2)
#define XIMPrimary   	(1L<<3)
#define XIMSecondary	(1L<<4)
#define XIMTertiary	(1L<<5)

typedef unsigned long XIMFeedback;

typedef enum {
    XIMVisiblePosMid = 1,/* Put visible_pos to the middle of the display. */
    XIMVisiblePosEnd = 2,/* Display the string including & before visible_pos*/
    XIMVisiblePosStart = 3,/* Display the string starting at visible_pos */
 } XIMTextVisiblePosType;
 
typedef struct _XIMText {
	unsigned short		length;	   /*Length of the string in character*/
	XIMFeedback 	*feedback; /* Text attribute for feedback 
					      of each character */
	Bool			encoding_is_wchar;
	XIMTextVisiblePosType	visible_type;  
	int 			visible_pos;
	union {
		char	*multi_byte;
		wchar_t	*wide_char;
	} string;
} XIMText;
 
typedef struct _XIMPreeditDrawCallbackStruct{
	int		caret;		/* Caret offset within pre-edit 
					   region */
	int		chg_first;	/* Starting change position in character
	 				   offset */
	int		chg_length;	/* Length of the change in character
					   count */
	XIMText		*text;		/* Intermediate text */
} XIMPreeditDrawCallbackStruct; 

/*
 * Status Region
 */

typedef enum {
	XIMTextType,
	BitmapType,
} XIMStatusDataType;
	
typedef struct _XIMStatusDrawCallbackStruct{
	XIMStatusDataType 	type;
	union {
		   XIMText		*text;
		   Pixmap		bitmap;
	} data;
} XIMStatusDrawCallbackStruct;

/*
 *	Aux callbacks
 */

#ifdef	NEW_JLE

/*
 *	Flag to specify the type of a field in Aux region.
 */
typedef	enum {
	AUX_FIELD_UNUSED  = 0,
	AUX_FIELD_INTERM  = 1,
	AUX_FIELD_DISPLAY = 2,
	AUX_FIELD_SELECT  = 3,
}  AuxFieldType;

/*
 *	Next structure is not attached to an actual callback.
 *	But NEW_JLE requires Display-Only field in Aux , to keep
 *	consistency we call it "DisplayCallback " for now.
 */
typedef struct _XIMDisplayStartCallbackStruct {
	int	flags;
	int	width;
	int	height;
	int	spos_x;
	int	spos_y;
} XIMDisplayStartCallbackStruct;

/* 
 *	Aux start must be called with enough information that determines
 *	the layout of aux-window and its fine-structure.
 *	Aux is actually a combination of pre-edit, lookup and display callbacks.
 */	
typedef struct _AuxStartFieid {
	AuxFieldType	ftyp;
	union {
		XIMValue			preedit; /* may not be used */
		XIMDisplayStartCallbackStruct	display;
		XIMLookupStartCallbackStruct	lookupchoice;
 	} field;
} AuxStartField;

typedef struct _XIMAuxStartCallbackStruct {
        XKeyEvent          *event;
	int		focus;	/* default focus field */
	int		count;  /* number of fields    */
	AuxStartFieid	*field;
}  XIMAuxStartCallbackStruct;

/*
 *	AuxDraw callback is invoked once per field.
 */
typedef struct _AuxDrawField {
	int             fnum;
	union {
		XIMText				preedit;  /* only for label */
		XIMText				display;
		XIMLookupDrawCallbackStruct	lookupchoice;
	}
} AuxDrawField;

typedef struct _XIMAuxDrawCallbackStruct {
	AuxDrawField	field;
} XIMAuxDrawCallbackStruct;

typedef struct _AuxProcessField {
	int		fnum;  /*?? This must be set in CB side ??*/
	union {
		XIMPreeditDrawCallbackStruct		preedit;
		XIMText				display;
			/* This field(display) may not have sense,
			   but we should keep for the sake of consistency */
		XIMLookupProcessCallbackStruct	lookupchoice;
	}
} AuxProcessField;
			
typedef	struct _XIMAuxProcessCallbackStruct {
	XKeyEvent          *event;
/*  not defined yet
	AuxOpCode	opcode; 
*/
	AuxProcessField	field;
}	

#else	NEW_JLE
 
typedef struct _XIMAuxStartCallbackStruct {
        XKeyEvent          *event;
        XIMText         *label;
        XIMText         *text;
}  XIMAuxStartCallbackStruct;

typedef XIMText  XIMAuxDrawCallbackStruct;

#endif	NEW_JLE
 

/*
 * LookupChoice Region
 */

#define		XIM_UNKNOWN_KEYSYM	0x77777777
#define		XIM_UNDETERMINED	0x77777776

#ifdef OLD_LOOKUP
typedef struct  {
        XIMText        *value;
}  ChoiceObject;

typedef struct {
        ChoiceObject    choices;
        int             max_len;
        int             n_choices;
        int             choice_per_window;
}  XIMChoices;
#endif

typedef enum {
        XIMCB_Success,
        XIMCB_FatalError,
}  XIMCBResult;
 
typedef int     XIMTextVisiblePosTYpe;
         
 
typedef enum    {
        DrawUpHorizontally = 0 ,
        DrawUpVertically = 1 ,
} DrawUpDirection ;
 
typedef enum    {
        XIMOwnsLabel = 0 ,
        CBOwnsLabel = 1 ,
} WhoOwnsLabel ;

typedef struct {
        int     choice_per_window;  /* Number of choices can be display
                                     * in the region
                                     */
        int     nrows;
        int     ncolumns;
        DrawUpDirection DrawUpDirection ;
        WhoOwnsLabel WhoOwnsLabel;      /* For callback to tell XIM
                                        * whether it wants to control
                                        * what label should be for the choices.
                                        */
} LayoutInfo ;
 
typedef  enum {
        HasNotBeenNegotiated = 0,
        XIMIsMaster = 1,
        CBIsMaster  = 2
} WhoIsMaster ;
 
typedef struct _XIMLookupStartCallbackStruct {
        XKeyEvent          *event ;
        WhoIsMaster     WhoIsMaster ; /* For callback to tell whether
                                        * is going to be a master
                                        */
        LayoutInfo      *XIMPreference ;
        LayoutInfo      *CBPreference ;
} XIMLookupStartCallbackStruct;

typedef struct _XIMChoiceObject{
        XIMText         *label;
        XIMText         *value;
} XIMChoiceObject;

typedef struct _XIMLookupDrawCallbackStruct{
    XIMChoiceObject     *choices;       /* the lookup choices */
    int                 n_choices;      /* Total number of lookup choices */
    int                 max_len;        /* Max number of characters per
                                         * choice item
                                         */
    int                 index_of_first_candidate ;
    int                 index_of_last_candidate ;
} XIMLookupDrawCallbackStruct;

typedef struct _XIMLookupProcessCallbackStruct {
        XKeyEvent                *event;
        int                    index_of_choice_selected;
                                        /* Set by callback for the
                                         * selected choice.
                                         * XIM_UNKNOW_KEYSYM and
                                         * XIM_UNDETERMINED are
                                         * also possible value.
                                         */


} XIMLookupProcessCallbackStruct;


#endif immgr_cb_DEFINED
