/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)atool.c	1.104	91/12/13 SMI"

#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>		/* XXX - SVR4 for R_OK/W_OK */
#include <sys/signal.h>		/* XXX - SVR4 (how'd we get by w/o this?!) */
#include <sys/types.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <stropts.h>
#include <string.h>
#include <math.h>

#include <multimedia/libaudio.h>
#include <multimedia/AudioDetect.h>

#include "loadsave/loadsave_panel.h"
#include "segment/segment_canvas.h"
#include "config/config_panel.h"

#include "atool_types.h"
#include "atool_panel_impl.h"
#include "atool_panel.h"
#include "atool_i18n.h"
#include "atool_debug.h"

#if !defined(OWV2)
/* put the DeskSet release name in the Namestripe */
extern char *ds_relname();
#endif

/* these are formats for sprintf's that are called frequently. need to
 * do dgettext() once and store results here because dgettext calls
 * are EXPENSIVE!.
 */
static char *len_fmt1 = NULL;
static char *len_fmt2 = NULL;

/* save the program name ... */
char *Progname;

#ifdef MAIN
main(int argc, char **argv)
{
	ptr_t		pdata;	/* panel data */
	char		*Prog;	/* name of program */

	Prog = argv[0];

	/* Initialize the panel */
	if ((pdata = AudPanel_Init(NULL, NULL)) == NULL)
		fprintf(stderr, MGET("%s: could not create audio panel\n"), 
		Prog);

	AudPanel_Show(pdata);

	/* Turn control over to XView. */
	xv_main_loop(AudPanel_Gethandle(pdata));

	fflush(stderr);
	exit(0);
}
#endif

/*
 * Create a Audio Data Panel
 */
ptr_t
AudPanel_Init(ptr_t owner, int *argcp, char **argv)
{
	struct atool_panel_data		*ap;
	int				i;	/* loop index */
	int				pflag;	/* play loaded file(s)? */
	register char 			**args;	/* scan ahead of argv */
	int				nargs;
	static char 			*envstr = "TMPDIR=";

	/* Init the status panel window */
	if ((ap = (struct atool_panel_data *)calloc(1, sizeof (*ap))) == NULL)
		return (NULL);


	/* override user's TMPDIR setting so tempnam will work properly */
	putenv(envstr);

	/* save a ptr of the basename of argv[0] */
	if ((Progname = strrchr(argv[0], '/')) == NULL)
		Progname = argv[0];
	else
		Progname++;

	ap->panel = AudPanel_INIT(owner, (ptr_t)ap, argcp, argv);

	/* init the format strings ... */
	len_fmt1 = strdup(MGET("Length: %6s [%6s]"));
	len_fmt2 = strdup(MGET("Length: %6s             "));

	ap->owner = owner;
	ap->shelf = NULL;
	ap->modified = FALSE;
	ap->cfile[0] = NULL;

	ap->link_app[0] = NULL;
	ap->compose = FALSE;

	/* something went wrong */
	if (ap->panel == NULL) {
		(void) free((ptr_t)ap);
		return (NULL);
	}

	/* initialize audio list pointer */
	list_init(&(ap->lp));

	/* init temp record file name, for now XXX */
	ap->recpath = NULL;

	/* XXX - set audio header API should support header initialization */
	ap->rec_hdr.sample_rate = 8000;
	ap->rec_hdr.samples_per_unit = 1;
	ap->rec_hdr.bytes_per_unit = 1;
	ap->rec_hdr.channels = 1;
	ap->rec_hdr.encoding = AUDIO_ENCODING_ULAW;

	/* init state variable */
	ap->pointer_cleared = FALSE;

	ConfigPanel_SetDefaults(AudPanel_ConfigPanel_hndl(ap));

	/* XXX - set defaults for things that are NOT customizable */
	SegCanvas_SETINCREMENTTIME(ap->subp.segment, 1.0);
	SegCanvas_Hashon(ap->subp.segment, 1);

	/* set tool state */
	ap->tstate = Unloaded;
	ap->Play_speed = NORMAL_SPEED;
	ap->insert = 0.0;
	ap->start = 0.0;
	ap->end = 0.0;

	/* set state (labels and such) */
	AudPanel_Changestate(ap);

	/* open the audio control device to enable SIGPOLLs */
	ap->ctldev = open(ATOOL_AUDIO_CTLDEV, O_RDWR, 0);
	ioctl(ap->ctldev, I_SETSIG, S_MSG);

	/* scan for any remaining non-toolkit related arg's */
	for(args=argv, nargs=*argcp; nargs && args && *args; nargs--) {
		if (!strcmp(*args, "-p")) {
			pflag = TRUE;
			scrunch_args(argcp, argv, args, 1);
		} else {
			args++;
		}
	}

	if (*argcp == 2) {
		/* load a single file */
		AudPanel_Loadfile(ap, argv[1], pflag);
	} else {
		/* insert multiple files, creating a new file with no name */
		for (i = 1; i < *argcp; i++) {
			/* insert audio files listed */
			AudPanel_Insertfile(ap, argv[i]);

			/* set insert position to end of file */
			ap->insert = list_getlength(ap->lp);
		}
		if (pflag) {
			AudPanel_Play(ap);
		}
	}
	return ((ptr_t) ap);
}

/* Return the File Panel window handle */
ptr_t
AudPanel_FilePanel_hndl(ptr_t atd)
{
	struct atool_panel_data		*ap;

	ap = (struct atool_panel_data *)atd;
	return (ap->subp.file);
}

/* Return the Audio Tool Config Panel window handle */
ptr_t
AudPanel_ConfigPanel_hndl(ptr_t atd)
{
	struct atool_panel_data		*ap;

	ap = (struct atool_panel_data *)atd;
	return (ap->subp.config);
}


/* Return the Audio Data Panel window handle */
ptr_t
AudPanel_Gethandle(ptr_t atd)
{
	struct atool_panel_data		*ap;

	ap = (struct atool_panel_data *)atd;
	return ((ptr_t)ap->panel);
}

/* Return the owner of the Audio Data Panel */
ptr_t
AudPanel_Getowner(ptr_t atd)
{
	struct atool_panel_data		*ap;

	ap = (struct atool_panel_data *)atd;
	return ((ptr_t)ap->owner);
}

/* Pop up the Audio Data Panel */
void
AudPanel_Show(ptr_t atd)
{
	struct atool_panel_data		*ap;

	ap = (struct atool_panel_data *)atd;

	/* Make sure the panel info is current */
	AudPanel_SHOW(ap->panel);
}

/* Dismiss the Audio Data Panel */
void
AudPanel_Unshow(ptr_t atd)
{
	struct atool_panel_data		*ap;

	ap = (struct atool_panel_data *)atd;

	/* hide any panels that are up */
	/* XXX - workaround for XView bugid: 1066111 */
	PlayctlPanel_Unshow(ap->subp.playctl);
	ConfigPanel_Unshow(ap->subp.config);
	FilePanel_Unshow(ap->subp.file);
	ReclevelPanel_Unshow(ap->subp.reclevel);

	AudPanel_UNSHOW(ap->panel);
}

/* Dismiss the Audio Data Panel - clear the data first. */
void
AudPanel_Hide(ptr_t atd)
{
	struct atool_panel_data		*ap;

	ap = (struct atool_panel_data *)atd;

	/* force unload -- even if in compose mode */
	AudPanel_Unloadfile(ap, TRUE);
	AudPanel_Unshow(ap);
}

/* really quit audiotool. if running tooltalk, just hide for a while. */
void
AudPanel_Quit(ptr_t atd)
{
	struct atool_panel_data		*ap;

	ap = (struct atool_panel_data *)atd;

	/* force a real quit */
	ap->tt_started = FALSE;
	xv_destroy_safe((Xv_opaque)ap->panel);
}

/* Set Busy Status on Audio Data Panel (frame) */
void
AudPanel_Busy(ptr_t atd)
{
	struct atool_panel_data		*ap;

	ap = (struct atool_panel_data *)atd;
	AudPanel_BUSY(ap->panel);
}

/* Set Un-Busy Status on Audio Data Panel (frame) */
void
AudPanel_Unbusy(ptr_t atd)
{
	struct atool_panel_data		*ap;

	ap = (struct atool_panel_data *)atd;
	AudPanel_UNBUSY(ap->panel);
}

/* Ring bell to indicate an error occurred */
void
AudPanel_Errorbell(ptr_t atd)
{
	struct atool_panel_data		*ap;

	ap = (struct atool_panel_data *)atd;
	AudPanel_ERRORBELL(ap->panel);
}

/* Show audiotool message (for state changes and errors) */
void
AudPanel_Errormessage(ptr_t atd, char *msg)
{
	struct atool_panel_data		*ap;

	ap = (struct atool_panel_data *)atd;
	AudPanel_SETLEFTFOOTER(ap->panel, msg);
	AudPanel_Errorbell(ap);
}

/* Show audiotool message (for state changes and errors) */
void
AudPanel_Message(ptr_t atd, char *msg)
{
	struct atool_panel_data		*ap;

	ap = (struct atool_panel_data *)atd;
	AudPanel_SETLEFTFOOTER(ap->panel, msg);
}

/* Show audiotool message (for state changes and errors) */
int
AudPanel_Isicon(ptr_t atd)
{
	struct atool_panel_data		*ap;

	ap = (struct atool_panel_data *)atd;

	return (AudPanel_ISICON(ap->panel));
}

/*
 * Display size current file & selection. Calls AudPanel_Sizemsg with
 * current values....
 */
void
AudPanel_Displaysize(ptr_t atd)
{
	struct atool_panel_data		*ap;
	char				str[100];
	char				ftime[40], stime[40];

	ap = (struct atool_panel_data *)atd;

	if ((ap->tstate == Unloaded) || ap->empty) {
		AudPanel_Sizemsg(ap, 0.0, 0.0);
	} else if (SegCanvas_Selection(ap->subp.segment)) {
		AudPanel_Sizemsg(ap, list_getlength(ap->lp),
				 (ap->end - ap->start));
	} else {
		AudPanel_Sizemsg(ap, list_getlength(ap->lp), 0.0);
	}
}


/* Display size of file and selection in the right footer */
void
AudPanel_Sizemsg(ptr_t atd, double flength, double slength)
{
	struct atool_panel_data		*ap;
	char				str[100];
	char				ftime[40], stime[40];

	ap = (struct atool_panel_data *)atd;

	/*
	 * if file size is 0, or no file loaded, clear the msg
	 */
	if ((flength == 0.0) || (ap->tstate == Unloaded) 
	    || (ap->empty && (ap->tstate != Recording))) {
		AudPanel_SETRIGHTFOOTER(ap->panel,"");
	} else {
		if (slength > 0.0) {
			sprintf(str, len_fmt1,
				audio_secs_to_str(flength, ftime, 1),
				audio_secs_to_str(slength, stime, 1));
		} else {
			/* a lousy guess at how many spaces to pad ... */
			sprintf(str, len_fmt2,
				audio_secs_to_str(flength, ftime, 1));
		}
		AudPanel_SETRIGHTFOOTER(ap->panel, str);
	}
}

/* Display current file name in the frame label, with the modified flag */
void
AudPanel_Namestripe(struct atool_panel_data *ap)
{
	char			msg[MAXPATHLEN];

	/* the rest of the info */
	if ( (*ap->cfile == NULL) && (ap->tstate == Unloaded) ){
		(void) sprintf(msg, "%s %s",
		       MGET("AudioTool"),
#ifdef OWV2
		       "V2"	/* no ds_relname() in V2 ... */
#else
		       ds_relname()       
#endif
		       );
	} else {
		(void) sprintf(msg, "%s %s - %s%s%s%s",
		       MGET("AudioTool"),
#ifdef OWV2
		       "V2",	/* no ds_relname() in V2 ... */
#else
		       ds_relname(),       
#endif
			       *ap->cfile ? ap->cfile : MGET("Untitled"),
			       ap->link_app[0] ? 
			           MGET(" From ") : "",
			       ap->link_app[0] ? ap->link_app : "",
			       ap->modified ? 
			       MGET(" [Modified]") : "");
	}
	AudPanel_SETLABEL(ap->panel, msg);

	AudPanel_SETICONLABEL(ap->panel, 
			      *ap->cfile ? 
			         ap->cfile : ((ap->tstate == Unloaded) ? 
				   MGET("AudioTool") : MGET("Untitled")));
}

/*
 * sets name of application audiotool is linked to. if a link name
 * is specified, create the include button, otherwise destroy it.
 * if going in to "compose" mode (cflag set), make sure all data
 * is cleared and proper state is set....
 */
void
AudPanel_Setlink(ptr_t atd, char *name, int cflag)
{
	struct atool_panel_data *ap;

	ap = (struct atool_panel_data*)atd;

	if (!(name && *name))	/* must have an app name to link ... */
		return;

	/* if going in to compose mode, make sure all data is cleared */
	if (cflag) {
		AudPanel_Unloadfile(ap, TRUE);
		ap->tstate = Stopped;
		ap->empty = TRUE;
		ap->compose = TRUE;
	}
	/* do this after AudPanel_Unloadfile (or it's a NOOP!) */
	strncpy(ap->link_app, name, MAXPATHLEN);

	AudPanel_Changestate(ap);
}

/* breaks link to application created by DnD LOAD (if one exists).
 */
void
AudPanel_Breaklink(ptr_t atd)
{
	struct atool_panel_data *ap;

	ap = (struct atool_panel_data*)atd;

	/* only break link if one is established */
	if (ap->link_app[0]) {
		ap->link_app[0] = NULL;
		/* no more file name if we break the link (?) */
		ap->compose = FALSE;
		AudPanel_DESTROY_DONE_BUTTON(ap->panel);

		/*
		 * notify link app that link has been broken (convert 
		 * SELN_END on load atom).
		 */
		discard_load(ap->panel);

		AudPanel_Changestate(ap);
	}
}

/* return TRUE if we have modified data */
int
AudPanel_Ismodified(ptr_t atd)
{
	struct atool_panel_data *ap;

	ap = (struct atool_panel_data*)atd;

	return (ap->modified);
}

/* return TRUE if we're in compose mode */
int
AudPanel_Iscompose(ptr_t atd)
{
	struct atool_panel_data *ap;

	ap = (struct atool_panel_data*)atd;

	return (ap->compose);
}


/* called when insert_selection is successfull */

void
AudPanel_Finishsaveback(ptr_t atd, int cflag)
{
	struct atool_panel_data *ap;

	ap = (struct atool_panel_data*)atd;

	/* under all cases, data becomes unmodified. if cflag is set,
	 * destroy done button, break link, and clear data.
	 */

	(void) unmodify(ap);

	AudPanel_Message(ap, MGET("Done Saving"));
	AudPanel_RESET_DONE_BUTTON(ap->panel);

	if (cflag) {
		AudPanel_Unloadfile(ap, TRUE); /* force unload ... */
		AudPanel_DESTROY_DONE_BUTTON(ap->panel);
		/* XXX - app should send TT hide msg -- not for V3. */
		AudPanel_Unshow(ap);
	}
}

/* 
 * cleanup before exit (flush audio buffer, etc.). if cflag is TRUE,
 * ask for confirmation before cleaning up. returns FALSE if cleanup
 * is cancelled by user, TRUE otherwise.
 */
 
int
AudPanel_Cleanup(ptr_t atd, int cflag)
{
	struct atool_panel_data *ap;
	char buf[MAXPATHLEN+100]; /* plenty for notice label */

	ap = (struct atool_panel_data *)atd;

	sprintf(buf, 
		MGET("Audio %s%s is modified. Discard edits?")
		, *ap->cfile ? "file " : "data",
		*ap->cfile ? ap->cfile : "");
	
	if (cflag && ap->modified && (!AudPanel_NOTICE(ap->panel, buf)))
	    return FALSE;

	/* stop whatever's being done (will flush list if playing) */
#ifdef notdef
	AudPanel_Busy(ap);
	AudPanel_Stop(ap);
#endif
	/*
	 * set to unmodified so we don't get prompted again.
	 */

	unmodify(ap);

	/* this will stop play/record and unload any data */
	AudPanel_Unloadfile(ap, TRUE); /* break any links ... */

	return TRUE;
}

/*
 * examines various objects to determine state of tool and update
 * labels and menus accordingly. call this after edits are made,
 * selections are made, etc.
 */

void
AudPanel_Changestate(ptr_t atd)
{
	struct atool_panel_data *ap;

	ap = (struct atool_panel_data *)atd;

	/* first, update title bar */
	AudPanel_Namestripe(ap);

	if ((ap->tstate == Unloaded) || (ap->tstate == Stopped))
	    AudPanel_SETLEVEL(ap->panel, 0.0); /* reset level meter */

	if ((ap->empty && (ap->tstate != Recording)) ||
	    (ap->tstate == Unloaded))
		AudPanel_POINTERLABEL(ap->panel, "");
	else
		AudPanel_POINTERLABEL(ap->panel, MGET("Pointer:"));
		
	/* set file menu apropriately */
	AudPanel_SETFILEMENU(ap->panel, 
	     ((ap->cfile[0] || ap->link_app[0]) &&
	        (ap->empty == FALSE)),				/* can save */
	     ((ap->empty == FALSE) && (ap->compose == FALSE)),   /* save as */
	     (ap->compose == FALSE));				/* can load */

	AudPanel_SETEDITMENU(ap->panel, 
			     SegCanvas_Selection(ap->subp.segment),
			     (int)AudPanel_Getshelf(ap),
			     AudPanel_Canundo(ap), 
			     AudPanel_Canredo(ap));

	Audio_SetDropsiteFull(ap->panel, ap->empty == FALSE);

	AudPanel_Displaysize(ap);
}	

/* These are the callbacks for the config panel, which will go away
 * for beta (some of this stuff will migrate to the tool prop's
 * panel).
 */

void
set_autoplay_load_proc(ptr_t cdp, int val)
{
	struct atool_panel_data	*ap;	/* audio panel data  */

	/* get audio panel data handle */
	ap = AudPanel_KEYDATA(ConfigPanel_Getowner(cdp));

	ap->Autoplay_load = val;
}

void
set_autoplay_sel_proc(ptr_t cdp, int val)
{
	struct atool_panel_data	*ap;	/* audio panel data  */

	/* get audio panel data handle */
	ap = AudPanel_KEYDATA(ConfigPanel_Getowner(cdp));

	ap->Autoplay_select = val;
}

void
set_confirm_proc(ptr_t cdp, int val)
{
	struct atool_panel_data	*ap;	/* audio panel data  */

	/* get audio panel data handle */
	ap = AudPanel_KEYDATA(ConfigPanel_Getowner(cdp));

	ap->Confirm_clear = val;
}

void
config_apply_proc(ptr_t cdp)
{
	struct atool_panel_data	*ap;	/* audio panel data  */

	/* get audio panel data handle */
	ap = AudPanel_KEYDATA(ConfigPanel_Getowner(cdp));

	/* update the graph, if it needs it */

	update_graph(ap, 0.0, AUDIO_UNKNOWN_TIME);
}

/* turn on/off silence detection */
void
set_silence_proc(ptr_t cdp, int val)
{
	struct atool_panel_data	*ap;	/* audio panel data  */

	/* get audio panel data handle */
	ap = AudPanel_KEYDATA(ConfigPanel_Getowner(cdp));

	ap->Detect_silence = val;
}

/* set threshold values for silence detection algorithm */
void
set_threshold_proc(ptr_t cdp, 
	double min_silence, 
	double min_sound,
	double thresh_scale,
	double noise_ratio)
{
	struct atool_panel_data	*ap; /* audio panel data  */

	/* get audio panel data handle */
	ap = AudPanel_KEYDATA(ConfigPanel_Getowner(cdp));

	DBGOUT((1, "setting thresholds: %.2f, %.2f, %.2f, %.2f\n",
		min_silence, min_sound, thresh_scale, noise_ratio));
	list_configdetect(ap->lp, DETECT_MINIMUM_SILENCE, min_silence);
	list_configdetect(ap->lp, DETECT_MINIMUM_SOUND, min_sound);
	list_configdetect(ap->lp, DETECT_THRESHOLD_SCALE, thresh_scale);
	list_configdetect(ap->lp, DETECT_NOISE_RATIO, noise_ratio);
}

/* set temp dir for record */
void
set_tempdir_proc(ptr_t cdp, char *dir)
{
	struct atool_panel_data	*ap;	/* audio panel data  */
	struct stat		st;
	char 			sbuf[BUFSIZ]; /* for msg */

	/* get audio panel data handle */
	ap = AudPanel_KEYDATA(ConfigPanel_Getowner(cdp));

	/* first make sure directory exists, otherwise reset to prev val */

	if ((stat(dir, &st) < 0) || !S_ISDIR(st.st_mode) ||
	    (access(dir, W_OK) < 0)) {
		sprintf(sbuf, MGET(
			"Invalid temp dir %s, resetting to %s\n"),
			dir, ap->recpath ? ap->recpath : DEF_TEMP_DIR);

		AudPanel_ALERT(ap->panel, sbuf);
		ConfigPanel_SetTempdir(cdp, 
			ap->recpath ? ap->recpath : DEF_TEMP_DIR);
	} else {
		DBGOUT((1, "set tmp dir to %s\n", dir));
		ap->recpath = dir;
	}
}

