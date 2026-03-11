#ifndef lint
static char sccsid[]="@(#)fm.drag.c	4.4 29 Jan 1992 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
#endif

/*
 *  Copyright (c) 1987-1991 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */

#include <xview/cursor.h>

#include "fm.h"
#include "fm.extern.h"

/* not defined in cursor.h */
#define OLC_FIRST_INDEX 		0	/* first index marker */
#define OLC_LAST_INDEX 			127	/* last index marker */

#ifndef OLC_DOC_MOVE_DRAG
/* 
 * XXX -- waiting for this to be included in <xview/cursor.h>.  This can
 * be removed once that occurs.
 */

/*
 * 	OPEN LOOK Cursor character definitions
 *
 *	Those marked with -- are not official OpenLook cursors and should
 *	not be used if possible.
 */
#define OLC_BASIC_PTR           	0	/* pointer */
#define OLC_BASIC_MASK_PTR      	1
#define OLC_MOVE_PTR            	2	/* old move, use OLC_MOVE */
#define OLC_MOVE_MASK_PTR       	3
#define OLC_COPY_PTR            	4	/* old copy, use OLC_COPY */
#define OLC_COPY_MASK_PTR       	5
#define OLC_BUSY_PTR            	6	/* busy */
#define OLC_BUSY_MASK_PTR       	7
#define OLC_STOP_PTR            	8 	/* -- stop */
#define OLC_STOP_MASK_PTR       	9
#define OLC_PANNING_PTR         	10	/* pan */
#define OLC_PANNING_MASK_PTR    	11
#define OLC_NAVIGATION_LEVEL_PTR        12	/* navigation */
#define OLC_NAVIGATION_LEVEL_MASK_PTR   13
#define OLC_BLANK_14 			14	/* -- blank at index 14 */
#define OLC_BLANK_15 			15	/* -- blank at index 15 */
#define OLC_OTHER_PTR 			16	/* -- another basic pointer */
#define OLC_OTHER_MASK_PTR 		17	
#define OLC_RESIZE 			18	/* resize bullseye */
#define OLC_RESIZE_MASK			19	
#define OLC_RIGHT_ARROW 		20	/* -- right arrow */
#define OLC_RIGHT_ARROW_MASK		21	
#define OLC_PLUS 			22	/* -- plus sign */
#define OLC_PLUS_MASK			23	
#define OLC_MULTIPLY 			24	/* -- multiply sign */
#define OLC_MULTIPLY_MASK		25	
#define OLC_HOURGLASS 			26	/* -- hourglass */
#define OLC_HOURGLASS_MASK		27	
#define OLC_DOC 			28	/* doc = document */
#define OLC_DOC_MASK			29	
#define OLC_DOCS			30	/* docs = document stack */
#define OLC_DOCS_MASK			31	
#define OLC_DROP			32	/* drop = drop target */
#define OLC_DROP_MASK			33	
#define OLC_DROP_STEM			34	/* drop with stem */
#define OLC_DROP_STEM_MASK		35	
#define OLC_COPY			36	/* pointer + copy */
#define OLC_COPY_MASK			37	
#define OLC_COPY_EDGE			38	/* copy = copy edge */
#define OLC_COPY_EDGE_MASK		39	
#define OLC_DOC_COPY			40	/* doc + copy */
#define OLC_DOC_COPY_MASK		41	
#define OLC_DOC_COPY_DRAG 		42	/* doc + copy + pointer */
#define OLC_DOC_COPY_DRAG_MASK 		43
#define OLC_DOC_COPY_DROP		44	/* doc + copy + drop */
#define OLC_DOC_COPY_DROP_MASK		45
#define OLC_DOC_COPY_NODROP		46	/* doc + copy + nodrop */
#define OLC_DOC_COPY_NODROP_MASK	47
#define OLC_DOCS_COPY			48	/* docs + copy */
#define OLC_DOCS_COPY_MASK		49	
#define OLC_DOCS_COPY_DRAG 		50	/* docs + copy + pointer */
#define OLC_DOCS_COPY_DRAG_MASK 	51
#define OLC_DOCS_COPY_DROP		52	/* docs + copy + drop */
#define OLC_DOCS_COPY_DROP_MASK		53
#define OLC_DOCS_COPY_NODROP		54	/* docs + copy + nodrop */
#define OLC_DOCS_COPY_NODROP_MASK	55
#define OLC_MOVE			56	/* pointer + move */
#define OLC_MOVE_MASK			57	
#define OLC_MOVE_EDGE			58	/* move = move edge */
#define OLC_MOVE_EDGE_MASK		59	
#define OLC_DOC_MOVE			60	/* doc + move */
#define OLC_DOC_MOVE_MASK		61	
#define OLC_DOC_MOVE_DRAG 		62	/* doc + move + pointer */
#define OLC_DOC_MOVE_DRAG_MASK 		63
#define OLC_DOC_MOVE_DROP		64	/* doc + move + drop */
#define OLC_DOC_MOVE_DROP_MASK		65
#define OLC_DOC_MOVE_NODROP		66	/* doc + move + nodrop */
#define OLC_DOC_MOVE_NODROP_MASK	67
#define OLC_DOCS_MOVE			68	/* docs + move */
#define OLC_DOCS_MOVE_MASK		69	
#define OLC_DOCS_MOVE_DRAG 		70	/* docs + move + pointer */
#define OLC_DOCS_MOVE_DRAG_MASK 	71
#define OLC_DOCS_MOVE_DROP		72	/* docs + move + drop */
#define OLC_DOCS_MOVE_DROP_MASK		73
#define OLC_DOCS_MOVE_NODROP		74	/* docs + move + nodrop */
#define OLC_DOCS_MOVE_NODROP_MASK	75
#define OLC_NODROP			76	/* nodrop */
#define OLC_NODROP_MASK			77
#define OLC_NODROP_STEM			78	/* nodrop with stem */
#define OLC_NODROP_STEM_MASK		79
#define OLC_TEXT_COPY			80	/* text copy */
#define OLC_TEXT_COPY_MASK		81
#define OLC_TEXT_COPY_DRAG		82	/* text copy + pointer */
#define OLC_TEXT_COPY_MOVE_MASK		83
#define OLC_TEXT_COPY_DROP		84	/* text copy + drop */
#define OLC_TEXT_COPY_DROP_MASK		85
#define OLC_TEXT_COPY_NODROP		86	/* text copy + nodrop */
#define OLC_TEXT_COPY_NODROP_MASK	87
#define OLC_TEXT_MOVE			88	/* text move */
#define OLC_TEXT_MOVE_MASK		89
#define OLC_TEXT_MOVE_DRAG		90	/* text move + pointer */
#define OLC_TEXT_MOVE_MOVE_MASK		91
#define OLC_TEXT_MOVE_DROP		92	/* text move + drop */
#define OLC_TEXT_MOVE_DROP_MASK		93
#define OLC_TEXT_MOVE_NODROP		94	/* text move + nodrop */
#define OLC_TEXT_MOVE_NODROP_MASK	95
#define OLC_TEXT_COPY_INSERT		96	/* text copy + insert */
#define OLC_TEXT_COPY_INSERT_MASK	97
#define OLC_TEXT_MOVE_INSERT		98	/* text move + insert */
#define OLC_TEXT_MOVE_INSERT_MASK	99
#define OLC_DATA_COPY_DROP		100	/* data copy + drop */
#define OLC_DATA_COPY_DROP_MASK		101
#define OLC_DATA_COPY_INSERT		102	/* data copy + insert */
#define OLC_DATA_COPY_INSERT_MASK	103
#define OLC_DATA_COPY_NODROP		104	/* data copy + nodrop */
#define OLC_DATA_COPY_NODROP_MASK	105
#define OLC_DATA_MOVE_DROP		106	/* data move + drop */
#define OLC_DATA_MOVE_DROP_MASK		107
#define OLC_DATA_MOVE_INSERT		108	/* data move + insert */
#define OLC_DATA_MOVE_INSERT_MASK	109
#define OLC_DATA_MOVE_NODROP		110	/* data move + nodrop */
#define OLC_DATA_MOVE_NODROP_MASK	111
#define OLC_INSERT			112	/* insert = insert target */
#define OLC_INSERT_MASK			113	
#define OLC_INSERT_STEM			114	/* insert with stem */
#define OLC_INSERT_STEM_MASK		115	
#define OLC_DATA_MOVE 			116	/* data move */
#define OLC_DATA_MOVE_MASK		117	
#define OLC_DATA_COPY			118	/* data copy */
#define OLC_DATA_COPY_MASK		119	
#define OLC_TEXT_POINTER		120	/* text/data pointer */
#define OLC_TEXT_POINTER_MASK		121
#define OLC_FOLDER 			122	/* folder */
#define OLC_FOLDER_MASK			123	
#define OLC_FOLDERS			124	/* folders= folder stack */
#define OLC_FOLDERS_MASK		125	
#define OLC_BLANK_126 			126	/* -- blank at index 126 */
#define OLC_BLANK_127 			127	/* -- blank at index 127 */
#endif /* OLC_DOC_MOVE_DRAG */

/******************************************************************************
*
*       Function:       ds_get_predefined_cursor
*
*       Description:    Returns a predefined cursor as described on p285
*                       of O'Reilly`s XView Programming Manual, ver 2.
*
*			Predefined cursors are really images from the font
*			-sun-open look cursor-----12-120-75-75-p-455-sunolcursor-1
*			These are the set of OpenLook dnd cursors which
*			should be used for drag and drop operations.
*
*       Parameters:     index 	Index into the array of glyphs the font
*				contains (128 cursors currently available).
*
*				In <xview/cursor.h> are the cursor defines
*				prefixed by OLC_ which you should use to 
*				identify the predefined cursor to use.
*
*				The following are some of the most common
*				to use.
*
*	OLC_DOC_MOVE_DRAG 	document + move + pointer
*       OLC_DOC_MOVE_DROP 	document + move + drop 
*       OLC_DOC_MOVE_NODROP 	document + move + no drop 
*
*       OLC_DOC_COPY_DRAG 	document + copy + pointer
*       OLC_DOC_COPY_DROP 	document + copy + drop
*       OLC_DOC_COPY_NODROP 	document + copy + no drop
*
*       OLC_DOCS_MOVE_DRAG 	document stack + move + pointer
*       OLC_DOCS_MOVE_DROP 	document stack + move + drop 
*       OLC_DOCS_MOVE_NODROP 	document stack + move + no drop 
*
*       OLC_DOCS_COPY_DRAG 	document stack + copy + pointer
*       OLC_DOCS_COPY_DROP 	document stack + copy + drop
*       OLC_DOCS_COPY_NODROP 	document stack + copy + no drop
*
*	Bugs: 		No predefined cursors exist for move/copy folders,
*			though the components exist to make them.  Need to
*			expand the function to make them.
*
*       Returns:        the created cursor or NULL if unable to create the cursor
*
******************************************************************************/

Xv_Cursor
ds_get_predefined_cursor(index)
	int  index ;
{
	Xv_Cursor       c ;
 
	if ( index < OLC_FIRST_INDEX || index > OLC_LAST_INDEX )
	{
		fprintf(stderr, "ds_get_predefined_cursor: unknown cursor index %d\n", index) ;
		return( NULL ) ;
	}
	else if ( index % 2 )    /* odd number indicates a mask cursor */
	{
		fprintf(stderr, "ds_get_predefined_cursor: index %d is a mask cursor -- using its own image\n", index) ;
		--index ;
	}
 
	c = (Xv_cursor) xv_create(0, CURSOR,
		CURSOR_SRC_CHAR,	index,
		CURSOR_MASK_CHAR, 	index+1, /* assume mask is next one */
		XV_NULL) ;
 
	return( c ) ;
}


Xv_Cursor
get_accept_cursor(isfolder, copy, many)  /* Build an accept cursor. */
Boolean isfolder ;                       /* Folder cursor wanted? */
Boolean copy ;                           /* Supply copy cursor */
Boolean many ;                           /* Multiple icons dragging? */
{
  Xv_Cursor cursor ;
 
  if (isfolder)
    {
           if (!copy && !many)
        cursor = get_folder_cursor(OLC_FOLDER_MOVE_DROP) ;
      else if (!copy && many)
        cursor = get_folder_cursor(OLC_FOLDERS_MOVE_DROP) ;
      else if (copy && !many)
        cursor = get_folder_cursor(OLC_FOLDER_COPY_DROP) ;
      else
        cursor = get_folder_cursor(OLC_FOLDERS_COPY_DROP) ;
    }
  else
    { 
           if (!copy && !many)
        cursor = ds_get_predefined_cursor(OLC_DOC_MOVE_DROP) ;
      else if (!copy && many)
        cursor = ds_get_predefined_cursor(OLC_DOCS_MOVE_DROP) ;
      else if (copy && !many)
        cursor = ds_get_predefined_cursor(OLC_DOC_COPY_DROP) ;
      else
        cursor = ds_get_predefined_cursor(OLC_DOCS_COPY_DROP) ;
    }
  return(cursor) ;
}


Xv_Cursor
get_drag_cursor(isfolder, copy, many)    /* Build a drag cursor. */
Boolean isfolder ;                       /* Folder cursor wanted? */
Boolean copy ;                           /* Supply copy cursor */
Boolean many ;                           /* Multiple icons dragging? */
{
  Xv_Cursor cursor ;

  if (isfolder)
    {
           if (!copy && !many)
        cursor = get_folder_cursor(OLC_FOLDER_MOVE_DRAG) ;
      else if (!copy && many)
        cursor = get_folder_cursor(OLC_FOLDERS_MOVE_DRAG) ;
      else if (copy && !many)
        cursor = get_folder_cursor(OLC_FOLDER_COPY_DRAG) ;
      else
        cursor = get_folder_cursor(OLC_FOLDERS_COPY_DRAG) ;
    }
  else
    {
           if (!copy && !many)
        cursor = ds_get_predefined_cursor(OLC_DOC_MOVE_DRAG) ;
      else if (!copy && many)
        cursor = ds_get_predefined_cursor(OLC_DOCS_MOVE_DRAG) ;
      else if (copy && !many)
        cursor = ds_get_predefined_cursor(OLC_DOC_COPY_DRAG) ;
      else
        cursor = ds_get_predefined_cursor(OLC_DOCS_COPY_DRAG) ;
    }
  return(cursor) ;
}
