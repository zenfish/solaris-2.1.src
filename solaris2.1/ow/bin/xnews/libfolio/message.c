#ident "@(#)message.c	1.2 91/07/06 LIBFOLIO SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include	<server/server.h>
#include	<portable/portable.h>
#include	<portable/c_varieties.h>
#include	<server/osi.h>  

/*
 * message.c  --  Contains list of error messages.
 *
 */

/* Cop error messages */
char	*errors[] = 
	{
	"Usage: cop font_name spool_dir",
	"Unable to open file",
	"Cannot match spool directory!",
	"Major problem with printer_valid file!",
	0
	};

/* SLS messages */
char	*messages[] = 
	{
	"invalid",
	"expired",
	"There is no %s file on machine '%s'.",
	"The password for %s on machine '%s' (%s) %s.",
	"There is no password for %s on machine '%s' (%s).",
	"Panic:  an unsupported software license support version was specified by %s.",
	"Please report to Sun support.",
	"Unexpected software license support error %d for %s/%s.",
	0
	};

/* fl.c error messages */
char	*fl_errors[] = {
	"Usage: fl <install_path>",
	"You must be root to run this program.",
	"This password is too long.",
	"Type in at least one character for a password entry.", 
	"Cannot open file.",
	"Cannot open file unless daemon is owner.",
	"Please check the root access permissions for this file.",
	"If you do not have full root access permissions in this file system",
	"then log onto the machine which locally mounts this file system and",
	"install the font(s) on that machine.",
	"No fontnames have been specified for installation.  Call font vendor.",
	"Write error",
	"You must set the NP_INSTALLHOME variable to run this program.", 
	0
};

/* User Instructions for fl.c */
char	*fl_instruct[] = {
	"Please type in your font license password",
	"It cannot be more than 100 characters long.",
	0
};
