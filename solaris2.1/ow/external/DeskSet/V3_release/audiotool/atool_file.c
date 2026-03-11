/* Copyright (c) 1991 by Sun Microsystems, Inc. */
#ident	"@(#)atool_file.c	1.21	92/09/04 SMI"

#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/fcntl.h>
#include <sys/stat.h>
#include <stropts.h>
#include <math.h>

#include <multimedia/libaudio.h>
#include <multimedia/audio_hdr.h>
#include <multimedia/audio_filehdr.h>

#include "loadsave/loadsave_panel.h"
#include "segment/segment_canvas.h"

#include "atool_types.h"
#include "atool_panel_impl.h"
#include "atool_panel.h"
#include "atool_i18n.h"

#include "atool_debug.h"

extern	char *sys_errlist[];

/*
 * Audiotool file routines
 */

/*
 * Return Audio Panel's current path and file name in fpath.
 * Assumes fpath has space to copy string to.
 */
AudPanel_Getpath(ptr_t atd,	/* audio tool data */
		 char *fpath,	/* file path name */
		 int len)	/* length of buffer */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	if (ap->cpath && *ap->cpath)
	    (void) strncpy(fpath, ap->cpath, len);
	else
	    *fpath = NULL;
}

/*
 * Set the Audio Panel's current path and file name.  If fname is NULL, get the
 * file name from the File Panel.  This will be the name that files are
 * loaded from, saved to, and Inserted into.  (The file to Insert is 
 * retrieved from the File Panel.)
 */
char *
AudPanel_Setpath(ptr_t atd, char *fullpath)
	       				    		/* audio tool data */
	    				          	/* audio file name */
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	char				*afile;	/* audio file name */
	char				*apath;	/* audio path name */

	ap = (struct atool_panel_data *)atd;

	if (fullpath == NULL) {
		/* Get file path and name from FilePanel */
		apath = FilePanel_Getpath(AudPanel_FilePanel_hndl(ap));
		afile = FilePanel_Getfile(AudPanel_FilePanel_hndl(ap));

		/* save names */
		(void) strncpy(ap->cpath, apath, MAXPATHLEN);
		(void) strncpy(ap->cfile, afile, MAXPATHLEN);
	} else {
		/* find start of file name, by looking for last slash */
		afile = strrchr(fullpath, '/');
		if (afile++ == NULL)
			afile = fullpath;

		/* save names */
		(void) strncpy(ap->cpath, fullpath, MAXPATHLEN);
		(void) strncpy(ap->cfile, afile, MAXPATHLEN);

		/* make sure the load/save box is up to date ... */
		FilePanel_Setpath(ap->subp.file, fullpath);

	}
	return (ap->cpath);
}

/*
 * Unload the file from the tool. force means force breaking of any links.
 */
AudPanel_Unloadfile(ptr_t atd, int force)
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	AudPanel_Stop(ap);

	/* check for existing edits */

	if (ap->modified) {
		if (!AudPanel_NOTICE(ap->panel,
				     MGET("Throw away Unsaved Edits?"))) {
			return (FALSE);
		}
	}

	/* reset the undo list */
	list_destroy(ap->lp);
	list_init(&(ap->lp));

	/* flag file as unnamed */
	/*(void) strncpy(ap->cfile, MGET("No File"), MAXPATHLEN); */
	(void) unmodify(ap);

	/* Update display */
	clear_graph(ap);

	/* change tool state */
	ap->insert = 0.0;
	ap->start = 0.0;
	ap->end = 0.0;

	ap->empty = TRUE;

	/*
	 * don't change to unloaded state if we're in compose mode. this
	 * way save back's & "Done" will work.
	 */
	if ((ap->compose == FALSE) || force) {
		ap->tstate = Unloaded;
		ap->cfile[0] = NULL;
		ap->Save_compressed = FALSE;
		/* break DnD/Seln/Tooltalk link */
		(void) AudPanel_Breaklink(ap);
	}

	AudPanel_Changestate(ap);

	return(TRUE);
}

/*
 * Load the tool with a file.  If a file name is passed use it, and update
 * the file panel, otherwise get the name from the file panel.
 * Return -1 if load fails.
 */int
AudPanel_Loadfile(ptr_t atd, char *fpath, int pflag)
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	char				*apath; /* audio file name */
	char				msg[MAXPATHLEN]; /* notice message */
	char				svname[MAXPATHLEN]; /* saved path */
	int				svmod;	/* saved modify flag */
	int				err;	/* audio error */
	int				encoding;
	ap = (struct atool_panel_data *)atd;

	/* stop activity */
	AudPanel_Stop(ap);

	/* check if file was modified & ask for veto */
	if (ap->modified) {
		(void) sprintf(msg,
			       MGET("Your Edits will be lost, Continue?"));
		/* post message, return if yes */
		if (!AudPanel_NOTICE(ap->panel, msg))
			return(FALSE);
	}

	/* save current filename and modify flag, in case of error */
	(void) strncpy(svname, ap->cpath, MAXPATHLEN);
	svmod = ap->modified;

	/* set current path name and update namestripe */
	apath = AudPanel_Setpath(ap, fpath);

	(void) unmodify(ap);

	/* 
	 * check if we have an empty or non-existent file. if so, unload
	 * data, and set path and change states so new data can be
	 * saved to named file.
	 */
	if (verify_emptyfile(ap, ap->cpath)) {
		AudPanel_Unloadfile(ap, TRUE); /* force unload */
		/* reset path (unloadfile nulls it out) */
		(void) AudPanel_Setpath(ap, fpath);

		/* XXX - should we set compose flag?? */
		sprintf(msg, MGET("New File %s"), ap->cfile);
		AudPanel_Message(ap, msg);

		/* XXX - what should the default be? */
		ap->Save_compressed = FALSE;

		/* change tool state */
		ap->tstate = Stopped;
		ap->empty = TRUE;
		AudPanel_Changestate(ap);
		return(TRUE);
	}

	/* make sure current file is ok to read */
	if ( !(encoding = verify_readfile(ap, ap->cpath)) ) {
		/* Error loading file....restore the original name */
loaderr:
		(void) AudPanel_Setpath(ap, svname);
		if (svmod)
			(void) modify(ap);
		else
			(void) unmodify(ap);
		AudPanel_Unbusy(ap);
		return(FALSE);
	}
	
	/* busy message */
	/* XXX - may have other compressed formats in future */
	sprintf(msg, MGET("%sLoading %s"), 
		(encoding == AUDIO_ENCODING_G721) ? "De-compressing and " : "",
		ap->cfile);

	AudPanel_Message(ap, msg);
	AudPanel_Busy(ap);

	/* Create an edit list for the file */
	if ((err = list_newfile(ap->lp, apath)) != AUDIO_SUCCESS) {
		switch(err) {
		    case AUDIO_UNIXERROR:
			    AudPanel_Errormessage(ap, sys_errlist[errno]);
		    break;
		    case AUDIO_ERR_BADHDR:
		    case AUDIO_ERR_BADFILEHDR:
		    case AUDIO_ERR_ENCODING:
			    AudPanel_Errormessage(ap, MGET("Not an audio file."));
		    break;
		    default:
			    AudPanel_Errormessage(ap, MGET(Audio_errmsg(err)));
		    break;
		}
		goto loaderr;
	}

	/* breaking any existing links */
	AudPanel_Breaklink(ap);

	/* set save compressed flag if G721 */
	ap->Save_compressed = (encoding == AUDIO_ENCODING_G721);

	/* reset pointer */
	AudPanel_Setinsert(ap, 0.0);

	/* NOTE: don't drop busy frame after load done. let update_graph
	 * reset to unbusy.
	 */

	/* Update display */
	update_graph(ap, 0.0, AUDIO_UNKNOWN_TIME);

	/* change tool state */
	ap->tstate = Stopped;
	ap->empty = FALSE;

	AudPanel_Changestate(ap);

	if (ap->Autoplay_load || pflag) {
		AudPanel_Play(ap);
	} 

	return(TRUE);
}


/*
 * Save the file.  If apath is NULL, use the file name from the FilePanel.
 * Otherwise, save to the specified file.
 */
int
AudPanel_Savefile(ptr_t atd, char *apath)
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	int				err;	/* audio error */
	char				*fi;	/* file name string index */
	char				*spath;	/* path to save to */
	char				*tpath;	/* temp path to save to */
	char				sdir[MAXPATHLEN]; /* save directory */
	char				sfile[MAXPATHLEN+10]; /* file name */
	Audio_hdr			hdr;

	ap = (struct atool_panel_data *)atd;

	/* react to current state */
	switch (ap->tstate) {
	case Recording:
		/* stop recording before saving file */
		AudPanel_Stop(ap);
		break;
	case Playing:
	case Unloaded:
	case Stopped:
		break;
	}

	if (apath == NULL) {	/* Save As... */
		/*
		 * User may change file name in FilePanel, which would make it
		 * inconsistent with the current name of AudPanel, which 
		 * AudPanel_Load/Save/Insertfile all use.  Here we
		 * garantee AudPanel's current path will be updated.
		 */
		AudPanel_Setpath(ap, NULL);

		/* get the current path name */
		spath = ap->cpath;

		/* verify access, post alert if file exists */
		if (!verify_writefile(ap, spath, TRUE))
			return (FALSE);

		/* set compressed flag from encoding setting on file panel */
		ap->Save_compressed = (FilePanel_Getencoding(ap->subp.file) ==
				       AUDIO_ENCODING_G721);

		/* at this point we break the link  */
		AudPanel_Breaklink(ap);

	} else if (ap->link_app[0]) { /* save back if linked ... */
		/* this is an async process. if it succeeds, the proper
		 * state will have been set (e.g. the file should be
		 * unloaded.)
		 */

		/*
		 * XXX - need to send back compressed data if compressed
		 * flag is set.
		 */
		sprintf(sfile, MGET("Saving back to %s"),
			ap->link_app);
		AudPanel_Message(ap, sfile);
		Audio_SAVEBACK(ap->panel, FALSE);

		return (TRUE);
	} else {		/* Save */
		/* save to the given path name */
		spath = apath;
	}

	/* find index to start of save file name */
	if (fi = strrchr(spath, '/')) {
		/* copy the save directory name */
		strncpy(sdir, spath, fi - spath);
		sdir[fi - spath] = '\0';	/* terminate string */
	} else {
		strcpy(sdir, "."); 		/* no dir, use "." */
	}

	/* create a temp name to write file to */
	if ((tpath = tempnam(sdir, "audio")) == NULL) {
		if (errno != 0)
			AudPanel_Errormessage(ap, sys_errlist[errno]);
		else 
			AudPanel_Errormessage(ap, MGET("Could not create a Save file"));
		return (FALSE);
	}

	/* busy message */
	sprintf(sfile, MGET("%sSaving %s"), 
	    ap->Save_compressed ? MGET("Compressing & ") : "",
	    ap->cfile);

	AudPanel_Message(ap, sfile);
	AudPanel_Busy(ap);

	/* get audio header XXX API should support headers */
	hdr.sample_rate = 8000;
	hdr.samples_per_unit = (ap->Save_compressed ? 2 : 1);
	hdr.bytes_per_unit = 1;
	hdr.channels = 1;
	hdr.encoding = (ap->Save_compressed ? AUDIO_ENCODING_G721 : 
		AUDIO_ENCODING_ULAW);

	/* reset errno */
	errno = 0;

	/* Write file out */
	if ((err = list_writefile(ap->lp, tpath, &hdr)) != AUDIO_SUCCESS) {
		switch (err) {
		    case AUDIO_ERR_NOEFFECT:
			    AudPanel_Errormessage(ap, MGET("Nothing to save."));
			    break;
		    case AUDIO_UNIXERROR:
			    AudPanel_Errormessage(ap, sys_errlist[errno]);
			    break;
		    default:
			    AudPanel_Errormessage(ap, MGET(Audio_errmsg(err)));
			    break;
		}
		AudPanel_Unbusy(ap);
		return (FALSE);
	}

	/* rename new file (rename() removes old one) */
	if (rename(tpath, spath) < 0) {
		/* remove temp file and free space used for temp name */
		(void) unlink(tpath);
		free(tpath);

		/* display error message */
		AudPanel_Errormessage(ap, sys_errlist[errno]);
		AudPanel_Unbusy(ap);
		return (FALSE);
	}

	/* free space used for temp name */
	free(tpath);

	/* throw away the current edit list, then make a new one */
	list_destroy(ap->lp);
	list_init(&(ap->lp));
	err = list_newfile(ap->lp, spath);

	/* check for a reload error, unload if error */
	if (err == AUDIO_SUCCESS) {
		/* reload succeeded, change edit state to unmodified */
		(void) unmodify(ap);

		/* clear saving message */
		AudPanel_Message(ap, "");
	} else {
		/* 
		 * Reload failed, unload file and display message.  Unmodify
		 * file first to prevent Unloadfile from posting an alert.
		 */
		(void) unmodify(ap);
		AudPanel_Unloadfile(ap, TRUE); /* force */
		sprintf(sfile, MGET("Reloading %s failed"), 
			ap->cfile);
		AudPanel_Errormessage(ap, sfile);
	}

	/* unbusy the tool */
	AudPanel_Unbusy(ap);
	return (TRUE);
}

/*
 * Insert a file at the insertion point.  If fpath is NULL, use the name
 * from the file box.
 */
AudPanel_Insertfile(ptr_t atd, char *fpath)
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	int				err;	/* audio error */
	double				start;	/* start of select (seconds) */
	double				end;	/* end of selection (seconds) */
	char				*ifile;	/* audio file to insert */
	Audio_Object			io;	/* insert object */
	double				io_secs;/* length of audio file */
	Audio_hdr			hdr;

	ap = (struct atool_panel_data *)atd;

	AudPanel_Stop(ap);

	/* busy message */
	AudPanel_Message(ap, MGET("Inserting File..."));

	/* get insert file name */
	if (fpath == NULL)
		ifile = FilePanel_Getpath(AudPanel_FilePanel_hndl(ap));
	else
		ifile = fpath;

	/* make sure current file is ok to read */
	if (!verify_readfile(ap, ifile))
		return(FALSE);
	
	/* Open the input file readonly */
	if ((err = audio_openfile(ifile, &io)) != AUDIO_SUCCESS) {
		switch (err) {
		case AUDIO_UNIXERROR:
			AudPanel_Errormessage(ap, sys_errlist[errno]);
		break;
		case AUDIO_ERR_BADHDR:
		case AUDIO_ERR_BADFILEHDR:
		case AUDIO_ERR_ENCODING:
			AudPanel_Errormessage(ap, MGET("Insert file is Not Compatible."));
		break;
		default:
			AudPanel_Errormessage(ap, MGET(Audio_errmsg(err)));
		break;
		}
		return(FALSE);
	}

	/* clear file panel footer of any previous error messages */
	FilePanel_Setfooter(AudPanel_FilePanel_hndl(ap), "");

	/*
	 * If selection exists, replace selection with insert file, 
	 * otherwise insert from the pointer position. 
	 */
	if (SegCanvas_Selection(ap->subp.segment)) {
		/* copy selection range */
		start = ap->start;
		end = ap->end;

		/* copy selection to the shelf */
		AudPanel_Putshelf(ap, start, end);
	} else {
		/* set start to insert pointer */
		start = ap->insert;

		/* tell list_replace no selection to cut */
		end = start;
	}

	/* insert file into list */
	list_replace(ap->lp, start, end, io);

	io_secs = audio_getlength(io);

	/* set pointer to end of insertion */
	AudPanel_Setpointer(ap, start + io_secs);

	/* free our handle to the data (list_replace implicitly refs io) */
	audio_dereference(io);

	/* flag file as modified */
	(void) modify(ap);
	ap->empty = FALSE;

	/* Update display */
	update_graph(ap, 0.0, AUDIO_UNKNOWN_TIME);

	/* update panel labels */
	AudPanel_Message(ap, "");

	/* if tool was unloaded, insert puts it in a stopped state */
	if (ap->tstate == Unloaded) 
		ap->tstate = Stopped;

	AudPanel_Changestate(ap);

	return(TRUE);
}

/*
 * Verify that we have a valid file path to read from.
 * Check to see if file exists, and there is read permission.
 *
 * Return:	TRUE, if directory and file are ok to write.
 */
int
verify_readfile(ptr_t atd, char *apath)
{
	struct atool_panel_data	*ap;		/* audio data pointer */
	int			err;		/* error code */
	char			*msg[150];	/* Add header message */
	struct stat		fstat;		/* file stats */ 
	int			encoding;

	ap = (struct atool_panel_data *)atd;

	/* check if current path exists */
	if ((err = stat(apath, &fstat)) < 0) {
		AudPanel_Errormessage(ap, sys_errlist[errno]);
		return (FALSE);

	} else if (S_ISDIR(fstat.st_mode)) {
		AudPanel_ALERT(ap->panel, MGET("Read Error: Filename not specified."));
		AudPanel_Errormessage(ap, MGET("Filename not specified."));
		return (FALSE);

	} else if (access(apath, R_OK) < 0) {
		/* do not have read permission */
		AudPanel_ALERT(ap->panel, MGET("Read Error: Permission Denied."));
		AudPanel_Errormessage(ap, MGET("Permission Denied."));
		return (FALSE);

	} else if (!S_ISREG(fstat.st_mode) || 
		   !(encoding = atool_isaudiofile(apath)) ) {

		/* file exists, but not a regular file */
		AudPanel_ALERT(ap->panel, MGET("Read Error: Not an Audio File (or unsupported audio encoding)."));
		AudPanel_Errormessage(ap, MGET("Not a Valid Audio File."));
		return (FALSE);

	}
	/*
	 * file exists and we have read permission. return the encoding
	 * (so we know what to save it back as....
	 */
	return (encoding);
}
	    
/*
 * Verify that we have a valid directory.
 * Check to see if file exists.  If so,  check write permission, and
 * post a warning alert that we're overwriting a file, if alert is TRUE.
 *
 * Return:	TRUE, if directory and file are ok to write.
 */
verify_writefile(ptr_t atd, char *apath, int alert)
	       			    		/* audio tool data */
	    			       		/* audio file path */
	   			      		/* TRUE, file exists warning */
{
	struct atool_panel_data	*ap;		/* audio data pointer */
	int			err;		/* error code */
	char			msg[256];	/* Notice message */
	struct stat		fstat;		/* file stats */ 

	ap = (struct atool_panel_data *)atd;

	/* check if current path exists */
	if (stat(apath, &fstat) < 0) {
		return (TRUE);

	} else if (S_ISDIR(fstat.st_mode)) {
		/* directory specified */
		AudPanel_Errormessage(ap, MGET("Filename not specified."));
		return (FALSE);

	} else if (access(apath, W_OK) < 0) {
		/* do not have write permission */
		AudPanel_Errormessage(ap, MGET("Permission Denied."));
		return (FALSE);

	} else if (S_ISREG(fstat.st_mode) && atool_isaudiofile(apath)) {
		if (alert) {
			sprintf(msg, MGET("%s exists, Overwrite?"), ap->cfile);
			return (AudPanel_NOTICE(ap->panel, msg));
		} else {
			/* expert mode, do you feel lucky */
			return (TRUE);
		}

	} else {
		/* file exists, but not a regular file */
		sprintf(msg, MGET("%s is not an audio file, Overwrite?"), ap->cfile);
		return (AudPanel_NOTICE(ap->panel, msg));
	}
}
	    
/*
 * Verify that we an empty or non-existant file that can be written
 * to. in this case, audiotool will use the filename but load no
 * data. when the file is saved it'll be stored in this file.
 *
 * Return:	TRUE, if file is empty (or non-existent) & ok to write.
 */
int
verify_emptyfile(ptr_t atd, char *path)
{
	struct atool_panel_data	*ap;		/* audio data pointer */
	struct stat		st;
	int			err;
	char			dir[MAXPATHLEN];
	char			*cp;

	ap = (struct atool_panel_data *)atd;

	if ((err = stat(path, &st)) < 0) {
		if (errno == ENOENT) {
			/* file doesn't exist, make sure we can create it */
			strncpy(dir, path, MAXPATHLEN);
			if (cp = strrchr(dir, '/')) {
				*cp = NULL;
				if (access(dir, W_OK) == 0) {
					DBGOUT((1, "no file dir %s writable\n",
						dir));
					return (TRUE);
				}
			} else { /* no dir part, check "." */
				if (access(".", W_OK) == 0) {
					DBGOUT((1, "no file '.' writable\n"));
					return (TRUE);
				}
			}
			/* no access, return FALSE */
			DBGOUT((1, "no file, can't write to dir %s\n",
				cp ? dir : "."));
			return (FALSE);
		} else {
			/* another stat error, return FALSE */
			DBGOUT((1, "stat error %d on file %s\n",
				errno, path));
			return(FALSE);
		}
	}

	/* it exists. see if it's 0 length & writable */
	if (S_ISREG(st.st_mode) && (st.st_size == 0) && 
	    (access(path, W_OK) == 0)) {
		DBGOUT((1, "0 length file %s\n", path));
		return (TRUE);
	}

	DBGOUT((1, "file %s exists & has data or no permission\n", path));
	return(FALSE);
}

/*
 * set file to be unmodified.  Update name stripe, if neccessary.
 * Return TRUE if change was made.
 */
unmodify(struct atool_panel_data *ap)
	                                        /* audio data pointer */
{
	int		change;

	change = ap->modified;
	if (change) {
		ap->modified = FALSE;
	}
	AudPanel_Changestate(ap);
	return (change);
}


/*
 * set file to be modified.  Update name stripe, if neccessary
 * Return TRUE if change was made.
 */
modify(struct atool_panel_data *ap)
	                                        /* audio data pointer */
{
	int		change;

	change = !ap->modified;
	if (change) {
		ap->modified = TRUE;
	}
	AudPanel_Changestate(ap);
	return (change);
}

/*
 * Called when load button is hit.
 */
load_proc(ptr_t fdp)
{
	struct atool_panel_data	*ap;	/* audio panel data  */
	int status = FALSE;

	/* get audio panel data handle */
	ap = AudPanel_KEYDATA(FilePanel_Getowner(fdp));

	switch (ap->tstate) {
	    case Playing:
	    case Recording:
		/* XXX stop activity */
		status = AudPanel_Loadfile(ap, NULL, FALSE);
		/* XXX restart activity */
	    break;
	    case Unloaded:
	    case Stopped:
		/* load file */
		status = AudPanel_Loadfile(ap, NULL, FALSE);
	    break;
	    default:
		fprintf(stderr,MGET("Internal error: bad tool state\n"));
	    break;
	}

	return (status);
}

/*
 * Called when save button is hit.
 */
int save_proc(ptr_t fdp)
{
	struct atool_panel_data	*ap;	/* audio panel data  */

	ap = AudPanel_KEYDATA(FilePanel_Getowner(fdp));

	switch (ap->tstate) {
	    case Recording:
		AudPanel_Stop(ap);
	    break;
	    case Unloaded:
	    case Stopped:
	    case Playing:
		AudPanel_Stop(ap);
		/* XXX is simultaneous playing and saving possible */
	    break;
	    default:
		fprintf(stderr,MGET("Internal error: bad tool state\n"));
	    break;
	}

	return (AudPanel_Savefile(ap, NULL));
}

/*
 * Called when insert button is hit.
 */
int import_proc(ptr_t fdp)
{
	struct atool_panel_data		*ap;	/* audio panel data  */

	ap = AudPanel_KEYDATA(FilePanel_Getowner(fdp));

	switch (ap->tstate) {
	    case Playing:
	    case Recording:
		/* XXX stop activity */
	    break;
	    case Unloaded:
	    case Stopped:
		/* insert file */
	    break;
	    default:
		fprintf(stderr,MGET("Internal error: bad tool state\n"));
	    break;
	}

	return (AudPanel_Insertfile(ap, NULL));
}

/* 	Callbacks from the Audio Display Canvas */

/*
 * Called from the Audio Display Canvas whenever the insertion point
 * is set.
 */
insert_proc(ptr_t spd)
	                        		/* segment data handle */
{
	struct atool_panel_data		*ap;	/* audio tool panel data  */

	ap = AudPanel_KEYDATA(SegCanvas_Getowner(spd));

	/* can't insert in these states */
	if ((ap->tstate == Unloaded) || (ap->tstate == Recording) || ap->empty)
		return;

	/* display size of file (overwrite selection range display if any) */
	AudPanel_Displaysize(ap);

	/* stop all activity after insert */
	AudPanel_Stop(ap);

	/* update pointer value and display */
	AudPanel_Setinsert(ap, SegCanvas_Getinsert(spd));
}

/* routines to check if the given audio hdr is a supported format */

int
is_valid_audio_format(Audio_hdr* hdr)
{
	return (   (hdr->sample_rate == 8000)
		&& (hdr->channels == 1)
		&& (hdr->bytes_per_unit == 1)
		&& (((hdr->encoding == AUDIO_ENCODING_ULAW)
		     && (hdr->samples_per_unit == 1))
		    ||
		    ((hdr->encoding == AUDIO_ENCODING_G721)
		     && (hdr->samples_per_unit == 2)))
		);
}

/*
 * XXX - this is to replace audio_isaudiofile (from libaudio.a) to
 * further check if the file is 8k, ulaw, mono (since this version of
 * audiotool does not support SS10 audio).
 */
int
atool_isaudiofile(char *name)
{
	int		fd;
	int		err;
	Audio_hdr	hdr;
	unsigned char	buf[sizeof (Audio_filehdr)];
	unsigned	isize;

	/* Open the file (set O_NDELAY in case the name refers to a device) */
	fd = open(name, O_RDONLY | O_NDELAY);
	if (fd < 0) {
		return (FALSE);
	}

	/* Read the header (but not the text info). */
	err = read(fd, (char *)buf, sizeof (buf));
	(void) close(fd);

	if ((err == sizeof (buf)) &&
	    (audio_decode_filehdr(buf, &hdr, &isize) == AUDIO_SUCCESS)) {
		/* 
		 * XXX - this gets called a lot, so don't call 
		 * the above routine.
		 */
		if ((hdr.sample_rate == 8000)
		    && (hdr.channels == 1)
		    && (hdr.bytes_per_unit == 1)
		    && (((hdr.encoding == AUDIO_ENCODING_ULAW)
			 && (hdr.samples_per_unit == 1)))
			||
			((hdr.encoding == AUDIO_ENCODING_G721)
			 && (hdr.samples_per_unit == 2))) {
			return (hdr.encoding);
		} else {
			return (FALSE);
		}
	}
	return (FALSE);
}

	
