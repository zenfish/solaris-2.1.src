#ifndef lint
static char sccsid[]="@(#)dragdrop.c	4.42 17 Aug 1992 Copyright (c) 1989-1991 Sun Microsystems, Inc.";
#endif
 
/*
 *  Copyright (c) 1989-1991 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */

#include <sys/param.h> 	/* MAXPATHLEN */
#include <sys/stat.h>

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <X11/X.h>
#include <xview/defaults.h>
#include <xview/font.h>
#include <xview/notice.h>
#include <xview/frame.h>
#include <xview/xview.h>
#include <xview/scrollbar.h>
#include <xview/panel.h>
#include <xview/dragdrop.h>
#include <xview/xv_xrect.h>
#include "../ce/ce.h"
#include "../ce/ce_err.h"
#include "fm.h"
#include "fm.extern.h"

static unsigned short folder_drag_move_image[] = {
#include "fol_drag_move.icon"
} ;

static unsigned short folders_drag_move_image[] = {
#include "fols_drag_move.icon"
} ;

static unsigned short folder_drag_copy_image[] = {
#include "fol_drag_copy.icon"
} ;

static unsigned short folders_drag_copy_image[] = {
#include "fols_drag_copy.icon"
} ;

static unsigned short folder_accept_move_image[] = {
#include "fol_acc_move.icon"
} ;

static unsigned short folders_accept_move_image[] = {
#include "fols_acc_move.icon"
} ;

static unsigned short folder_accept_copy_image[] = {
#include "fol_acc_copy.icon"
} ;

static unsigned short folders_accept_copy_image[] = {
#include "fols_acc_copy.icon"
} ;

Xv_Cursor folder_drag_move_cursor ;
Xv_Cursor folders_drag_move_cursor ;
Xv_Cursor folder_drag_copy_cursor ;
Xv_Cursor folders_drag_copy_cursor ;
Xv_Cursor folder_accept_move_cursor ;
Xv_Cursor folders_accept_move_cursor ;
Xv_Cursor folder_accept_copy_cursor ;
Xv_Cursor folders_accept_copy_cursor ;

#ifndef MIN
#	define MIN(a,b) (a > b ? b : a)
#	define MAX(a,b) (a > b ? a : b)
#endif MIN


#ifdef DND_DEBUG
#       define DB(f)    	FPRINTF(stderr, f)
#       define DB1(f,a) 	FPRINTF(stderr, f,a)
#       define DB2(f,a,b) 	FPRINTF(stderr, f,a,b)
#       define DB3(f,a,b,c) 	FPRINTF(stderr, f,a,b,c)
#       define DB4(f,a,b,c,d) 	FPRINTF(stderr, f,a,b,c,d)
#       define DB5(f,a,b,c,d,e) FPRINTF(stderr, f,a,b,c,d,e)
#else /* not DND_DEBUG */
#       define DB(f)
#       define DB1(f,s)
#       define DB2(f,a,b)
#       define DB3(f,a,b,c)
#       define DB4(f,a,b,c,d)
#       define DB5(f,a,b,c,d,e)
#endif DND_DEBUG

#define TARGET_RESPONSE   	0x1
#define HOST_RESPONSE     	0x2
#define TRANSPORT_RESPONSE      0x4
#define FILE_NAME_RESPONSE      0x8
#define DATA_LABEL_RESPONSE     0x10
#define BYTES_REQUESTED   	0x20
#define BYTES_XFERRED     	0x40

#define RESPONSE_1  	0x1f
#define RESPONSE_2  	0x7f

Boolean DND_BY_BITS = FALSE ;		/* dnd by bits only? for debugging */

typedef struct {
  char  *data;
  int  alloc_size;
  int  bytes_used;
} CHAR_BUF;

void add_dlist();
void destroy_dlist();
void display_dlist();

typedef struct Pitch_List_Struct {
  Pitch				pitch;   /* pointer to the associated 
					    pitch structure */
  Atom				rank;    /* Atom representing the selection 
					    rank for that transaction */
  struct Pitch_List_Struct 	*right;  /* right pointer */
  struct Pitch_List_Struct 	*left;   /* left pointer */
} Pitch_List_Object;

struct Pitch_List_Struct *Pitch_list = NULL;

void add_to_plist();
void delete_from_plist();


/* structure for maintaining the dnd atoms we are interested in */

typedef struct Atoms_Struct {
  Atom text;	   /* native format of data */
  Atom incr;
  Atom targets;	   /* list of targets supported by sender */
  Atom length;
  Atom delete;
  Atom null;
  Atom file;	   /* name of file */
  Atom name;	   /* name of application supplying the selection data */
  Atom host;	   /* name of host FILE_NAME is on */
  Atom atm_file;   /* the file name transport */
  Atom done;	   /* ??? */
  Atom label;	   /* last component of pathname */
  Atom atm;	   /* list of atoms showing the atm's the sender supports */
  Atom available;  /* different types sender is willing to source */
  Atom enum_count; /* number of items in current selection */
  Atom enum_item;  /* current item, range = [0..enum_count-1] */
  Atom execute;	   /* true if dnd object is "executable" */
  Atom link_copy;  /* true if dnd object is "executable" */
  Atom current ;   /* current item we are looking at */
} Atoms_Object ;


/* KLUDGE - a small state machine is needed to correctly interpret the
 * stop dnd call.  We cannot stop the dnd request in the middle of
 * a list of atoms else something will break, and cause the stop
 * to screw up
 */
enum Stop_State_Type {
  DO_NOTHING,                   /* ignore request */
  TRANSFER_INTERRUPTED,         /* ready to stop the dnd catch */
  TRANSFER_FINISHED,		/* no problems occurred transferring */
  READY_TO_GET_NEXT,            /* ready to grab next item */
  READY_TO_GET_BITS		/* ready to grab bits */
} ;


typedef struct Atoms_Struct *Atoms ;
static Atoms A ;

int Catch_key   = -1 ;	/* key to attach dnd receive context to */
int Pitch_key   = -1 ;	/* key to attach selection owner to */
int Drop_site_key   = -1 ;	/* key to attach drop sites with */

static Notify_value clear_context_itimer_func P((Selection_requestor, int)) ;

static void count_reply_proc        P((Selection_requestor, Atom, Atom,
                                       Xv_opaque, unsigned long, int)) ;
static void init_folder_cursors     P(()) ;
static void make_dnd_filename       P((Catch, char *, int, int)) ;
static void null_proc               P(()) ;

static Xv_Cursor init_folder_cursor P((unsigned short *)) ;

static Selection_owner          Shelf_owner = 0;
static Selection_item           Shelf_item = 0;

/*
 *	For outputting debugging messages
 */
#ifdef __STDC__
#include <stdarg.h>		/* for variable length declarations */
#else /* __STDC__ */
#include <varargs.h>
#endif /* __STDC__ */

/* VARARGS */
#ifdef __STDC__
dout(char *fmt, ...)
#else /* not __STDC__ */
dout(fmt, va_alist)               /* debug statements for dnd */
  char *fmt ;
  va_dcl
#endif /* __STDC__ */
{
  va_list args;
  char buffer[MAXPATH+80];
 
#ifdef __STDC__
  va_start(args, fmt);
#else /* __STDC__ */
  va_start(args);
#endif /* __STDC__ */
 
  VSPRINTF(buffer, fmt, args);
 
  if (*buffer)
    (void)printf("%s", buffer);
 
  va_end(args);
}


/*
 * 	for debugging
 */
void
print_atom_list(atom_list, length)
Atom  *atom_list;
int  length;
{
  int  i;
  char *name ;

  if ( !atom_list ) return ;

  for (i = 0; i < length; i++)
  {
    name = ( atom_list[i]>0 ? 
             XGetAtomName(Fm.display, atom_list[i]) : "[none]" ) ;
    dout("\t\tAtom %2d = %s\n", i, name) ;
  }
}


int
atom_in_list(atom, atom_list, length)
Atom  atom;
Atom  *atom_list;
int  length;
{
  int  i;

  if ( !atom_list ) 
  {
    DB2("atom_in_list()\t No list %d found for atom %d\n", atom_list, atom) ;
    return(FALSE) ;
  }

  for (i = 0; i < length; i++)
    if (atom_list[i] == atom) return(TRUE);

  DB2("atom_in_list()\t Atom %d not found in list %d\n", atom, atom_list) ;

  return(FALSE);
}


/*  
 *  Clears the context block in preparation for a new drag/drop 
 *  transaction.
 */
int
clear_context(catch, all_state)
Catch  catch;
Boolean all_state ;
{

/*  Note: save these fields for subsequent requests:
 *        destdir, over_file, drop_method
 */

  if (catch->target_list) FREE(catch->target_list);
  catch->target_list = NULL;

  catch->num_targets = 0;

  if (all_state) {
    catch->items_caught = 0;
    catch->num_items = 0;
    catch->destdir[0] = 0 ;

    if ( catch->over_file) FREE(catch->over_file) ;
    catch->over_file = NULL ;

    if ( catch->drop_method) FREE(catch->drop_method) ;
    catch->drop_method = NULL ;
  }

  if (catch->transport_list) FREE(catch->transport_list);
  catch->transport_list = NULL;

  catch->num_transports = 0;

  if (catch->data_label) FREE(catch->data_label);
  catch->data_label = NULL;

  if (catch->src_hostname) FREE(catch->src_hostname);
  catch->src_hostname = NULL;

  if (catch->src_filename) FREE(catch->src_filename);
  catch->src_filename = NULL;

  catch->chosen_target = 0;
  catch->chosen_transport = 0;

  catch->state_mask = 0;
  catch->stop_hit = 0;
  catch->processing_stream = 0;
  catch->tmpfile[0] = 0;
  catch->fp = 0;
  catch->display_list = NULL;

}


Boolean
copy_by_filename(file, dest, catch, link)
char *file ;	/* full pathname of source file */
char *dest ;	/* destination of where to copy/move */
Catch catch ;
int link ;
{
  char sdir[MAXPATHLEN] ;       /* Source directory of filename */
  char *label ;                 /* filename only */
  struct stat fstatus ;
  Boolean isdir = FALSE ;
  char buf[MAXPATHLEN+64] ;     /* command buffer */
  char destfile[MAXPATHLEN] ;	/* pathname of destination file */
  char *s ;

/* Get source directory */
 
  STRCPY(sdir, file) ;
  s = strrchr(sdir, '/') ;
  if ( !s )
    ERR_EXIT(EGET("Full pathname required")) ;
 
  if (!catch->data_label || !*catch->data_label)
  {
    label = ++s ;                 /* setup filename */
    *(--s) = 0 ;                  /* separate from src dir */
  }
  else
    label = catch->data_label;
 
/* make full filename for destination */

  sprintf(destfile, "%s/%s", dest, label) ;

/* make sure we have a unique filename */

  (void)unique_filename(destfile) ;

/* 
 * copy the file in -- be sure to quote filenames.
 * Use -r to copy folders.
 */

  SPRINTF(buf, "%s \"%s\" \"%s\"", link ? "ln -s" : "cp -r", file, destfile) ;
  if (fm_run_str(buf, TRUE))
    {
      FM_SHOWERR() ;
      return(FALSE) ;
    }
  fm_clrmsg() ;			/* clear footer */

/*
 *  If we are copying a folder, and we are displaying a tree view, then the
 *  tree node structure needs to be updated, before redisplaying the tree
 *  pane.
 */
  if ( stat(destfile, &fstatus) == 0 )
    if ( (fstatus.st_mode & S_IFMT) == S_IFDIR )
      isdir = TRUE ;

  if (Fm.treeview)
    if (isdir == TRUE)
    {
      Tree_Pane_Object *dest_node ;

      dest_node = path_to_node((WCHAR *) dest) ;
      if (dest_node != NULL)
        add_tree_entry(dest_node,   (WCHAR *) label) ;
      fm_drawtree(TRUE) ;
    }

/* Redisplay the folders affected by the move */

  if (catch)
    add_dlist(&(catch->display_list), dest, label);
  else
    display_all_folders(FM_BUILD_FOLDER, dest) ;
  return(TRUE) ;
}


Boolean
move_by_filename(file, dest, catch)
char *file ;			/* full pathname of file */
char *dest ;			/* destination of where to copy/move */
Catch catch ;
{
  int reply ;
  char sdir[MAXPATHLEN] ;       /* Source directory of filename */
  char *s ;
  char *label ;			/* filename only */
  struct stat fstatus ;
  Boolean isdir = FALSE ;
  char buf[MAXPATHLEN+64] ;	/* command buffer */

/* Get source directory */

  STRCPY(sdir, file) ;
  s = strrchr(sdir, '/') ;
  if ( !s ) 
    ERR_EXIT(EGET("Full pathname required")) ;

  label = ++s ;			/* setup filename */
  *(--s) = 0 ;  		/* separate from src dir */

/* Check to see if dropped on the starting directory */

  if ( EQUAL(sdir, dest) )
  {
    fm_msg(TRUE, EGET("Ignoring drag and drop on same folder") ) ;
    return FALSE ;
  }

/* make sure we have a unique filename */

  if ( file_exists(label, dest) )
  {
    sprintf(buf, MGET("Overwrite %s?"), label) ;
    if ( !notice(buf, "Yes", "Cancel") )
      return FALSE ;	/* user cancelled this particular drop */
  }

  SPRINTF(buf, "%s/%s", dest, label) ;

  if ((reply = do_move(file, buf)) == 0) fm_clrmsg() ;      /* Clear footer. */

  if (reply == 0)
    {

/*  If moving to/from the WB, then save/delete the old path info
 *  used for the undelete feature. If moving to the waste basket, timestamp
 *  the file with the current time. 
 */

      if (Fm.frame[WASTE])
        {
          if (EQUAL(dest, (char *) Fm.file[WASTE]->path))
            {
              save_delete_path((WCHAR *) sdir, (WCHAR *) label) ;
              (void) utimes(buf, (struct timeval *) NULL) ;
            }
          else if (EQUAL(sdir, (char *) Fm.file[WASTE]->path))
            remove_delete_path((WCHAR *) label) ;
        }

/*  If we are moving a folder, and we are displaying a tree view, then the
 *  tree node structure needs to be updated, before redisplaying the tree
 *  pane.
 */

      SPRINTF(buf, "%s/%s", dest, label) ;
      if (stat(buf, &fstatus) == 0)
        if ((fstatus.st_mode & S_IFMT) == S_IFDIR)
          isdir = TRUE ;

      if (Fm.treeview)
        if (isdir == TRUE)
          {
            Tree_Pane_Object *dest_node, *src_node ;

            src_node  = path_to_node((WCHAR *) sdir) ;
            dest_node = path_to_node((WCHAR *) dest) ;
            if (src_node  != NULL)
              remove_tree_entry(src_node, (WCHAR *) label) ;
            if (dest_node != NULL)
              add_tree_entry(dest_node,   (WCHAR *) label) ;
            fm_drawtree(TRUE) ;
          }
    }

/* Redisplay the folders affected by the move */

  if (catch) {
    add_dlist(&(catch->display_list), dest, label);
    add_dlist(&(catch->display_list), sdir, NULL);
  }
  else {
    display_all_folders(FM_BUILD_FOLDER, dest) ;
    display_all_folders(FM_BUILD_FOLDER, sdir) ;
  }

  return((reply == 0) ? TRUE : FALSE) ;
}


int
get_item_bits(sel)
Selection_requestor sel ;
{
  int  end_enum_context = -1;
  Catch catch = (Catch) xv_get(sel, XV_KEY_DATA, Catch_key) ;

  if ( !catch ) {
    DB("get_item_bits()\t Unable to get dnd catch") ;
    really_stop_dnd(sel, FALSE) ;
    return ;
  }

  xv_set(sel,
    SEL_REPLY_PROC, dnd_catch_proc,
    SEL_TYPES, 
      A->enum_item,
      catch->chosen_target, 
      A->enum_item, 
      0,

    SEL_TYPE_INDEX, 0,
      SEL_PROP_TYPE, XA_INTEGER,
      SEL_PROP_DATA, &catch->items_caught,
      SEL_PROP_FORMAT, 32,
      SEL_PROP_LENGTH, 1,
    SEL_TYPE_INDEX, 2,
      SEL_PROP_TYPE, XA_INTEGER,
      SEL_PROP_DATA, &end_enum_context,
      SEL_PROP_FORMAT, 32,
      SEL_PROP_LENGTH, 1,
    0 );
  
  DB2("get_item_bits()\t sel=%d, catch=%d\n", sel, catch) ;

/* initiate the non-blocking request */
  sel_post_req(sel); 
}


/*
 * Makes a unique filename for the dnd dropped file
 */
static void
make_dnd_filename(c, bits, len, mode)
Catch c ;
char *bits ;			/* bits */
int len ;			/* length of bits */
int mode ;			/* mode of new file to create */
{
  File_Pane_Object *tmp ;	/* setup dummy for fm.bind.c routines */
  char template[128], *file ;
  CE_ENTRY get_tns_entry_by_bits() ;
  char *get_file_template(), *ds_expand_template() ;
  char *label = NULL;
  int fd;

  /* if there is a data label, try that first.  If there is no
     usable label, and there is a filename for the transfer,
     then try to prune the leaf off of it, and use that for
     the label. */

  if (c->data_label && *c->data_label) 
    label = c->data_label;
  else if (c->src_filename && *c->src_filename) {
    char *s_ptr = c->src_filename;
    char *e_ptr = s_ptr;

    while (*e_ptr++) ;

    while ((*(e_ptr - 1) != '/') && (e_ptr != s_ptr))
      e_ptr--;

    label = e_ptr;
  }

  if (label && *label) {
    if (*label == '/') {
      strcpy(c->tmpfile, label);
    } else {
      sprintf(c->tmpfile, "%s/%s", c->destdir, label);
    }

    fd = open(c->tmpfile, O_CREAT | O_EXCL, mode);
    if (fd >= 0) {
      /* success! */
      close(fd);
      return;
    }

    /* failure - the file already existed, or there was no
       usable template.  Go try the tns template */
  }

  /* Create a dummy file pane object so a tns_entry can be gotten.
   * Get the file template associated with the tns entry.
   * Expand the template to an acual filename.
   * Finally, free up the dummy file pane object.
   */
  tmp = (File_Pane_Object *)fm_malloc((unsigned)sizeof(File_Pane_Object));
  tmp->tns_entry = get_tns_entry_by_bits((char *)bits, len) ;
  (void)get_file_template(tmp, template) ;
  FREE(tmp) ;

  file = ds_expand_template(c->destdir, (char *)template, mode) ;

  if ( !file )
    c->tmpfile[0] = NULL;
  else
  {
    strcpy(c->tmpfile, file) ;
    FREE(file) ;
  }
}


/*
 * Close temporary file where bits were written to
 */
void
close_tmp_file(catch)
Catch catch ;
{
  char	*s = strrchr(catch->tmpfile, '/');


  /* Close open pipe or file.  catch->over_file will only be set
   * if we are over an object (other than a folder) and this indicates
   * a pipe was used.
   */
  if ( catch->over_file )
    pclose(catch->fp);		/* close pipe */
  else
    fclose(catch->fp);		/* close file */

  /* redisplay if looking at the same folder where drop occurred */
  if (s && !catch->over_file) {
    s++;
    add_dlist(&(catch->display_list), catch->destdir, s);
  }

  /* we tell the source that we are all done.  */
 
  DB4("- object %d/%d received, data_label=%s, file=%s\n", 
      catch->items_caught + 1, 
      catch->num_items, 
      catch->data_label,
      catch->tmpfile);
}


/* XXX XView kludge: by an itimer to clean up the catch and selection. */

static Notify_value
clear_context_itimer_func(sr, which) 
Selection_requestor sr ;
int which;
{
	Catch  catch = (Catch) xv_get(sr, XV_KEY_DATA, Catch_key) ;

	if ( catch ) {
	  clear_context(catch, TRUE) ;
	  FREE(catch) ;
	}
	(void)xv_destroy_safe(sr) ;
	sr = NULL ;
	return(NOTIFY_DONE) ;
}


/* Huge monolithic routine that processes all the replies 
   to the questions that I ask about the current drag/drop 
   selection.  These requests are made in groups, and the 
   routine contains a state machine whose current state is stored 
   in the dnd block.  This routine updates the 
   state machine as replies, or failed replies come in.  
   Changes in state may require issuing new requests for data, 
   which are processed by this same routine.  */


/*ARGSUSED*/
int
dnd_catch_proc ( sel_req, target, type, replyBuf, len, format )
Selection_requestor sel_req;
Atom target;    		/* current atom we are checking */
Atom type;    			/* type of atom we are checking */
Xv_opaque replyBuf;    		/* ptr to converted data */
unsigned long len;    		/* length of replyBuf */
int format;    			/* data type of returned data */
{
  extern Boolean exec_drop_method() ;
  extern char *expand_filename() ;
  Pitch  pitch = (Pitch) xv_get(sel_req, XV_KEY_DATA, Pitch_key) ;
  Catch  catch = (Catch) xv_get(sel_req, XV_KEY_DATA, Catch_key) ;
  int   *err_ptr = (int *) replyBuf;
  char  *char_buf = (char *) replyBuf;
  int    old_length;
  Event  event;

  if ( !pitch && !catch ) 
  {
/*  This is a critical error -- do not call really_stop_dnd() since this
 *  will just get into an infinite loop always calling this proc.
 *  Instead, just return and let the sender time out.
 */
    if ( Fm.debug )
      FPRINTF(stderr, "Unable to get context of %s", !pitch ? "drop" : "drag" ) ;
    return ;
  }

  /* try to turn the type and target atoms into 
     some useful text for debugging. */

#ifdef DND_DEBUG
  if ( 1 )
  {
    static Selection_requestor old_sel ;
    static Catch old_catch ;
 
    fprintf(stderr,"\ndnd_catch_proc()\t sel=%d, catch=%d", sel_req, catch) ;
    if ( old_sel != 0 && old_sel != sel_req )
      fprintf(stderr, " (CHANGED)\n") ;
    else
      fprintf(stderr, "\n") ;
    fprintf(stderr, "- len = %d, format = %d, buf = %d state = %d\n", 
           len, format, err_ptr, catch->state_mask) ;
    old_sel = sel_req ;
    old_catch = catch ;
  }
#endif DND_DEBUG

  if ( Fm.debug )
  {
    char *name = NULL ;
 
    name = ( type>0 ? XGetAtomName(Fm.display, type) : "[none]" ) ;
    dout("------- Processing\n\ttype   atom (%3d) %s\n", type, name);

    name = ( target>0 ? XGetAtomName(Fm.display, target) : "[none]" ) ;
    dout("\ttarget atom (%3d) %s", target, name);
  }

  /* Simply processing the return from the termination 
     request.  No action necessary */

  if ( target == A->enum_item )
  {
/*  KLUDGE -- interupting a request causes static data to be overwritten.
 *  Hence posting a stop dnd or get next item request will screw up the
 *  current request you are working on.  Use this small state machine
 *  to wait until its safe to ask for info.
 */
    if ( catch->stop_state == TRANSFER_INTERRUPTED ||
         catch->stop_state == TRANSFER_FINISHED )
    {
      Boolean delete = FALSE ;

      /* only tell sender to delete if transfer completed and
       * this is a move operation 
       */
      if ( catch->stop_state == TRANSFER_FINISHED && !catch->copying )
        delete = TRUE ;

      catch->stop_state = DO_NOTHING ;

      if ( Fm.debug )
        dout("\n\tStopping %s dnd, transfer %s%s\n",
             catch->copying ? "copy" : "move",
             catch->stop_state == TRANSFER_FINISHED ? "finished" : "interrupted",
             delete ? ", sending DELETE back" : "") ;

      really_stop_dnd(sel_req, delete) ;
    }
    else if ( catch->stop_state == READY_TO_GET_NEXT )
    {
      if ( Fm.debug )
        dout("\tAsking for next file\n") ;

      catch->stop_state = DO_NOTHING ;
      begin_item_transfer(sel_req);
    }
    else if ( catch->stop_state == READY_TO_GET_BITS )
    {
      if ( Fm.debug )
        dout("\tAsking for bits\n") ;

      catch->stop_state = DO_NOTHING ;
      get_item_bits(sel_req);
    }
    if ( Fm.debug )
      dout("\n") ;

    return;
  }

  if (target == A->done) 
  {

/* no longer receiving dnd data -- safe to destroy selection requestor */

/* XXX XView kludge : xview is freeing the selection twice.  Put an 
 * itimer in here to stop the free until later.
 */
	struct itimerval itv;

    if ( Fm.debug )
      dout("\n\tNo longer receiving dnd data, destroying selection requester\n") ;

	/* start an itimer to do the real cleanup */
	itv.it_interval.tv_sec = 0;
	itv.it_interval.tv_usec = 0;
	itv.it_value.tv_sec = 1;
	itv.it_value.tv_usec = 0;

	(void)notify_set_itimer_func((Notify_client)sel_req,
		(Notify_func)clear_context_itimer_func, ITIMER_REAL,
		&itv, 0);

    return;
  }

  if ( len == SEL_ERROR )
  {

    if ( Fm.debug )
      dout("\treplyBuf length error") ;

    if ( (*err_ptr) == SEL_BAD_CONVERSION ) 
    {
/* a conversion of some type failed.  Mark the state variable */

      if ( Fm.debug )
        dout(", bad conversion detected, changing state variable\n") ;

      if (target == A->targets)
        catch->state_mask |= TARGET_RESPONSE;
      else if (target == A->host)
        catch->state_mask |= HOST_RESPONSE;
      else if (target == A->atm)
        catch->state_mask |= TRANSPORT_RESPONSE;
      else if (target == A->file)
        catch->state_mask |= FILE_NAME_RESPONSE;
      else if (target == A->label)
        catch->state_mask |= DATA_LABEL_RESPONSE;
    }
    else
    {
      /* Some internal error happened as a result of 
         an earlier posted request.  Tell the user and stop receiving. */

      if ( Fm.debug )
        dout(", internal error detected, stopping catch\n") ;

      switch (*err_ptr) {
        case SEL_BAD_PROPERTY :
          fm_msg(TRUE,"dnd receive error: Bad property");
          break;
        case SEL_BAD_TIME:
          fm_msg(TRUE,"dnd receive error: Bad time");
          break;
        case SEL_BAD_WIN_ID:
          fm_msg(TRUE,"dnd receive error: Bad window id");
          break;
        case SEL_TIMEDOUT:
          fm_msg(TRUE,"dnd receive error: Timed out");
          break;
        case SEL_PROPERTY_DELETED:
          fm_msg(TRUE,"dnd receive error: Property deleted");
          break;
        case SEL_BAD_PROPERTY_EVENT:
          fm_msg(TRUE,"dnd receive error: Bad property event");
          break;
      }
      catch->stop_state = TRANSFER_INTERRUPTED ;
      return;
    }
  }
  else if (type == A->incr)
  {
    if ( Fm.debug )
      dout("\tcatch->processing_stream = TRUE\n") ;

    catch->processing_stream = TRUE;
  }
  else if ((target == XA_STRING) || (target == A->text))
  {
    if ( Fm.debug )
      dout("\tData stream coming thru\n") ;

    if ((!catch->stop_hit) &&
        (len || (!len && !catch->processing_stream)))
    {
      /* The length is non-zero, so data, and 
         not the end of transmission */

      if (!catch->tmpfile[0])
      {
        if ( catch->over_file )
        {
	  /* setup drop method for pipe */
          STRCPY(catch->tmpfile, catch->drop_method) ;
          expand_filename(catch->tmpfile, catch->over_file) ;
  
          if ( Fm.debug )
            dout("\tOver file %s\n", catch->tmpfile) ;

	  /* open pipe */
	  catch->fp = popen(catch->tmpfile, "w") ;
	  if ( !catch->fp )
	  {
            if ( Fm.debug )
              dout("\tUnable to open file, stopping dnd\n") ;

            fm_msg(TRUE, EGET("Unable to open %s pipe for dnd transfer"),
                   catch->tmpfile ) ;
            catch->stop_state = TRANSFER_INTERRUPTED ;
            return;
	  }
        }
        else
        {
	  int mode;
	  int fdes = NULL ;

	  /* Make sure the directory for the catch is writable... */

          if ( Fm.debug )
            dout("\tOver folder %s\n", catch->destdir) ;

	  if (access(catch->destdir, W_OK) != 0)
	  {
            if ( Fm.debug )
              dout("\tUnable to write to folder, stopping dnd\n") ;

            fm_msg(TRUE, EGET("Unable to write to %s for dnd transfer"),
                   catch->destdir ) ;
            catch->stop_state = TRANSFER_INTERRUPTED ;
            return;
	  }
          /* Store data into a unique file in the directory */

	  mode = catch->executable ? 0777 : 0666;
          catch->executable = 0;
	  make_dnd_filename(catch, char_buf, len, mode) ;

	  if (!catch->tmpfile[0])
          {
            if ( Fm.debug )
              dout("\tUnable to create %s, stopping dnd\n", catch->tmpfile) ;

            fm_msg(TRUE, EGET("Unable to create destination file for drop.  Check permissions or disc space."));
            catch->stop_state = TRANSFER_INTERRUPTED ;
            return;
          }

          catch->fp = fopen(catch->tmpfile, "w");
          if ( !catch->fp ) 
          {
	    close(fdes);
	    unlink(catch->tmpfile);
            if ( Fm.debug )
              dout("\tUnable to open %s, stopping dnd\n", catch->tmpfile) ;
            fm_msg(TRUE, EGET("Unable to open %s file for dnd transfer"),
                   catch->tmpfile ) ;
            catch->stop_state = TRANSFER_INTERRUPTED ;
            return;
          }
        }
      }
  
      /* send bits */
      fwrite(char_buf, 1, len, catch->fp);
  
      if ( !catch->processing_stream)
      {
        close_tmp_file(catch) ;
        catch->state_mask |= BYTES_XFERRED;
      }
    }
    else if (catch->processing_stream)
    {
      /* The length was 0, so end of a data transmission */
      if ( Fm.debug )
        dout("\tData len = 0, end of data transmission\n") ;
      close_tmp_file(catch) ;
      catch->state_mask |= BYTES_XFERRED;
    }
    else
    {
      if ( Fm.debug )
        dout("\ttarget=XA_STRING or TEXT, stopping dnd\n") ;

      catch->stop_state = TRANSFER_INTERRUPTED ;
      return;
    }
  }
  else if (target == A->targets)
  {
    if (len)
    {
      if (catch->target_list && !catch->processing_stream)
      {
        FREE(catch->target_list);
        catch->target_list = NULL;
      }

      if (!catch->target_list)
      {
        catch->target_list = (Atom *) malloc(len * 4);
        memcpy((char *)catch->target_list, (char *)replyBuf, len * 4);
        if (!catch->processing_stream)
          catch->state_mask |= TARGET_RESPONSE;
      }
      else
      {
        catch->target_list = (Atom *) realloc(catch->target_list, 
                                              catch->num_targets * 4 + len * 4);
        memcpy((char *)&catch->target_list[catch->num_targets - 1], 
               (char *)replyBuf, len * 4);
      }

      if ( Fm.debug ) {
        dout("\n") ;
        print_atom_list(catch->target_list, len) ;
      }
    }
    else
    {
      if ( Fm.debug )
        dout("\tcatch->state_mask = TARGET_RESPONSE\n") ;

      catch->state_mask |= TARGET_RESPONSE;
      catch->processing_stream = FALSE;
    }

    catch->num_targets += len;
  }
  else if (target == A->atm)
  {
    if (len)
    {
      if (catch->transport_list && !catch->processing_stream)
      {
        FREE(catch->transport_list);
        catch->transport_list = NULL;
      }

      if (!catch->transport_list)
      {
        catch->transport_list = (Atom *) malloc(len * 4);
        memcpy((char *)catch->transport_list, (char *)replyBuf, len * 4);
        if (!catch->processing_stream)
          catch->state_mask |= TRANSPORT_RESPONSE;
      }
      else
      {
        catch->transport_list = (Atom *) realloc(catch->transport_list, 
					catch->num_transports * 4 + len * 4);
        memcpy((char *)&catch->transport_list[catch->num_transports - 1], 
			(char *)replyBuf, len * 4);
      }
      if ( Fm.debug ) {
        dout("\n") ;
        print_atom_list(catch->transport_list, len) ;
      }
    }
    else
    {
      if ( Fm.debug )
        dout("\tcatch->state_mask = TRANSPORT_RESPONSE\n") ;

      catch->state_mask |= TRANSPORT_RESPONSE;
      catch->processing_stream = FALSE;
    }

    catch->num_transports += len;
  }
  else if (target == A->host)
  {
    if (len)
    {
      if (catch->src_hostname && !catch->processing_stream)
      {
        FREE(catch->src_hostname);
        catch->src_hostname = NULL;
      }

      if (!catch->src_hostname)
      {
        catch->src_hostname = malloc(len + 1);
        memcpy((char *)catch->src_hostname, (char *)replyBuf, len);
        catch->src_hostname[len] = NULL;
        if (!catch->processing_stream)
          catch->state_mask |= HOST_RESPONSE;
      }
      else
      {
        old_length = strlen(catch->src_hostname);
        catch->src_hostname = (char *) realloc(catch->src_hostname, old_length + len + 1);
        memcpy((char *)&catch->src_hostname[old_length], (char *)replyBuf, len);
        catch->src_hostname[old_length + len] = NULL;
      }
      if ( Fm.debug )
        dout(" : %s\n", catch->src_hostname) ;
    }
    else
    {
      if ( Fm.debug )
        dout("\tcatch->state_mask = HOST_RESPONSE\n") ;

      catch->state_mask |= HOST_RESPONSE;
      catch->processing_stream = FALSE;
    }
  }
  else if (target == A->file)
  {
    if (len)
    {
      if (catch->src_filename && !catch->processing_stream)
      {
        FREE(catch->src_filename);
        catch->src_filename = NULL;
      }

      if (!catch->src_filename)
      {
        catch->src_filename = malloc(len + 1);
        if ( !catch->src_filename )
          fm_msg(TRUE, EGET("Unable to create catch filename")) ;
        memcpy((char *)catch->src_filename, (char *)replyBuf, len);
        catch->src_filename[len] = NULL;
        if (!catch->processing_stream)
          catch->state_mask |= FILE_NAME_RESPONSE;
        DB1("- file caught %s\n", catch->src_filename) ;
      }
      else
      {
        old_length = strlen(catch->src_filename);
        catch->src_filename = (char *) realloc(catch->src_filename, old_length + len + 1);
        if ( !catch->src_filename )
          fm_msg(TRUE, EGET("Unable to reallocate catch filename")) ;
        memcpy((char *)&catch->src_filename[old_length], (char *)replyBuf, len);
        catch->src_filename[old_length + len] = NULL;
      }
      if ( Fm.debug )
        dout("\n\t%s\n", catch->src_filename) ;
    }
    else
    {
      if ( Fm.debug )
        dout("\tcatch->state_mask = FILE_NAME_RESPONSE\n") ;

      catch->state_mask |= FILE_NAME_RESPONSE;
      catch->processing_stream = FALSE;
    }
  }
  else if (target == A->label)
  {
    if (len)
    {
      if (catch->data_label && !catch->processing_stream)
      {
        FREE(catch->data_label);
        catch->data_label = NULL;
      }

      if (!catch->data_label)
      {
        catch->data_label = malloc(len + 1);
        memcpy((char *)catch->data_label, (char *)replyBuf, len);
        catch->data_label[len] = NULL;
        if (!catch->processing_stream)
          catch->state_mask |= DATA_LABEL_RESPONSE;
      }
      else
      {
        old_length = strlen(catch->data_label);
        catch->data_label = (char *) realloc(catch->data_label, old_length + len + 1);
        memcpy((char *)&catch->data_label[old_length], (char *)replyBuf, len);
        catch->data_label[old_length + len] = NULL;
      }
      if ( Fm.debug )
        dout(" : %s\n", catch->data_label) ;
    }
    else
    {
      if ( Fm.debug )
        dout("\tcatch->state_mask = DATA_LABEL_RESPONSE\n") ;

      catch->state_mask |= DATA_LABEL_RESPONSE; 
      catch->processing_stream = FALSE;
    }
  }
  else if (target == A->execute && len >= 1)
  {
    if (format == 32) {
      catch->executable = *(int *) replyBuf;
    }
    if ( Fm.debug )
      dout(" : %d\n", catch->executable) ;
  }
  else
  {
    if ( Fm.debug )
      dout("\n\tUnknown target, ignoring\n") ;
    return;
  }

  if (catch->state_mask == RESPONSE_1)
  {
    if ( Fm.debug )
      dout("\tFirst batch of replies processed, asking for second\n") ;

    if ( !atom_in_list(XA_STRING, catch->target_list, catch->num_targets) &&
         !atom_in_list(A->atm_file, catch->transport_list, catch->num_targets) &&
         !atom_in_list(A->text, catch->target_list, catch->num_targets) )
    {
      if ( Fm.debug )
        dout("\tAtom not in target or transport list, stopping dnd\n") ;

	  /* STRING_EXTRACTION fm.message
	   * "filemgr" is the name of an application.  Translate if appropriate.
	   * The "drop" operation below means the "drag and drop" operation.
	   */
      notice_prompt(Fm.frame[0], &event,
        NOTICE_MESSAGE_STRINGS,
          MGET("The sourcing application cannot\nsend data that filemgr can operate on.\nThe drop operation has been cancelled."),
          0,
        NOTICE_BUTTON_NO, "Continue",
        0);

      catch->stop_state = TRANSFER_INTERRUPTED ;
      return;
    }

    /* if the source selection is advertising link copy as a target, it
       must be holding the clipboard, and the operation is illegal
       if the selection holder is not on the same host as the paste target */

    if (atom_in_list(A->link_copy, catch->target_list, catch->num_targets) &&
        (!atom_in_list(A->atm_file, catch->transport_list, catch->num_targets) ||
        !EQUAL((char *)Fm.hostname, catch->src_hostname)))
    {

	  /* STRING_EXTRACTION fm.message
	   * "File Managers" is the "filemgr" application.
	   * "Links" here means symbolic links.
	   */
      notice_prompt(Fm.frame[0], &event,
        NOTICE_MESSAGE_STRINGS,
          MGET("Links may not be pasted between\nFile Managers operating on different hosts.\nThe drop operation has been cancelled."),
          0,
        NOTICE_BUTTON_NO, "Continue",
        0);

      catch->stop_state = TRANSFER_INTERRUPTED ;
      return;
    }

    if (!atom_in_list(XA_STRING, catch->target_list, catch->num_targets))
      catch->chosen_target = A->text;
    else
      catch->chosen_target = XA_STRING;
  
    /* determine what sort of data we have coming */
    /* get the host name to go with the file name */
  
/*
 * 	This determines if we can transfer by filename
 */
    if ( !DND_BY_BITS &&
       atom_in_list(A->atm_file, catch->transport_list, catch->num_transports) && 
       catch->src_filename)
    {
      if ( EQUAL((char *)Fm.hostname, catch->src_hostname) )
      {
        Boolean copy = TRUE ;
	Boolean err = FALSE ;

/* life is hunky dory.  Use the file name in place. */

        if ( catch->src_filename[0] == NULL )
        {
          if ( Fm.debug )
            dout("\tBad filename received, asking for next\n") ;

          fm_msg(TRUE, "Bad filename received");
          clear_context(catch, FALSE);
          catch->stop_state = READY_TO_GET_NEXT ;
          return ;
        }

	if ( Fm.debug )
          dout("\tFile\t%s %d/%d %s to\n\t\t%s\n",
                catch->src_filename, 
		catch->items_caught, catch->num_items,
		catch->copying ? "copied" : "moved",
                catch->destdir ) ;

        if ( catch->copying )
        {
          if ( catch->over_file )
            err = !exec_drop_method(catch->src_filename, catch->destdir, 
                             catch->over_file, catch->drop_method, copy) ;
          else
            err = !copy_by_filename(catch->src_filename, catch->destdir, catch,
                                    atom_in_list(A->link_copy, catch->target_list, catch->num_targets));
        }
        else
        {
          if ( catch->over_file )
            err = !exec_drop_method(catch->src_filename, catch->destdir, 
                             catch->over_file, catch->drop_method, !copy);
          else
            err = !move_by_filename(catch->src_filename, catch->destdir, catch) ;
        }

        catch->items_caught++;

  	if ( err )
	{
          if ( Fm.debug )
		dout("\tError occurred while copying/moving the file\n") ;

	  catch->stop_state = TRANSFER_INTERRUPTED ;
	  return ;
	}
        else if (catch->items_caught < catch->num_items)
        {
          if ( Fm.debug )
		dout("\tFile caught, getting next file\n") ;
          clear_context(catch, FALSE);
          catch->stop_state = READY_TO_GET_NEXT ;
          return ;
        }
        else
        {
          if ( Fm.debug )
		dout("\tLast item caught, stopping dnd\n") ;
          catch->stop_state = TRANSFER_FINISHED ;

          display_dlist(&(catch->display_list));
          destroy_dlist(&(catch->display_list));
          return;
        }
      }
    }
    /* we have to deal with a data stream */
  
    if ( Fm.debug )
	dout("\tAsking for raw bits\n") ;

    catch->stop_state = READY_TO_GET_BITS ;
    catch->state_mask |= BYTES_REQUESTED;

    return ;
  }
  else if (catch->state_mask == RESPONSE_2)
  {

    catch->items_caught++;
    if (catch->items_caught < catch->num_items)
    {
      if ( Fm.debug )
	dout("\t??? caught, getting next ???\n") ;

      clear_context(catch, FALSE);
      catch->stop_state = READY_TO_GET_NEXT ;
      return ;
    }
    else
    {
      if ( Fm.debug )
	dout("\tLast ??? caught, stopping dnd\n") ;

      catch->stop_state = TRANSFER_FINISHED ;

      display_dlist(&(catch->display_list));
      destroy_dlist(&(catch->display_list));

      return;
    }
  }
}


/* Stop the drag and drop operation.  Converts _OL_DRAGDROP_DONE 
   on the current selection, signaling the end, and then 
   puts the rest of the application back to normal. */

int
really_stop_dnd(sel, delete)
Selection_requestor sel ;
Boolean delete ;		/* Send delete atom to sender? */
{
  DB2("really_stop_dnd(sel=%d, delete=%d)\t called\n", sel, delete);

/* Signal termination of transaction.  If delete set, then send
 * a signal to sender to delete transmitted material.
 */
  if ( delete )
    xv_set(sel, SEL_REPLY_PROC, dnd_catch_proc, 
           SEL_TYPES, A->delete, A->done, 0, 
           0);
  else
    xv_set(sel, SEL_REPLY_PROC, dnd_catch_proc, 
           SEL_TYPES, A->done, 0, 
           0);

  sel_post_req(sel);
}


#ifdef KLUDGE
/* Stop the drag and drop operation.  Converts _OL_DRAGDROP_DONE 
   on the current selection, signaling the end, and then 
   puts the rest of the application back to normal. */

set_stop_state(sel, state)
Selection_requestor sel ;
Stop_State_Type state ;
{
  Catch catch = (Catch) xv_get(sel, XV_KEY_DATA, Catch_key) ;

  catch->stop_state = state ;
  
  DB("set_stop_state()\t called\n");

/* Signal termination of transaction */
  xv_set(sel,
    SEL_REPLY_PROC, dnd_catch_proc,
    SEL_TYPES, A->done, 0,
    0);

  sel_post_req(sel);
}
#endif KLUDGE


int
resize_drop_site(canvas, paint_window)
Xv_Window canvas ;
Xv_Window paint_window ;
{
  Rect *winp ;
  Xv_drop_site ds ;

  winp = (Rect *)xv_get(canvas, CANVAS_VIEWABLE_RECT, paint_window) ;

  if ( !winp ) ERR_EXIT("Unable to get size of pixwin") ;

  /* for performance, check if there really is a change in width 
   * & height before resetting drop site.
   */

  DB("resize_drop_site()\t") ;
  DB4(" (x,y,w,h)=(%d,%d,%d,%d)\n",
      winp->r_left, winp->r_top, winp->r_width, winp->r_height ) ;

  ds = xv_get(paint_window, XV_KEY_DATA, Drop_site_key);

  if (!ds)
  {
    DB1("bogus drop site for pw %d\n", paint_window) ;
    return;
  }
  xv_set(ds,
    DROP_SITE_DELETE_REGION, NULL,	/* nullify the list first */
    DROP_SITE_REGION, winp,		/* now add drop site (one only) */
    0);
}

   
/*
 * Resizes all drop sites for a given window and its subviews 
 */ 
void 
resize_window_drop_sites(wno)
int wno ; 
{ 
  Xv_Window	pw;
  
/* Kludge - force a resize of the tree pane drop site when the main frame 
 * is resized, indicated by wno == FM_WIN.  Needed since the canvas size 
 * of the tree does not change during a frame resize, hence no repaint
 * event it generated. 
 */
  
  if ( wno == WNO_TREE || wno == FM_WIN ) 
  { 
      CANVAS_EACH_PAINT_WINDOW(Fm.tree.canvas, pw)
        resize_drop_site(Fm.tree.canvas, pw ) ; 
      CANVAS_END_EACH
  } 
 
  if ( wno != WNO_TREE ) 
  { 
      CANVAS_EACH_PAINT_WINDOW(Fm.file[wno]->canvas, pw)
        resize_drop_site(Fm.file[wno]->canvas, pw) ; 
      CANVAS_END_EACH
  } 
} 
 

/*
 * Setup and start the requestor (sel) to receive drop.
 */
int
begin_item_transfer(sel)
Selection_requestor sel ;
{
  int  end_enum_context = -1;
  Catch catch = (Catch) xv_get(sel, XV_KEY_DATA, Catch_key) ;

  if ( !catch ) {
    DB("begin_item_transfer()\t Unable to get dnd catch\n") ;
    really_stop_dnd(sel, FALSE) ;
    return ;
  }

  DB2("begin_item_transfer()\t sel=%d, catch=%d\n", sel, catch) ;
  XV_SET(sel,

/* procedure to call when selection value received */
    SEL_REPLY_PROC, dnd_catch_proc,

/* list of atom types we are requesting */
    SEL_TYPES, 
      A->enum_item,    /* begin atom */
      A->targets,
      A->host,
      A->atm, 
      A->file,
      A->execute,
      A->label,    
      A->enum_item,    /* end atom */
      0,

/* for atom 0 (A->enum_item), associate these properties with */
    SEL_TYPE_INDEX, 0,
      SEL_PROP_TYPE, XA_INTEGER,
      SEL_PROP_DATA, &catch->items_caught,
      SEL_PROP_FORMAT, 32,
      SEL_PROP_LENGTH, 1,

/* for atom 6 (A->enum_item), associate these properties with */
    SEL_TYPE_INDEX, 7,
      SEL_PROP_TYPE, XA_INTEGER,
      SEL_PROP_DATA, &end_enum_context,
      SEL_PROP_FORMAT, 32,
      SEL_PROP_LENGTH, 1,

    0 );

/* initiate the non-blocking request */
  sel_post_req(sel); 
}


/*ARGSUSED*/
static void
count_reply_proc ( sel_req, target, type, replyBuf, len, format )
Selection_requestor     sel_req;
Atom                    target;
Atom                    type;
Xv_opaque               replyBuf;
unsigned long           len;
int                     format;
{
  Catch catch = (Catch)xv_get(sel_req, XV_KEY_DATA, Catch_key) ;
  int *count_ptr = (int *) replyBuf;

  if ( !catch ) {
    DB("count_reply_proc()\t Unable to get dnd catch\n") ;
    really_stop_dnd(sel_req, FALSE) ;
    return ;
  }

  DB2("count_reply_proc()\t sel=%d, catch=%d\n", sel_req, catch) ;
  if ((len == SEL_ERROR) && ((*count_ptr) == SEL_BAD_CONVERSION))
  {
    /* a conversion of some type failed.  Mark the state variable */

    DB("count_reply_proc()\t count conversion failed\n");
    if (target == A->enum_count)
      catch->num_items = 1;
  }
  else if (len == SEL_ERROR)
  {
    /* Some internal error happened as a result of 
       an earlier posted request.  Tell the user and stop receiving. */

    DB1("replyBuf length error, internal error detected, stopping catch=%d\n", catch) ;

    switch (*count_ptr) {
      case SEL_BAD_PROPERTY :
        fm_msg(TRUE,"dnd receive error: Bad property");
        break;
      case SEL_BAD_TIME:
        fm_msg(TRUE,"dnd receive error: Bad time");
        break;
      case SEL_BAD_WIN_ID:
        fm_msg(TRUE,"dnd receive error: Bad window id");
        break;
      case SEL_TIMEDOUT:
        fm_msg(TRUE,"dnd receive error: Timed out");
        break;
      case SEL_PROPERTY_DELETED:
        fm_msg(TRUE,"dnd receive error: Property deleted");
        break;
      case SEL_BAD_PROPERTY_EVENT:
        fm_msg(TRUE,"dnd receive error: Bad property event");
        break;
    }
    really_stop_dnd(sel_req, FALSE) ;
    return;
  }
  else if (target == A->enum_count)
    catch->num_items = *count_ptr;
 
 
  DB2("count_reply_proc()\t catch(%d) had %d items\n", catch, catch->num_items);
 
  begin_item_transfer(sel_req);
}


int
load_from_dnd(sel)
Selection_requestor sel ;
{
  DB1("load_from_dnd()\t\t sel=%d\n", sel);

/* clear the left footer for new response status */
  fm_clrmsg() ;

/* Setup a mini-reply proc to get number of items in selection */
  xv_set(sel,
    SEL_TYPES, 		A->enum_count, 0,
    SEL_REPLY_PROC, 	count_reply_proc,
    0);
 
  sel_post_req(sel);	/* send off the non-blocking request */
}


static Xv_Cursor
init_folder_cursor(image)
unsigned short image[] ;
{
  Server_image sv ;

  sv = xv_create(XV_NULL, SERVER_IMAGE,
                 SERVER_IMAGE_BITS,  image,
                 SERVER_IMAGE_DEPTH, 1,
                 XV_WIDTH,           64,
                 XV_HEIGHT,          64,
                 0) ;
  return((Xv_Cursor) xv_create(XV_NULL,      CURSOR,
                            CURSOR_IMAGE, sv, 
                            CURSOR_XHOT,  20,
                            CURSOR_YHOT,  16, 
                            CURSOR_OP,    PIX_SRC ^ PIX_DST,
                            0)) ;
}


static void
init_folder_cursors()
{
  folder_drag_move_cursor    = init_folder_cursor(folder_drag_move_image) ;
  folders_drag_move_cursor   = init_folder_cursor(folders_drag_move_image) ;
  folder_drag_copy_cursor    = init_folder_cursor(folder_drag_copy_image) ;
  folders_drag_copy_cursor   = init_folder_cursor(folders_drag_copy_image) ;
  folder_accept_move_cursor  = init_folder_cursor(folder_accept_move_image) ;
  folders_accept_move_cursor = init_folder_cursor(folders_accept_move_image) ;
  folder_accept_copy_cursor  = init_folder_cursor(folder_accept_copy_image) ;
  folders_accept_copy_cursor = init_folder_cursor(folders_accept_copy_image) ;
}


Xv_Cursor
get_folder_cursor(type)
int type ;
{
  switch (type)
    {
      case OLC_FOLDER_MOVE_DRAG  : return(folder_drag_move_cursor) ;
      case OLC_FOLDER_MOVE_DROP  : return(folder_accept_move_cursor) ;
      case OLC_FOLDERS_MOVE_DRAG : return(folders_drag_move_cursor) ;
      case OLC_FOLDERS_MOVE_DROP : return(folders_accept_move_cursor) ;
      case OLC_FOLDER_COPY_DRAG  : return(folder_drag_copy_cursor) ;
      case OLC_FOLDER_COPY_DROP  : return(folder_accept_copy_cursor) ;
      case OLC_FOLDERS_COPY_DRAG : return(folders_drag_copy_cursor) ;
      case OLC_FOLDERS_COPY_DROP : return(folders_accept_copy_cursor) ;
    }
}


int
init_atoms()
{
  Xv_Server    server;

  DB("init_atoms()\t called\n") ;

  server = XV_SERVER_FROM_WINDOW(Fm.frame[0]);

  A = (Atoms)LINT_CAST(malloc(sizeof(Atoms_Object))) ;
  if ( !A ) {
    fprintf(stderr, EGET("Unable to malloc memory for Atoms struct") ) ;
    return ;
  }
  memset((char *)A, NULL, sizeof(Atoms_Object));

  A->text       = xv_get(server, SERVER_ATOM, "TEXT");
  A->incr       = xv_get(server, SERVER_ATOM, "INCR");
  A->targets    = xv_get(server, SERVER_ATOM, "TARGETS");
  A->length     = xv_get(server, SERVER_ATOM, "LENGTH");
  A->name       = xv_get(server, SERVER_ATOM, "NAME");
  A->host       = xv_get(server, SERVER_ATOM, "_SUN_FILE_HOST_NAME");
  A->file       = xv_get(server, SERVER_ATOM, "FILE_NAME");
  A->atm_file   = xv_get(server, SERVER_ATOM, "_SUN_ATM_FILE_NAME");
  A->delete     = xv_get(server, SERVER_ATOM, "DELETE");
  A->done       = xv_get(server, SERVER_ATOM, "_SUN_SELECTION_END");
  A->label      = xv_get(server, SERVER_ATOM, "_SUN_DATA_LABEL");
  A->atm        = xv_get(server, SERVER_ATOM, "_SUN_ALTERNATE_TRANSPORT_METHODS");
  A->available  = xv_get(server, SERVER_ATOM, "_SUN_AVAILABLE_TYPES");
  A->enum_count = xv_get(server, SERVER_ATOM, "_SUN_ENUMERATION_COUNT");
  A->enum_item  = xv_get(server, SERVER_ATOM, "_SUN_ENUMERATION_ITEM");
  A->execute    = xv_get(server, SERVER_ATOM, "_SUN_EXECUTABLE");
  A->link_copy  = xv_get(server, SERVER_ATOM, "_SUN_LINK_COPY");
  A->null       = xv_get(server, SERVER_ATOM, "NULL");

  init_folder_cursors() ;
}


int
create_drop_site(wno, pw)
int wno ;
Xv_Window pw ;
{
  extern void resize_window_drop_sites() ;

  if ( Drop_site_key == -1 ) 
    Drop_site_key = xv_unique_key() ;	/* dnd receive context key */

  xv_set(pw,
    XV_KEY_DATA, Drop_site_key, 
    xv_create(pw, DROP_SITE_ITEM,
      DROP_SITE_ID,     wno,
      DROP_SITE_EVENT_MASK,   DND_MOTION | DND_ENTERLEAVE,
      0),
    0);

  resize_window_drop_sites(wno);
}

/*
 *  Setup the dnd receive context (the catch)
 */
Catch
create_catch(ec)
Event_Context ec ;
{
  Catch catch ;
  int item ;
  Boolean over_name = FALSE ;	/* count if over filename? */
  extern Boolean is_dnd_object() ;
  char buf[MAXPATHLEN] ;
  char *get_drop_method() ;

  catch = (Catch)fm_malloc(sizeof(Dnd_Receive_Object));
  memset((char *)catch, NULL, sizeof(Dnd_Receive_Object));

/*  Save the destination directory where drop was intended.  If over a 
 *  folder, be sure to save it as part of path.  If over another type
 *  of item, save the item to check for a drop method later.
 *
 *  XXX: (comment from Martin Knutson).
 * 
 *       After catch->destdir has been constructed, filemgr should test
 *       for the writability of the destination directory. The drawback
 *       I see to this is there is currently no way to percolate any sort
 *       of error condition back up, and terminate the operation here, and
 *       I'm not sure how you cater for the case where you drop on a file
 *       that you have permission to modify, but you don't have write
 *       permission on the directory it resides in.  I suppose
 *       create_seln_requestor() could return a NULL selection handle as
 *       an error condition.  One could also imagine some extra logic where
 *       if you were over a file, and there was a drop method associated
 *       with the file, you would check the access permissions on the file
 *       instead of the access permissions on the directory.
 */

  if ( ec->wno == WNO_TREE )
  {

    /* we already know we are over a tree item */
    (void) fm_getpath(ec->tree_item, (WCHAR *) buf) ;
    SPRINTF(catch->destdir, "%s", buf ) ;
  }
  else
  {
    item = fm_over_item(ec->x, ec->y, over_name, ec->wno) ;
    if ( item != FM_EMPTY )
    {
      if (is_dnd_target(Fm.file[ec->wno]->object[item]))
      {
        if (Fm.file[ec->wno]->object[item]->type == FT_DIR)
          SPRINTF(catch->destdir, "%s/%s", Fm.file[ec->wno]->path,
                  Fm.file[ec->wno]->object[item]->name) ;
        else
        {
/* Save the filename and drop method of item we are over.  Be sure
 * to expand the possible filename in the drop method, and to free
 * over_file and drop_method later.
 */
          catch->over_file = strdup((char *) Fm.file[ec->wno]->object[item]->name) ;
          catch->drop_method = strdup(get_drop_method(Fm.file[ec->wno]->object[item])) ;
          if ( !catch->drop_method )
          {
            fm_msg(TRUE, EGET("Unable to find dnd filter for %s"), 
                   catch->over_file ) ;
            free(catch->over_file) ;
          }
          
          SPRINTF(catch->destdir, "%s", Fm.file[ec->wno]->path) ;
        }
      }
      else
        SPRINTF(catch->destdir, "%s", Fm.file[ec->wno]->path) ;
    }
    else
      SPRINTF(catch->destdir, "%s", Fm.file[ec->wno]->path) ;
  }

  catch->items_caught = 0 ;	/* default to 1st item */
  catch->stop_state = DO_NOTHING ;
  catch->copying = ( ec->id == ACTION_DRAG_COPY ? TRUE : FALSE ) ;

  return(catch) ;
}



Selection_requestor
create_seln_requestor(ec)
Event_Context ec ;
{
  Selection_requestor sel = NULL ;
  Catch catch = NULL ;
  Canvas canvas = NULL ;

  if ( Catch_key == -1 ) 
    Catch_key = xv_unique_key() ;	/* dnd receive context key */
  
  catch = create_catch(ec) ;
   
/* create the requestor for the dnd drop */

  canvas = ( ec->wno == WNO_TREE ? Fm.tree.canvas : Fm.file[ec->wno]->canvas) ;

  sel = xv_create(canvas, SELECTION_REQUESTOR, 
    XV_KEY_DATA, Catch_key, catch,
    0);

  DB3("create_seln_requestor(%d)\t sel=%d, catch=%d\n", ec->wno, sel, catch) ;

  return(sel) ;
}


/* This routine sets up the external appearance of the tool
   to deal with the state of owning a link back into some
   data holders space.  Thus when the user tries to save
   the data, we know to ship the bytes back to the original
   data holder. */

/*ARGSUSED*/
int
set_load_state(on)
int     on;
{
#ifdef XXX
  Menu_item       load_item;

  if (!textsw) return;

  load_item = xv_get(xv_get(textsw, TEXTSW_SUBMENU_FILE), MENU_NTH_ITEM,
2);
  if (!load_item) return;

  if (on && !load_on)
  {
    old_item_proc = (int (*)()) xv_get(load_item, MENU_NOTIFY_PROC);
    xv_set(load_item, MENU_NOTIFY_PROC, save_thru_load, 0);
    load_on = TRUE;
  }
  else if (!on && load_on)
  {
    xv_set(load_item, MENU_NOTIFY_PROC, old_item_proc, 0);
    load_on = FALSE;
  }
#endif XXX
}


/*
 * this routine (may be? is?) needed because we cannot do a blocking
 * request and still have another request come in and be processed.
 * We are about to do an INSERT_SELECTION (which is the expected response...)
 * and we need to be able to respond to the insertsion callback.
 * The one job of this routine is to clean things up, and give an error
 * if stuff failed.
 */
static void
null_proc() 
{
  DB("null_proc()\t called\n") ;
}


/*
 *  Read a file len bytes at a time.  It returns the bytes 
 *  read -- it is up to the caller to detect the file is done by 
 *  checking the bytes returned.
 */
int
get_file_contents(fp, buf, len)
FILE *fp ;
char *buf ;
int len ;
{
  int count = 0 ;
  
  count = fread(buf, 1, len, fp) ;

  return( count ) ; 
}


/*
 * Free up all the memory associated with the pitch (dnd send context).
 */
void
cleanup_pitch(p)
Pitch p ;
{
  int i ;

  if (!p)
    return;

  DB1("cleanup_pitch(%d)\t freeing memory\n", p) ;

  for (i=0; i< p->num_items; i++)
  {
    if ( p->files[i].name )       FREE(p->files[i].name) ;
    if ( p->files[i].data_label ) FREE(p->files[i].data_label) ;
  }
  if ( p->files ) FREE(p->files) ;
  if ( p ) FREE(p) ;

  delete_from_plist(&Pitch_list, p);

}


/*
 * Free up all the memory associated with the dnd object
 */
void
destroy_dnd_object(dnd)
Dnd dnd ;
{
  Pitch p = (Pitch) xv_get(dnd, XV_KEY_DATA, Pitch_key ) ;

  if ( p ) 
    cleanup_pitch( p ) ;
  p = NULL ;
  XV_SET(dnd, XV_KEY_DATA, Pitch_key, p, 0 ) ;

  (void)xv_destroy_safe( dnd ) ;
}


/*
 *  The convert proc is called whenever someone makes a request to the dnd
 *  selection.  Two cases we handle within the convert proc: DELETE and
 *  _SUN_SELECTION_END.  Everything else we pass on to the default convert
 *  proc which knows about our selection items.
 */
int
dnd_convert(seln, type, data, length, format)
Selection_owner seln;
Atom *type;
Xv_opaque *data;
long *length;
int *format;
{
/* XXXX bug fix in svr4 */
  static int length_buf;
  static Atom target_list[16];
  static Atom types_list[2];
  Pitch p = (Pitch) xv_get(seln, XV_KEY_DATA, Pitch_key ) ;
  char *name ;			/* atom's name */
  char *s = NULL ;

  if ( !p )
  {
    if ( Fm.debug )
      FPRINTF(stderr, EGET("Unable to get context of drop") ) ;
    return(FALSE) ;
  }

  /* try to turn the type and target atoms into
     some useful text for debugging. */


  DB2("\ndnd_convert() sel=%d, pitch=%d\n", seln, p);

  if ( Fm.debug )
  {

    name = ( *type>0 ? XGetAtomName(Fm.display, *type) : "[none]" ) ;
    dout("------- Converting\n\ttype atom (%d) %s", *type, name);
  }

  /* Interesting sidelight here.  You cannot simply set the type
     in the reply to the type requested.  It must be the actual
     type of the data returned.  HOST_NAME, for example would
     be returnd as type STRING. */
 
  if (*type == A->done)
  {

/* Destination has told us it has completed the drag and drop 
 * transaction.  We should respond with a zero-length NULL reply.  
 */
    /* Yield ownership of the selection */

    /* XXX seln = dnd_object? */

    /* in the case of the clipboard, we don't necessarily want to 
       automatically yield ownership.  Let someone else come and 
       get it. */

    if (xv_get(seln, SEL_RANK) != xv_get(XV_SERVER_FROM_WINDOW(Fm.frame[0]), SERVER_ATOM, "CLIPBOARD")) {
      xv_set(seln, SEL_OWN, False, 0);
 
      if ( Fm.debug )
        dout("\n\tdnd drop completed\n") ;

      cleanup_pitch(p) ;
      p = NULL ;
      XV_SET(seln, XV_KEY_DATA, Pitch_key, p, 0 ) ;
    }
    *format = 32;
    *length = 0;
    *data   = NULL;
    *type   = A->null;
    return(TRUE);
  }
  else if (*type == A->enum_count)
  {
    if ( Fm.debug ) 
      dout(" : %d\n", p->num_items);

    length_buf = p->num_items ;
    *format = 32;
    *length = 1;
    *type = XA_INTEGER;
    *data = (Xv_opaque) &length_buf;
    return(TRUE);
  }
  else if (*type == A->enum_item)
  {
    Sel_prop_info *spi = NULL ;

    spi = (Sel_prop_info *)xv_get(seln, SEL_PROP_INFO) ;
    if ( !spi || spi->length != 1 || 
         spi->format != 32 || spi->type != XA_INTEGER )
    {
/* if the length is not at least 2, format 32 then give up */
      p->item = 0 ;	/* default to 1st item */
    }
    else 
    {
/*  The catcher will signal he is done with an item by returning 
 *  a value of -1.  Set to 0 so we will always return data, just in case.
 */
      p->item = *(unsigned *)spi->data ;
      if ( p->item < 0 ) 
        p->item = 0 ;	/* default to 1st item */
    }

    if ( spi ) FREE(spi) ;

    if ( Fm.debug ) 
      dout(" : %d\n", p->item);

    *format = 32;
    *length = 0;
    *type = XA_INTEGER;
    *data = 0 ;
    return(TRUE);
  }
  else if (*type == A->delete)
  {
    int i ;

    /* 
     * If we are moving bits, then we need to delete the original items.
     * When moving/copying by filename, files are already gone.
     */
 
    if ( Fm.debug )
      dout("\n\tdeleting files\n") ;

/*  If the wastebasket exists, then delete the files to there, in case
 *  the user wishes to get them back.
 */

    for (i = 0; i < p->num_items; i++) {
      if (access(p->files[i].name, F_OK) == 0) {
        if (Fm.confirm_delete)
          {
            if (Fm.frame[WASTE] == NULL)
              fm_create_wastebasket();
  
            if (!move_by_filename(p->files[i].name, (char *) Fm.file[WASTE]->path, NULL))
              fm_msg(TRUE, EGET("Did not place \"%s\" in wastebasket"),
                   p->files[i].name ) ;

          }
        else
          {

/*  Just erase the files -- if they do not exist then ignore the error
 *  message. Put out other error messages though.
 */

            if (unlink(p->files[i].name) && errno != ENOENT)
              perror("filemgr") ;
          }
        }
    }

    *format = 32;
    *length = 0;
    *data = NULL;
    *type = A->null;
    return(TRUE);
  }
  else if (*type == A->length)
  {
    if ( Fm.debug ) 
      dout(" : %d\n", p->files[p->item].size) ;

    length_buf = p->files[p->item].size ;
    *format = 32;
    *length = 1;
    *type = XA_INTEGER;
    *data = (Xv_opaque) &length_buf;
    return(TRUE);
  }
  else if (*type == A->length)
  {
    if (p->link_copy) {
      length_buf = 1 ;
      *format = 32;
      *length = 1;
      *type = XA_INTEGER;
      *data = (Xv_opaque) &length_buf;
      return(TRUE);
    }
  }
  else if (*type == A->host)
  {
    /* Return the hostname that the application is running on */
 
    if ( Fm.debug ) 
      dout(" : %s\n", Fm.hostname) ;

    *format = 8;
    *length = strlen((char *)Fm.hostname);
    *data = (Xv_opaque)Fm.hostname;
    *type = XA_STRING;
    return(TRUE);
  }
  else if (*type == A->name)
  {
    /* Return the hostname that the application is running on */
 
    if ( Fm.debug ) 
      dout(" : %s\n", Fm.hostname) ;

    *format = 8;
    *length = strlen((char *)Fm.hostname);
    *data = (Xv_opaque)Fm.hostname;
    *type = XA_STRING;
    return(TRUE);
  }
  else if (*type == A->file)
  {
    /* Return the full pathname of the file being transferred */
 
    if ( Fm.debug ) 
      dout("\n\t%s\n", p->files[p->item].name) ;

    *format = 8;
    *length = strlen(p->files[p->item].name) ;
    *data = (Xv_opaque)p->files[p->item].name ;
    *type = XA_STRING;
    return(TRUE);
  }
  else if (*type == A->label)
  {
    /* Return the basename of the file being transferred */
 
    if ( Fm.debug ) 
      dout(" : %s\n", p->files[p->item].data_label) ;

    *format = 8;
    *length = strlen(p->files[p->item].data_label);
    *data = (Xv_opaque)p->files[p->item].data_label ;
    *type = XA_STRING;
    return(TRUE);
  }
  else if (*type == A->execute)
  {
    static executable;

    executable = p->files[p->item].type == FT_APP ? 1 : 0;

    if ( Fm.debug ) 
      dout(" : %s\n", executable ? "true" : "false") ;

    *format = 32;
    *length = 1;
    *data = (Xv_opaque) &executable;
    *type = XA_INTEGER;
  }
  else if (*type == A->targets)
  {
    static int i ;		/* keep around after function exits */
 
    /* This request should return all of the targets
       that can be converted on this selection.  This
       includes the types, as well as the queries that
       can be issued. */
   
    *format = 32;
    *type = XA_ATOM;
    i = 0 ;
    target_list[i++] = XA_STRING;
    target_list[i++] = A->text;
    target_list[i++] = A->delete;
    target_list[i++] = A->targets;
    target_list[i++] = A->host;
    target_list[i++] = A->length;
    target_list[i++] = A->done;
    target_list[i++] = A->atm;
    target_list[i++] = A->enum_item;
    target_list[i++] = A->enum_count;
    target_list[i++] = A->label;
    target_list[i++] = A->file;
    target_list[i++] = A->atm_file;
    target_list[i++] = A->execute;
    if (p->link_copy)
      target_list[i++] = A->link_copy;
    *length = i ;

    if ( Fm.debug ) {
      dout("\n") ;
      print_atom_list(target_list, i) ;
    }

    *data = (Xv_opaque) target_list;
    return(TRUE);
  }
  else if (*type == A->atm)
  {
    static int i ;		/* keep around after function exits */

    *format = 32;
    *type = XA_ATOM;
    i = 0 ;
    types_list[i++] = A->atm_file;
    *length = i ;
    *data = (Xv_opaque) types_list;

    if ( Fm.debug ) {
      dout("\n") ;
      print_atom_list(types_list, i) ;
    }

    return(TRUE);
  }
  else if (*type == A->available)
  {
    static int i ;		/* keep around after function exits */

    /* This target returns all of the data types that
       the holder can convert on the selection. */

    s = ( p->files[p->item].type_name_atom>0 ? 
          XGetAtomName(Fm.display, p->files[p->item].type_name_atom):"[none]" );

    *format = 32;
    *type = XA_ATOM;
/* send _SUN_TYPE_<tns entry> atom first for brain-dead mailtool */
    i = 0 ;
    types_list[i++] = p->files[p->item].type_name_atom ;
    types_list[i++] = XA_STRING;
    *length = i ;
    *data = (Xv_opaque) types_list;

    if ( Fm.debug ) {
      dout("\n") ;
      print_atom_list(types_list, i) ;
    }

    return(TRUE);
  }
  else if ( (*type == XA_STRING) || (*type == A->text) ||
            (*type == p->files[p->item].type_name_atom ) )
  {
    /* if the number of bytes will fit into one buffer, then we just
       ship the whole thing at once.  If it is greater that the
       size of a buffer, we need to go into sending INCR messages. */
   
    if ( !p->bitsending )
    {
      if ( p->files[p->item].type == FT_DIR ) {
        fm_msg(TRUE, EGET("You cannot drag folders to the other application")) ;
        return(0) ;
      }
      else if ( p->files[p->item].type == FT_SYS ) {
        fm_msg(TRUE, EGET("You cannot drag system files to the other application")) ;
        return(0) ;
      }
      else if ( p->files[p->item].type != FT_APP &&
                p->files[p->item].type != FT_DOC ) {
        fm_msg(TRUE, EGET("You can only drag applications and documents to the other application")) ;
        return(0) ;
      }

      if ( Fm.debug ) 
        dout("\n\ttrying to open %s\n", p->files[p->item].name) ;

      if ( (p->fp=fopen(p->files[p->item].name, "r")) == NULL ) {
        fm_msg(TRUE, EGET("Unable to open %s file for dnd transfer"),
               p->files[p->item].name ) ;
        return(FALSE) ;
      }

      if ( p->files[p->item].size <= MIN(XFER_BUFSIZ - 1, *length) )
      {
   
        /* It all fits, ship without using INCR */
   
        p->files[p->item].size = get_file_contents(p->fp, 
                                   p->xfer_buf, MIN(XFER_BUFSIZ, *length) ) ;

        if ( Fm.debug ) 
          dout("\tsending bits all at once, size=%d\n", p->files[p->item].size) ;

        fclose(p->fp) ;

        *format = 8;
        *length = p->files[p->item].size ;
        *data = (Xv_opaque)p->xfer_buf;
   
        if (*type == A->text)
          *type = p->files[p->item].type_name_atom ;
   
        return(TRUE);
      }
      else
      {
        /* Too big.  Set up for shipping the stream as chunks of data */
   
        if ( Fm.debug ) 
          dout("\n\ttoo big to ship at once, start asking for %d chunks\n",
               p->files[p->item].size ) ;

        length_buf = p->files[p->item].size ;
        *type = A->incr;
        *length = 1;
        *format = 32;
        *data = (Xv_opaque) &length_buf;
        p->bitsending = TRUE;
        return(TRUE);
      }
    }
    else
    {
      /* Auxilliary request for more data */

      p->files[p->item].size = get_file_contents(p->fp, 
                                 p->xfer_buf, MIN(XFER_BUFSIZ, *length) ) ;

      if ( Fm.debug ) 
        dout("\n\tsending bits, chunk size=%d\n", p->files[p->item].size) ;

      *length = p->files[p->item].size ;
      *format = 8;
      *data = (Xv_opaque)p->xfer_buf;
 
      if (*type == A->text)
        *type = p->files[p->item].type_name_atom ;
   
      if ( *length == 0 )
      {
        p->bitsending = FALSE;
        fclose(p->fp) ;
      }
      return(TRUE);
    }
  }
  else
  {
    if ( Fm.debug ) 
      dout("\n\tlet the default convert proc take this\n") ;

    /* Let the default convert procedure deal with the request */
    return(sel_convert_proc(seln, type, data, (unsigned long *) length, format));
  }
/*NOTREACHED*/
}      
 

/*
 *  Return the number of selected items in a window
 */
int
number_selected_items(wno)
int wno ;
{
  register File_Pane_Object **curr, **end ;  /* file pane object ptrs */
  register int cnt = 0 ;

  curr = Fm.file[wno]->object ;
  end  = Fm.file[wno]->object + Fm.file[wno]->num_objects ;

  for (; curr != end; curr++ )
    if ( (*curr)->selected ) 
      cnt++ ;

  return(cnt) ;
}


/*
 *  setup the pitch (dnd send object) with selected items info.
 */
static void
setup_tree_dnd_selections(ec, pitch, cut)
Event_Context ec ;
Pitch pitch ;
int cut;
{
  register Tree_Pane_Object *t ;
  char *type_name, buf[MAXPATHLEN] ;
  register int cnt = 0 ;
  extern char *get_default_type_name() ;
  char *s_ptr, *b_ptr;
  Xv_Server server = XV_SERVER_FROM_WINDOW(Fm.frame[FM_WIN]);

  /* In the case of a cut operation, some funny things have to go on here.
     The data label has to be set to the old name, the file needs to me
     renamed to "..filename", and the new filename inserted into the
     pitch list.  When the selection later gets lost, all the files in the
     pitch list will be cleaned up.

     An additional little item to remember.  Files that have pathnames
     that begin with /tmp_mnt/... get changed over to /net/... so that the
     automounter will be able to find them again later.  When this is all
     said and done, we need to remember to refresh the folder and tree
     panes */

  pitch->num_items = 1 ;
  pitch->files = (Pitch_File_Object *)
                 calloc(pitch->num_items, sizeof(Pitch_File_Object)) ;

  if ( !pitch->files )
  {
    fm_msg(TRUE, EGET("Unable to setup tree pane dnd selections") ) ;
    pitch->num_items = 0 ; 
    return ;
  }

  t = ec->tree_item ;
  fm_getpath(t, (WCHAR *) buf) ;
	      
  /* get rid of /tmp_mnt/ */

  if (strncmp((char *) buf, "/tmp_mnt/net", 12) == 0)
    s_ptr = buf + 8;
  else
    s_ptr = buf;

  if (cut) {

  /* move the directory in question to ..directory, and save it in the
     pitch */

    pitch->files[cnt].name = (char *)fm_malloc(strlen(s_ptr)+4);
    SPRINTF(pitch->files[cnt].name, "%s", s_ptr) ;
    b_ptr = pitch->files[cnt].name + strlen(s_ptr) + 2;
    while (*(b_ptr - 2) != '/') {
      *b_ptr = *(b_ptr - 2);
      b_ptr--;
    }

    *b_ptr = '.';
    *(b_ptr - 1) = '.';

    rename(pitch->files[cnt].name, s_ptr);

/*  If we've deleted a folder and we are displaying a tree view, then the
 *  tree node structure needs to be updated, before redisplaying the path/
 *  tree pane. It's done here, rather then where drawtree is set, just in
 *  case the delete failed.
 */
    if (Fm.treeview) 
    {
        Tree_Pane_Object *src_node ;

        *(b_ptr - 2) = NULL;

        src_node  = path_to_node((WCHAR *) s_ptr) ;
        if (src_node  != NULL)
        {
          remove_tree_entry(src_node, (WCHAR *) (b_ptr + 1)) ;
          fm_drawtree(TRUE);
        }
    }

  } else {
    pitch->files[cnt].name = (char *)fm_malloc(strlen(s_ptr)+2);
    SPRINTF(pitch->files[cnt].name, "%s", s_ptr) ;
  }

  pitch->files[cnt].data_label = strdup((char *)t->name) ;
  pitch->files[cnt].size = 0 ;		/* folders are sent w/o a size */
  pitch->files[cnt].wno   = ec->wno ;
  pitch->files[cnt].index = FT_UNCHECKED ;
  type_name = get_default_type_name(FT_DIR) ;
  if ( type_name )
  {
    SPRINTF(buf, "%s%s", "_SUN_TYPE_", type_name) ;
    pitch->files[cnt].type_name_atom = xv_get(server, SERVER_ATOM, buf) ;
  }
  else
    pitch->files[cnt].type_name_atom = A->null ;
}


/*
 *  setup the pitch (dnd send object) with selected file pane objects
 */
static void
setup_file_dnd_selections(ec, pitch, cut)
Event_Context ec ;
Pitch pitch ;
int cut;
{
  extern char *get_type_name() ;
  register File_Pane_Object **curr, **end ;  /* file pane object ptrs */
  register int cnt = 0, obj = 0 ;
  int i ;
  char *s, buf[128], buf1[MAXPATHLEN] ;
  char *s_ptr;
  int found_selection;
  int redraw_tree = FALSE;
  Xv_Server server = XV_SERVER_FROM_WINDOW(Fm.frame[0]);

  /* In the case of a cut operation, some funny things have to go on here.
     The data label has to be set to the old name, the file needs to me
     renamed to "..filename", and the new filename inserted into the
     pitch list.  When the selection later gets lost, all the files in the
     pitch list will be cleaned up.

     An additional little item to remember.  Files that have pathnames
     that begin with /tmp_mnt/... get changed over to /net/... so that the
     automounter will be able to find them again later.  When this is all
     said and done, we need to remember to refresh the folder and tree
     panes */

  pitch->num_items = 0 ;
  for (i = 0; i < Fm.num_win; i++)
    pitch->num_items += number_selected_items(i) ;

  pitch->files = (Pitch_File_Object *)
                 calloc(pitch->num_items, sizeof(Pitch_File_Object)) ;

  if ( !pitch->files )
  {
    fm_msg(TRUE, EGET("Unable to setup file pane dnd selections") ) ;
    pitch->num_items = 0 ; 
    return ;
  }

  for (i = 0; i < Fm.num_win; i++)
    {
      obj = 0 ;
      found_selection = FALSE;
      curr = Fm.file[i]->object ;
      end  = Fm.file[i]->object + Fm.file[i]->num_objects ;

      for (; curr != end; curr++)
        {
          if ((*curr)->selected)
            {  
	      /* get rid of /tmp_mnt/ */

	      if (strncmp((char *) Fm.file[i]->path, "/tmp_mnt/net", 12) == 0)
		s_ptr = (char *) Fm.file[i]->path + 8;
	      else
		s_ptr = (char *) Fm.file[i]->path;

	      if (cut) {

		/* move the file in question to ..file, and save it in the
		   pitch */

                pitch->files[cnt].name = (char *)
                                fm_malloc(strlen((char *) (*curr)->name) +
                                          strlen(s_ptr) + 4) ;
                SPRINTF(pitch->files[cnt].name, "%s/..%s", 
                        s_ptr, (*curr)->name) ;
                SPRINTF(buf1, "%s/%s", 
                        s_ptr, (*curr)->name) ;
		rename(buf1, (char *) pitch->files[cnt].name);


/*  If we've deleted a folder and we are displaying a tree view, then the
 *  tree node structure needs to be updated, before redisplaying the path/
 *  tree pane. It's done here, rather then where drawtree is set, just in
 *  case the delete failed.
 */
                if (((*curr)->type == FT_DIR) && Fm.treeview) 
                {
                  Tree_Pane_Object *src_node ;

                  src_node  = path_to_node((WCHAR *) Fm.file[i]->path) ;
                  if (src_node  != NULL)
                  {
                    remove_tree_entry(src_node, (WCHAR *) (*curr)->name) ;;
                    redraw_tree = TRUE;
                  }
                }
	      } else {
                pitch->files[cnt].name = (char *)
                                fm_malloc(strlen((char *) (*curr)->name) +
                                          strlen(s_ptr) + 2) ;
                SPRINTF(pitch->files[cnt].name, "%s/%s", 
                        s_ptr, (*curr)->name) ;
	      }
              pitch->files[cnt].data_label = strdup((char *)(*curr)->name) ;
              pitch->files[cnt].size = (*curr)->size ;
              pitch->files[cnt].type = (*curr)->type ;
              pitch->files[cnt].wno   = i ;
              pitch->files[cnt].index = obj ;
              s = get_type_name(*curr) ;
              if (s)
                {
                  SPRINTF(buf, "%s%s", "_SUN_TYPE_", s) ;
                  pitch->files[cnt].type_name_atom =
                    xv_get(server, SERVER_ATOM, buf) ;
                }
              else pitch->files[cnt].type_name_atom = A->null ;
              cnt++ ;
	      found_selection = TRUE;
            }  
          obj++ ;
        }

      if (cut && found_selection) {
        display_all_folders(FM_NEW_FOLDER, (char *) Fm.file[i]->path) ;
        display_all_folders(FM_BUILD_FOLDER, (char *) Fm.file[i]->path) ;
      }

      if (redraw_tree)
        fm_drawtree(TRUE);
    }
}


/*
 *  Setup the dnd send context.
 */
Pitch
create_pitch(ec, cut)
Event_Context ec ;
int cut;
{
  Pitch pitch ;

  pitch = (Pitch)fm_malloc(sizeof(Dnd_Send_Object));
  memset((char *)pitch, NULL, sizeof(Dnd_Send_Object));

  pitch->item = 0 ;		/* default to 1st item */
  pitch->cut_to_clipboard = cut;

  if ( ec->wno == WNO_TREE )
    setup_tree_dnd_selections(ec, pitch, cut) ;
  else
    setup_file_dnd_selections(ec, pitch, cut) ;

#ifdef DND_DEBUG
  if ( 1 )
  {
    int i ;

    fprintf(stderr, "- pitch=%d, hostname=%s", pitch, Fm.hostname ) ;
    fprintf(stderr, "- pitch drag items:\n") ;
    for (i=0; i<pitch->num_items; i++)
      fprintf(stderr, "  file %3d: size=%8d, name=%s\n",
        i, pitch->files[i].size, pitch->files[i].data_label ) ;
  }
#endif DND_DEBUG

  add_to_plist(&Pitch_list, pitch);

  return(pitch) ;
}


/*
 *  Create the dnd send object, including the context of the send.
 */
Dnd
create_dnd_object(ec)
Event_Context ec ;
{
  Boolean isfolder = TRUE ;
  Dnd dnd_object ;
  Xv_Cursor cursor, acursor ;
  Pitch pitch ;

  DB("\ncreate_dnd_object() called\n") ;

  if ( Pitch_key == -1 ) 
    Pitch_key = xv_unique_key() ;	/* dnd sender context key */
   
  pitch  = create_pitch(ec, FALSE) ;

  if (ec->wno >= 0)
    isfolder = (Fm.file[ec->wno]->object[ec->item]->type == FT_DIR) ;
  cursor = get_drag_cursor(isfolder, ec->control, (pitch->num_items > 1) ) ;
  acursor = get_accept_cursor(isfolder, ec->control, (pitch->num_items > 1) ) ;
  if ( !cursor )
    return(NULL) ;

  if ( ec->wno == WNO_TREE )
    dnd_object = (Dnd)xv_create(Fm.tree.canvas, DRAGDROP,
      SEL_CONVERT_PROC, dnd_convert,
      DND_TYPE, ( ec->control ? DND_COPY : DND_MOVE ),
      XV_KEY_DATA, Pitch_key, pitch,
      DND_CURSOR, cursor,
      DND_ACCEPT_CURSOR, acursor,
      0) ;
  else
    dnd_object = (Dnd)xv_create(Fm.file[ec->wno]->canvas, DRAGDROP,
      SEL_CONVERT_PROC, dnd_convert,
      DND_TYPE, ( ec->control ? DND_COPY : DND_MOVE ),
      XV_KEY_DATA, Pitch_key, pitch,
      DND_CURSOR, cursor,
      DND_ACCEPT_CURSOR, acursor,
      0) ;
 
  if ( !dnd_object )
    fm_msg(TRUE, EGET("Unable to create drag and drop object") ) ;
 
  return (dnd_object) ;
}


void
scroll_to_file_and_select(dir, file)
char *dir, *file ;
{
  File_Pane_Object **curr, **end ;
  int n, w ;

  for (w = 0; w < Fm.num_win; w++)
    if ((char *) Fm.file[w]->path != NULL)
      if (EQUAL(dir, (char *) Fm.file[w]->path))
        {
          n = 0 ;
          end = Fm.file[w]->object + Fm.file[w]->num_objects ;
          for (curr = Fm.file[w]->object; curr != end; curr++, n++)
            {
              if (EQUAL((char *) (*curr)->name, file))
                {
                  Fm.file[w]->object[n]->selected = TRUE ;
                  draw_ith(n, w) ;
                  fm_scroll_to(n, w) ;
                }
            }
        }
}

void
add_dlist(d_list, dirname, new_file)

struct Dnd_Display_Struct 	**d_list;
char		*dirname;
char		*new_file;

{
  struct Dnd_Display_Struct	*s_ptr, *b_ptr;

#ifdef DND_DEBUG
    fprintf(stderr, "enter add_dlist\n");
#endif

  if (!dirname)
    return;

  if (!*d_list) {

#ifdef DND_DEBUG
    fprintf(stderr, "adding folder %s\n", dirname);
    if (new_file) fprintf(stderr, "adding file %s\n", new_file);
#endif

    s_ptr = *d_list = (struct Dnd_Display_Struct *) 
      calloc(1, sizeof(struct Dnd_Display_Struct));
    s_ptr->dir_name = strdup(dirname);
    if (new_file)
      s_ptr->justify = strdup(new_file);
    s_ptr->next = NULL;
  } else {
    s_ptr = *d_list;
    b_ptr = s_ptr;

    while (s_ptr) {
      if (!strcmp(b_ptr->dir_name, dirname)){
        if (new_file) {
          if (b_ptr->justify)
            free(b_ptr->justify);
  
          b_ptr->justify = strdup(new_file);
        }
        return;
      } else {
	b_ptr = s_ptr;
	s_ptr = s_ptr->next;
      }
    }

#ifdef DND_DEBUG
    fprintf(stderr, "adding folder %s\n", dirname);
    if (new_file) fprintf(stderr, "adding file %s\n", new_file);
#endif

    s_ptr = b_ptr->next = (struct Dnd_Display_Struct *) 
      calloc(1, sizeof(struct Dnd_Display_Struct));
    s_ptr->dir_name = strdup(dirname);
    if (new_file)
      s_ptr->justify = strdup(new_file);
    s_ptr->next = NULL;
  }
}

void
destroy_dlist(d_list)

struct Dnd_Display_Struct	**d_list;

{
  struct Dnd_Display_Struct	*s_ptr = *d_list;
  struct Dnd_Display_Struct	*n_ptr = s_ptr;

  while (s_ptr) {
    if (s_ptr->dir_name)
      free(s_ptr->dir_name);

    if (s_ptr->justify)
      free(s_ptr->justify);
    n_ptr = s_ptr->next;
    free(s_ptr);
    s_ptr = n_ptr;
  }

  *d_list = NULL;
}

void
display_dlist(d_list)

struct Dnd_Display_Struct	**d_list;

{
  struct Dnd_Display_Struct	*s_ptr = *d_list;

  while (s_ptr) {

#ifdef DND_DEBUG
    fprintf(stderr, "redisplaying folder %s\n", s_ptr->dir_name);
#endif

    display_all_folders(FM_NEW_FOLDER, s_ptr->dir_name) ;
    display_all_folders(FM_BUILD_FOLDER, s_ptr->dir_name) ;
    if (s_ptr->justify)
      scroll_to_file_and_select(s_ptr->dir_name, s_ptr->justify);
    s_ptr = s_ptr->next;
  }
}

void
add_to_plist(pitch_list, pitch)

struct Pitch_List_Struct	**pitch_list;
Pitch				pitch;

{
  if (*pitch_list == NULL) {
    *pitch_list = (struct Pitch_List_Struct *) calloc(sizeof(struct Pitch_List_Struct), 1);
    (*pitch_list)->right = NULL;
    (*pitch_list)->left = NULL;
    (*pitch_list)->pitch = pitch;
  } else {
    struct Pitch_List_Struct	*tmp = *pitch_list;
    while (tmp->right) {
      if (tmp->pitch == pitch) {
        return;
      }
      tmp = tmp->right;
    }
    tmp->right = (struct Pitch_List_Struct *) calloc(sizeof(struct Pitch_List_Struct), 1);
    tmp->right->left = tmp;
    tmp->right->right = NULL;
    tmp->right->pitch = pitch;

  }
}

void
delete_from_plist(pitch_list, pitch)

struct Pitch_List_Struct 	**pitch_list;
Pitch				pitch;

{
  struct Pitch_List_Struct *p_ptr = *pitch_list;

  do {
    if (p_ptr->pitch == pitch) {

      if (p_ptr == *pitch_list) 
        *pitch_list = p_ptr->right;
      else 
         p_ptr->left->right = p_ptr->right;

      if (p_ptr->right)
        p_ptr->right->left = p_ptr->left;

      free(p_ptr);
      return;
    }
    else
      p_ptr = p_ptr->right;

  } while (p_ptr) ;

}

compare_with_plist(file)

char	*file;

{
  struct Pitch_List_Struct 	*pitch_list = Pitch_list;

  while (pitch_list) {

    int file_count = pitch_list->pitch->num_items;
    int i;
    Pitch_File_Object *object_set = pitch_list->pitch->files;

    for (i = 0; i < file_count; i++)
      if (strcmp(object_set[i].name, file) == 0) return(TRUE) ;

    pitch_list = pitch_list->right;
  }
  return(FALSE);
}

paste_like_dnd_from_menu(menu, menu_item)

Menu menu;
Menu_item menu_item;

{
  Event_Context ec, setup_event_context() ;
  Event *event = (Event *) xv_get(menu, MENU_FIRST_EVENT);
  int wno = xv_get(menu, MENU_CLIENT_DATA);

  ec = setup_event_context(Fm.frame[wno], event) ;
  ec->x = ec->y = -1 ;

  paste_like_dnd(ec);
}

paste_like_dnd(ec)

Event_Context ec ;

{
  Selection_requestor sel = NULL ;
  Catch catch = NULL ;
  Canvas canvas = NULL ;
  Selection_requestor      shelf_requestor = 0;

  if ( Catch_key == -1 ) 
    Catch_key = xv_unique_key() ;	/* dnd receive context key */

  ec->id = ACTION_DRAG_COPY;
  
  catch = create_catch(ec) ;
   
/* create the requestor for the dnd drop */

  canvas = ( ec->wno == WNO_TREE ? Fm.tree.canvas : Fm.file[ec->wno]->canvas) ;

/*  if (!shelf_requestor) */
    shelf_requestor = xv_create(canvas, SELECTION_REQUESTOR, 
         SEL_RANK,    xv_get(XV_SERVER_FROM_WINDOW(Fm.frame[0]), SERVER_ATOM, "CLIPBOARD"),
         SEL_REPLY_PROC, dnd_catch_proc,
         XV_KEY_DATA, Catch_key, catch,
         0);

  load_from_dnd(shelf_requestor);

}

lose_clipboard(selection)

Selection_owner	selection;

{
  Pitch p = (Pitch) xv_get(selection, XV_KEY_DATA, Pitch_key);
  int i;
  struct stat statbuf;
  char buf[MAXPATHLEN];

  if (p->cut_to_clipboard)
  {
    /* all the files in this pitch were put there thru the action
       of a "cut".  When the selection is taken by someone else, the
       files may be cleaned up */

    for (i = 0; i < p->num_items; i++)
    {
      stat(p->files[i].name, &statbuf);
      if (S_ISDIR(statbuf.st_mode))
      {
        Tree_Pane_Object *src_node ;
        char	buf[MAXPATHLEN];
        char    *s;

        sprintf(buf, "rm -rf \"%s\"", p->files[i].name);
        if (fm_run_str(buf, TRUE)) FM_SHOWERR() ;

        STRCPY(buf, p->files[i].name);
        s = strrchr(buf, '/') ;
        *s = NULL;
        s++;

        src_node  = path_to_node((WCHAR *) buf) ;
        if (src_node  != NULL)
          remove_tree_entry(src_node, (WCHAR *) s) ;
        fm_drawtree(TRUE);
      }
      else
        unlink(p->files[i].name);
    }
  }

  cleanup_pitch((Pitch) xv_get(selection, XV_KEY_DATA, Pitch_key));
  XV_SET(selection, XV_KEY_DATA, Pitch_key, NULL, 0 ) ;
}

fm_copy_like_dnd(menu, menu_item)

Menu menu;
Menu_item menu_item;

{
  Event_Context ec, setup_event_context() ;
  Event *event = (Event *) xv_get(menu, MENU_FIRST_EVENT);
  int wno = xv_get(menu, MENU_CLIENT_DATA);

  ec = setup_event_context(Fm.frame[wno], event) ;
  ec->x = ec->y = -1 ;

  copy_like_dnd(ec, FALSE);
}

fm_link_like_dnd(menu, menu_item)

Menu menu;
Menu_item menu_item;

{
  Event_Context ec, setup_event_context() ;
  Event *event = (Event *) xv_get(menu, MENU_FIRST_EVENT);
  int wno = xv_get(menu, MENU_CLIENT_DATA);

  ec = setup_event_context(Fm.frame[wno], event) ;
  ec->x = ec->y = -1 ;

  copy_like_dnd(ec, TRUE);
}

copy_like_dnd(ec, link)

Event_Context ec ;
int link;

{

  Canvas canvas = NULL ;
  Pitch p;

  canvas = ( ec->wno == WNO_TREE ? Fm.tree.canvas : Fm.file[ec->wno]->canvas) ;

  if ( Pitch_key == -1 ) 
    Pitch_key = xv_unique_key() ;	/* dnd sender context key */

  if (!Shelf_owner)
    Shelf_owner = xv_create(canvas, SELECTION_OWNER,
                          SEL_RANK,    xv_get(XV_SERVER_FROM_WINDOW(Fm.frame[0]), SERVER_ATOM, "CLIPBOARD"),
                          SEL_LOSE_PROC, lose_clipboard, 
                          0);

  if (!Shelf_item)
    Shelf_item = xv_create(Shelf_owner, SELECTION_ITEM, 0);

  xv_set(Shelf_owner, SEL_OWN, FALSE, 0);
  xv_set(Shelf_owner, SEL_OWN, TRUE, 0);
  p = create_pitch(ec, FALSE);
  p->link_copy = link;
  xv_set(Shelf_owner, XV_KEY_DATA, Pitch_key, p, 0) ;
  xv_set(Shelf_owner, SEL_CONVERT_PROC, dnd_convert, 0);

  fm_msg(FALSE, Fm.msg[MHOWTOPASTE], link ? Fm.msg[MLINK] : Fm.msg[MCOPY]);
}


fm_cut_like_dnd(menu, menu_item)

Menu menu;
Menu_item menu_item;

{
  Event_Context ec, setup_event_context() ;
  Event *event = (Event *) xv_get(menu, MENU_FIRST_EVENT);
  int wno = xv_get(menu, MENU_CLIENT_DATA);

  ec = setup_event_context(Fm.frame[wno], event) ;
  ec->x = ec->y = -1 ;

  cut_like_dnd(ec);
}

cut_like_dnd(ec)

Event_Context ec ;

{

  Canvas canvas = NULL ;
  Pitch p;

  canvas = ( ec->wno == WNO_TREE ? Fm.tree.canvas : Fm.file[ec->wno]->canvas) ;

  if ( Pitch_key == -1 ) 
    Pitch_key = xv_unique_key() ;	/* dnd sender context key */

  if (!Shelf_owner)
    Shelf_owner = xv_create(canvas, SELECTION_OWNER,
                          SEL_RANK,    xv_get(XV_SERVER_FROM_WINDOW(Fm.frame[0]), SERVER_ATOM, "CLIPBOARD"),
                          SEL_LOSE_PROC, lose_clipboard, 
                          0);

  if (!Shelf_item)
    Shelf_item = xv_create(Shelf_owner, SELECTION_ITEM, 0);

  xv_set(Shelf_owner, SEL_OWN, FALSE, 0);
  xv_set(Shelf_owner, SEL_OWN, TRUE, 0);
  p = create_pitch(ec, TRUE);
  xv_set(Shelf_owner, XV_KEY_DATA, Pitch_key, p, 0) ;
  xv_set(Shelf_owner, SEL_CONVERT_PROC, dnd_convert, 0);
  fm_msg(FALSE, Fm.msg[MHOWTOPASTE], Fm.msg[MMOVE]);

}

yield_shelf()

{
  if (Shelf_owner)
    xv_set(Shelf_owner, SEL_OWN, FALSE, 0);
}

