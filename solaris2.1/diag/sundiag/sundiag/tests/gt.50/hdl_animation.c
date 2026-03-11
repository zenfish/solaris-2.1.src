
#ifndef lint
static  char sccsid[] = "@(#)hdl_animation.c 1.8 92/08/17 Copyr 1990 Sun Micro";
#endif

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <sys/wait.h>
#include <sdrtns.h>     /* sdrtns.h should always be included */
#include <gttest.h>
#include <errmsg.h>

extern
char *getfname();

static
int pid;


/**********************************************************************/
char *
hdl_arbitration()
/**********************************************************************/
{
    extern int	exclude_pg[];

    char *xecute_in_bg();
    char *raster_arbitration_test();

    static char errtxt[256];

    char *errmsg;
    int err=0;


    func_name = "hdl_arbitration";
    TRACE_IN

    /* Exclude all plane groups except cursor and wid planes */
    exclude_pg[0] = TRUE;  /* REG_PG_A */
    exclude_pg[1] = TRUE;  /* REG_PG_A */
    exclude_pg[2] = TRUE;  /* REG_PG_A */
    exclude_pg[3] = TRUE;  /* IMAGE_PG_A */
    exclude_pg[4] = TRUE;  /* REG_PG_A */
    exclude_pg[7] = TRUE;  /* REG_PG_A */

    (void)clear_all();

    /* draw double-buffered, test WID and CURSOR planes */
    errmsg = xecute_in_bg(ARBITRATION_DB_CHK);
    if (errmsg) {
	TRACE_OUT
	return(errmsg);
    }

    errmsg = raster_arbitration_test();

    /* stop back ground process */
    (void)stop_dl();

    if (errmsg) {
	(void)strcpy(errtxt, DLXERR_ACCELERATOR_PORT_DRAWING_TO_DB);
	(void)strcat(errtxt, errmsg);
	(void)error_report(errtxt);
	err = 1;
    }
    
    (void)clear_all();

    /* Now, include the groups again */
    exclude_pg[0] = FALSE;  /* REG_PG_A */
    exclude_pg[1] = FALSE;  /* REG_PG_A */
    exclude_pg[2] = FALSE;  /* REG_PG_A */
    exclude_pg[3] = FALSE;  /* IMAGE_PG_A */
    exclude_pg[4] = FALSE;  /* REG_PG_A */
    exclude_pg[7] = FALSE;  /* REG_PG_A */

    if (err) {
	TRACE_OUT
	return(DLXERR_ARBITRATION_FAILED);
    } else {
	TRACE_OUT
	return(char *)0;
    }

}

/**********************************************************************/
char *
xecute_in_bg(testname)
/**********************************************************************/
char *testname;

{
    extern char *exec_dl_nowait();
    extern int fastclear_set;
    char *errmsg;
    int fcs_save;


    func_name = "xecute_in_bg";
    TRACE_IN

    (void)xtract_hdl(testname);

    
    fcs_save = fastclear_set;
    fastclear_set = 0;
    
    (void)clear_all();
    errmsg = exec_dl_nowait(getfname(testname, HDL_CHK));
    
    fastclear_set = fcs_save;
    

    if (errmsg) {
	TRACE_OUT
	return(errmsg);
    } else {
	sleep(3);
    }

    TRACE_OUT
    return (char *)0;

}

/**********************************************************************/
char *
raster_arbitration_test()
/**********************************************************************/
{

    extern char *raster_complete_test();
    static char errtxt[256];

    char *errmsg;
    int i;


    func_name = "raster_arbitration_test";
    TRACE_IN

    errmsg = raster_complete_test();
    if (errmsg) {
	TRACE_OUT
	return errmsg;
    }

    TRACE_OUT
    return (char *)0;
}
