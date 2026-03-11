/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GsBuff.cc	1.18	92/10/23 SMI"	/* SOURCE	*/

//
// GsBuff.cc
//
// Routines to manage GPSI buffers on the Egret.
//
// xgli_gs_gpsi_open - Allocates and assigns info to the GpsiBuf class
// xgli_gs_gpsi_free - Frees GPSI buffer
// xgli_gs_gpsi_post_buf - Posts GPSI buffer and allocates a new buffer
//

// #include <stdio.h>
#include <malloc.h>
#include <sys/time.h>	     // for select();

#ifdef _SOLARIS1
#include <pixrect/gp1cmds.h> // for GP1_*
#else
#include <sys/select.h>      // for select();
#include <sys/gp1cmds.h>
#endif

#include "xgli/utils.h"     // TODO remove, should be in Drawable.h
#include "xgli/SysState.h"  //for XGLI_*ERROR()
#include "xgli/RasterWin.h"
#include "GsBuff.h"
#include "GsMac.h"

extern     int  xgli_gs_gpsi_get_static_block(int);
extern     int  xgli_gs_gpsi_alloc(Shmem_t*, int, u_int*, int, int);
extern     int  xgli_gs_gpsi_free_static_block(int, int);
extern     int  xgli_gs_gpsi_post(Shmem_t*, int, int);
extern     int  xgli_gs_gpsi_sync(Shmem_t*, int);

// Used to be #ifdef XGL_DBG
#include <stdlib.h>

extern "C" void xgli_gs_gpb_print(short*, short*);
// Used to be #endif


// ********************************************
// XGLI_GS_GPSI_OPEN - Allocates and assigns info to the GpsiBuf class
// 
// Assigns GpsiBuf fields, allocates a context block and a process block
//
//  ioctl_fd    ioctl file descriptor number of the Egret
//  minordev    The Egret's minor device number
//  shmem       A pointer to the base of GPSI shared memory on the Egret
//  cg_index    Frame buffer index number
//
//  Returns	TRUE if all was successful, NULL otherwise
//
Gpsi_dev_info* xgli_gs_gpsi_open(int      ioctl_fd, 
                                 char     minordev, 
                                 Shmem_t *shmem, 
                                 int      cg_index)
{
    int            delay = 90;
    Gpsi_dev_info* gpsi_dev;

    if ((gpsi_dev = (Gpsi_dev_info *)malloc(sizeof(Gpsi_dev_info))) == NULL) {
	XGLI_DI_ERROR((XglSysState*)NULL,"di-1",XGL_WIN_RAS,NULL,NULL);
        return(NULL);
    }

    gpsi_dev->minordev   = minordev;
    gpsi_dev->ioctl_fd   = ioctl_fd;
    gpsi_dev->shmem_base = shmem;
    gpsi_dev->cg_index   = cg_index;
    gpsi_dev->clip_id    = -1;
    gpsi_dev->mem_posn   = NULL;
    gpsi_dev->smem_posn  = NULL;
    gpsi_dev->current_empty_ptr = NULL;

    // Default to 2d viewport.
    gpsi_dev->flags = 0;
  
    if ((gpsi_dev->hw_context = xgli_gs_gpsi_get_static_block(ioctl_fd)) == -1){
	XGLI_ERROR((XglSysState*)NULL, XGL_ERROR_NONRECOVERABLE, 
		   XGL_ERROR_SYSTEM, "gs-4", XGL_WIN_RAS, NULL, NULL);
        return(NULL);
    }
  
    // Allocate buffer - loop until allocated
    while ((gpsi_dev->shmem_offset = 
        xgli_gs_gpsi_alloc(shmem, NUM_BLOCKS, &gpsi_dev->bitvec, 
			   minordev, ioctl_fd)) == 0 && delay-- > 0)
    ;

    // Timed out getting blocks, use software
    if (delay <= 0) {
        xgli_gs_gpsi_free_static_block(ioctl_fd, gpsi_dev->hw_context);
        free((char*)gpsi_dev);
        return(NULL);
    }

    gpsi_dev->current_ptr = &((Shmem_t *) shmem) [gpsi_dev->shmem_offset];
    *gpsi_dev->current_ptr++ = GP1_USE_CONTEXT | (char) gpsi_dev->hw_context;
    *gpsi_dev->current_ptr++ = GP1_CLEAR_CONTEXT;
    *gpsi_dev->current_ptr++ = GP1_SET_FB_NUM | (char) gpsi_dev->cg_index;

    //
    // Take out space for EOCL and bitvec too
    //
    gpsi_dev->bytes_left = NUM_BLOCKS * BLOCK_SIZE - 4 * WORD_SIZE -sizeof(int);

    return(gpsi_dev);
}


// ******************************************************
// XGLI_GS_GPSI_FREE - Frees GPSI buffer
//
//  The buffer is not processed.  The context block is also freed.
//

int xgli_gs_gpsi_free(Gpsi_dev_info *gpsi_dev) 
{
    XglSysState*   sysSt = gpsi_dev->ras->getSysState();

    //
    // put EOCL at beginning of buffer to ensure nothing else is done
    //
    gpsi_dev->current_ptr =
        &((Shmem_t *) gpsi_dev->shmem_base)[gpsi_dev->shmem_offset];
    *gpsi_dev->current_ptr++ = GP1_EOCL | GP1_FREEBLKS;
    GP1_PUT_I(gpsi_dev->current_ptr, gpsi_dev->bitvec);

    if (xgli_gs_gpsi_post(gpsi_dev->shmem_base, gpsi_dev->shmem_offset,
                          gpsi_dev->ioctl_fd) != 0) {
	// 
	// Unable to post GPSI buffer.
	// 
	XGLI_ERROR(sysSt, XGL_ERROR_NONRECOVERABLE, XGL_ERROR_SYSTEM, "gs-1",
		   XGL_WIN_RAS, NULL, NULL);
        return 0;
    }

    if (xgli_gs_gpsi_sync(gpsi_dev->shmem_base, gpsi_dev->ioctl_fd) != 0) {
	//
	// Unable to sync GPSI buffer.
	//
	XGLI_ERROR(sysSt, XGL_ERROR_NONRECOVERABLE, XGL_ERROR_SYSTEM,
		   "gs-2", XGL_WIN_RAS, NULL, NULL);
        return 0;
    }

  if (xgli_gs_gpsi_free_static_block(gpsi_dev->ioctl_fd, 
				     gpsi_dev->hw_context) != 0) {
	//
	// Unable to free static GPSI buffer.
	//
	XGLI_ERROR(sysSt, XGL_ERROR_NONRECOVERABLE, XGL_ERROR_SYSTEM,
		   "gs-3", XGL_WIN_RAS, NULL, NULL);
        return 0; 
    }

    free((char*)gpsi_dev);
    gpsi_dev = NULL;

    return 1; // success
}


// *******************************************************
// XGLI_GS_GPSI_POST_BUF - Posts GPSI buffer and allocates a new buffer or returns
//                    the old buffer
//
//  The buffer is freed and a new buffer allocated when block == FREE_BLOCKS.
//
//  If block == KEEP_BLOCKS the same command block that was passed in is
//  returned.  It is up to the calling process to sync with the Egret to
//  ensure valid data in the block.
//
//  The context block that was passed in is used with any newly allocated
//  buffers.
//
void xgli_gs_gpsi_post_buf(Gpsi_dev_info *gpsi_dev, 
                           short          block)  // FREE_BLOCKS or KEEP_BLOCKS
{
    register short     *sp;	        // Shared memory pointer
    register Xgl_irect *rp;	        // Pointer to rect-list
    XglDrawable        *drawable;       // Access to DGA functions.
    short               n_cliprect;     // Number of cliprects 
    static   int        print_buf = -1; // Print buffer, y or n (debugging)
				        //  (clamped to XGLI_MAX_CLIPRECTS
    Gpsi_dev_info gpsi_load_clip;       // Used to load clip list into context
    struct timeval sleep_interval;
    XglSysState*   sysSt = gpsi_dev->ras->getSysState();

// Used to be #ifdef XGL_DBG
    //
    // Set print buffer flag, -1 = unset
    //
    if (print_buf == -1)
        print_buf = (int) getenv("PrintBuf");
// Used to be #endif

    //
    // Set to 0 for testing if it has been allocated
    //
    gpsi_load_clip.current_ptr = (short *) NULL;

    //
    // Reset mem_posn since we are allocating a new block
    //
    gpsi_dev->mem_posn = NULL;
    gpsi_dev->smem_posn = NULL;

// Used to be #ifdef XGL_DBG
    if (gpsi_dev->bytes_left < 0 || gpsi_dev->bytes_left > 
	                                              BLOCK_SIZE * NUM_BLOCKS) {
        XGLI_GS_TRACE("GPSI_BUFF:xgli_gs_gpsi_post_buf - ", "");
        XGLI_GS_TRACE("bytes_left: %d\n",gpsi_dev->bytes_left);
    }

    if (gpsi_dev->current_ptr -
       &(gpsi_dev->shmem_base[gpsi_dev->shmem_offset]) > NUM_BLOCKS*BLOCK_SIZE){
        XGLI_GS_TRACE("GPSI_BUFF:xgli_gs_gpsi_post_buf - ", "");
        XGLI_GS_TRACE("buffer size: %d\t", NUM_BLOCKS * BLOCK_SIZE);
        XGLI_GS_TRACE("bytes written: %d\n", gpsi_dev->current_ptr - 
			      &(gpsi_dev->shmem_base[gpsi_dev->shmem_offset]));
    }
// Used to be #endif

    //
    // Free blocks once posted ?
    //
    if (block == FREE_BLOCKS) {
        *gpsi_dev->current_ptr++ = GP1_EOCL | GP1_FREEBLKS;
        GP1_PUT_I(gpsi_dev->current_ptr, gpsi_dev->bitvec);
    } else
        *gpsi_dev->current_ptr = GP1_EOCL;

// Used to be #ifdef XGL_DBG
    if (print_buf) {
        //
        // Print out GPSI buffer
        //
        xgli_gs_gpb_print(&((Shmem_t *) gpsi_dev->shmem_base)
		    			              [gpsi_dev->shmem_offset],
		          NULL);
    }
// Used to be #endif

    drawable = gpsi_dev->drawable;
    WIN_LOCK(drawable);

    if (drawable->clipChanged()) {

        //
        // Allocate new block to post cliprect
        //
        gpsi_load_clip.hw_context = gpsi_dev->hw_context;
        gpsi_load_clip.minordev   = gpsi_dev->minordev;
        gpsi_load_clip.ioctl_fd   = gpsi_dev->ioctl_fd;
        gpsi_load_clip.shmem_base = gpsi_dev->shmem_base;

        //
        // Allocate buffer
        //
        while ((gpsi_load_clip.shmem_offset = 
		xgli_gs_gpsi_alloc(gpsi_dev->shmem_base, NUM_CLIP_BLOCKS, 
				   &gpsi_load_clip.bitvec, 
				   gpsi_dev->minordev, 
				   gpsi_dev->ioctl_fd)) == 0) {

            sleep_interval.tv_sec = 0;
            sleep_interval.tv_usec = 10;
            (void) select(32, 0, 0, 0, &sleep_interval);
        }

        sp = gpsi_load_clip.current_ptr =
          &((Shmem_t *) gpsi_load_clip.shmem_base)[gpsi_load_clip.shmem_offset];
        *sp++ = GP1_USE_CONTEXT | (char) gpsi_dev->hw_context;
        *sp++ = GP1_SET_CLIP_LIST;

        if (drawable->getMergeClipListCount() > 0) {

	    //
            // Clamp to XGLI_MAX_CLIPRECTS
	    //
            n_cliprect = (short)drawable->getMergeClipListCount();
            if (n_cliprect > XGLI_MAX_CLIPRECTS)
                n_cliprect = XGLI_MAX_CLIPRECTS;
 
            *sp++ = n_cliprect;

            const Xgl_irect_list &rect_list = drawable->getMergeClipList();
            rp = rect_list.rects;

	    //
	    // Cliprects are DC. No window position conversion necessary.
	    //
            while(n_cliprect--) {
                *sp++ = (short)(rp->xmin);
                *sp++ = (short)(rp->ymin);
                *sp++ = (short)(rp->xmax - rp->xmin + 1);
                *sp++ = (short)(rp->ymax - rp->ymin + 1);
                rp++;
            }
        } else {
 
	    //
            // Put in rectangle of 0 width & height
	    //
            *sp++ = 1;
            *sp++ = 0; *sp++ = 0;
            *sp++ = 0; *sp++ = 0;
        }    
        gpsi_load_clip.current_ptr = sp;
    }

    //
    // See if viewport needs to be updated
    //
    if (drawable->getWindowX() != gpsi_dev->x || 
	drawable->getWindowY() != gpsi_dev->y || 
	gpsi_dev->flags & INIT_VIEWPORT) {

        gpsi_dev->flags &= ~INIT_VIEWPORT;

	//
        // See if clipping already loaded buffer
	//
        if (gpsi_load_clip.current_ptr == NULL) {

	    //
	    // Allocate new block and post cliprects
	    //
	    gpsi_load_clip.hw_context = gpsi_dev->hw_context;
	    gpsi_load_clip.minordev   = gpsi_dev->minordev;
	    gpsi_load_clip.ioctl_fd   = gpsi_dev->ioctl_fd;
	    gpsi_load_clip.shmem_base = gpsi_dev->shmem_base;

	    //
            // Allocate buffer
	    //
            while((gpsi_load_clip.shmem_offset = 
		    xgli_gs_gpsi_alloc(gpsi_load_clip.shmem_base, 
			  	       NUM_CLIP_BLOCKS, 
				       &gpsi_load_clip.bitvec, 
				       gpsi_load_clip.minordev, 
				       gpsi_load_clip.ioctl_fd)) == 0) {
                sleep_interval.tv_sec = 0;
                sleep_interval.tv_usec = 10;
                (void) select(32, 0, 0, 0, &sleep_interval);
            }

	    gpsi_load_clip.current_ptr =
	      &((Shmem_t *) gpsi_load_clip.shmem_base)
	                                         [gpsi_load_clip.shmem_offset];
	    *gpsi_load_clip.current_ptr++ = GP1_USE_CONTEXT | 
					    (char)gpsi_dev->hw_context;
        }

	//
        // Load new viewport
	//
        if (gpsi_dev->flags & THREE_D_CTX) {
	    *gpsi_load_clip.current_ptr++ = GP1_SET_VWP_3D;

            GP1_PUT_F(gpsi_load_clip.current_ptr, gpsi_dev->xscale);
            GP1_PUT_F(gpsi_load_clip.current_ptr, gpsi_dev->xoffset);

            GP1_PUT_F(gpsi_load_clip.current_ptr, gpsi_dev->yscale);
            GP1_PUT_F(gpsi_load_clip.current_ptr, gpsi_dev->yoffset);

            GP1_PUT_F(gpsi_load_clip.current_ptr, gpsi_dev->zscale);
            GP1_PUT_F(gpsi_load_clip.current_ptr, gpsi_dev->zoffset);
        } else {
	    *gpsi_load_clip.current_ptr++ = GP1_SET_VWP_2D;

            GP1_PUT_F(gpsi_load_clip.current_ptr, gpsi_dev->xscale);
            GP1_PUT_F(gpsi_load_clip.current_ptr, gpsi_dev->xoffset);

            GP1_PUT_F(gpsi_load_clip.current_ptr, gpsi_dev->yscale);
            GP1_PUT_F(gpsi_load_clip.current_ptr, gpsi_dev->yoffset);
	}
        gpsi_dev->x = (short)drawable->getWindowX();
        gpsi_dev->y = (short)drawable->getWindowY();
    }

    if (gpsi_load_clip.current_ptr != NULL) {
	//
        // Done with clipping and viewport update buffer
	//
	*gpsi_load_clip.current_ptr++ = GP1_EOCL | GP1_FREEBLKS;
	GP1_PUT_I(gpsi_load_clip.current_ptr, gpsi_load_clip.bitvec);

// Used to be #ifdef XGL_DBG
        if (print_buf) {
	    // Print clip buffer
	    TRACE("\n**Clipping Buffer**");
	    xgli_gs_gpb_print(&((Shmem_t *)gpsi_load_clip.shmem_base)
			                         [gpsi_load_clip.shmem_offset],
			      NULL);
	    TRACE("\n********************\n");
	}
        {
	    Shmem_t* base = &((Shmem_t *) gpsi_load_clip.shmem_base)
						[gpsi_load_clip.shmem_offset];
            int my_bytes_left = NUM_BLOCKS * BLOCK_SIZE - 
				(gpsi_load_clip.current_ptr - base);

	    if (my_bytes_left != gpsi_dev->bytes_left) {
		XGLI_GS_TRACE("GsBuff: GPSI Buff allocation error:", "");
                XGLI_GS_TRACE("\n\t\testimated bytes left: %d ", my_bytes_left);
                XGLI_GS_TRACE(" actual bytes left: %d\n\n", gpsi_dev->bytes_left);
	    }
	}
// Used to be #endif

	//
	// Post clip buffer
	//
	if (xgli_gs_gpsi_post(gpsi_load_clip.shmem_base,
	         gpsi_load_clip.shmem_offset, gpsi_load_clip.ioctl_fd) == -1) {
		XGLI_ERROR(sysSt, XGL_ERROR_NONRECOVERABLE, XGL_ERROR_SYSTEM,
			   "gs-1", XGL_WIN_RAS, NULL, NULL);
	    return;
	}
    }

    //
    // Post command buffer
    //
    if (xgli_gs_gpsi_post(gpsi_dev->shmem_base, gpsi_dev->shmem_offset,
	                                         gpsi_dev->ioctl_fd) == -1) {
	//
        // Unable to post GPSI command buffer.
	//
	XGLI_ERROR(sysSt, XGL_ERROR_NONRECOVERABLE, XGL_ERROR_SYSTEM,
		   "gs-1", XGL_WIN_RAS, NULL, NULL);
      return;
    }
  
    WIN_UNLOCK(drawable);

    //
    // Alocate new buffer, if needed
    //
    if (block == FREE_BLOCKS) {
	//
        // Loop until new buffer is allocated
	//
        while((gpsi_dev->shmem_offset =
	        xgli_gs_gpsi_alloc(gpsi_dev->shmem_base, NUM_BLOCKS, 
				   &gpsi_dev->bitvec, 
				   gpsi_dev->minordev, 
				   gpsi_dev->ioctl_fd)) == 0) {

            sleep_interval.tv_sec = 0;
            sleep_interval.tv_usec = 10;
            (void) select(32, 0, 0, 0, &sleep_interval);
        }

        gpsi_dev->current_ptr = &((Shmem_t *) gpsi_dev->shmem_base) 
						      [gpsi_dev->shmem_offset];
        *gpsi_dev->current_ptr++ = GP1_USE_CONTEXT | (char)gpsi_dev->hw_context;

	//
        // Take out space for EOCL and bitvec (an int -> 4 bytes) too
	//
        gpsi_dev->bytes_left = NUM_BLOCKS * BLOCK_SIZE - 2 * 
			       WORD_SIZE - sizeof (int);
    } else
        xgli_gs_gpsi_sync(gpsi_dev->shmem_base, gpsi_dev->ioctl_fd);

    //
    // Set empty pointer to bottom of empty GS buffer.
    //
    gpsi_dev->current_empty_ptr = gpsi_dev->current_ptr;
}
