/*
 *  Copyright (c) 1987-1990 Sun Microsystems, Inc.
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

#define MGET(s)   (char *)gettext(s)
#define MSGFILE   "printtool.message"

#define DROP_IMAGE_HEIGHT   32
#define DROP_IMAGE_WIDTH  32
#define OFFSET  4
#define NUM_BEEPS        1	/* number of beeps for error messages */
#define INTERVAL        10	/* number of seconds between print checks */
#define NO_BELL 	 0	/* ring bell = FALSE */
#define BELL    	 1	/* ring bell = TRUE */
#define JUSTIFY_COL  	 13	/* column to justify panel items around */
#define OTHER    	 8	/* other item index */
#define DISPLAY_AREA_WIDTH  60
#define DISPLAY_AREA_HEIGHT  14
#define CMD_ARG(s)	!strcmp(*argv, (s))
#define EQUAL(s1, s2)	!strcmp(s1, s2)
#define FPRINTF 	(void) fprintf
#define XV_CREATE 	(void) xv_create
#define XV_SET 		(void) xv_set

typedef struct Printtool_Struct {
  Frame   	frame ;
  Panel    	panel ;
  Panel_item  	drop_site_i ;
  Panel_item  	list_i ;
  Panel_item  	file_i ;
  Panel_item    info_bt;
  Panel_item   	filter_i ;
  Panel_item    filter_choice ;
  Panel_item   	other_i ;
  Panel_item   	copies_i ;
  Panel_item   	stack_i ;
  Panel_item   	print_bt ;
  Panel_item   	status_bt ;
  Panel_item   	stop_bt ;
  Server_image 	icon ;
  Server_image 	icon_mask ;
  Server_image 	drop_site_image ;
  Server_image 	busy_drop_site_image ;
  Xv_font	font ; 		/* font used by tool */
  Xv_font	fixedfont ; 	/* fixed font used in scrolling list */

  int    	bell ; 		/* ring the bell? */
  int    	testing ; 	/* testing mode */
  int    	check_interval ;/* interval between printer status checks */
  int		other_value;    /* ordinal position of "other" in the 
				   filter choice stack */
  char    	errfile[16] ; 	/* error file */
  char    	*printer ; 	/* printer preset by user */
  char		*method_copy;	/* backup copy of user print method */

  Display  	*display ;
  Drawable  	xid ;
  GC		gc ;
  
  CE_NAMESPACE 	file_ns ; 	/* handle to file namespace (fns) */
  CE_ATTRIBUTE 	file_type ; 	/* handle to fns type attribute */
  CE_NAMESPACE 	type_ns ; 	/* handle to type namespace (tns) */
  CE_ATTRIBUTE 	type_print ; 	/* handle to tns print attribute */
  CE_ATTRIBUTE 	type_name_template ; 	/* handle to tns name template attribute */
  int 		ce_running ; 	/* Classing Engine Available? */
} Printtool_Object ;
