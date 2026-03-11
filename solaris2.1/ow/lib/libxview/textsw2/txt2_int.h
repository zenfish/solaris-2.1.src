#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_int.h 1.7 90/11/30";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 *	text_int.h	-- Internally known data structures for text/tty/term
 *
 *	(c) Sun Microsystems, Inc. -- 1989
 */

#ifndef xview_textsw_int_DEFINED
#define xview_textsw_int_DEFINED

/*	all the includes that are needed are sucked in */
#include <xview_private/txt2_sys.h>
#include <xview_private/txt2_ext.h>
#include <xview_private/txt2_actions.h>
#include <xview_private/txt2_ctype.h>
#include <xview_private/txt2_idata.h>


/*	this are the error definitions			*/
/*	note that there are also enum types that are	*/
/*	defined in txt_ext.h that are used for errors	*/
#define	FIRST_ERROR_NUM		2000

#define	TEXT_ERR_NO_MEMORY	(FIRST_ERROR_NUM +  0)
#define	TEXT_ERR_BAD_FONT	(FIRST_ERROR_NUM +  1)
#define	TEXT_ERR_LOAD_FILE	(FIRST_ERROR_NUM +  2)
#define	TEXT_ERR_SAVE_FILE	(FIRST_ERROR_NUM +  3)

/*	lifted from original textsw implementation	*/
#define	TEXTSW_INFINITY	((Textsw_index)0x77777777)
#define	TEXTSW_MAGIC_NUMBER	12345678
#define	TEXTSW_DELIMITERS	" \t,.:;?!\'\"`*/-+=(){}[]<>\\\|\~@#$%^&"

/*	possible keystates. Note that the 'K' is 
 *	because someone else is using one of these 
 *	names..
 */
typedef	enum	{
	KNORMAL, 	KSHIFT_NORMAL,
	KCONTROL,	KSHIFT_CONTROL,
	KMETA,		KSHIFT_META,
	KILLEGAL,
} Key_State;

/*	this is used for the remapping of keys with the rc files.
 *	the hardcoded size of this matches the possible entries 
 *	for the remap. there are five different possible combos.
 */
 
typedef	struct	{
	char		*map_entry[5];	
} Map_Table;

typedef	struct	{
	int		Normal;
	int		Shift_Normal;
	int		Control;
	int		Shift_Control;
	int		Meta;
	int		Shift_Meta;
	Map_Table	*Remap_Table;
} Action_Lookup;


/*	these are bit settings for view flags	*/


/*	these are bit settings for buffer flags	*/
#define	TEXT_EDITTED	0x0000


/*	these are bit settings for line flags	*/

/*	general state flags for text		*/
#define	TEXT_CHR_ATTR	0x000F
#define	TEXT_CHR_MASK	0x001F
#define	TEXT_EXTENT	0x0020
#define	TEXT_GLYPHED	0x0040
#define	TEXT_MARKED	0x0080
#define TEXT_TAB_INVLD	0x0100
#define	TEXT_TAB_PRESNT	0x0200

/*	ca mode flags 				*/
#define	TEXT_VISIBLE	0x0100
#define	TEXT_CA_LINE	0x0200
#define	TEXT_FIRST_CA	0x0400
#define	TEXT_UNUSED	0x0800

/*	primary and secondary selection flags */
#define	TEXT_SELECTP	0x1000
#define	TEXT_ENDPNTP	0x2000
#define	TEXT_SELECTS	0x4000
#define	TEXT_ENDPNTS	0x8000


/*	these are bit settings for char flags	*/
/*	(note that their presence is or'ed 
 *	 into the line flags) 
 */
#define	TEXT_BOLD	0x01
#define	TEXT_ITALIC	0x02
#define	TEXT_UNDERLINE	0x04
#define	TEXT_INVERSE	0x08
#define	TEXT_PLAIN	0x10

/*	shortcuts to read the flag settings 	*/
#define	EXTENT(a)	(((a)->flags & TEXT_EXTENT) 		!= 0)
#define	VISIBLE(a)	(((a)->flags & TEXT_VISIBLE) 		!= 0)
#define	CHR_ATTR(a)	(((a)->flags & TEXT_CHR_ATTR) 		!= 0)
#define	IS_LINE_CA(a)	(((a)->flags & TEXT_CA_LINE) 		!= 0)
#define	IS_FIRST_CA(a)	(((a)->flags & TEXT_FIRST_CA) 		!= 0)
#define	MARKED(a)	(((a)->flags & TEXT_MARKED) 		!= 0)
#define	GLYPHED(a)	(((a)->flags & TEXT_GLYPHED) 		!= 0)
#define	TAB_INVALID(a)	(((a)->flags & TEXT_TAB_INVLD) 		!= 0)
#define	TAB_PRESENT(a)	(((a)->flags & TEXT_TAB_PRESNT)		!= 0)

/*	selection flag macros			*/
#define	PRIMARY(a)	(((a)->flags & TEXT_SELECTP) 		!= 0)
#define	SECONDARY(a)	(((a)->flags & TEXT_SELECTS) 		!= 0)
#define	PRIMARY_END(a)	(((a)->flags & TEXT_ENDPNTP) 		!= 0)
#define	SECOND_END(a) 	(((a)->flags & TEXT_ENDPNTS) 		!= 0)
#define	SELECTE(a)	(((a)->flags & (TEXT_SELECTP|TEXT_SELECTS))!= 0)
#define	ENDPNTE(a)	(((a)->flags & (TEXT_ENDPNTP|TEXT_ENDPNTS))!= 0)


#define	SEL_BOTH(a)	(PRIMARY(a) && SECONDARY(a))

/*	selection levels for clicks on the same area	*/
#define	TEXT_SEL_NONE	0
#define	TEXT_SEL_WORD	1
#define	TEXT_SEL_LINE	2
#define	TEXT_SEL_DOC	3
#define	TEXT_SEL_LAST	4

/*	selection byte offset start and end points	*/
#define	SEL_START_INDEX(textsw)	(textsw->sel_start.tline->buf_index + \
				 textsw->sel_start.tindex)

#define	SEL_END_INDEX(textsw)	(textsw->sel_end.tline->buf_index + \
				 textsw->sel_end.tindex)

/*	stuff for markers		*/
#define	MARKER_STARTNUM	10000

#endif xview_textsw_int_DEFINED
