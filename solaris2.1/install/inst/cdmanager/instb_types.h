
/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

/*
 * instb_types.h
 *
 */

typedef short	APP_INDEX;	/* Index of application entry in array */
typedef short	CAT_INDEX;	/* Index of category entry in array */

typedef enum { INSTB_FALSE = 0, INSTB_TRUE = 1 } BOOLEAN;

typedef struct disp_array	{
	
	APP_INDEX	app;	/* The application index */
	int		repaint;	/* Does this spot need to be redrawn */
} DISP_ARRAY;
