#ifndef lint
static char     sccsid[] = "@(#)snap_print.c 1.1 89/10/25 Copyr 1985 Sun Micro";
#endif

/*
 * Copyright (c) 1985 by Sun Microsystems, Inc.
 */

#include	<sys/wait.h>
#include	"snapshot.h"


#define	STDIN	0
#define	STDOUT	1
#define	STDERR	2
#define	BUFFSIZE	512

char	*path;

char deskset_path[512];
char *getenv();

void
print_snapfile()
{

    	char	print_cmd[2048];
	static	char   	print_command[MAXPATHLEN];
	static	char	command_name[MAXPATHLEN];

	static	char	printer_option[] = "-P";

	static	char	printfile_option[] = "-f";
	static	char	destination_filename[MAXPATHLEN];

	static	char	rotate_option[] = "-r";
	static	char	double_option[] = "-2";

	static	char	width_option[] = "-w";
	static	char	width_value[MAXPATHLEN];

	static	char	height_option[] = "-h";
	static	char	height_value[MAXPATHLEN];

	static	char	position_option[] = "-l";
	static	char	left_position[MAXPATHLEN];
	static	char	bottom_position[MAXPATHLEN];

	static	char	complete_filename[MAXPATHLEN];

    	show_message("Printing . . .");
	
    	strcpy(print_cmd, getenv("OPENWINHOME"));
    	strcat(print_cmd, "/bin/snapshot.print ");

	/* remove before checking in on spitfire */
	/*strcpy(print_cmd , "./snapshot.print ");*/

				    /*  Set up printer or destination  */
	if (xv_get(snap_destination_item, PANEL_VALUE) == 0) {
	    strcat(print_cmd, printer_option);
	    strcat(print_cmd, " ");
	    strcat(print_cmd, xv_get(snap_printer_name_item, PANEL_VALUE));
	    strcat(print_cmd, " ");
	} else {
	    strcat(print_cmd, printfile_option);
	    strcat(print_cmd, " ");
	    strcat(print_cmd, xv_get(snap_print_directory_item, PANEL_VALUE));
	    strcat(print_cmd, "/");
	    strcat(print_cmd, xv_get(snap_print_file_item, PANEL_VALUE));
	    strcat(print_cmd, " ");
	}
					    /*  Set up rotate option  */
	if ((int)xv_get(snap_print_orientation_item, PANEL_VALUE) == 1) {
	    strcat(print_cmd, rotate_option);
	    strcat(print_cmd, " ");
	}
					/*  Set up double bits option  */
	if ((short)xv_get(snap_double_bits_item, PANEL_VALUE) == 1) {
	    strcat(print_cmd, double_option);
	    strcat(print_cmd, " ");
	}
					    /*  Set up position option  */
	strcat(print_cmd, position_option);
	strcat(print_cmd, " ");

	strcat(print_cmd, xv_get(snap_print_left_position_value_item, PANEL_VALUE));
	strcat(print_cmd, " ");
	strcat(print_cmd, xv_get(snap_print_bottom_position_value_item, PANEL_VALUE));
	strcat(print_cmd, " ");
					    /*  Set up scale option  */
	if (xv_get(snap_scaleto_item, PANEL_VALUE) == 1) {
	    strcat(print_cmd, width_option);
	    strcat(print_cmd, " ");
	    strcat(print_cmd, xv_get(snap_width_value_item, PANEL_VALUE));
	    strcat(print_cmd, " ");
	} else if (xv_get(snap_scaleto_item, PANEL_VALUE) == 2) {
	    strcat(print_cmd, height_option);
	    strcat(print_cmd, " ");
	    strcat(print_cmd, xv_get(snap_height_value_item, PANEL_VALUE));
	    strcat(print_cmd, " ");
	} else if (xv_get(snap_scaleto_item, PANEL_VALUE) == 3) {
	    strcat(print_cmd, width_option);
	    strcat(print_cmd, " ");
	    strcat(print_cmd, xv_get(snap_width_value_item, PANEL_VALUE));
	    strcat(print_cmd, " ");
	    strcat(print_cmd, height_option);
	    strcat(print_cmd, " ");
	    strcat(print_cmd, xv_get(snap_height_value_item, PANEL_VALUE));
	    strcat(print_cmd, " ");
	}
					    /*  Set up name of file  */
	strcat(print_cmd, snap_pathname);

	if (system(print_cmd) == 0)
		message("Print Complete");
   	else
		message("Print Failed");
}
