#ifndef lint
static char sccsid[]="@(#)fm.waste.c	4.17 17 Aug 1992 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
#endif

/*
 *  Copyright (c) 1987-1991 Sun Microsystems, Inc.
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

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <errno.h>

# include <xview/xview.h>
# include <xview/panel.h>
# include <xview/canvas.h>
# include <xview/scrollbar.h>
# include <xview/seln.h>
# include <xview/alert.h>
# include <X11/Xlib.h>
# include <X11/Xutil.h>

#include "fm.h"
#include "fm.extern.h"

static Icon   Waste_icon = NULL ;
Server_image  full_waste_mask_image;
Server_image  full_waste_image;
Server_image  empty_waste_mask_image;
Server_image  empty_waste_image;

#ifdef CD_SUPPORT
static unsigned short C_image[] = {
#include "cd.icon"
} ;
static unsigned short C_mask[] = {
#include "cd.mask.icon"
} ;
static Icon         CD_icon    = NULL ;
static Server_image CD_sv      = NULL ;
static Server_image CD_mask_sv = NULL ;
#endif /*CD_SUPPORT*/

#ifdef DISKETTE_SUPPORT
static unsigned short D_image[] = {
#include "diskette.icon"
} ;
static unsigned short D_mask[] = {
#include "diskette.mask.icon"
} ;
static Icon         Diskette_icon    = NULL ;
static Server_image Diskette_sv      = NULL ;
static Server_image Diskette_mask_sv = NULL ;
#endif /*DISKETTE_SUPPORT*/

static Menu waste_menu = NULL ;

typedef struct Delete_Struct {
  WCHAR *path ;				/* old path */
  WCHAR *file ;				/* filename */
  struct Delete_Struct *next ;
} Delete_Object ;

typedef struct Delete_Struct *Delete_item ;
static Delete_item DelList = NULL ;

static Delete_item get_delete_path    P((WCHAR *)) ;

static void quit_folder P((Frame)) ;


/*
 * Set the wastebasket icon to full or empty
 */
int
set_waste_icon()
{
  Boolean full = (Boolean) (Fm.file[WASTE]->num_objects != 0) ;
  static Server_image full_image = NULL, full_mask = NULL  ;
  static Server_image empty_image = NULL, empty_mask = NULL  ;
  static unsigned short full_bits[] = {
#   include "waste-full.icon"
  };
  static unsigned short full_mask_bits[] = {
#   include "waste-full_mask.icon"
  };
  static unsigned short empty_bits[] = {
#   include "waste-empty.icon"
  };
  static unsigned short empty_mask_bits[] = {
#   include "waste-empty_mask.icon"
  };

  if ( !Waste_icon )
    Waste_icon = (Icon)xv_create(Fm.frame[WASTE], ICON,
      ICON_TRANSPARENT_LABEL, LGET("Waste"),
      WIN_RETAINED, TRUE,
      0);  

  if ( !full_image )
    full_image = (Server_image)xv_create(0, SERVER_IMAGE,
      SERVER_IMAGE_BITS,  full_bits,
      SERVER_IMAGE_DEPTH,  1,
      XV_WIDTH,           64,
      XV_HEIGHT,          64,
      0);  

  if ( !full_mask )
    full_mask = (Server_image)xv_create(0, SERVER_IMAGE,
      SERVER_IMAGE_BITS,  full_mask_bits,
      SERVER_IMAGE_DEPTH,  1,
      XV_WIDTH,           64,
      XV_HEIGHT,          64,
      0);  

  if ( !empty_image )
    empty_image = (Server_image)xv_create(0, SERVER_IMAGE,
      SERVER_IMAGE_BITS,  empty_bits,
      SERVER_IMAGE_DEPTH,  1,
      XV_WIDTH,           64,
      XV_HEIGHT,          64,
      0);  

  if ( !empty_mask )
    empty_mask = (Server_image)xv_create(0, SERVER_IMAGE,
      SERVER_IMAGE_BITS,  empty_mask_bits,
      SERVER_IMAGE_DEPTH,  1,
      XV_WIDTH,           64,
      XV_HEIGHT,          64,
      0);  

  XV_SET(Waste_icon,
    ICON_IMAGE,         full ? full_image : empty_image,
    ICON_MASK_IMAGE,    full ? full_mask  : empty_mask,
    XV_WIDTH,           64,
    XV_HEIGHT,          64,
    WIN_RETAINED,	TRUE,
    ICON_TRANSPARENT,	TRUE,
    0);  

  XV_SET(Fm.frame[WASTE], FRAME_ICON, Waste_icon, XV_SHOW, TRUE, 0);

  return(Waste_icon) ; 
}


/*ARGSUSED*/
void
delete_wastebasket(m, mi)    /* delete all files in the wastebasket */
Menu m ;
Menu_item mi ;
{
  char buf[MAXPATHLEN], fname[MAXPATHLEN] ;
  void flush_delete_list() ;

  MENU_PRESSED(m, mi) ;    /* for usability testing */

  fm_busy_cursor(TRUE, FM_WIN);
  SPRINTF(fname, "%s/.wastebasket", Fm.home) ;
  SPRINTF(buf,   "/bin/rm -rf %s",  fname) ;
  if (fm_run_str(buf, TRUE)) FM_SHOWERR() ;

/* We just deleted the wastebasket directory, so restore & redisplay it */

  MKDIR(fname, 0777) ;
  fm_display_folder(FM_BUILD_FOLDER, WASTE) ;
  flush_delete_list() ;			/* set delete list to null */
  fm_busy_cursor(FALSE, FM_WIN);
}


Notify_value
wb_quit(frame, status)
  Frame frame;
  Destroy_status status;
{
  void quit_waste() ;

/*
 *  Since the WB is created with a NULL parent, it will not be destroyed
 *  automatically when the main frame is destroyed.  Do it explicitly.
 */
  switch (status)
  {
  case DESTROY_SAVE_YOURSELF:  	/* save current state */
  case DESTROY_CHECKING:    	/* use to veto a termination request */
  case DESTROY_PROCESS_DEATH: 	/* really dying, so save state info */
    /* do nothing */
    break;

  case DESTROY_CLEANUP:    	/* terminate request; clean up after self */
    quit_waste() ;
    return(notify_next_destroy_func(frame, status)) ;
  }

  return( NOTIFY_DONE ) ;
}


void
quit_waste()
{
  if ( Fm.frame[WASTE] )
  {
    if (Fm.file[WASTE]->num_objects && fm_alert(Fm.frame[0],
         MGET("Do you want to delete files in the wastebasket?")) )
    {
      delete_wastebasket((Menu) NULL, (Menu_item) NULL);
    }
    xv_destroy_safe(Fm.frame[WASTE]);
    Waste_icon = NULL ;
    Fm.frame[WASTE] = NULL;
/*
 * turn off repaint timer if main frame is closed
 */
    if ( Fm.frame[FM_WIN] && (int)xv_get(Fm.frame[FM_WIN], FRAME_CLOSED) )
      set_timer(0) ;
  }
}


static void
quit_folder(frame)
  Frame frame;
{
  register int i;
 
  xv_destroy_safe(frame);
 
  for (i=1; i<Fm.num_win; i++)
    if (frame == Fm.frame[i])
      break;

  if (i==Fm.num_win) {
    ERR_EXIT(EGET("Unable to find frame")) ;
    return;
  }
  else if (i==Fm.num_win-1)
    Fm.num_win--;
 
  /* Free up file structure memory */
  Fm.file[i]->num_objects = 0 ;
  Fm.frame[i]  = 0;
  if (Fm.curr_wno == i)
    fm_chdir(0);
}


/*
 * XXX - debugging routine to print delete list
 */
void
print_delete_list()
{
  Delete_item di ;
  int i = 1 ;

  fprintf(stderr,"\n--- Delete List ---\n") ;
  for (di = DelList; di; di = di->next, i++)
    fprintf(stderr,"(%2d) file=%s, path=%s\n", i, di->file, di->path) ;
  fprintf(stderr,"-------------------\n") ;
}


static Delete_item
get_delete_path(file)
WCHAR *file ;
{
  Delete_item di ;

  for (di = DelList; di; di = di->next)
    if ( !strcmp((char *)di->file, (char *)file) ) return(di) ;

  return(NULL) ;
}
 

void
save_delete_path(path, file)
WCHAR *path ;
WCHAR *file ;
{
  Delete_item di ;

  di = (Delete_item)fm_malloc(sizeof(Delete_Object));

  di->path = (WCHAR *)strdup((char *)path) ;
  di->file = (WCHAR *)strdup((char *)file) ;

/* link us at the start of the list */

  di->next = DelList ;
  DelList = di ;
}


void
flush_delete_list()
{
  Delete_item cp, dp ;		/* current ptr, delete ptr */

  for (cp = DelList; cp; ) 
  {
    dp = cp ;
    if ( dp->path) FREE( (WCHAR *)dp->path ) ;
    if ( dp->file) FREE( (WCHAR *)dp->file ) ;
    cp = cp->next ;		/* jump to next item before getting deleted */
    FREE( (Delete_item)dp ) ;
  }
  DelList = NULL ;
}


void
remove_delete_path(file)
WCHAR *file ;		/* file to delete */
{
  Delete_item cp, pp = NULL ;	/* current ptr, previous ptr */

  if ( !file )
  {
    FPRINTF(stderr, 
            EGET("filemgr: empty file passed to remove_delete_path()\n") ) ;
    return ;
  }

/* Loop thru until we find the item to delete */

  for (cp = DelList; cp; cp = cp->next)
    if ( !EQUAL((char *)cp->file, (char *)file) ) 
      pp = cp ;		/* set previous ptr and go to next node */
    else
      break ;		/* file found */

  if ( !cp ) {
    if ( Fm.debug )
      FPRINTF(stderr, EGET("filemgr: Unable to remove old delete path %s\n"),
              file ) ;
    return ;
  }

  if ( !pp ) {			/* at start of list */
    pp = cp ;
    DelList = cp->next ;
  }

/* remove the item from the list, and free its memory */
  pp->next = cp->next ;
  free( (WCHAR *)cp->path ) ;
  free( (WCHAR *)cp->file ) ;
  free( (Delete_item)cp ) ;
}


/*
 *  XXX this should be removed and consolidated with move_by_filename().
 */
int
fm_transfer_window(copy, target_wno)
  Boolean copy;
  int target_wno;
{
  Boolean wastree = FALSE;
  Boolean drawtree = FALSE;
  Tree_Pane_Object *src_node;
  Tree_Pane_Object *dest_node;
  register File_Pane_Object **f_p, **l_p;  /* Files array pointers */
  char buf[MAXPATH+32];
  char src_dir[MAXPATH+32];
  int error;
  WCHAR *av[256];
  WCHAR *fv[256];      /* Folders being moved/copied. */
  int argc = 0;
  int fcnt = 0;      /* Folder move/copy count. */
  int i;
  int reply, status ;
  int curr_wno = Fm.curr_wno ;	/* make sure does not change w/i routine */

  if (target_wno == WASTE && Fm.frame[WASTE] == NULL)
    if (fm_create_wastebasket() == FAILURE)
      return ;

  fm_busy_cursor(TRUE, curr_wno);
  fm_busy_cursor(TRUE, target_wno);

  if (copy) {
    av[argc++] = (WCHAR *) "/bin/cp";
    av[argc++] = (WCHAR *) "-r";        /* Recursive */
  }
  else {
    av[argc++] = (WCHAR *) "/bin/mv";
    av[argc++] = (WCHAR *) "-f";        /* Force */
  }

  if (Fm.tree.selected)
    {
      SPRINTF(buf, "%s/%s", Fm.file[target_wno]->path, Fm.tree.selected->name) ;
      if (access(buf, F_OK) == 0)
        {
          STRCAT(buf, MGET(" exists.  Overwrite?")) ;
          status = notice_prompt(Fm.frame[curr_wno], NULL,
            ALERT_MESSAGE_STRINGS, buf, 0,
            NOTICE_BUTTON_YES,     Fm.msg[MYES],
            NOTICE_BUTTON_NO,      Fm.msg[MNO],
            NOTICE_BUTTON,         Fm.msg[MCANCEL], 2,
            0);

/* XXX need to add undelete code for this case */

          if (status != NOTICE_YES)
            {
              fm_busy_cursor(FALSE, curr_wno);
              fm_busy_cursor(FALSE, target_wno);
              return;
            }
        }    

/* Give warning if user is trying to drop a folder on itself */

      SPRINTF(buf,"%s/%s", Fm.file[target_wno]->path, Fm.tree.selected->name);
      if (strcmp(buf, (char *) Fm.file[target_wno]->path) == 0)
        {
          fm_msg(TRUE, MGET("Cannot drop folder \"%s\" onto itself"),
                 Fm.tree.selected->name) ;
          return;
        }

      fm_getpath(Fm.tree.selected->parent, (WCHAR *) src_dir) ;
      SPRINTF(buf, "%s/%s", src_dir, Fm.tree.selected->name) ;
      av[argc++] = (WCHAR *) buf ;
      fv[fcnt++] = Fm.tree.selected->name ;
      drawtree = TRUE;
    }
  else
    {
      l_p = Fm.file[curr_wno]->object + Fm.file[curr_wno]->num_objects ;
      for (f_p = Fm.file[curr_wno]->object; f_p < l_p; f_p++)
        {
          if ((*f_p)->selected) 
            {

/* Prompt user if we overwrite a file */

              SPRINTF(buf, "%s/%s", Fm.file[target_wno]->path, (*f_p)->name) ;
              if (access(buf, F_OK) == 0) 
                {
                  STRCAT(buf, MGET(" exists.  Overwrite?")) ;
                  status = notice_prompt(Fm.frame[curr_wno], NULL,
                    ALERT_MESSAGE_STRINGS, buf, 0,
                    NOTICE_BUTTON_YES, Fm.msg[MYES], 
                    NOTICE_BUTTON_NO, Fm.msg[MNO], 
                    NOTICE_BUTTON, Fm.msg[MCANCEL], 2,
                    0);

                  if (status == NOTICE_NO) 
                    continue;
                  else if (status == NOTICE_YES) {
                    if ( target_wno == WASTE )
                      save_delete_path(Fm.file[curr_wno]->path, 
                                       (*f_p)->name) ;
                    else if ( curr_wno == WASTE )
/* XXX - this assumes the transfer will occur w/o error */
                      remove_delete_path( (*f_p)->name ) ;
                  }
                  else
                    {
/* user cancelled the request */
                      fm_busy_cursor(FALSE, curr_wno);
                      fm_busy_cursor(FALSE, target_wno);
                      return;
                    }
                }
              else {
                if ( target_wno == WASTE )
                  save_delete_path(Fm.file[curr_wno]->path, (*f_p)->name) ;
                else if ( curr_wno == WASTE )
/* XXX - this assumes the transfer will occur w/o error */
                  remove_delete_path( (*f_p)->name ) ;
              }

/* Give warning if user is trying to drop a folder on itself */

              SPRINTF(buf,"%s/%s", Fm.file[target_wno]->path,(*f_p)->name) ;
              if (strcmp(buf, (char *) Fm.file[target_wno]->path) == 0)
                {
                  fm_msg(TRUE, MGET("Cannot drop folder \"%s\" onto itself"),
                         (*f_p)->name) ;
                  continue;
                }

              av[argc++] = (*f_p)->name;
              if (!copy) (*f_p)->mtime = 1;

/*  If any of the files we are moving/copying are folders, then set
 *  drawtree to true, and save that folder name. If we are displaying a
 *  tree view, and drawtree is true, then we need to update the tree node
 *  structure before redisplaying the path/tree pane.
 */
              if ((*f_p)->type == FT_DIR)
                {
                  drawtree = TRUE;
                  fv[fcnt++] = (*f_p)->name;
                }
            }
        }
    }

  /* Do we have any files to transfer? */
  if (argc > 2) 
  {
    if (!copy)
      {
        error = 0 ;
        while (--argc > 1)
          {
            SPRINTF(buf, "%s/%s", Fm.file[target_wno]->path, av[argc]) ;
            reply = do_move((char *) av[argc], buf) ;
            error += reply ;

/* If there wasn't an error in the move, then timestamped with current time. */

            if (!reply) (void) utimes(buf, (struct timeval *) NULL) ;
          }
      }
    else
      {
        av[argc++] = Fm.file[target_wno]->path ;
        av[argc] = NULL ;
        if ((error = fm_run_argv((char **) av, TRUE)) != NULL) FM_SHOWERR() ;
      }

/*  If there wasn't an error on the move/copy, and we've moved or copied one
 *  or more folders, and we are displaying a tree view, then the tree node
 *  structure needs to be updated, before redisplaying the path/tree pane.
 *  It's done here, rather then where drawtree is set, just in case the
 *  move/copy failed.    
 */
    if (!error && drawtree && Fm.treeview) {

/* If we've dragged a folder from the tree to wastebasket, then deselect. */

      if (Fm.tree.selected && target_wno == WASTE)
        {
          wastree = TRUE;
          fm_treedeselect();
        }

      src_node = (Fm.tree.selected) ? Fm.tree.selected->parent
                                    : Fm.tree.current;
      dest_node = path_to_node(Fm.file[target_wno]->path) ;
      for (i = 0; i < fcnt; i++) {
        if (copy)
          add_tree_entry(dest_node, fv[i]);
        else {
          remove_tree_entry(src_node, fv[i]);
          add_tree_entry(dest_node, fv[i]);
        }
      }
      fm_drawtree(TRUE) ;
    }

    fm_display_folder((BYTE) FM_BUILD_FOLDER, target_wno);
    if (!copy)
      fm_display_folder((BYTE) (error ? 
          FM_BUILD_FOLDER : FM_SMALLER_FOLDER), curr_wno);

/*  If the transfer came from the path/tree pane, and there is a folder pane
 *  monitoring the parent of the directory that has been moved, then redisplay
 *  that folder.
 */

    if (wastree == TRUE)
      for (i = 0; i < Fm.num_win; i++)
        if (!strcmp((char *) Fm.file[i]->path, src_dir))
          fm_display_folder((BYTE) FM_BUILD_FOLDER, i) ;

    if (curr_wno == WASTE || target_wno == WASTE)
      set_waste_icon();
  }
 
  fm_busy_cursor(FALSE, curr_wno);
  fm_busy_cursor(FALSE, target_wno);
}
 

/*
 * XXX - fm_transfer() needs to rewritten to be more efficient
 */
/*ARGSUSED*/
void
undelete(m, mi)    /* undelete selected files in the wastebasket */
Menu m ;
Menu_item mi ;
{
  register File_Pane_Object **cp, **lp;  /* Files array pointers */
  char buf[MAXPATH+32];
  int i;
  Delete_item di ;
  WCHAR *file[MAXBIND];
  int cnt = 0 ;		/* number of selected files */

  MENU_PRESSED(m, mi) ;    /* for usability testing */

  fm_busy_cursor(TRUE, WASTE);
  fm_clrmsg() ;			/* clear status line */

/*
 * Get a list of selected files to undelete.  Need to do this up
 * front since move_by_filename will unselect files.
 */
  lp = Fm.file[WASTE]->object + Fm.file[WASTE]->num_objects ;
  for (cp = Fm.file[WASTE]->object; cp < lp; cp++)
  {
    if ((*cp)->selected) 
        file[cnt++] = (WCHAR *)strdup((char*)(*cp)->name) ;
    if ( cnt >= MAXBIND ) {
      SPRINTF(buf, EGET("Only %d items can be undeleted at a time"), MAXBIND) ;
      (void)notice(buf, MGET("Ok"), NULL) ;
      break ;	/* exit from loop */
    }
  }

  for ( i=0 ; i<cnt ; i++ )
  {
    di = get_delete_path( file[i] ) ;
    if ( !di ) {
      SPRINTF(buf, 
              EGET("Original location for %s not saved -- please restore manually"), 
	      file[i]) ;
      (void)notice(buf, MGET("Ok"), NULL) ;
    }
    else {
      SPRINTF(buf, "%s/%s", Fm.file[WASTE]->path, file[i]) ;
      fm_msg(FALSE, MGET("Undeleting %s"), file[i] );
      if ( !move_by_filename(buf, (char *) di->path, NULL) )
        /* print error to user and move on */
        FPRINTF(stderr, "filemgr: unable to undelete %s\n", file[i] );
      else
        fm_clrmsg() ;		/* clear footer */
    }
    FREE(file[i]) ;
  } /* for i */

  fm_busy_cursor(FALSE, WASTE);
}
 

/*ARGSUSED*/
void
fm_cut_to_wastebasket(m, mi)
Menu m ;
Menu_item mi ;
{
  MENU_PRESSED(m, mi) ;    /* for usability testing */

  fm_transfer_window(FALSE, WASTE);
}


#ifdef CD_SUPPORT
static Notify_value
quit_cd(frame, status)
Frame frame ;
Destroy_status status ;
{
  void cd_quit() ;

  switch (status)
    {
      case DESTROY_SAVE_YOURSELF : /* Save current state. */
      case DESTROY_CHECKING      : /* Used to veto a termination request. */
                                   /* Do nothing. */
                                   break ;

      case DESTROY_PROCESS_DEATH : /* Really dying; so save info. */
      case DESTROY_CLEANUP       : /* Termination request; cleanup after self */
                                   cd_quit() ;
                                   break ;
      default : fm_msg(TRUE, MGET("Invalid Terminate Request Received: %d"),
                       status) ;
    }   
        
  return(notify_next_destroy_func(frame, status)) ;
}       


void
cd_quit()   /* Called by quit_proc() and quit_cd(). */
{
  char buf[512] ;

  set_timer(0) ;	/* turn timer repaint check off */
  if (Fm.curr_wno == CDISK) fm_chdir(0) ;
  if (Fm.cd_mounted == TRUE)
    {
      SPRINTF(buf, "%s/bin/xview/fm_mount umount /cdrom",
              getenv("OPENWINHOME")) ;
      if (fm_run_str(buf, TRUE))
        {
          if (errno != 127) errno >>= 8 ;
          fm_msg(TRUE, "Unable to umount diskette: %s",
                 sys_errlist[errno]) ;
        }

      SPRINTF(buf, "%s/bin/xview/fm_mount eject /dev/r%s",
              getenv("OPENWINHOME"), Fm.cd_name) ;
      if (fm_run_str(buf, TRUE))
        {
          if (errno != 127) errno >>= 8 ;
          fm_msg(TRUE, "Unable to eject compact disk: %s",
                 sys_errlist[errno]) ;
        }
    }    
  if (CD_icon != NULL)
    {
      xv_destroy_safe(CD_icon) ;
      CD_icon = NULL ;
    }

  if (Fm.frame[CDISK] != NULL)
    {
      xv_destroy_safe(Fm.frame[CDISK]) ;
      Fm.frame[CDISK] = NULL ;
    }

  set_timer(Fm.interval) ;	/* turn timer repaint check back on */
  Fm.cd_mounted = FALSE ;
}


fm_create_cd(path)
char *path ;
{
  if (CD_sv == NULL)
    CD_sv = xv_create(XV_NULL,           SERVER_IMAGE,
                      XV_WIDTH,          64,
                      XV_HEIGHT,         64,
                      SERVER_IMAGE_BITS, C_image,
                      0) ;

  if (CD_mask_sv == NULL)
    CD_mask_sv = xv_create(XV_NULL,           SERVER_IMAGE,
                           XV_WIDTH,          64,
                           XV_HEIGHT,         64,
                           SERVER_IMAGE_BITS, C_mask,
                           0) ;

  if (CD_icon == NULL)
    CD_icon = xv_create(XV_NULL,         ICON,
                        ICON_IMAGE,      CD_sv,
                        ICON_MASK_IMAGE, CD_mask_sv,
                        0) ;

  if (Fm.frame[CDISK] == NULL)
    {
      Fm.frame[CDISK] = xv_create(XV_NULL,           FRAME,
                                  FRAME_CLOSED,      TRUE,
                                  FRAME_ICON,        CD_icon,
                                  FRAME_SHOW_FOOTER, FALSE,
                                  WIN_ROWS,          POPUP_ROWS,
                                  WIN_COLUMNS,       POPUP_COLS,
                                  0) ;
      if (!Fm.frame[CDISK])
        ERR_EXIT(EGET("Unable to create compact disk frame")) ;

      notify_interpose_destroy_func(Fm.frame[CDISK], quit_cd) ;
      fm_create_folder_canvas(Fm.frame[CDISK], CDISK) ;
    }

  STRCPY(Fm.file[CDISK]->path, path) ;

  fm_display_folder(FM_BUILD_FOLDER, CDISK) ;
  XV_SET(Fm.frame[CDISK], XV_SHOW, TRUE, 0) ;
}
#endif /*CD_SUPPORT*/


#ifdef DISKETTE_SUPPORT
static Notify_value
quit_diskette(frame, status)
Frame frame ;
Destroy_status status ;
{
  void diskette_quit() ;

  switch (status)
    {
      case DESTROY_SAVE_YOURSELF : /* Save current state. */
      case DESTROY_CHECKING      : /* Used to veto a termination request. */
                                   /* Do nothing. */
                                   break ;

      case DESTROY_PROCESS_DEATH : /* Really dying; so save info. */
      case DESTROY_CLEANUP       : /* Termination request; cleanup after self */

                                   diskette_quit() ;
                                   break ;
      default : fm_msg(TRUE, MGET("Invalid Terminate Request Received: %d"),
                       status) ;
    }

  return(notify_next_destroy_func(frame, status)) ;
}
 

void
diskette_quit()   /* Called by quit_proc() and quit_diskette(). */
{
  char buf[512] ;

  set_timer(0) ;	/* turn timer repaint check off */
  if (Fm.curr_wno == DISKETTE) fm_chdir(0) ;
  if (Fm.diskette_mounted == TRUE)
    {
      SPRINTF(buf, "%s/bin/xview/fm_mount umount /diskette",
              getenv("OPENWINHOME")) ;
      if (fm_run_str(buf, TRUE))
        {
          if (errno != 127) errno >>= 8 ;
          fm_msg(TRUE, "Unable to umount diskette: %s",
                 sys_errlist[errno]) ;
        }

      SPRINTF(buf, "%s/bin/xview/fm_mount eject /dev/r%s",
              getenv("OPENWINHOME"), Fm.diskette_name) ;
      if (fm_run_str(buf, TRUE))
        {
          if (errno != 127) errno >>= 8 ;
          fm_msg(TRUE, "Unable to eject diskette: %s",
                 sys_errlist[errno]) ;
        }
    }    
  if (Diskette_icon != NULL)
    {
      xv_destroy_safe(Diskette_icon) ;
      Diskette_icon = NULL ;
    }

  if (Fm.frame[DISKETTE] != NULL)
    {
      xv_destroy_safe(Fm.frame[DISKETTE]) ;
      Fm.frame[DISKETTE] = NULL ;
    }

  set_timer(Fm.interval) ;	/* turn timer repaint check back on */
  Fm.diskette_mounted = FALSE ;
}


fm_create_diskette(path, read_only)
char *path ;
Boolean read_only ;
{
/* Indicate read-only diskette by white hole in icon. */

  if (Diskette_sv == NULL)
    Diskette_sv = xv_create(XV_NULL,           SERVER_IMAGE,
                            XV_WIDTH,          64,
                            XV_HEIGHT,         64,
                            SERVER_IMAGE_BITS, D_image,
                            0) ;

  if (Diskette_mask_sv == NULL)
    Diskette_mask_sv = xv_create(XV_NULL,          SERVER_IMAGE,
                                XV_WIDTH,          64,
                                XV_HEIGHT,         64,
                                SERVER_IMAGE_BITS, D_mask,
                                0) ;

  if (Diskette_icon == NULL)
    Diskette_icon = xv_create(XV_NULL,         ICON,
                              ICON_IMAGE,      Diskette_sv,
                              ICON_MASK_IMAGE, Diskette_mask_sv,
                              0) ;

#ifdef WANTED
  pr_rop(&Diskette_pr, 16, 41, 2, 2, PIX_SRC,
         read_only ? &White_pr : &Black_pr, 0, 0) ;
#endif /*WANTED*/
 
  if (Fm.frame[DISKETTE] == NULL)
    {
      Fm.frame[DISKETTE] = xv_create(XV_NULL,           FRAME,
                                     FRAME_CLOSED,      TRUE,
                                     FRAME_ICON,        Diskette_icon,
                                     FRAME_SHOW_FOOTER, FALSE,
                                     WIN_ROWS,          POPUP_ROWS,
                                     WIN_COLUMNS,       POPUP_COLS,
                                     0) ;
      if (!Fm.frame[DISKETTE])
        ERR_EXIT(EGET("Unable to create diskette frame")) ;

      notify_interpose_destroy_func(Fm.frame[DISKETTE], quit_diskette) ;
      fm_create_folder_canvas(Fm.frame[DISKETTE], DISKETTE) ;
    }

  STRCPY(Fm.file[DISKETTE]->path, path) ;

  fm_display_folder(FM_BUILD_FOLDER, DISKETTE) ;
  XV_SET(Fm.frame[DISKETTE], XV_SHOW, TRUE, 0) ;
}
#endif /*DISKETTE_SUPPORT*/


int
fm_new_folder_window(path, name, x, y)
  char *path;
  char *name;
  int x, y;           /* Coordinates */
{
  register int wno;
  Notify_value Fm_frame_event();

  /* Create window in first available slot */
  for (wno = WIN_SPECIAL+1; wno < Fm.maxwin; wno++)
    if (Fm.frame[wno] == NULL) break ;

  if (wno < Fm.maxwin) 
  {
    Fm.frame[wno] = xv_create(Fm.frame[0], FRAME_CMD,
      FRAME_SHOW_RESIZE_CORNER,   TRUE,
      FRAME_SHOW_FOOTER,       FALSE,
      FRAME_CMD_PUSHPIN_IN,     TRUE,
      FRAME_DONE_PROC,       quit_folder,
      WIN_X,       x,
      WIN_Y,       y,
      WIN_ROWS,    POPUP_ROWS,
      WIN_COLUMNS,  POPUP_COLS,
      0);

    /* command panel has a command panel, so disable it */
    XV_SET( xv_get(Fm.frame[wno], FRAME_CMD_PANEL), XV_SHOW, FALSE, 0);

    notify_interpose_event_func(Fm.frame[wno], Fm_frame_event, NOTIFY_SAFE);
    notify_interpose_event_func(Fm.frame[wno], Fm_frame_event, NOTIFY_IMMEDIATE);

    Fm.curr_wno = wno;
    fm_create_folder_canvas(Fm.frame[wno], wno);

    /* At end of list; bump up counter */
    if (wno>=Fm.num_win)
      Fm.num_win++;
  }
  else
    {
      fm_msg(TRUE, MGET("No more folder popups available")) ;
      return(1) ;
    }

  STRCPY((char *) Fm.file[Fm.curr_wno]->path, path) ;
  if (path[0] != '\0' && path[strlen(path)] != '/')
    STRCAT((char *) Fm.file[Fm.curr_wno]->path, "/") ;
  STRCAT((char *) Fm.file[Fm.curr_wno]->path, name) ;

  fm_display_folder((BYTE) FM_NEW_FOLDER, Fm.curr_wno);
  XV_SET(Fm.frame[Fm.curr_wno], XV_SHOW, TRUE, 0);
  return(0) ;
}
 

Menu
create_waste_floating_menu()
{
  if ( !waste_menu ) {
    extern int fm_select_all() ;
    extern int fm_delete_object() ;
    extern int fm_cut_like_dnd() ;
    extern int fm_copy_like_dnd() ;
    extern int paste_like_dnd_from_menu() ;

    waste_menu = (Menu)xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, "Wastebasket floating menu",
#endif UI_STUDY
      MENU_TITLE_ITEM,  LGET("Wastebasket"),
      MENU_ITEM, MENU_STRING,  LGET("Empty Wastebasket"),
        MENU_NOTIFY_PROC, delete_wastebasket,
        XV_HELP_DATA,   "filemgr:Waste_Empty_Wastebasket",
        0, 
      MENU_ITEM, MENU_STRING,  LGET("Select All"),
        MENU_NOTIFY_PROC, fm_select_all,
        XV_HELP_DATA,   "filemgr:Waste_Select_All",
        0, 
      MENU_ITEM, MENU_STRING,  "",
        MENU_INACTIVE,  TRUE,
        MENU_FEEDBACK,  FALSE,
        0,
      MENU_ITEM, MENU_STRING,  LGET("Delete"),
        MENU_NOTIFY_PROC, fm_delete_object,
        XV_HELP_DATA,   "filemgr:Waste_Delete",
        0, 
      MENU_ITEM, MENU_STRING,  LGET("Undelete"),
        MENU_NOTIFY_PROC, undelete,
        XV_HELP_DATA,   "filemgr:Waste_Undelete",
        0, 
      MENU_ITEM, MENU_STRING,  "",
        MENU_INACTIVE,  TRUE,
        MENU_FEEDBACK,  FALSE,
        0,
      MENU_ITEM, MENU_STRING,  LGET("Cut"),
        MENU_NOTIFY_PROC, fm_cut_like_dnd,
        XV_HELP_DATA,   "filemgr:Edit_Cut",
        0, 
      MENU_ITEM, MENU_STRING,  LGET("Copy"),
        MENU_NOTIFY_PROC, fm_copy_like_dnd,
        XV_HELP_DATA,   "filemgr:Edit_Copy",
        0, 
      MENU_ITEM, MENU_STRING,  LGET("Paste"),
        MENU_NOTIFY_PROC, paste_like_dnd_from_menu,
        XV_HELP_DATA,   "filemgr:Edit_Paste",
        0, 
      0) ;
  }

  return(waste_menu) ;
}


/*
 *  Returns the wastebasket pane menu with proper items turned on/off
 */
Menu
get_waste_pane_menu()
{
  Boolean empty    = TRUE ;	/* empty folder */
  Boolean selected = FALSE ;	/* anything selected */
  Menu_item mi = NULL ;
  enum menu_indexes { 
    /* Title item         1 */
    EMPTY               = 2,
    SELECT_ALL          = 3,
    /* Blank item         4 */
    DELETE              = 5,
    UNDELETE            = 6,
    /* Blank item         7 */
    CUT                 = 8,
    COPY                = 9,
    PASTE               = 10
  } ;

  if ( !waste_menu )
    waste_menu = create_waste_floating_menu() ;

  if ( waste_menu ) {
    
/* Only highlight those options which apply */

    empty    = (Boolean) (Fm.file[WASTE]->num_objects == 0) ;
    selected = (Boolean) (get_first_selection(WASTE) != NULL) ;
  
    mi = (Menu_item)xv_get(waste_menu, MENU_NTH_ITEM, EMPTY) ;
    XV_SET(mi, MENU_INACTIVE, empty, 0) ;

    mi = (Menu_item)xv_get(waste_menu, MENU_NTH_ITEM, SELECT_ALL);
    XV_SET(mi, MENU_INACTIVE, empty, 0) ;

    mi = (Menu_item)xv_get(waste_menu, MENU_NTH_ITEM, DELETE) ;
    XV_SET(mi, MENU_INACTIVE, !selected, 0) ;

    mi = (Menu_item)xv_get(waste_menu, MENU_NTH_ITEM, UNDELETE) ;
    XV_SET(mi, MENU_INACTIVE, !selected, 0) ;

    mi = (Menu_item)xv_get(waste_menu, MENU_NTH_ITEM, CUT) ;
    XV_SET(mi, MENU_INACTIVE, !selected || !Fm.writable, 0) ;

    mi = (Menu_item)xv_get(waste_menu, MENU_NTH_ITEM, COPY) ;
    XV_SET(mi, MENU_INACTIVE, !selected, 0) ;

    mi = (Menu_item)xv_get(waste_menu, MENU_NTH_ITEM, PASTE) ;
    XV_SET(mi, MENU_INACTIVE, !Fm.writable, 0) ;
  }

  return(waste_menu) ;
}


int
fm_create_wastebasket()
{
  int  ilocx, ilocy;
  Xv_Window  child;
  Notify_value Fm_frame_event(), wb_quit();
  extern void create_frame_drop_site() ;
  extern int wno_key ;
  Rect *rect ;
 
  if ( wno_key == -1 )
    wno_key = xv_unique_key() ; /* init key to associate wno with */

  if (Fm.file[WASTE]->path == NULL)
    Fm.file[WASTE]->path = (WCHAR *) fm_malloc((unsigned) (MAXPATH+1)) ;

  STRCPY((char *) Fm.file[WASTE]->path, (char *) Fm.home) ;
  if (Fm.home[strlen((char *) Fm.home)-1] != '/')
    STRCAT((char *) Fm.file[WASTE]->path, "/") ;
  STRCAT((char *) Fm.file[WASTE]->path, ".wastebasket") ;
  if (access((char *) Fm.file[WASTE]->path, F_OK) == -1)
    if (mkdir((char *) Fm.file[WASTE]->path, 0777) == -1)
      {
        fm_msg(TRUE, (WCHAR *) MGET("Can't create wastebasket '%s' : %s"),
               Fm.file[WASTE]->path, sys_errlist[errno]) ;
        return(FAILURE) ;
      }

  Fm.frame[WASTE] = xv_create(XV_NULL, FRAME,
    FRAME_CLOSED,      	TRUE,
    FRAME_WM_COMMAND_ARGC_ARGV, 0, -1,
    FRAME_SHOW_FOOTER, 	FALSE,
    WIN_ROWS,          	POPUP_ROWS,
    WIN_COLUMNS,       	POPUP_COLS,
    XV_KEY_DATA, 	wno_key, WASTE,
    0);

  if (!Fm.frame[WASTE])
    ERR_EXIT(EGET("Unable to create wastebasket")) ;

  create_frame_drop_site(Fm.frame[WASTE], WASTE) ; 

/*  Hopefully certain wastebasket details were retrieved from the users
 *  filemgr init file. These are now used to set the size and position of
 *  the wastebasket. If these values were not successfully read, then they
 *  will have default values of -1, in which case, the actions are not
 *  performed. Open frame adjustments done here, and the icon adjustments
 *  are done at the end of the routine.
 */

/*  Wastebasket window state - open or closed. */

  if (Fm.waste_info[0] == 0 || Fm.waste_info[0] == 1)
    XV_SET(Fm.frame[WASTE], FRAME_CLOSED, Fm.waste_info[0], 0);

/*  Open window X position. */

  if (Fm.waste_info[3] >= 0 && Fm.waste_info[3] < Fm.screen_width)
    XV_SET(Fm.frame[WASTE], WIN_X, Fm.waste_info[3], 0);

/*  Open window Y position. */

  if (Fm.waste_info[4] >= 0 && Fm.waste_info[4] < Fm.screen_height)
    XV_SET(Fm.frame[WASTE], WIN_Y, Fm.waste_info[4], 0);

/*  Open window width. */

  if (Fm.waste_info[5] >= 0 && Fm.waste_info[5] < Fm.screen_width)
    XV_SET(Fm.frame[WASTE], WIN_WIDTH, Fm.waste_info[5], 0);

/*  Open window height. */

  if (Fm.waste_info[6] >= 0 && Fm.waste_info[6] < Fm.screen_height)
    XV_SET(Fm.frame[WASTE], WIN_HEIGHT, Fm.waste_info[6], 0);

/* 
 *  Reset width & height to POPUP_ROWS & POPUP_COLS if invalid values 
 *  found.  Need to do after frame_set_rect() call.
 */

  if (Fm.waste_info[5] < 0 || Fm.waste_info[5] >= Fm.screen_width)
    XV_SET(Fm.frame[WASTE], WIN_COLUMNS, POPUP_COLS, 0);

  if (Fm.waste_info[6] < 0 || Fm.waste_info[6] >= Fm.screen_height)
    XV_SET(Fm.frame[WASTE], WIN_ROWS, POPUP_ROWS, 0);

  notify_interpose_event_func(Fm.frame[WASTE], Fm_frame_event, NOTIFY_SAFE);
  notify_interpose_event_func(Fm.frame[WASTE], Fm_frame_event, NOTIFY_IMMEDIATE);

  notify_interpose_destroy_func(Fm.frame[WASTE], wb_quit);

  fm_create_folder_canvas(Fm.frame[WASTE], WASTE);

  XTranslateCoordinates(Fm.display,
    xv_get(xv_get(Fm.frame[WASTE], FRAME_ICON), XV_XID), 
    xv_get(xv_get(xv_get(Fm.frame[WASTE], FRAME_ICON), XV_ROOT), XV_XID), 
    0, 0, &ilocx, &ilocy, &child);

/*  Possibly set icon X position from .filemgrrc file. */

  if (Fm.waste_info[1] >= 0 && Fm.waste_info[1] < Fm.screen_width)
    ilocx = Fm.waste_info[1];
 
/*  Possibly set icon Y position from .filemgrrc file. */
 
  if (Fm.waste_info[2] >= 0 && Fm.waste_info[2] < Fm.screen_height)
    ilocy = Fm.waste_info[2];

/*
  XV_SET(xv_get(Fm.frame[WASTE], FRAME_ICON), 
         WIN_X, ilocx, WIN_Y, ilocy, 0);
*/
  rect = (Rect *)xv_get(Fm.frame[WASTE], FRAME_CLOSED_RECT);
  rect->r_left = ilocx;
  rect->r_top  = ilocy;
  XV_SET(Fm.frame[WASTE], FRAME_CLOSED_RECT, rect, 0);

/*
 * Build the cache with wastebasket contents.  Note this calls 
 * set_waste_icon(), which does an XV_SHOW = TRUE on the WB frame.
 * B/c of this, make sure it happens after the xv_set of X & Y
 * icon coordinates above.  This fixes bug 1065270 where the WB
 * would not paint correctly at startup.
 */
  fm_display_folder((BYTE) FM_BUILD_FOLDER, WASTE);

/*
 * Note, no need to turn on the itimer with set_timer() since the 
 * event ACTION_OPEN will do so later on.
 */

  return(SUCCESS) ;
}
