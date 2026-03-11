#ident  "@(#)xv_display.c 1.1 92/06/22"

#include "ui.h"
#include "swmtool.h"

/*
 * Called when the user applies their display changes;
 * we save each value for use during "reset" and re-display
 * the software using the new parameters.
 */
void
#ifdef __STDC__
SetDisplayModes(void)
#else
SetDisplayModes()
#endif
{
	BaseMenu_DispWin_objects *ip = BaseMenu_DispWin;
	Config	config;

	config_get(&config);
	
	config.gui_mode.value = (int)xv_get(ip->DispIconic, PANEL_VALUE);
	config.namelen.value = (int)xv_get(ip->DispName, PANEL_VALUE);
	config.ncols.value = (int)xv_get(ip->DispCols, PANEL_VALUE);
	config.notice.value = (int)xv_get(ip->DispNotice, PANEL_VALUE);

	config_set(&config);

	ResetModules();
	DisplayModules();
}

/*
 * Called when user presses "reset"; reset values from last "apply".
 */
void
#ifdef __STDC__
ResetDisplayModes(void)
#else
ResetDisplayModes()
#endif
{
	BaseMenu_DispWin_objects *ip = BaseMenu_DispWin;
	Config	config;

	config_get(&config);
	
	xv_set(ip->DispIconic, PANEL_VALUE, config.gui_mode.value, NULL);
	xv_set(ip->DispName, PANEL_VALUE, config.namelen.value, NULL);
	xv_set(ip->DispCols, PANEL_VALUE, config.ncols.value, NULL);
	xv_set(ip->DispNotice, PANEL_VALUE, config.notice.value, NULL);

	if (show_notice && xv_get(ip->DispNotice, PANEL_VALUE) == 1)
		show_notice = 0;
}
