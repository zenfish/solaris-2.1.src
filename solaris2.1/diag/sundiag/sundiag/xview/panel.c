#ifndef lint
static	char sccsid[] = "@(#)panel.c 2.15 91/10/02 Copyright Sun Micro";
#endif

/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */
#include <xview/xview.h>
#include <xview/panel.h>
#include "sundiag.h"
/*
#include <sys/stat.h>
*/
#include "procs.h"

#define BUTTON_X		0	/* button block's origin */
#define BUTTON_Y		1

#define BUTTON_ROWS		1	/* gap between button rows */
#define BUTTON_COLS		15	/* gap between button columns */
#define ITEM_GAP		2	/* gap between button items */

/*
 * control panel object declarations
 */
Panel_item		test_item;
Panel_item		reset_item;
Panel_item		log_files_item;
Panel_item		option_files_item;
Panel_item		options_item;
Panel_item		pscrn_item;
Panel_item		ttime_item;
Panel_item		eeprom_item;
Panel_item		mode_item=XV_NULL;
Panel_item		select_item=XV_NULL;

/******************************************************************************
 * Initialize the objects in the control subwindow.			      *
 ******************************************************************************/
init_control(sundiag_control_top)
Panel	sundiag_control_top;
{

/*---- 1st row ----*/

	/***** START(STOP) TESTS *****/
	test_item = xv_create(sundiag_control_top, PANEL_BUTTON,
	    XV_X,		xv_col(sundiag_control_top, BUTTON_Y),
	    XV_Y,		xv_row(sundiag_control_top, BUTTON_X),
      	    PANEL_LABEL_STRING, "    Start     ",
      	    PANEL_NOTIFY_PROC,  start_proc,
	    XV_HELP_DATA,	"sundiag:StartStopButton",
      	    NULL);

	/***** RESET TESTS *****/
	reset_item = xv_create(sundiag_control_top, PANEL_BUTTON,
	    XV_X,		xv_col(sundiag_control_top, BUTTON_Y + BUTTON_COLS +
				 	xv_get(test_item, PANEL_ITEM_Y) ),
	    XV_Y,		xv_row(sundiag_control_top, BUTTON_X),
      	    PANEL_LABEL_STRING, "    Reset     ",
      	    PANEL_NOTIFY_PROC,  reset_proc,
	    XV_HELP_DATA,	"sundiag:ResetButton",
      	    NULL);

	/***** Print Screen *****/
	pscrn_item = xv_create(sundiag_control_top, PANEL_BUTTON,
	    XV_X,		xv_col(sundiag_control_top, BUTTON_Y + 
					2*ITEM_GAP + 2*BUTTON_COLS + 
					xv_get(reset_item, PANEL_ITEM_Y) ),
	    XV_Y,		xv_row(sundiag_control_top, BUTTON_X),
      	    PANEL_LABEL_STRING, "    Print     ",
      	    PANEL_NOTIFY_PROC,  pscrn_proc,
	    XV_HELP_DATA,	"sundiag:PrintButton",
      	    NULL);

/*---- 2nd row ----*/

	/***** OPTIONS *****/
	options_item = xv_create(sundiag_control_top, PANEL_BUTTON,
	    XV_X,		xv_col(sundiag_control_top, BUTTON_Y),
	    XV_Y,		xv_row(sundiag_control_top, BUTTON_X + BUTTON_ROWS),
      	    PANEL_LABEL_STRING, "Set Options...",
      	    PANEL_NOTIFY_PROC,  options_proc,
	    XV_HELP_DATA,	"sundiag:OptionsButton",
      	    NULL);

	/***** TEST TIMES *****/
	ttime_item = xv_create(sundiag_control_top, PANEL_BUTTON,
	    XV_X,		xv_col(sundiag_control_top, BUTTON_Y + BUTTON_COLS +
				 	xv_get(test_item, PANEL_ITEM_Y) ),
	    XV_Y,		xv_row(sundiag_control_top, BUTTON_X + BUTTON_ROWS),
      	    PANEL_LABEL_STRING, " Schedule...  ",
      	    PANEL_NOTIFY_PROC,  ttime_proc,
	    XV_HELP_DATA,	"sundiag:ScheduleButton",
      	    NULL);




	/***** LOG FILES *****/
	log_files_item = xv_create(sundiag_control_top, PANEL_BUTTON,
	    XV_X,		xv_col(sundiag_control_top, BUTTON_Y +
                                        2*ITEM_GAP + 2*BUTTON_COLS +
                                        xv_get(reset_item, PANEL_ITEM_Y) ),
	    XV_Y,		xv_row(sundiag_control_top, BUTTON_X + BUTTON_ROWS),
      	    PANEL_LABEL_STRING, " Log Files... ",
      	    PANEL_NOTIFY_PROC,  log_files_proc,
	    XV_HELP_DATA,	"sundiag:LogfilesButton",
      	    NULL);

/*---- 3rd row ----*/

	/***** OPTION FILES *****/
	option_files_item = xv_create(sundiag_control_top, PANEL_BUTTON,
	    XV_X,		xv_col(sundiag_control_top, BUTTON_Y),
	    XV_Y,		xv_row(sundiag_control_top, BUTTON_X + 2*BUTTON_ROWS),
      	    PANEL_LABEL_STRING, "Option Files..",
      	    PANEL_NOTIFY_PROC,  option_files_proc,
	    XV_HELP_DATA,	"sundiag:OpfilesButton",
      	    NULL);

	/***** CHECK EEPROM*****/
    if (!has_sbus())		/* has sbus -> no eeprom */
    {
	eeprom_item = xv_create(sundiag_control_top, PANEL_BUTTON,
	    XV_X,		xv_col(sundiag_control_top, BUTTON_Y + 
					BUTTON_COLS + 
					xv_get(reset_item, PANEL_ITEM_Y) ),
	    XV_Y,		xv_row(sundiag_control_top, BUTTON_X + 2*BUTTON_ROWS),
      	    PANEL_LABEL_STRING, "  EEPROM...   ",
      	    PANEL_NOTIFY_PROC,  eeprom_proc,
	    XV_HELP_DATA,	"sundiag:EEPROMButton",
      	    NULL);
    }

/*---- the remains ----*/

	/***** TEST MODE *****/
	mode_item = xv_create(sundiag_control_top, PANEL_CHOICE,
	    PANEL_VALUE_X,	xv_col(sundiag_control_top, 20),
	    XV_Y,	xv_row(sundiag_control_top, BUTTON_X + 3*BUTTON_ROWS),
	    PANEL_LAYOUT,	PANEL_HORIZONTAL,
            PANEL_LABEL_STRING,         "Intervention:",
	    PANEL_CHOICE_STRINGS,	"Disable", "Enable", 0,
	    PANEL_VALUE,		intervention,
	    PANEL_NOTIFY_PROC,		interven_proc,
	    XV_HELP_DATA,		"sundiag:InterventionButton",
            NULL);

	/***** TEST SELECTIONS *****/
	select_item = xv_create(sundiag_control_top, PANEL_CHOICE,
	    PANEL_VALUE_X,	xv_col(sundiag_control_top, 20),
	    XV_Y,	xv_row(sundiag_control_top, BUTTON_X + 4*BUTTON_ROWS),
	    PANEL_LAYOUT,		PANEL_HORIZONTAL,
            PANEL_LABEL_STRING,         "Test:",
	    PANEL_CHOICE_STRINGS,	"Default", "None", "All", 0,
	    PANEL_VALUE,		select_value,
	    PANEL_NOTIFY_PROC,		select_proc,
	    XV_HELP_DATA,		"sundiag:TestSelectionButton",
            NULL);
}		

