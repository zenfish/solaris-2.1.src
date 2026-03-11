/* static  char sccsid[] = "@(#)mbeditor.h 1.15 91/07/18 Copyr 1991 Sun Microsystems, Inc.";
	mbeditor.h
*/

typedef struct {
        Frame           frame;
        Panel           panel;
	Canvas		canvas;
	Panel_item	insert_button;
	Panel_item	delete_button;
	Panel_item	change_button;
	Panel_item	clear_button;
        Panel_item      datestr;
        Panel_item      date;
        caddr_t         datefield;
        char            dateval[100];
        Panel_item      whatstr;
	Multiple_text_item what;
        Panel_item      timestr;
	Panel_item	timestack;
        Panel_item      time;
        char            timeval[25];
	Menu		timemenu;
	Menu		actionmenu;
	Frame		listframe;
	Panel		listpanel;
	Panel_item	apptbox;
	Panel_item	calbox;
        Panel_item      ampm;
        int             ampmval;
        Panel_item      durstr;
	Panel_item	durationstack;
        Panel_item      duration;
        char            durval[25];
        Panel_item      minhr;
        int             minhrval;
        Panel_item      periodstr;
        Panel_item      periodstack;
        Panel_item      periodunit;
        int             periodval;
        Panel_item      scopestr;
	Panel_item	scopestack;
        Panel_item      scope;
        char            *scopeval;
	Panel_item	scopeunit;
	char		*scopeunitval;
	Panel_item	appt_type;
} Mbeditor;

typedef enum {
	INSERTION = 0,
	DELETION = 1,
	CHANGE = 2
} Editor_op;

extern Boolean showing_browser();
extern void mbe_list_flush();
extern void make_mbeditor();
extern void reset_values();
extern void backup_values();
extern void add_to_calbox();
extern void mb_add_index();
extern void mb_redisplay();
extern void did_op_succeed();
extern void mb_add_times();
extern void new_mbeditor();
extern Notify_value sched_proc();
extern void mb_hide_ampm();
extern Menu mb_make_time_menu();
extern Menu mb_make_duration_menu();
extern Boolean mbe_showing();
