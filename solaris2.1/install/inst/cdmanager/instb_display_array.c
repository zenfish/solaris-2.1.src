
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
 * Handles setup of Disp_array
 */
#include "instb_defs.h"
#include "instb_types.h"
#include "instb_app.h"
#include "instb_category.h"
#include "instb_extern.h"
#include "instb_errs.h"
#include "instb_strings.h"

/*
 * Sets up the display array for the current category
 */
setup_disp_array()
{

	APP_INDEX	nextapp;
	int		row;
	int		column;
	int		toomany;

	if (Curcat > Malloccats) {
#ifdef DEBUG
		fprintf(Outfile, "Category %d is out of range. Exiting\n", Curcat);
		display_error(INSTB_INTERNAL_ERROR);
#endif DEBUG
		exit(1);
	}
	toomany = 0;
	row = 0;
	column = 0;
	nextapp = Cats[Curcat].app;
	Endrow = -1;
	Endcolumn = -1;

	while(nextapp != INSTB_NOTINUSE) {

		if (toomany == 1) {
			display_error(INSTB_TOO_MANY_APPS);
			break;
		}
		Endrow = row;
		Endcolumn = column;
		Disp_array[(row * (Maxcolumn + 1)) + column].app = nextapp;
		Disp_array[(row * (Maxcolumn + 1)) + column].repaint
		    = INSTB_REPAINT;
	
		nextapp = find_next_app_in_cat(nextapp, Curcat);
		if(nextapp == INSTB_NOTINUSE)
			break;
		if (column < Maxcolumn )
			column++;
		else {
			column = 0;
			if (row < Maxrow)
				row++;
			else
				if(realloc_disp_array() == INSTB_OK)
					row++;
				else
					toomany = 1;
		}
	}
}
/*
 * This function clears the display array Disp_array
 * from lowrow, lowcol through highrow, highcol
 *
 * It does NOT set the next valid position
 * this must be done by the calling routine.
 */
clear_disp_array(lowrow, lowcol, highrow, highcol)
int lowrow;
int lowcol;
int highrow;
int highcol;
{
	int i, j;
	int end;
	for ( i = lowrow; i <= highrow; i++) {
		for(j = lowcol; j <= highcol; j++) {
			Disp_array[(i * (Maxcolumn + 1)) + j].app
			   = INSTB_NOTINUSE;
			Disp_array[(i * (Maxcolumn + 1)) + j].repaint
			   = INSTB_OK;
		}
	}
}
int
check_display(row, col)
int row;
int col;
{

	if (Disp_array[(row * (Maxcolumn + 1)) + col].app == INSTB_NOTINUSE)
		return(INSTB_NOTINUSE);
	else
		return(INSTB_OK);
}
init_disp_array()
{

	Disp_array = (DISP_ARRAY *)malloc(MAXNUMROW * MAXNUMCOLUMN *
	    sizeof(DISP_ARRAY));
	Maxrow = MAXNUMROW - 1;
	Maxcolumn = MAXNUMCOLUMN - 1;
	clear_disp_array(0, 0, Maxrow, Maxcolumn);
	Endrow = INSTB_NOTINUSE;
	Endcolumn = INSTB_NOTINUSE;
}
realloc_disp_array()
{
	DISP_ARRAY	*dsptr;
	int 		oldmaxrow;

#ifdef DEBUG
	fprintf(Outfile, "realloc_disp_array called\n");
#endif DEBUG
	dsptr = (DISP_ARRAY *)realloc(Disp_array,
	    (((Maxrow + 1) + MAXNUMROW) * MAXNUMCOLUMN) *
	    sizeof(DISP_ARRAY));
	if(dsptr == NULL) {
#ifdef DEBUG
		fprintf(Outfile, "realloc_disp_array failed\n");
#endif DEBUG
		return(INSTB_NOTOK);
	}
	else
	   	Disp_array = dsptr;
	oldmaxrow = Maxrow + 1;
	Maxrow += MAXNUMROW;
	clear_disp_array(oldmaxrow, 0, Maxrow, Maxcolumn);
	return(INSTB_OK);
}
