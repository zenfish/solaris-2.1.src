#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <xview/xview.h>
#include <xview/panel.h>

/*
 * Returns TRUE if the given xview event is a double click
 * event.
 * The time and drag thresholds are initialized to the values
 * specified in the .Xdefaults file.
 */
int
#ifdef __STDC__
doubleclick(Event *event)
#else
doubleclick(event)
	Event	*event;
#endif
{
	int			ret_value = FALSE;
	struct	timeval		current_select_time;

	static	short		first_time = TRUE;
	static	int		time_threshold;
	static	int		drag_threshold;
	static	struct timeval 	last_select_time;
	static 	Rect		last_area;
	static struct timeval	last_doubleclick_time;

	if (event_action(event) != ACTION_SELECT || !event_is_down(event))
		return FALSE;

	/*
	 * Init the thresholds the first time this is called.
	 */
	if( first_time )
	{
		time_threshold =
			defaults_get_integer("openwindows.multiclicktimeout",
					     "OpenWindows.MultiClickTimeout",
					     4);

		/*
		 * Convert for timeval.tv_usec.
		 */
		time_threshold *= 100000;
				
		drag_threshold = 
			defaults_get_integer("openwindows.dragthreshold",
					     "OpenWindows.DragThreshold", 5);

		first_time	= FALSE;
	}
	
	current_select_time = event_time(event);

	/* 
	 * Make sure we have not moved too far in between clicks.
	 */
	if (rect_includespoint(&last_area, event_x(event), event_y(event)))
		{
		if (current_select_time.tv_sec == last_select_time.tv_sec)
			{
			/* Check if micro seconds are in range */
			if ((current_select_time.tv_usec -
			     last_select_time.tv_usec) < time_threshold)
				ret_value = TRUE;
			}
		else if (current_select_time.tv_sec ==
			 (last_select_time.tv_sec + 1))
			{
			/* Check for rollover condition. */
			if ((1000000 - last_select_time.tv_usec +
			     current_select_time.tv_usec) < time_threshold)
				ret_value = TRUE;
			}
		}
	/*
	 * Ignore this one if it is within the threshold of the last
	 * double click time - this treats triple clicks the same as
	 * double clicks by ignoring the third click.
	 */
	if (ret_value)
		{
		if (current_select_time.tv_sec == last_doubleclick_time.tv_sec)
			{
			/* Check if micro seconds are in range */
			if ((current_select_time.tv_usec -
			     last_doubleclick_time.tv_usec) < time_threshold)
				ret_value = FALSE;
			}
		else if (current_select_time.tv_sec ==
			 (last_doubleclick_time.tv_sec + 1))
			{
			/* Check for rollover condition. */
			if ((1000000 - last_doubleclick_time.tv_usec +
			     current_select_time.tv_usec) < time_threshold)
				ret_value = FALSE;
			}
		}
	if (ret_value)
		last_doubleclick_time = current_select_time;
	last_select_time = current_select_time;
	last_area.r_left = event_x(event) - drag_threshold;
	last_area.r_top  = event_y(event) - drag_threshold;
	last_area.r_width = last_area.r_height = 2 * drag_threshold;

	return ret_value;
}
