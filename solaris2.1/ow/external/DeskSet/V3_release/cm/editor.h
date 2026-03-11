
/*static  char sccsid[] = "@(#)editor.h 2.22 92/05/11 Copyr 1991 Sun Microsystems, Inc.";
	editor.h
*/
#ifdef OW_I18N
#define WHAT_LEN	256 * MB_LEN_MAX
#else
#define WHAT_LEN	256
#endif

typedef struct {
	Panel_item	item;
	char		itemval[WHAT_LEN+1];
} Panel_Text_item;

typedef Panel_Text_item Multiple_text_item[5];

typedef enum {
	minsunit = 0,
	hrsunit = 1,
	daysunit = 2
}Advunit;

typedef struct {
        Frame           frame;
        Panel           panel;
	Canvas		canvas;
	Panel_item	insert_button;
	Panel_item	delete_button;
	Panel_item	change_button;
	Panel_item	clear_button;
	Panel_item	abbrev_editor_button;
	Panel_item	full_editor_button;
        Panel_item      datestr;
        Panel_item      datetext;
        char            dateval[100];
	caddr_t		datefield;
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
	Panel_item	box;
	Panel_item	appt_type;
	Panel_item	private;
        Panel_item      ampm;
        int             ampmval;
        Panel_item      durstr;
	Panel_item	durationstack;
        Panel_item      duration;
        char            durval[25];
        Panel_item      minhr;
        int             minhrval;
        Panel_item      periodstack;
        Panel_item      periodunit;
        int            periodval;
        Panel_item      alarmstr;
        Panel_item      reminder;
        int             remindval;
        Panel_item      to;
        char            *toval;
	Panel_item	scopestack;
        Panel_item      scope;
        char            *scopeval;
	Panel_item	scopeunit;
	char		*scopeunitval;
	Panel_item	beepadvance;
	Panel_item	beepunitstack;
	Panel_item	beepunit;
	Advunit		beepunitval;
	Panel_item	flashadvance;
	Panel_item	flashunitstack;
	Panel_item	flashunit;
	Advunit		flashunitval;
	Panel_item	openadvance;
	Panel_item	openunitstack;
	Panel_item	openunit;
	Advunit		openunitval;
	Panel_item	mailadvance;
	Panel_item	mailunitstack;
	Panel_item	mailunit;
	Advunit		mailunitval;
	Boolean		fulleditor;
/* SCRIPTS
	Panel_item	unixscriptstr;
	Panel_item	unixadvance;
	Panel_item	unixunitlabel;
	char		unixadvanceval[5];
	Panel_item	unixcmd;
	char		*unixcmdval;
*/
} Editor;

extern void set_defaults();
extern caddr_t make_editor();
extern void add_times();
extern void add_interest();
extern void get_range();
extern void clear_footer();
extern void redisplay();
extern void setup_redisplay_lists();
extern void update_redisplay_lists();
extern Boolean showing();
extern Boolean valid_time();
extern Notify_value date_notify();
extern Notify_value e_show_abbrev_editor(), e_show_full_editor();
extern Menu e_make_time_menu();
extern Menu e_make_duration_menu();
extern void e_hide_ampm();
