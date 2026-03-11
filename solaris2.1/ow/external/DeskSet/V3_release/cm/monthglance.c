#ifndef lint
static  char sccsid[] = "@(#)monthglance.c 1.31 92/06/19 Copyr 1991 Sun Microsystems, Inc.";
#endif

/* monthglance.c */

#include <stdio.h>
#include <ctype.h>
#include <rpc/rpc.h>
#include <sys/types.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/font.h>
#include <xview/cms.h>
#include <ds_listbx.h>
#include "util.h"
#include "graphics.h"
#include "select.h"
#include "timeops.h"
#include "ps_graphics.h"
#include "props.h"
#include "appt.h"
#include "table.h"
#include "calendar.h"
#include "editor.h"
#include "gettext.h"

extern Abb_Appt *
paint_day_entries(day, x, y, list)
        Tick day; int x, y; Abb_Appt *list;
{
        char *buf;
        int nlines = 0, maxchars;
        Abb_Appt *a=NULL;
        Calendar *c=calendar;
	Props *p = (Props*)c->properties;
        Lines *lines=NULL;

        XContext *xc    = c->xcontext;
        Xv_Font pf      = c->fonts->lucida10;
        int boxw        = c->view->boxw;
        int boxh        = c->view->boxh;
        int pfy         = xv_get(pf, FONT_DEFAULT_CHAR_HEIGHT);
        int maxlines    = (boxh-3)/pfy;  /* -3 pixel fudge factor */
        Tick lower      = lowerbound(day);
        Tick upper      = next_ndays(day, 1);

        gr_clear_box(xc, x-1, y-pfy, boxw-4, boxh-pfy-5);

        a = list;
        while(a != NULL) {
                if (a->appt_id.tick > lower && a->appt_id.tick < upper) {
                        if (nlines < maxlines-1) {
				lines = text_to_lines(a->what, 1);
                                if (lines != NULL) {
                                        buf = ckalloc(cm_strlen(lines->s) + 18);
                                	format_line(a->appt_id.tick, lines->s, 
						buf, 0, a->tag->showtime,
						p->default_disp_VAL);
				}
                                else {
                                        buf = ckalloc(15);
                                	format_line(a->appt_id.tick, (char*)NULL, 
						buf, 0, a->tag->showtime,
						p->default_disp_VAL);
				}
				destroy_lines(lines); lines=NULL;
                                maxchars = gr_nchars(boxw-5, buf, pf);
						  buf[maxchars] = '\0';
                                (void)gr_text(xc, x, y, pf, buf);
                                free(buf); buf=NULL;
                                y = y + pfy;
                                nlines++;
                        }
                        a = a->next;
                }
                else break;
        }
        return(a);
}

extern void
paint_month(c, key)
        Calendar *c; Tick key;
{
        int x, y, i;
        int ndays, firstdom, boxw, boxh, margin, today_dom;
        Tick day;
        char buf[20];
        struct tm tm;
        struct Range range;
        XContext *xc;
        Fonts *fonts=NULL;
        Xv_Font pf=NULL;
        Abb_Appt *list=NULL, *list1=NULL, *h=NULL;
	Boolean inrange;
	Props *p = (Props*)c->properties;
 
        tm              = *localtime(&key);
        tm.tm_mday      = 1;
#ifdef SVR4
        tm.tm_isdst      = -1;
        day             = mktime(&tm);
#else
        day             = timelocal(&tm);
#endif "SVR4"
        ndays           = monthlength(key);
        firstdom             = fdom(key);
        boxw            = c->view->boxw;
        boxh            = c->view->boxh;
        margin          = c->view->outside_margin;
        xc              = c->xcontext;
        fonts           = c->fonts;
 
        /* days 1-15 */
        range.key1 = lowerbound(day);
        range.key2 = next_ndays(range.key1, 15);
        range.next = NULL;
        table_abbrev_lookup_range(c->view->current_calendar, &range,
                                        &list);
        /* days 15-31 */
        range.key1 = /* nextday(range.key2); */ range.key2-1;
        range.key2 = (int)nextmonth(day);
        range.next = NULL;
        table_abbrev_lookup_range(c->view->current_calendar, &range,
                                        &list1);
        if (list==NULL) 
                list = list1;
        else {
		h = list;
                while (h->next) 
                        h = h->next;
                h->next = list1;
        }
	h = list;

        pf = (Xv_Font) fonts->lucida12b;
        x = firstdom; y = 0;

	inrange = today_inrange(c, day);
	today_dom = dom(now());

        for(i = 1; i <= ndays; i++) {
		if (c->xcontext->screen_depth>=8 && today_dom == atoi(numbers[i]) && inrange)
                	(void) gr_text_rgb(xc, (x * boxw) + margin+3,
                        (y*boxh)+c->view->topoffset+margin+
                        xv_get(pf, FONT_DEFAULT_CHAR_HEIGHT), pf,
				numbers[i], CMS_BACKGROUND_PIXEL, 
				xv_get(c->panel, WIN_CMS));
		else
                	(void) gr_text(xc, (x * boxw) + margin+3,
                        (y*boxh)+c->view->topoffset+margin+
                        xv_get(pf, FONT_DEFAULT_CHAR_HEIGHT), pf,
				numbers[i]);
                list = paint_day_entries(day,(x*boxw)+margin+3,
                        (y*boxh)+c->view->topoffset+margin+3+
                                xv_get(pf, FONT_DEFAULT_CHAR_HEIGHT)+
                                xv_get(fonts->lucida9,
                                FONT_DEFAULT_CHAR_HEIGHT), list);
                day = nextday(day);
                x++;
                if (x > 6 & i != ndays) {
                        x = 0;
                        y++;
                }
        }
        destroy_abbrev_appt(h);
        format_date(key, p->ordering_VAL, buf, 0);
        (void)gr_text(xc, margin, c->view->topoffset/2+5, fonts->lucida12b, buf);
}
 
 
extern void
paint_grid(c)
        Calendar *c;
{
        int i;
        int boxh        = c->view->boxh;
        int boxw        = c->view->boxw;
        int nrows       = c->view->nwks;
        int margin      = c->view->outside_margin;
        int rightmargin = c->view->winw - margin - 1;
        int bottomargin = c->view->topoffset+ margin+boxh*nrows;
        XContext *xc    = c->xcontext;
 
        /* horizontal */
        for (i = 1; i <= nrows; i++) {
                gr_draw_line(xc, margin,
                        (i*boxh)+c->view->topoffset+margin,
                 rightmargin-2, i*boxh+c->view->topoffset+margin,
                 gr_solid);
        }
 
        /* vertical */
        for (i = 0; i < 8; i++) {
                gr_draw_line(xc, margin+(i*boxw),
                        c->view->topoffset+margin,
                margin+(i*boxw), bottomargin, gr_solid);
        }
        /* embolden grid outline */
        gr_draw_box(xc, margin-1,
                c->view->topoffset-1, 7*boxw+2,
                        nrows*boxh+2+margin);
}
static void
paint_daynames(c)
        Calendar *c;
{
        int i, middle;
        int boxw        = c->view->boxw;
        int margin      = c->view->outside_margin;
        Xv_Font pf      = c->fonts->lucida12b;
        XContext *xc    = c->xcontext;

        for(i = 0; i < 7; i++) {
                gr_draw_box(xc, (boxw * i)+margin,
                        c->view->topoffset,
                        boxw, margin);
                middle = gr_center(boxw+margin, days[i], pf);
                gr_text(xc,
                        (boxw*i)+middle+3, c->view->topoffset+margin-3,
                        pf, days[i]);
        }
}
extern void
paint_monthview(c)
        Calendar *c;
{
        int w = (int) xv_get(c->canvas, XV_WIDTH);
        int h = (int) xv_get(c->canvas, XV_HEIGHT);
        Tick date = c->view->date;
 
        c->view->nwks = numwks(date);
        cache_dims(c, w, h);
        paint_daynames(c);
        paint_grid(c);
        paint_month(c, c->view->date);
}

/* ARGSUSED */
extern Notify_value
month_button (m, mi)
        Menu m;
        Menu_item mi;
{
        Calendar *c = (Calendar *) xv_get (m, MENU_CLIENT_DATA);
        XContext *xc = c->xcontext;

        if (c->view->glance==monthGlance)
		 return NOTIFY_DONE;
        c->view->glance = monthGlance;

	   if ( strcmp("C", (char *)xv_get(calendar->frame, XV_LC_DISPLAY_LANG)) ) {
		xv_set(calendar->items->button8, PANEL_LABEL_STRING, LGET("Last Month"), NULL);
		xv_set(calendar->items->button9, PANEL_LABEL_STRING, LGET("This Month"), NULL);
		xv_set(calendar->items->button10, PANEL_LABEL_STRING, LGET("Next Month"), NULL);
	   }

        cache_dims (c, xv_get (c->canvas, XV_WIDTH, 0),
                xv_get (c->canvas, XV_HEIGHT, 0));
        gr_clear_area(xc, 0, 0, c->view->winw, c->view->winh);
        paint_monthview (c);
        calendar_select(c, daySelect, NULL);

	return NOTIFY_DONE;
}
extern void
print_month (c)
        Calendar *c;
{
        FILE *fp;
        int n, i;
        int lo_hour, hi_hour, rows;
        char buf[50];
        Props *p = (Props *)c->properties;
        Tick tick     = c->view->date;
        struct tm tm;
        int day, ndays, dom;
 
        if ((fp=ps_open_file()) == NULL)
                return;
         
        ps_init_printer(fp, LANDSCAPE);
 
        n = atoi(p->repeatVAL);
        if (n <= 0)
                n = 1;
 
        for (; n > 0; n--)
        {
                tm    = *localtime(&tick);
                tm.tm_mday = 1;
#ifdef SVR4
                tm.tm_isdst = -1;
		day   = (int)mktime(&tm);
#else
                day   = (int)timelocal(&tm);
#endif "SVR4"
                ndays = monthlength(tick);
                dom   = fdom(tick);

                ps_init_month(fp);

                /* print month & year on top */
                format_date(tick, p->ordering_VAL, buf, 0);
                ps_print_header(fp, buf);

                /* print days of the week at the top */
                rows = numwks (tick);

                /* need minimum 5 rows to paint miniature months */
                if (rows == 4) rows++;

                /* print days of week in boxes at top, and monthly grid */
                ps_month_daynames(fp, rows);

                /* print the times and text of appts */
                for (i = 1; i <= ndays; i++)
                {
                        /* clear box & print date */
                        ps_month_timeslots(fp, i, dom++);

                        /* setup a time limit for appts searched */
                        lo_hour = (int)lowerbound (day);
                        hi_hour = next_ndays(day, 1);

                        /* print out times and appts */
                        ps_print_appts (fp, lo_hour, hi_hour, monthGlance);
 
                        if (dom >= 7) dom = 0;
                        day = nextday(day);
                }
 
                /* paint miniature previous & next month */
                ps_print_little_months(fp, tick);
 
                ps_finish_printer(fp);
                tick = nextmonth(tick);
        }
        
        if (fp)
                fclose(fp);
        ps_print_file();
}
 
/* ARGSUSED */
extern Notify_value
ps_month_button (m, mi)
    Menu m;
    Menu_item mi;
{
        Calendar *c = (Calendar *) xv_get(m, MENU_CLIENT_DATA);

        print_month(c);

	return NOTIFY_DONE;
}


/* ADDED FOR PRINTING */
extern void
get_time_str (a, buf)
        Abb_Appt *a; char *buf;
{
	Calendar *c = calendar;
	Props *p = (Props*)c->properties;
        Tick tick = a->appt_id.tick;
        int hr = hour(tick);
        int mn = minute(tick);

        buf[0]=NULL;
        if (a==NULL || !a->tag->showtime || magic_time(a->appt_id.tick))
                return;

	if (p->default_disp_VAL == hour12) {
		adjust_hour(&hr);
        	(void) sprintf(buf, "%2d:%02d ", hr, mn);
	}
	else
        	(void) sprintf(buf, "%02d%02d ", hr, mn);
}

static Boolean
hot_box(c, x, y)
	Calendar *c; int x, y;
{
	int margin	= c->view->outside_margin;
	int boxw	= c->view->boxw;
	int boxh	= c->view->boxh;
	int col		= (x-margin)/boxw;
	int row		= (y-c->view->topoffset-margin)/boxh;
	Boolean hot	= false;
	Xv_Font pf	= c->fonts->lucida10b;

	if ((x-(boxw*col+margin) <
             3*xv_get(pf, FONT_DEFAULT_CHAR_WIDTH)) &&
             ((y-(boxh*row)-c->view->topoffset-margin) < 
			xv_get(pf, FONT_DEFAULT_CHAR_HEIGHT)+5))
			hot = true;
	return(hot);
}
	
extern int
month_event(c, event)
	Calendar *c;
	Event *event;
{
	static int lastcol, lastrow;
	static Event lastevent;
	int x, y, j, toffset; 
	int boxw, boxh, row, col, margin, id;
	Tick date;
	Props *p = (Props*)c->properties;
	Editor *e = (Editor*)c->editor;

	boxw	= c->view->boxw;
	boxh	= c->view->boxh;
	margin	= c->view->outside_margin;
	date	= c->view->date;
	x	= event_x(event);
	y	= event_y(event);
	id	= event_id(event);
	toffset = c->view->topoffset;

	if (boxw == 0)
		col = 0;
	else 
		col	= (x-margin)/boxw;
	if  (boxh == 0)
		row = 0;
	else 
		row	= (y-c->view->topoffset-margin)/boxh;

	/* boundary conditions */
	if (x < margin || col > 6 || y < (margin+toffset) || row > c->view->nwks-1) {
		calendar_deselect(c);
		lastcol=0; lastrow=0;
		return; 
	}

	switch(id) {
	case LOC_DRAG:
		if (col !=lastcol || row !=lastrow) {
			calendar_deselect(c);
			j = xytoclock(col+1, row+1, date);
			if (j > 0) {
                                c->view->olddate = c->view->date;
				c->view->date = j;
				calendar_select(c, daySelect, (caddr_t)NULL);
			}
			lastcol=col;
			lastrow=row;
		}
		break;
	case MS_LEFT:
		if (event_is_down(event)) {    
		 	if (ds_is_double_click(&lastevent, event)) {
				if (lastcol == col && lastrow == row) 
					new_appointment(c);
			}
			else {
				calendar_deselect(c);
				j = xytoclock(col+1, row+1, date);
				if (j > 0)
					if (hot_box(c, x, y)) {
                                                c->view->olddate = c->view->date;
						c->view->date = j;
						calendar_select(c, 
							weekSelect, row);
					}
					else {
                                                c->view->olddate = c->view->date;
						c->view->date = j;
						calendar_select(c, daySelect,
							 (caddr_t)NULL);
						reset_editor(c);
					}
			}
			lastcol=col;
			lastrow=row;
		}
		else if (xytoclock(col+1, row+1, date) > 0)
			if (hot_box(c, x, y)) 
				week_button((Menu)xv_get(c->items->button2, PANEL_ITEM_MENU), NULL);
		break;
	default:
	break;
	};		/* switch */
	lastevent = *event;

}

