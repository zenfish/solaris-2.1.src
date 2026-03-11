/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_ATOOL_PANEL_IMPL_H
#define	_MULTIMEDIA_ATOOL_PANEL_IMPL_H

#ident	"@(#)atool_panel_impl.h	1.50	92/09/04 SMI"

#define AudPanel_List(p)		p->lp
#define AudPanel_Pts(p)			p->dp

#include <sys/param.h>
#include <netdb.h>		/* XXX - SVR4 for MAXHOSTNAMELEN */
#include <xview/xview.h>	/* for XView types, etc. */

#include "atool_types.h"
#include "atool_panel.h"
#include "agc.h"

/* XXX - device naming has to be fleshed out */
#define ATOOL_AUDIO_DEV		"/dev/audio"
#define ATOOL_AUDIO_CTLDEV	"/dev/audioctl"

/* default temp dir */
#define DEF_TEMP_DIR		"/tmp"

/* these are for placing the reset buttons (this will go away) */
#define RB_CONTROL	0	/* in the control area */
#define RB_TOP		1	/* on the top panel */
#define RB_NONE		2	/* no reset button */

/* some default settings for config options */
#define DEF_AUTO_PLAY_SELECT		FALSE
#define DEF_AUTO_PLAY_LOAD		TRUE
#define DEF_HASHON			TRUE
#define DEF_GRAPH_SCALE			30.0
#define DEF_RESET_BUTTON		RB_CONTROL

#define NORMAL_SPEED			1.0
#define FASTFWD_SPEED			2.0
#define FASTREV_SPEED			- 2.0

/* call backs from sub panels, and sub canvas (living in atool.c) */
int	load_proc(ptr_t fdp);
int	save_proc(ptr_t fdp);
int	import_proc(ptr_t fdp);
int	filt_proc (ptr_t fdp);
int	insert_proc(ptr_t spd);
int	select_proc(ptr_t spd);
int	cursor_proc(ptr_t spd);
int	cursor_label_proc();

/* call backs for config sub panel (some of this may dissappear) */
void 	set_autoplay_load_proc(ptr_t cdp, int val);
void 	set_autoplay_sel_proc(ptr_t cdp, int val);
void 	set_reset_proc(ptr_t cdp, int val);
void 	set_confirm_proc(ptr_t cdp, int val);
void 	set_silence_proc(ptr_t cdp, int val);
void 	set_threshold_proc(ptr_t cdp, double min_silence, double min_sound,
			   double thresh_scale, double noise_ratio );
void 	set_tempdir_proc(ptr_t cdp, char *dir);
void	config_apply_proc(ptr_t cdp);

/* state of audio tool */
typedef enum {
	Unloaded,		/* tool does not have a file loaded */
	Stopped,		/* file is loaded but not active */
	Playing,		/* file is being played */
	Recording		/* file is being recorded */
} Atool_state;

struct atool_subpanel_data {
	ptr_t 		device;		/* audio device panel handle */
	ptr_t		segment;	/* segment display, UNUSED */
	ptr_t		playctl;	/* play gain panel handle */
	ptr_t		reclevel;	/* record gain panel handle */
	ptr_t		file;		/* file panel handle */
	ptr_t		config;		/* tool props */
};

struct atool_panel_data {
	/* window handles */
	ptr_t				panel;	/* handle of main panel */
	ptr_t				owner;	/* owner of main panel */
	struct atool_subpanel_data	subp;	/* handle to sub panels */

	/* button images */
	ptr_t		play_button_image;
	ptr_t		stop_play_button_image;
	ptr_t		record_button_image;
	ptr_t		stop_record_button_image;

	/* interesting menu handles */
	ptr_t		edit_menu;
	ptr_t		file_menu;

	/* layout state info */
	int		frame_height;
	int		frame_width;
	int		lower_panel_width;
	int		lower_panel_y;
	int		right_panel_x;

	/* general info */
	char		cpath[MAXPATHLEN];	/* current path */
	char		cfile[MAXPATHLEN];	/* file name */
	char            *recpath;    		/* temp record file name */
	int		modified;		/* file was modified */

	/* for DnD/ToolTalk */
	char		link_app[MAXPATHLEN];	/* name of link app */
	int		compose;		/* in compose mode? */

	/* Audio handles */
	Audio_Object	shelf;			/* selection shelf data */
	Undolist	lp;			/* Audio edit list */
	AudioDetectPts	*dp;			/* silent ranges */
	Audio_hdr	rec_hdr;		/* file header for recording */
	int		ctldev;			/* fd of /dev/audioctl */

	/* selection parameters */
	double          insert;                 /* start of play or record */
	double		start;			/* offset to start in secs */
	double		end;			/* offset to end in secs */
	int		adjust_end;		/* adjusting end of selection */

	/* state */
	Atool_state	tstate;			/* current state */
	Atool_state	laststate; 		/* last state */
	int		Async;			/* number of SIGIOs blocked */
	int		Save_sigmask;		/* saved signal mask */
	int		pointer_cleared;	/* pointer image cleared */
	int		empty;			/* stopped but no data */
	int		tt_started;		/* stared by tooltalk */
	int		Autoplay_load;		/* play loaded files */
	int		Autoplay_select;	/* play after a selection */
	int		Detect_silence;		/* silence detection? */
	int		Confirm_clear;		/* conirm before clear? */

	/* XXX - should really save proto audiohdr, or at least encoding */
	int		Save_compressed;	/* save as compressed? */
	double		Play_speed;		/* audio rate 1 = normal */

};


/* Define private interfaces */
extern ptr_t	AudPanel_INIT(ptr_t owner, ptr_t ap, int *argcp, char **argv);
extern void	AudPanel_SETLABEL(ptr_t sp, char *str);
extern void	AudPanel_SHOW(ptr_t sp);
extern void	AudPanel_UNSHOW(ptr_t sp);

extern void	AudPanel_SETFILEMENU(ptr_t sp, int can_save, int can_saveas,
				     int can_load);
extern void	AudPanel_SETEDITMENU(ptr_t sp, int hassel, int can_paste, 
				     int can_undo, int can_redo);

extern void	AudPanel_CREATE_DONE_BUTTON(ptr_t sp, char *file_type);
extern void	AudPanel_DESTROY_DONE_BUTTON(ptr_t sp);
extern void	AudPanel_RESET_DONE_BUTTON(ptr_t sp);
extern void	AudPanel_INACTIVE_DONE_BUTTON(ptr_t sp);

extern int	AudPanel_ISICON(ptr_t sp);

void		RevButton_held(void*);
void		FwdButton_held(void*);
void		RevButton_letgo(void*);
void		FwdButton_letgo(void*);


extern	void	AudPanel_CURSORLABEL(ptr_t sp, char *str);
extern	void	AudPanel_CURSORTIME(ptr_t sp, char *time_str);

/* more of the same */
extern ptr_t	AudPanel_FilePanel_hndl(ptr_t atd);
extern ptr_t	AudPanel_DataInfoPanel_hndl(ptr_t atd);
extern ptr_t	AudPanel_PropsPanel_hndl(ptr_t atd);
extern ptr_t	AudPanel_ConfigPanel_hndl(ptr_t atd);
extern int	AudPanel_Cleanup(ptr_t atd, int cflag);
extern void	AudPanel_Changestate(ptr_t atd);

/* editing functions */
extern void AudPanel_Undo(ptr_t atd);
extern void AudPanel_Undoall(ptr_t atd);
extern void AudPanel_Redo(ptr_t atd);
extern void AudPanel_Redoall(ptr_t atd);
extern void AudPanel_Copy(ptr_t atd);
extern void AudPanel_Deletesilentends(ptr_t atd);
extern void AudPanel_Deleteallsilence(ptr_t atd);
extern void AudPanel_Deleteunselected(ptr_t atd);
extern void AudPanel_Finishsaveback(ptr_t atd, int cflag);
extern void AudPanel_Cut(ptr_t atd);
extern void AudPanel_Paste(ptr_t atd);
extern void AudPanel_Again(ptr_t atd);
extern void AudPanel_Clearselect(ptr_t atd);

extern struct atool_panel_data *AudPanel_KEYDATA(ptr_t obj);
extern void			AudPanel_Namestripe(struct atool_panel_data *ap);

extern int		audio_play(ptr_t atd, double pos, double speed);

extern char *Progname;		/* the only global var? :-) */

extern int atool_isaudiofile(char *path);

#endif /* !_MULTIMEDIA_ATOOL_PANEL_IMPL_H */


