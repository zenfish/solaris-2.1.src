#ifndef lint
static  char sccsid[] = "@(#)dayglance.c 2.36 92/06/16 Copyr 1991 Sun Microsystems, Inc.";
#endif

/* dayglance.c */

#include <stdio.h>
#include <rpc/rpc.h>
#include <xview/xview.h>
#include <xview/canvas.h>
#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/scrollbar.h>
#include <xview/icon_load.h>
#include <xview/openmenu.h>
#include <xview/font.h>
#include <xview/cms.h>
#include <ds_listbx.h>
#include "util.h"
#include "timeops.h"
#include "props.h"
#include "appt.h"
#include "table.h"
#include "ps_graphics.h"
#include "graphics.h"
#include "select.h"
#include "dayglance.h"
#include "calendar.h"
#include "editor.h"
#include "gettext.h"

extern int debug;

#ifdef SVR4
extern int sprintf(char *, const char *, ...);
#else
extern char *sprintf();		/* LINT */
extern time_t timelocal();	/* LINT */
#endif SVR4

#define INSIDE_MARGIN 6

/* for positioning and drawing day view boxes */

static void
paint_month_header(c, date, y, w)
	Calendar *c;
	Tick date;
	int y, w;
{
	char buf[40];
	int x;

        buf[0]  = '\0';
        (void) sprintf(buf, "%s %d", months[month(date)], year(date));
	x = gr_center(w, buf, c->fonts->lucida14b) 
		+ c->view->outside_margin;
        gr_text(c->xcontext, x, y, c->fonts->lucida14b, buf);
}
extern void
paint_day_header(c, date)
	Calendar *c;
        Tick date;
{
	Props *p = (Props*)c->properties;
	int pfy, x;
	char buf[100];
	Boolean inrange = false;

        pfy= xv_get(c->fonts->lucida14b, FONT_DEFAULT_CHAR_HEIGHT);
        buf [0] = '\0';
        format_date(date, p->ordering_VAL, buf, 1);
	inrange = today_inrange(c, date);
	x = gr_center(c->view->winw-(int)MOBOX_AREA_WIDTH, buf,
			c->fonts->lucida14b) + (int)MOBOX_AREA_WIDTH;
	if (c->xcontext->screen_depth >= 8 && (dom(now()) == dom(date)) && inrange) 
        	gr_text_rgb(c->xcontext, x, c->view->topoffset - (pfy/2),
                        c->fonts->lucida14b, buf, CMS_BACKGROUND_PIXEL,
			xv_get(c->panel, WIN_CMS));
	else
        	gr_text(c->xcontext, x, c->view->topoffset - (pfy/2),
                        c->fonts->lucida14b, buf);
}
	
extern void
paint_dayview_hour(c, hr_tick, y)
	Calendar *c;
	Tick hr_tick;	/* lowerbound of the hour, e.g. 7:00 */
	int y;
{
	Range range;
	Abb_Appt *a = NULL, *head = NULL;
	int w = c->view->boxw;
	int h = c->view->boxh;
	int x;
	char *appt_str;
	Lines *lines = NULL, *headlines = NULL;
	int pfy, curr_line, maxlines;
	Xv_Font pf = c->fonts->lucida10b;
	Xv_Font pf2 = c->fonts->lucida10;
	Props *p = (Props*)c->properties;

	/* draw in appointments */
	range.key1 = hr_tick;
        range.key2 = next_nhours(range.key1+1, 1);
        range.next = NULL;
        table_abbrev_lookup_range(c->view->current_calendar, &range, &a);
        head = a;
	
	x = MOBOX_AREA_WIDTH + HRBOX_MARGIN + 6;
	pfy     = xv_get(pf, FONT_DEFAULT_CHAR_HEIGHT);
	maxlines = (h - 6) / pfy;
	curr_line = 0;
	gr_clear_box(c->xcontext, x-2, y+2, w-HRBOX_MARGIN, h-4);
	y += pfy;
	while (a != NULL) {
		if (curr_line < maxlines) {
			headlines = lines = text_to_lines(a->what, 4);
			if (lines != NULL && lines->s != NULL) { 
				appt_str = ckalloc(cm_strlen(lines->s)+18);
				format_line(a->appt_id.tick, lines->s, appt_str, 
					a->duration, a->tag->showtime, 
					p->default_disp_VAL);
				lines = lines->next;
			}
			else {
				appt_str = ckalloc(15);
				format_line(a->appt_id.tick, (char*)NULL, 
					appt_str, a->duration, a->tag->showtime, 
					p->default_disp_VAL);
			}
			appt_str[cm_strlen(appt_str)]=NULL;
			gr_text(c->xcontext, x, y, pf, appt_str);
			y += pfy;
			free(appt_str); appt_str = NULL;
			curr_line++;
			if (curr_line < maxlines && lines != NULL) {
				appt_str = ckalloc(324);
				cm_strcpy(appt_str, "    ");
				while(lines != NULL)
					if (lines->s != NULL) {
						cm_strcat(appt_str, lines->s);
					lines = lines->next;
					if (lines != NULL && lines->s != NULL)
						cm_strcat(appt_str, " - ");
				}
				gr_text(c->xcontext, x, y, pf2, appt_str);
				y += pfy;
				free(appt_str); appt_str = NULL;
				curr_line++;
			}
			destroy_lines(headlines); lines=NULL;
			a = a->next;
		}
		else 
			break;
	}
	destroy_abbrev_appt(head);

}

extern int
morning(hr)
	int hr;
{
	return(hr<12);
}
static void
paint_dayview_appts(c)
	Calendar *c;
{
	int w = c->view->boxw;
	int h = c->view->boxh;
	int begin_time, end_time;
	int x, x2, y, y2, num_hrs, i, last_hr, hr, x_off;
	Xv_Font pf = c->fonts->lucida10b;
	Xv_Font pf2 = c->fonts->lucida10;
	Props *p = (Props*)c->properties;
	Boolean am = true;
	char buf[5], *appt_str;
	Range range;
	int pfy, curr_line, maxlines;
	Lines *lines = NULL, *headlines = NULL;
	Abb_Appt *a = NULL, *head = NULL;

	/* draw horizontal lines */
	begin_time = p->begin_slider_VAL;
	end_time = p->end_slider_VAL;
	num_hrs = end_time - begin_time;
	x = MOBOX_AREA_WIDTH+2;
	x2 = x + w;
	y = c->view->topoffset;
	for (i = 0; i < num_hrs; i++) {
		gr_draw_line(c->xcontext, x, y, x2, y, gr_solid);
		y += h;
	}
	/* draw vertical line */
	y = c->view->topoffset;
	y2 = c->view->winh;
	x += HRBOX_MARGIN;
	gr_draw_line(c->xcontext, x, y, x, y2, gr_solid);

	x = MOBOX_AREA_WIDTH+3;
	y += h/2+4;
	/* draw in hours */
	for (i = begin_time; i < end_time; i++) {
		hr = i;
		if (p->default_disp_VAL == hour12) {
			am = adjust_hour(&hr);
			(void) sprintf(buf, "%d%s", hr, am ? "a" : "p");
		}
		else
			(void) sprintf(buf, "%02d", hr);
		x_off = gr_center(HRBOX_MARGIN, buf, pf); 
		gr_text(c->xcontext, x+x_off, y, pf, buf);
		y += h;
	}

	/* draw in appointments */
	range.key1 = lower_bound(begin_time, c->view->date);
        range.key2 = next_nhours(range.key1, num_hrs+1);
        range.next = NULL;
        table_abbrev_lookup_range(c->view->current_calendar, &range, &a);
        head = a;

	x = MOBOX_AREA_WIDTH + HRBOX_MARGIN + 6;
	pfy     = xv_get(pf, FONT_DEFAULT_CHAR_HEIGHT);
	maxlines = (h - 6) / pfy;
	curr_line = last_hr = 0;
	while (a != NULL) {
		hr = hour(a->appt_id.tick);
		if (hr >= begin_time && hr < end_time) {
			if (last_hr != hr) curr_line = 0;
			y = c->view->topoffset + 2 + pfy;
			if (curr_line < maxlines) {
				y += (curr_line * pfy) + h * (hr - begin_time);
				headlines = lines = text_to_lines(a->what, 4);
				if (lines != NULL && lines->s != NULL) { 
					appt_str = ckalloc(cm_strlen(lines->s)+18);
					format_line(a->appt_id.tick, lines->s, 
						appt_str, a->duration, 
						a->tag->showtime, 
						p->default_disp_VAL);
					lines = lines->next;
				}
				else {
					appt_str = ckalloc(15);
					format_line(a->appt_id.tick, (char*)NULL, 
						appt_str, a->duration, 
						a->tag->showtime, 
						p->default_disp_VAL);
				}
				appt_str[cm_strlen(appt_str)]=NULL;
				gr_text(c->xcontext, x, y, pf, appt_str);
				free(appt_str); appt_str = NULL;
				curr_line++;
				if (curr_line < maxlines && lines != NULL) {
				 	appt_str = ckalloc(324);
					cm_strcpy(appt_str, "    ");
					while (lines != NULL) { 
						if (lines->s != NULL) 
							cm_strcat(appt_str, lines->s);
						lines = lines->next;
						if (lines != NULL && lines->s != NULL)
							cm_strcat(appt_str, " - ");
					}
					y += pfy;
					gr_text(c->xcontext, x, y, pf2, 
						appt_str);
					curr_line++;
					free(appt_str); appt_str = NULL;
				}
				destroy_lines(headlines); lines=NULL;
			}
		}
		a = a->next;
		if (a != NULL) {
			last_hr = hr;
			hr = hour(a->appt_id.tick);
		}
	}
	destroy_abbrev_appt(head);
}

init_mo(c)
	Calendar *c;
{
	Day *day_info = (Day *)c->view->day_info;
	day_info->month1 = previousmonth(c->view->date);
	day_info->month2 = c->view->date;
	day_info->month3 = nextmonth(c->view->date);
}

extern void 
init_dayview(c)
	Calendar *c;
{
        int  tot_rows, wks_1, wks_2, wks_3;
	int w = (int) xv_get(c->canvas, XV_WIDTH);
        int h = (int) xv_get(c->canvas, XV_HEIGHT);
	Day *day_info = (Day *) c->view->day_info;

	(void)cache_dims(c, w, h);

	day_info->day_selected = -1;
	day_info->mobox_width = (int)MOBOX_AREA_WIDTH - 
			2*c->view->outside_margin;
	/* col width of day number in month boxes */
        day_info->col_w = 
		(day_info->mobox_width-INSIDE_MARGIN*2)/7;
	/* width of all of the month boxes */
        day_info->mobox_width = 7 * day_info->col_w + 
			2 * INSIDE_MARGIN;

	wks_1 = numwks(day_info->month1);
	wks_2 = numwks(day_info->month2);
	wks_3 = numwks(day_info->month3); 
	/* total rows in three months */ 
	tot_rows = wks_1 + wks_2 + wks_3 + 3; 

	/* row height of day number in month boxes */
        day_info->row_h = (c->view->winh - 3*c->view->topoffset-c->view->outside_margin) 
			/ tot_rows;

	/* height of 1st month */
        day_info->mobox_height1 = day_info->row_h * 
			(wks_1+1);
	/* height of 2nd month */
        day_info->mobox_height2 = day_info->row_h * 
			(wks_2+1);
	/* height of 2rd month */
        day_info->mobox_height3 = day_info->row_h * 
			(wks_3+1);

	day_info->month1_y = c->view->topoffset;
	day_info->month2_y = 2*c->view->topoffset + 
			day_info->mobox_height1; 
	day_info->month3_y = 3*c->view->topoffset + 
			day_info->mobox_height1 +
			day_info->mobox_height2;
	((Selection*)(c->view->current_selection))->row = 0;
}
extern Tick
monthbox_xytodate(c, x, y)
	Calendar *c;
	int x, y;
{
	char str[5];
	Day *day_info = (Day *)c->view->day_info;
	int pfy   = xv_get(c->fonts->fixed12b, FONT_DEFAULT_CHAR_HEIGHT);
	int col_w = day_info->col_w;
        int row_h = day_info->row_h;
	int row, col, x_off;
	int day_selected, tmpx;

	col = (x-c->view->outside_margin-INSIDE_MARGIN) / col_w;
	if (col < 0) return;
	tmpx = c->view->outside_margin + INSIDE_MARGIN + col * col_w;

	if (y < (day_info->month1_y + 
			day_info->mobox_height1)) {
		row = (y-day_info->month1_y-row_h) / row_h;
        	day_selected = (7 * (row+1)) - fdom(day_info->month1)
				 - (6 - col);
		if (day_selected <= 0 || day_selected >
			 monthlength(day_info->month1)) 
				return;
		day_info->day_selected = day_selected;
		day_info->day_selected_y = 
			day_info->month1_y + (row+1)*row_h; 
              	c->view->olddate = c->view->date;
		c->view->date = next_ndays(first_dom(day_info->month1),
			 day_info->day_selected);
	}
	else if (y < (day_info->month2_y +
                        day_info->mobox_height2)) {
		row = (y-day_info->month2_y-row_h) / row_h;
        	day_selected = (7 * (row+1)) - fdom(day_info->month2)
				 - (6 - col);
		if (day_selected <= 0 || day_selected >
			 monthlength(day_info->month2)) 
				return;
		day_info->day_selected = day_selected;
		day_info->day_selected_y = 
			day_info->month2_y + (row+1)*row_h; 
                c->view->olddate = c->view->date;
		c->view->date = next_ndays(first_dom(day_info->month2),
			 day_info->day_selected);
	}
	else if (y < (day_info->month3_y +
                        day_info->mobox_height3)) {
		row = (y-day_info->month3_y-row_h) / row_h;
        	day_selected = (7 * (row+1)) - fdom(day_info->month3) 
				- (6 - col);
		if (day_selected <= 0 || day_selected > 
				monthlength(day_info->month3)) 
				return;
		day_info->day_selected = day_selected;
		day_info->day_selected_y = 
			day_info->month3_y + (row+1)*row_h; 
              	c->view->olddate = c->view->date;
		c->view->date = next_ndays(first_dom(day_info->month3),
			 day_info->day_selected);
	}
	day_info->day_selected_x = tmpx;
	sprintf(str, "%d", day_info->day_selected);
	x_off = gr_center(col_w, str, c->fonts->lucida14b);
	day_info->day_selected_x2 =
		day_info->day_selected_x+x_off;
	day_info->day_selected_y2 =
		day_info->day_selected_y + pfy;

}
extern void
monthbox_datetoxy(c)
	Calendar *c;
{
	char str[5];
	int week, x_off, dayw, daym, mo;
	Day *day_info = (Day *) c->view->day_info;
	int pfy   = xv_get(c->fonts->fixed12b, FONT_DEFAULT_CHAR_HEIGHT);
	int col_w = day_info->col_w;
	int row_h = day_info->row_h;

	mo = month(c->view->date);
	dayw = dow(c->view->date);
	daym = dom(c->view->date);
	week = wom(c->view->date);
	day_info->day_selected_x = c->view->outside_margin + 
			INSIDE_MARGIN + col_w*dayw;

	if (mo == month(day_info->month1)) 
		day_info->day_selected_y = 
			day_info->month1_y + 
			row_h*week;
	else if (mo == month(day_info->month2))  
		day_info->day_selected_y = 
			day_info->month2_y + 
			row_h*week;
	else if (mo == month(day_info->month3)) 
		day_info->day_selected_y = 
			day_info->month3_y + 
			row_h*week;
	sprintf(str, "%d", daym);
	x_off = gr_center(col_w, str, c->fonts->lucida14b);
	day_info->day_selected_x2 = 
			day_info->day_selected_x+x_off;
	day_info->day_selected_y2 = 
			day_info->day_selected_y + pfy;
	day_info->day_selected = daym;
}
extern Boolean
in_moboxes(c, x, y)
	Calendar *c;
	int x, y;
{
	int margin = c->view->outside_margin;
	int topoff = c->view->topoffset;
	Boolean in_mobox = false;
	Day *day_info = (Day *)c->view->day_info;
	int row_h = day_info->row_h;

	if (x < (MOBOX_AREA_WIDTH-margin-2*INSIDE_MARGIN) && 
	   	x > margin && y > topoff && 
		( (y < (day_info->month3_y+
			day_info->mobox_height3) &&
			y > (day_info->month3_y+row_h)) || 
		  (y < (day_info->month2_y+
                	day_info->mobox_height2) &&
			y > (day_info->month2_y+row_h)) ||
		  (y < (day_info->month1_y+
			day_info->mobox_height1) &&
			y > day_info->month1_y+row_h) ) )
		in_mobox = true;

	return in_mobox;
}
static void
paint_moboxes(c)
        Calendar *c;
{
        char str[3];
        int da_om, m_oy, moy, molength, i, x, y, pfy2, pfy;
	Day *day_info = (Day *)c->view->day_info;
	int col_w = day_info->col_w;
	int row_h = day_info->row_h;
	int mobox_width = day_info->mobox_width, x_off;
	Xv_Font f = c->fonts->lucida12;
	Xv_Font f2 = c->fonts->fixed12b;
	
	monthbox_deselect(c);
        pfy   = xv_get(f2, FONT_DEFAULT_CHAR_HEIGHT);
        pfy2   = xv_get(c->fonts->lucida12b, FONT_DEFAULT_CHAR_HEIGHT);
	da_om = dom(c->view->date);
	m_oy = month(c->view->date);

	y = c->view->topoffset - pfy/2;
	paint_month_header(c, day_info->month1, y, mobox_width);

        /* paint gray box */
	if (c->xcontext->screen_depth < 8)
        	gr_make_gray(c->xcontext, c->view->outside_margin, 
			day_info->month1_y, mobox_width, 
			day_info->mobox_height1, 25);
	else
        	gr_make_grayshade(c->xcontext, c->view->outside_margin, 
			day_info->month1_y, mobox_width, 
			day_info->mobox_height1, LIGHTGREY);
	/* outline the box */
	gr_draw_box(c->xcontext, c->view->outside_margin, 
			day_info->month1_y, mobox_width,
			 day_info->mobox_height1);

	x = c->view->outside_margin + 2*INSIDE_MARGIN+2;
        y = day_info->month1_y + pfy2;
        /* paint day names */
	for (i = 0; i < 7; i++) {
        	gr_text(c->xcontext, x, y, f2, days3[i]);
		x += col_w;
	}
        x = c->view->outside_margin + INSIDE_MARGIN +
		 col_w * fdom(day_info->month1);
        y = day_info->month1_y + row_h + pfy;
	molength = monthlength(day_info->month1); 
	moy = month(day_info->month1);
        for (i = 1; i <= molength; i++) {
                sprintf(str, "%d", i);
		x_off = gr_center(col_w, str, f);
		gr_text(c->xcontext, x+x_off, y, f, str);
		if (m_oy == moy &&  da_om == i) { 
			day_info->day_selected_x = x;
			day_info->day_selected_y = y - pfy;
			day_info->day_selected_x2 = x+x_off;
			day_info->day_selected_y2 = y;
			day_info->day_selected = i;
		}
		x += col_w;
                if (x > (mobox_width + c->view->outside_margin - 
				2*INSIDE_MARGIN)) {
                        y += row_h;
			x = c->view->outside_margin + INSIDE_MARGIN;
                }
        }

	
	y = day_info->month2_y - pfy/2;
	paint_month_header(c, day_info->month2, y, mobox_width);

        /* paint gray box */
	if (c->xcontext->screen_depth < 8)
        	gr_make_gray(c->xcontext, c->view->outside_margin, 
			day_info->month2_y, mobox_width, 
			day_info->mobox_height2, 
			25);
	else
        	gr_make_grayshade(c->xcontext, c->view->outside_margin, 
			day_info->month2_y, mobox_width, 
			day_info->mobox_height2, 
			LIGHTGREY);
	/* outline the box */
	gr_draw_box(c->xcontext, c->view->outside_margin, 
			day_info->month2_y, mobox_width, 
			day_info->mobox_height2);
 
	x = c->view->outside_margin + 2*INSIDE_MARGIN+2;
        y = day_info->month2_y + pfy2;
        /* paint day names */
	for (i = 0; i < 7; i++) {
        	gr_text(c->xcontext, x, y, f2, days3[i]);
		x += col_w;
	}
        
        x = c->view->outside_margin + INSIDE_MARGIN +
		 col_w * fdom(day_info->month2);
        y = day_info->month2_y + row_h + pfy;
	molength = monthlength(day_info->month2); 
	moy = month(day_info->month2);
        for (i = 1; i <= molength; i++) {
                sprintf(str, "%d", i);
		x_off = gr_center(col_w, str, f);
		gr_text(c->xcontext, x+x_off, y, f, str);
		if (moy == m_oy && da_om == i) { 
			day_info->day_selected_x = x;
			day_info->day_selected_y = y - pfy;
			day_info->day_selected_x2 = x+x_off;
			day_info->day_selected_y2 = y;
			day_info->day_selected = i;
		}
		x += col_w;
                if (x > (mobox_width + c->view->outside_margin - 
				2*INSIDE_MARGIN)) {
                        y += row_h;
			x = c->view->outside_margin + INSIDE_MARGIN;
                }
        }

	/* paint third months box */
	y = day_info->month3_y - pfy/2;
	paint_month_header(c, day_info->month3, y, mobox_width);

        /* paint gray box */
	if (c->xcontext->screen_depth < 8)
        	gr_make_gray(c->xcontext, c->view->outside_margin, 
			day_info->month3_y, 
			mobox_width, day_info->mobox_height3, 
			25);
	else
		gr_make_grayshade(c->xcontext, c->view->outside_margin,
                        day_info->month3_y,
                        mobox_width, day_info->mobox_height3,
                        LIGHTGREY);
        /* outline the box */
        gr_draw_box(c->xcontext, c->view->outside_margin, 
			day_info->month3_y, mobox_width, 
			day_info->mobox_height3);

	x = c->view->outside_margin + 2*INSIDE_MARGIN+2;
        y = day_info->month3_y + pfy2;
        /* paint day names */
	for (i = 0; i < 7; i++) {
        	gr_text(c->xcontext, x, y, f2, days3[i]);
		x += col_w;
	}

	/* paint day numbers */
        x = c->view->outside_margin + INSIDE_MARGIN +
		 col_w * fdom(day_info->month3);
	y = day_info->month3_y + row_h + pfy;
	molength = monthlength(day_info->month3); 
	moy = month(day_info->month3);
        for (i = 1; i <= molength; i++) {
                sprintf(str, "%d", i);
		x_off = gr_center(col_w, str, f);
		gr_text(c->xcontext, x+x_off, y, f, str);
		if (moy == m_oy && da_om == i) { 
			day_info->day_selected_x = x;
			day_info->day_selected_y = y - pfy;
			day_info->day_selected_x2 = x+x_off;
			day_info->day_selected_y2 = y;
			day_info->day_selected = i;
		}
		x += col_w;
                if (x > (mobox_width + c->view->outside_margin - 
				2*INSIDE_MARGIN)) {
                        y += row_h;
			x = c->view->outside_margin + INSIDE_MARGIN;
                }
        }
	monthbox_select(c);

}

extern void
paint_dayview(c, repaint)
	Calendar *c;
	Boolean repaint;
{
	Props *p = (Props*)c->properties;
	Selection *sel;

	/* repaint all */
	if (repaint) {
		gr_clear_area(c->xcontext, 0, 0, 
			c->view->winw, c->view->winh);
		/* draw line separating mo. boxes and appts. */
        	gr_draw_line(c->xcontext, (int)MOBOX_AREA_WIDTH+1,
			 0, (int)MOBOX_AREA_WIDTH+1,
                         c->view->winh, gr_solid);
        	gr_draw_line(c->xcontext, (int)MOBOX_AREA_WIDTH+2, 
			 0, (int)MOBOX_AREA_WIDTH+2,
                         c->view->winh, gr_solid);
        	gr_draw_line(c->xcontext, (int)MOBOX_AREA_WIDTH+2, 
			 c->view->topoffset-1, c->view->winw,
                         c->view->topoffset-1,  gr_solid);
        	gr_draw_line(c->xcontext, (int)MOBOX_AREA_WIDTH+2, 
			 c->view->topoffset, c->view->winw,
                         c->view->topoffset, gr_solid);
		paint_moboxes(c);
	}
	/* just repaint schedule area */
	else {
		gr_clear_area(c->xcontext, 
				(int)MOBOX_AREA_WIDTH+4, 0, 
				c->view->winw - (int)MOBOX_AREA_WIDTH+4,
				c->view->winh);
        	gr_draw_line(c->xcontext, (int)MOBOX_AREA_WIDTH+2, 
			 c->view->topoffset, c->view->winw,
                         c->view->topoffset,  gr_solid);
        	gr_draw_line(c->xcontext, (int)MOBOX_AREA_WIDTH+2, 
			 c->view->topoffset+1, c->view->winw,
                         c->view->topoffset+1, gr_solid);
	}
	paint_day_header(c, c->view->date);
	(void)paint_dayview_appts(c);
}
extern void
paint_day(c)
	Calendar *c;
{
        if (c->view->glance==dayGlance) 
		return;
        c->view->glance=dayGlance;

	if ( strcmp("C", (char *)xv_get(calendar->frame, XV_LC_DISPLAY_LANG)) ) {
		xv_set(calendar->items->button8, PANEL_LABEL_STRING, LGET("Yesterday"), NULL);
		xv_set(calendar->items->button9, PANEL_LABEL_STRING, LGET("Today"), NULL);
		xv_set(calendar->items->button10, PANEL_LABEL_STRING, LGET("Tomorrow"), NULL);
	}
	
	init_mo(c);
	(void)init_dayview(c);
	gr_clear_area(c->xcontext, 0, 0, c->view->winw, c->view->winh);
	(void) paint_dayview(c, true); 
	calendar_select(c, hourSelect, (caddr_t)NULL);
}
	
/* ARGSUSED */
extern Notify_value
day_button (m, mi)
	Menu m;
	Menu_item mi;
{
	paint_day(xv_get(m, MENU_CLIENT_DATA));

	return NOTIFY_DONE;
}

extern void
print_day(c)
    Calendar *c;
{
	FILE	*fp;
	int	n, i, timeslots; 
	Tick	lo_hour, hi_hour;
	char	buf[100];
	Props     *props   = (Props *)c->properties;
	Props *p = (Props *)c->properties;
	int       daybegin = props->begin_slider_VAL;
	int       dayend   = props->end_slider_VAL;
	Tick      tick      = c->view->date;
 
	if ((fp=ps_open_file()) == NULL)
		return;
	 
	ps_init_printer(fp, PORTRAIT);
	 
	n = atoi(p->repeatVAL);
	if (n <= 0) n = 1;

	for (; n > 0; n--) {
		ps_init_day(fp);

		/*
		 * Need to find the max number of timeslots which will be shown
		 * in one column, for later calculation of box height.
	 	 */  
		if ((!morning(daybegin)) || dayend <= 12) 
			timeslots = dayend - daybegin;
		else
			timeslots = ((12-daybegin) > (dayend-12)) ?
			     (12-daybegin) : (dayend-12);
	 
		format_date(tick, p->ordering_VAL, buf, 1);
		ps_print_header(fp, buf);        /* print date at top */
		ps_day_header(fp, timeslots);    /* print morning/afternoon boxes */
	 
		for (i=daybegin; i < dayend; i++) {
			ps_day_timeslots (fp, i);    /* print hourly boxes */
			lo_hour = lower_bound(i, tick);
			hi_hour = next_nhours(lo_hour+1, 1);
			ps_print_appts (fp, lo_hour, hi_hour, dayGlance);
		}
 
		ps_finish_printer(fp);	/* print page and set for next one */
		tick = nextday(tick); 
	}
	if (fp)
		(void) fclose(fp);
	ps_print_file();
}

/* ARGSUSED */
extern Notify_value
ps_day_button (m, mi)
    Menu m;
    Menu_item mi;
{
    	Calendar *c = (Calendar *)xv_get (m, MENU_CLIENT_DATA, 0);

    	print_day(c);

	return NOTIFY_DONE;
}
static int
day_xytoclock(c, x, y, t)
	Calendar *c;
	int x, y;
	Tick t;
{
	int daybegin, hr, val;
	char buf[10];
	struct tm tm;
	Props *p;

	p	= (Props *)c->properties;
        daybegin= p->begin_slider_VAL; 
	tm	= *localtime(&t);

	hr = (x == 1) ? (12 + y) : (y + daybegin);

	(void)sprintf(buf, "%d/%d/%d", tm.tm_mon+1, tm.tm_mday, tm.tm_year+1900);
	val	=cm_getdate(buf, NULL);
	val	= val+(hr*(int)hrsec);
	adjust_dst(t, val);
	return(val);
}

extern int
day_event(c, event)
    Calendar *c;
    Event *event;
{
	static int lastcol, lastrow;
        static Event lastevent;
	struct pr_pos xy;
        int x, y, j;
        int boxw, boxh, margin, id;
        Tick date = c->view->date;
	Boolean in_mbox = false; /* in month boxes ? */
	Editor *e = (Editor*)c->editor;
	Day *day_info = (Day *)c->view->day_info;

        boxw    = c->view->boxw;
        boxh    = c->view->boxh;
        margin  = c->view->outside_margin;
        x	= event_x(event);
        y	= event_y(event);
        id      = event_id(event);


	/* boundary conditions */
	if ((!(in_mbox = in_moboxes(c, x, y)) && x < MOBOX_AREA_WIDTH+2) ||
		(x > MOBOX_AREA_WIDTH+2 && y < c->view->topoffset)) {
		lastcol=0; lastrow=0;
		return;
	}
	if (in_mbox) {
        	xy.x = (x - margin)/ day_info->col_w;
        	xy.y = (x - c->view->topoffset)/ day_info->row_h;
	}
	else {
		xy.x	= boxw;
		xy.y	= (y - c->view->topoffset)/boxh;
	}

        switch(id) {
        case LOC_DRAG:
		if (!in_mbox) {
                	if (xy.x !=lastcol || xy.y !=lastrow) {
				calendar_deselect(c);
                        	j = day_xytoclock(c, xy.x, xy.y, date);
                        	if (j >= 0) {
                                        c->view->olddate = c->view->date;
					c->view->date = j;
                                	calendar_select(c, hourSelect, (caddr_t)&xy);
                       		}
				lastcol=xy.x;
                        	lastrow=xy.y;
                	}
		}
                break;
        case MS_LEFT:
                if (event_is_down(event)) {
			if (ds_is_double_click(&lastevent, event)) {
				if (lastcol == xy.x && lastrow == xy.y) 
					new_appointment(c);
				if (in_mbox) {
					monthbox_deselect(c);
					monthbox_xytodate(c, x, y);
					monthbox_select(c);
				}
				else {
					j = day_xytoclock(c, xy.x, xy.y, date);
					set_editor_time((Props*)c->properties,
						 hour(j), e);
				}
			}
			else {
				if (in_mbox) {
					monthbox_deselect(c);
					monthbox_xytodate(c, x, y);	
        				paint_dayview(c, false);
                			calendar_select(c, hourSelect,
							(caddr_t)NULL);
					monthbox_select(c);
					reset_editor(c);
				}
				else {
					calendar_deselect(c);
					j = day_xytoclock(c, xy.x, xy.y, date);
					if (j >= 0) {
						c->view->olddate = c->view->date;
                                       		c->view->date = j;
                                       		calendar_select(c, hourSelect, (caddr_t)&xy);
						reset_editor(c);
						set_editor_time((Props*)c->properties, hour(j), e);
				
					}
				}
			}
			lastcol=xy.x;
			lastrow=xy.y;
                }
                break;
	default:
        break;
        };              /* switch */
	lastevent = *event;
 
}

