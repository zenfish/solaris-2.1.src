/*	static char sccsid[] = "@(#)browser.h 2.21 92/02/10 Copy 1988 Sun Micro; 
	browser.h
*/
#include <xview/cursor.h>

typedef struct {
	Frame           frame;
        Panel           panel;
        Canvas          canvas;
        caddr_t         current_selection;      
	Panel_item	box;
        Panel_item      name;
        Panel_item      datetext;
        Panel_item      datestr;
        Tick            date;
	Panel_item	mailbutton;
	Panel_item	schedbutton;
        int     	col_sel;
        int     	row_sel;
        Tick     	begin_week_tick;
        int     	canvas_w;
        int     	canvas_h;
        int     	chart_width;
        int     	chart_height;
        int     	boxh;
        int     	boxw;
        int     	chart_x;
        int     	chart_y;
        Tick    	begin_day_tick;
        Tick    	end_day_tick;
        Tick    	begin_hr_tick;
        Tick    	end_hr_tick;
	XContext        *xcontext;
	char	 	*multi_array;
	int		segs_in_array;
        Server_image 	busy_icon;
	caddr_t		editor;
	int 		curr_tz;
	/* backup vals for editor*/
	char		dateval[100];
	char		timeval[25];
	char		durval[25];
	int		ampmval;
	int		minhrval;
	char		whatval[4][100];
} Browser;
typedef struct {
	int tz_data;
	int data_version;
} Cdata;

#define BOX_SEG 4 
#define MINS_IN_SEG (60/BOX_SEG)

extern void mb_paint_canvas(), mb_draw_chartgrid(), mb_draw_appts();
extern void initialize_array(), mb_clearchart(), mb_update_segs();
extern void mb_update_array(), mb_update_busyicon(), mb_reset_calbox();
extern void mb_init_menu(), init_browser(), init_array(), init_browchart();
extern caddr_t make_browser();
extern void deregister_names();
extern Boolean browser_showing();
