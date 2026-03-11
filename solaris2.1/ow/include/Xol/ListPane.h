#ifndef	_XOL_LISTPANE_H
#define	_XOL_LISTPANE_H

#pragma	ident	"@(#)ListPane.h	3.7 92/02/21 include/Xol SMI"	/* scrolllist:include/Xol/ListPane.h 1.7 	*/

/*
 *	Copyright (C) 1986,1991  Sun Microsystems, Inc
 *			All rights reserved.
 *		Notice of copyright on this source code
 *		product does not indicate publication.
 *
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by
 * the U.S. Government is subject to restrictions as set forth
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988)
 * and FAR 52.227-19 (c) (June 1987).
 *
 *	Sun Microsystems, Inc., 2550 Garcia Avenue,
 *	Mountain View, California 94043.
 *
 */

/*	Copyright (c) 1990 UNIX System Laboratories, Inc.	*/
/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF     	*/
/*	UNIX System Laboratories, Inc.                     	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * New Resources:
 *
 * Name			Type		Default		Meaning
 * ----			----		-------		-------
 * XtNdelete		Token		n/a		delete item from list
 * XtNeditOn		Token		n/a		edit item in list
 * XtNeditOff		Boolean		FALSE		done editing
 * XtNfont		XFontStuct	---		font
 * XtNfontColor		Pixel		Black		font color
 * XtNinsert		Token		n/a		insert item into list
 * XtNmove		Token		n/a		move to node in tree
 * XtNrecomputeWidth	Boolean		TRUE		resize or live w/ size
 * XtNselectable	Boolean		True		SINGLE / MULTI_LEVEL
 * XtNtouch		Token		n/a		list item has changed
 * XtNupdateView	Boolean		TRUE		lock/unlock view
 * XtNview		Token		n/a		view list item
 * XtNviewHeight	Cardinal	---		# items desired in view
 *
 * The following were added to accomodate the need to specify
 * the preferred maximum and preferred minimum widths for the
 * ScrollingList (if their values are 0, then these are ignored):
 * XtNprefMaxWidth      Dimension       0               Maximum width for list
 * XtNprefMinWidth      Dimension       0               Minimum width for list
 */


#include <Xol/OpenLook.h>
#include <Xol/Primitive.h>		/* include superclasses' header */

#include <X11/Intrinsic.h>


#ifdef	__cplusplus
extern "C" {
#endif


#define	OL_B_LIST_ATTR_APPL	0x0000ffff
#define	OL_B_LIST_ATTR_CURRENT	0x00020000
#define	OL_B_LIST_ATTR_SELECTED	0x00040000
#define	OL_B_LIST_ATTR_FOCUS	0x00080000

/* for 1.0 compatibility */
#define	OL_LIST_ATTR_APPL	OL_B_LIST_ATTR_APPL
#define	OL_LIST_ATTR_CURRENT	OL_B_LIST_ATTR_CURRENT
#define	OL_LIST_ATTR_SELECTED	OL_B_LIST_ATTR_SELECTED


typedef struct _OlListItem {                    /* OLIT list item */
        OlDefine                label_type;
        XtPointer               label;
        XImage*                 glyph;
        OlBitMask               attr;
        XtPointer               user_data;
        unsigned char           mnemonic;
}                       OlListItem;

typedef struct _OlListToken*	OlListToken;	/* opaque item token */

typedef struct _OlListDelete {			/* XtNuserDelete call_data */
	OlListToken*		tokens;
	Cardinal		num_tokens;
}                       OlListDelete;


#if	defined(__STDC__) || defined(__cplusplus)

typedef OlListToken	(*OlApplAddItemProc)(Widget widget,
	OlListToken parent, OlListToken reference,
	OlListItem item);
			
typedef void		(*OlApplDeleteItemProc)(Widget widget,
	OlListToken token);
		
typedef void		(*OlApplEditCloseProc)(Widget widget);
		
typedef void		(*OlApplEditOpenProc)(Widget widget, Boolean insert,
	OlListToken reference);
			
typedef void		(*OlApplTouchItemProc)(Widget widget,
	OlListToken token);
		
typedef void		(*OlApplUpdateViewProc)(Widget widget, Boolean ok);
		
typedef void		(*OlApplViewItemProc)(Widget widget,
	OlListToken token);

#else	/* __STDC__ || __cplusplus */

typedef OlListToken	(*OlApplAddItemProc)();
typedef void		(*OlApplDeleteItemProc)();
typedef void		(*OlApplEditCloseProc)();
typedef void		(*OlApplEditOpenProc)();
typedef void		(*OlApplTouchItemProc)();
typedef void		(*OlApplUpdateViewProc)();
typedef void		(*OlApplViewItemProc)();

#endif	/* __STDC__ || __cplusplus */


/* C Widget type definition */
typedef struct _ListPaneClassRec*	ListPaneWidgetClass;
typedef struct _ListPaneRec*		ListPaneWidget;


/* Class record pointer */
extern WidgetClass			listPaneWidgetClass;


#if	defined(__STDC__) || defined(__cplusplus)

extern OlListItem*	OlListItemPointer(OlListToken token);

#else	/* __STDC__ || __cplusplus */

extern OlListItem*	OlListItemPointer();

#endif	/* __STDC__ || __cplusplus */


#ifdef	__cplusplus
}
#endif


#endif	/* _XOL_LISTPANE_H */
