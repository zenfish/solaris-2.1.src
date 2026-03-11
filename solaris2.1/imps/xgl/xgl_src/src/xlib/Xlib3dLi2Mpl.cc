/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Xlib3dLi2Mpl.cc 1.34 92/10/23 SMI"

#include <malloc.h>
#include <X11/Xlib.h>
#include "xgli/PrimData.h"
#include "DpCtx3dXlib.h"
#include "Xlib3dLi2Mpl.h"


//
//  Xlib LI2 MultiPolyline function:
//  1. Handle attribute changes and update the GC
//  2. Draw the lines
//
//  source: 2.0 xlib_mpline.cpp/xgli_xlib_3d_mpline() 
//      TODO: check for 2D! 
//      TODO: DcOrientation?
// 

int XglDpCtx3dXlib::li2MultiPolyline(XglPrimData* pd)
{
    TRACE("XglXlibCtx3d::li2MultiPolyline");

    XglLevel*         level;
    Xgli_point_list*  ipt_lists;
    Xgl_pt_f3d*       xglpts; 
    long              numpl;     // number of point list
    XPoint*           xpts;
    Xgl_boolean       xpts_allocated = False;

    Xgl_render_mode renderMode = ctx->getRenderBuffer();
    if (renderMode == XGL_RENDER_NONE)
        return 1;
    if (*pDrawBuf == *pDisplayBuf)
        renderMode = XGL_RENDER_DRAW_BUFFER;

    const XglStrokeGroup3d* curr_stroke = ctx->getCurrentStroke();
    Xgl_usgn32        use_v_color, use_v_flag;

    // pd will never be NULL when it gets here

    Xgl_boolean closed = (Xgl_boolean)(pd->getProcessFlags() & XGLI_CLOSE_FLAG);
 
    level = pd->getCurrentLevelData();
    numpl = level->getNumPointLists();
    ipt_lists = level->getPointLists();

    // all vertices must be of the same point type - if one has no vertex 
    // color/flag, all the rest will not have vertex color/flag either
    // use vertex color if stroke color selector specify vertex and
    // vertex point type has color
    if ((curr_stroke->getColorSelector() == XGL_LINE_COLOR_VERTEX) &&
        (ipt_lists->pt_type & XGL__CLR)) 
        use_v_color = TRUE;
    else
        use_v_color = FALSE;

    use_v_flag = ipt_lists->pt_type & XGL__FLG;
    
    // Fall back to swp if:
    // ~~~~~~~~~~~~~~~~~~~

    // 3D specific: 
    //    Z buffer used, or 
    //    Depth-cueing on, or
    //    has vertex color and color interp is on
    if (ctx->getHlhsrMode() || 
        ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF ||
        (use_v_color && curr_stroke->getColorInterp()))
        return 0; 

    // (has vertex color or vertex flag) and not in Xset, Xclear, Xcopy
    //     or XcopyInverted mode  
    //     (can't draw line by line, problem at joints)
    if ((use_v_color || use_v_flag) && !(ctx->getRop() & 
        (XGL_ROP_CLEAR|XGL_ROP_COPY|XGL_ROP_COPY_INVERTED|XGL_ROP_SET)))
        return 0;       // can't handle

    // ~~~~~~~~~~~~~~~~~~~~

    // TODO: Line pattern setup?

    // check if there have been changes in the update table
    // check if primitive has changed to fix color
    // check here to avoid unnecessary function call
    if (udTable.primOrUpdateTableChanged())
        handleMplineChanges(curr_stroke, udTable);

    if (curr_stroke->getStyle() == XGL_LINE_ALT_PATTERNED)
        SET_X_BACKGROUND(curr_stroke->getAltColor()); 
 
    if (use_v_color) {      // has vertex color, draw line by line
        if (use_v_flag) {   // has vertex flag
            if (renderMode & XGL_RENDER_DRAW_BUFFER)
                drawLineWithVColorNFlag(xglpts, ipt_lists, numpl, closed, *pDrawBuf);
            if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                drawLineWithVColorNFlag(xglpts, ipt_lists, numpl, closed, *pDisplayBuf);
        } else {
            if (renderMode & XGL_RENDER_DRAW_BUFFER)
                drawLineWithVColor(xglpts, ipt_lists, numpl, closed, *pDrawBuf);
            if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                drawLineWithVColor(xglpts, ipt_lists, numpl, closed, *pDisplayBuf);
        }
    } else {                // no vertex color, draw with line color
        // Set line color foreground if changed
        // NOTE:  Can't rely on update table for color,
        //        as GC use foreground color all the time!!
        Xgl_color line_color = curr_stroke->getColor();
        SET_X_FOREGROUND(line_color);

        if (use_v_flag) {        // has vertex flag, draw line by line
            if (renderMode & XGL_RENDER_DRAW_BUFFER)
                drawLineWithVFlag(xglpts, ipt_lists, numpl, closed, *pDrawBuf);
            if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                drawLineWithVFlag(xglpts, ipt_lists, numpl, closed, *pDisplayBuf);
         } else {              // draw lines as a list
            // numpts is first used to get the longest point lists for
            // malloc'ing, then it's used to track numpts in individual list
            long numpts;
            GET_MAX_NUMPTS(numpts, numpl, ipt_lists);
            
            if (xNPts < numpts) {
                // The max possible is xMaxLintPts
                if (numpts > xMaxLinePts)   numpts = xMaxLinePts;
                if (!(xpts = new XPoint[numpts])) {
                    // TODO: error
                    return 0;
                }
                xpts_allocated = True;
            } else
                xpts = xPts;

            for (long i = 0; i < numpl; i++, ipt_lists++) {
                Xgl_boolean last_segment = FALSE;
                XPoint      xpt0;

                numpts = ipt_lists->current_num_points;
                xglpts = (Xgl_pt_f3d*) ipt_lists->geom_ptr.base_ptr;

                // save first point in case we need to close
                xpt0.x = (short)xglpts->x; 
                xpt0.y = (short)xglpts->y;
 
                // step size can change from one list to the other
                Xgl_usgn32 geom_step = ipt_lists->geom_ptr.step_size;
        
                // XDrawLines() can only handle (xMaxLinePts-1) number of lines
                // per call has to break down into several XDrawLines call
                if ((numpts + 1) > xMaxLinePts) {   // in case need to close
                    if (xLineWidth < 2 && !(ctx->getRop() &
                        (XGL_ROP_CLEAR|XGL_ROP_COPY|XGL_ROP_COPY_INVERTED|XGL_ROP_SET))) {
                        // avoid touching same pixel twice at the joints
                        // draw one dot first then capNotLast
                        // don't bother about doing this for wide line > 1
                        XSetLineAttributes(display, gc,
                            xLineWidth, xLineStyle, CapNotLast, xJoinStyle); 

                        do {
                            if (renderMode & XGL_RENDER_DRAW_BUFFER)
                                XDrawPoint(display, *pDrawBuf, gc, (int)xglpts->x, (int)xglpts->y);  
                            if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                                XDrawPoint(display, *pDisplayBuf, gc, (int)xglpts->x, (int)xglpts->y);  
                            XLIB_DRAW_LINES(Xgl_pt_f3d, xglpts, xMaxLinePts, xpts, geom_step);                      
                            numpts = numpts - xMaxLinePts + 1,
                            // set the base pointer for the next call
                            XGLI_INCR(xglpts, Xgl_pt_f3d*, (xMaxLinePts-1)*geom_step);
                        } while (numpts > xMaxLinePts);

                        // reset to original xCapStyle
                        XSetLineAttributes(display, gc, 
                            xLineWidth, xLineStyle, xCapStyle, xJoinStyle);
                    } else {
                        do {
                            TRACE("numpts > xMaxLinePts"); 
                            XLIB_DRAW_LINES(Xgl_pt_f3d, xglpts, xMaxLinePts, xpts, geom_step);                                                
                            numpts = numpts - xMaxLinePts + 1, 
                            // set the base pointer for the next call 
                            XGLI_INCR(xglpts, Xgl_pt_f3d*, (xMaxLinePts-1)*geom_step);
                        } while (numpts > xMaxLinePts);
                    }
                }

                if (numpts > 0) {
                    last_segment = TRUE;
                    XLIB_DRAW_LINES(Xgl_pt_f3d, xglpts, numpts, xpts, geom_step);
                }
            }
        }
    }

    if (xpts_allocated)
        delete xpts;

    restoreMplineChanges(); // restore settings done to handle Xlib differences


    if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
        XFlush(display);

    return 1;   // successful
}

