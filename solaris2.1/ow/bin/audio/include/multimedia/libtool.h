/*
 * @(#)libtool.h 1.6 89/04/18 SMI
 *
 * window tool library header file
 */


/* definitions for window system independent routines */

/* definitions for regular expression routines */
extern int shell_match();

/* definitions for menu routines */
extern char *dir_menu();
extern char *dirmenu_accept_all();
extern char *dirmenu_filter_dot();
extern int dir_menu_destroy();


/* definitions for window system dependent routines */

/* definitions for menu routines */
extern char *tool_menu_genproc();
extern char *tool_menu_create();
extern void tool_menu_destroy();
extern char *tool_menu_addpullright();
extern char *tool_menu_additem();

