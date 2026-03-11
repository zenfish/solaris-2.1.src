#ident "@(#)dlextnst.h	1.2 90/11/15 X11SERVER SMI"

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * All Rights Reserved
 */

 /*
	dlextnst.h
 */

 
#ifndef DLEXTNSTRUCT_H
#define DLEXTNSTRUCT_H
 
typedef struct _DlExtensionEntry {
	char dl_name[32];		/* name of the extension */
	char dl_so_name[32];		/* shared library name */ 
	char dl_init_func_name[32];	/* init function */
	int  dl_status;			/* status flags */
	void *dl_handle;		/* handle returned by dlopen() */
} DlExtensionEntry;

/* status flags  */
#define DL_DEMAND_LOAD  0x01       
#define DL_STARTUP_LOAD 0x02          /* extension is loaded during start up */
#define DL_LOADED       0x04
#define DL_ERROR        0x08          /* unable to load extension */


/* XNeWS_ExtnTbl fields */
#define DL_NUM_FIELDS	     4
#define DL_EXT_NAME          0
#define DL_SO_NAME           1
#define DL_INIT_FUNC_NAME    2
#define DL_AUTOLOAD	     3
#define DL_SO_LEN	     256
#define DL_LINESIZE          1024
#define DL_OFF_STR	     "OFF"
#define DL_ON_STR            "ON"

#define DL_TBL_NAME          "XNeWS_ExtnTbl"

#endif /* DLEXTNSTRUCT_H */
