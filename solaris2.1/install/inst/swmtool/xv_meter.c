#ident  "@(#)xv_meter.c 1.2 92/07/09"

#include "defs.h"
#include <xview/xview.h>
#include <xview/panel.h>
#include <group.h>
#include "swmtool.h"

typedef struct fs_meter {
	Panel_item	gauge;
	Panel_item	used;
	Panel_item	free;
} Fs_meter;

void
UpdateMeter(show)
	int	show;
{
	FSlist	*space_meter;
	static Fs_meter *fsitems;
	static int init;
	static int ok_last_time = 1;
	int ok_this_time;
	register int i;
	
	if (!init) {
		space_meter = update_fs_list();
		fsitems = (Fs_meter *)xmalloc(FS_MAX * sizeof (Fs_meter));

		fsitems[FS_ROOT].gauge = Meter_MeterWin->RootGauge;
		fsitems[FS_ROOT].used = Meter_MeterWin->RootUsed;
		fsitems[FS_ROOT].free = Meter_MeterWin->RootFree;

		fsitems[FS_USR].gauge = Meter_MeterWin->UsrGauge;
		fsitems[FS_USR].used = Meter_MeterWin->UsrUsed;
		fsitems[FS_USR].free = Meter_MeterWin->UsrFree;

		fsitems[FS_OPT].gauge = Meter_MeterWin->OptGauge;
		fsitems[FS_OPT].used = Meter_MeterWin->OptUsed;
		fsitems[FS_OPT].free = Meter_MeterWin->OptFree;

		fsitems[FS_VAR].gauge = Meter_MeterWin->VarGauge;
		fsitems[FS_VAR].used = Meter_MeterWin->VarUsed;
		fsitems[FS_VAR].free = Meter_MeterWin->VarFree;

		fsitems[FS_EXPORT].gauge = Meter_MeterWin->ExpGauge;
		fsitems[FS_EXPORT].used = Meter_MeterWin->ExpUsed;
		fsitems[FS_EXPORT].free = Meter_MeterWin->ExpFree;

		fsitems[FS_USROWN].gauge = Meter_MeterWin->OwnGauge;
		fsitems[FS_USROWN].used = Meter_MeterWin->OwnUsed;
		fsitems[FS_USROWN].free = Meter_MeterWin->OwnFree;

		for (i = 0; i < FS_MAX; i++) {
			xv_set(fsitems[i].gauge,
			    PANEL_LABEL_STRING, space_meter[i].fs_name, NULL);
		}
		xv_set(Meter_MeterWin->AllSpace,
			GROUP_COLUMN_ALIGNMENT,	GROUP_LABELS, NULL);
		init++;
	}

	/*
	 * Initialize contents of meter
	 */
	space_meter = update_space_usage(thishost, get_mode());
	ok_this_time = 1;
	for (i = 0; i < FS_MAX; i++) {
		if (space_meter[i].fs_index == FS_MNTP) {
			FSlist	*sp = &space_meter[i];
			char	usedstr[20];
			char	freestr[20];
			long	pct;
			/*
			 * real mount point
			 */
			pct = 100 - ((100 * sp->fs_free) / sp->fs_size);
			(void) sprintf(usedstr, "%6.2f",
				((float)sp->fs_used) / 1024);
			(void) sprintf(freestr, "%6.2f", 
				((float)sp->fs_free) / 1024);
			xv_set(fsitems[i].gauge,
				PANEL_INACTIVE, FALSE,
				PANEL_VALUE,	pct,
				NULL);
			xv_set(fsitems[i].used,
				PANEL_INACTIVE, FALSE,
				PANEL_VALUE,	usedstr,
				NULL);
			xv_set(fsitems[i].free,
				PANEL_INACTIVE, FALSE,
				PANEL_VALUE,	freestr,
				NULL);
			if (sp->fs_free < 0)
				ok_this_time = 0;
		} else {
			/*
			 * theoretical mount point, part
			 * of another file system.
			 */
			xv_set(fsitems[i].gauge,
				PANEL_INACTIVE, TRUE,
				PANEL_VALUE,	0,
				NULL);
			xv_set(fsitems[i].used,
				PANEL_INACTIVE, TRUE,
				PANEL_VALUE,	"000.00",
				NULL);
			xv_set(fsitems[i].free,
				PANEL_INACTIVE, TRUE,
				PANEL_VALUE,	"000.00",
				NULL);
                }

	}
	/*
	 * Display the meter if requested, or if the
	 * user just selected software that ran a file
	 * system out of space.  Once the user dismisses
	 * the meter, we don't redisplay it until we
	 * encounter another space to no space transition
	 * or until explicitly requested.
	 */
	if (show || (!ok_this_time && ok_last_time))
		xv_set(Meter_MeterWin->MeterWin,
			FRAME_CMD_PUSHPIN_IN,	TRUE,
			XV_SHOW,		TRUE,
			NULL);
	ok_last_time = ok_this_time;
}
