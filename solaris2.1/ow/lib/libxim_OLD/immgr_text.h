/*     @(#)immgr_text.h 50.2 91/03/29 SMI      */

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */
#ifndef immgr_text_DEFINED
#define immgr_text_DEFINED
 
#include <widec.h>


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
typedef enum {
    IMPlain = 0,
    IMPrimary = 1,		/* Primary emphasis */
    IMSecondary = 2		/* Secondary emphasis */
} IMTextAttrType; 

 
typedef struct _IMString {
	int		len;  /*  Length of the string in character */
	IMTextAttrType	*attr;	/* Text attribute for feedback of each character */
	Bool		encoding_is_wchar;
	union {
		char	*text;
		wchar_t	*text_wc;
	} Text_data;
} IMString;
 
typedef struct {
	int		cur;		/* Caret offset within pre-edit 
					   region */
	int		chg_top;	/* Starting change position in character
	 				   offset */
	int		chg_len;	/* Length of the change in character
					   count */
	IMString	string;		/* Intermediate text */
} IMTextInfo; 


#define	IM_TEXT_INTERMEDIATE	0x0000001
#define	IM_TEXT_CONVERTED	0x0000002
#define	IM_TEXT_COMMITED	0x0000004

#endif immgr_text_DEFINED
