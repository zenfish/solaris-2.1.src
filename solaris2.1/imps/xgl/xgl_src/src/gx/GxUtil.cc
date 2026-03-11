
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)GxUtil.cc 1.38 92/10/23 SMI"
 
#include "xgli/utils.h"
#include "xgli/Transform.h"
#include "xgli/Context2d.h"
#include "xgli/Context3d.h"
#include "xgli/ViewCache.h"
#include "xgli/ViewCache2d.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Device.h" //to get drawable
#include "xgli/StrokeGroup.h" //for getPattern()
#include "xgli/StrokeGroup3d.h" //for getPattern()
#include "xgli/LinePattern.h"
#include "xgli/SysState.h" //for XGLI_ERROR
#include "DpCtxGx.h"



	// Utility: load a 1-bit stipple pattern into the GX registers.
	// returns TRUE if it will fit, FALSE otherwise.
	// TODO: cache this?
	// TODO: deal with PATTALIGN register

Xgl_boolean
load_stipple(const XglPixRect& spanPatPr, GxAddr fbc)
{
	Xgl_usgn32 w = spanPatPr.getWidth() ;
	Xgl_usgn32 h = spanPatPr.getHeight() ;

	if( spanPatPr.getDepth() == 1  &&
	    (w==16 || w==8 || w==4 || w==2 || w==1)  &&
	    (h==16 || h==8 || h==4 || h==2 || h==1) )
	{
	  int		x,y ;
	  Xgl_usgn32	idx, patbits = 0 ;

	  WAIT_FOR_IDLE(fbc) ;

	  idx = L_FBC_PATTERN0 ;
	  for(y=0; y<16; ++y)		// 16 lines
	  {
	    for(x=0; x<16; ++x)		// of 16 pixels/line
	    {
	      patbits <<= 1 ;
	      patbits |= spanPatPr.getWrappedValue(x,y) ;
	    }
	    if( y%2 == 1 )
	      fbc[idx++] = patbits ;
	  }

	  return 1 ;
	}
	else
	  return 0 ;
}


#ifdef	XGL_DBG
void
show_stat(Xgl_usgn32 stat)
{
	printf("status = %x:\n", stat) ;
	if(stat & L_FBC_DRAW_EXCEPTION ) printf("  draw exception\n") ;
	if(stat & L_FBC_TEC_EXCEPTION ) printf("  tec_exception\n") ;
	if(stat & L_FBC_FULL) printf("  full\n") ;
	if(stat & L_FBC_BUSY) printf("  busy\n") ;
	if(stat & L_FBC_UNSUPPORTED_ATTR) printf("  unsupported\n") ;
	if(stat & L_FBC_HRMONO) printf("  hrmono\n") ;
	if(stat & L_FBC_ACC_OVERFLOW) printf("  acc_overflow\n") ;
	if(stat & L_FBC_ACC_PICK) printf("  acc_pick\n") ;
	if(stat & L_FBC_TEC_HIDDEN) printf("  hidden\n") ;
	if(stat & L_FBC_TEC_INTERSECT) printf("  intersect\n") ;
	if(stat & L_FBC_TEC_VISIBLE) printf("  visible\n") ;
	if(stat & L_FBC_BLIT_HARDWARE) printf("  blit hw\n") ;
	if(stat & L_FBC_BLIT_SOFTWARE) printf("  blit sw\n") ;
	if(stat & L_FBC_BLIT_SRC_HID) printf("  blit src hidden\n") ;
	if(stat & L_FBC_BLIT_SRC_INT) printf("  blit src int\n") ;
	if(stat & L_FBC_BLIT_SRC_VIS) printf("  blit src vis\n") ;
	if(stat & L_FBC_BLIT_DST_HID) printf("  blit dst hidden\n") ;
	if(stat & L_FBC_BLIT_DST_INT) printf("  blit dst int\n") ;
	if(stat & L_FBC_BLIT_DST_VIS) printf("  blit dst vis\n") ;
	if(stat & L_FBC_DRAW_HARDWARE) printf("  draw hw\n") ;
	if(stat & L_FBC_DRAW_SOFTWARE) printf("  draw sw\n") ;
	if(stat & L_FBC_DRAW_HIDDEN) printf("  draw hidden\n") ;
	if(stat & L_FBC_DRAW_INTERSECT) printf("  draw int\n") ;
	if(stat & L_FBC_DRAW_VISIBLE) printf("  draw vis\n") ;
}


void
show_coords(Xgl_usgn32 *tec)
{
	printf("input: (%f,%f,%f)\n", TEC_FLOAT(tec, L_TEC_DATA00),
		TEC_FLOAT(tec, L_TEC_DATA01), TEC_FLOAT(tec, L_TEC_DATA02)) ;
	printf("mv output: (%f,%f,%f,%f)\n",
		TEC_FLOAT(tec, L_TEC_DATA04), TEC_FLOAT(tec, L_TEC_DATA05),
		TEC_FLOAT(tec, L_TEC_DATA06), TEC_FLOAT(tec, L_TEC_DATA07)) ;
	printf("vdc output: (%f,%f,%f)\n", TEC_FLOAT(tec, L_TEC_DATA08),
		TEC_FLOAT(tec, L_TEC_DATA09), TEC_FLOAT(tec, L_TEC_DATA10)) ;
}


void
show_mat2d(Xgl_usgn32 *tec,int n)
{
	printf("[%f %f]\n",
	  TEC_FLOAT(tec, L_TEC_DATA00+n+0), TEC_FLOAT(tec, L_TEC_DATA00+n+3));
	printf("[%f %f]\n",
	  TEC_FLOAT(tec, L_TEC_DATA00+n+1), TEC_FLOAT(tec, L_TEC_DATA00+n+4));
	printf("[%f %f]\n",
	  TEC_FLOAT(tec, L_TEC_DATA00+n+2), TEC_FLOAT(tec, L_TEC_DATA00+n+5));
}


void
show_mat(Xgl_usgn32 *tec,int n)
{
	printf("[%f %f %f %f]\n",
	  TEC_FLOAT(tec, L_TEC_DATA00+n+0), TEC_FLOAT(tec, L_TEC_DATA00+n+4),
	  TEC_FLOAT(tec, L_TEC_DATA00+n+8), TEC_FLOAT(tec, L_TEC_DATA00+n+12));
	printf("[%f %f %f %f]\n",
	  TEC_FLOAT(tec, L_TEC_DATA00+n+1), TEC_FLOAT(tec, L_TEC_DATA00+n+5),
	  TEC_FLOAT(tec, L_TEC_DATA00+n+9), TEC_FLOAT(tec, L_TEC_DATA00+n+13));
	printf("[%f %f %f %f]\n",
	  TEC_FLOAT(tec, L_TEC_DATA00+n+2), TEC_FLOAT(tec, L_TEC_DATA00+n+6),
	  TEC_FLOAT(tec, L_TEC_DATA00+n+10), TEC_FLOAT(tec, L_TEC_DATA00+n+14));
	printf("[%f %f %f %f]\n",
	  TEC_FLOAT(tec, L_TEC_DATA00+n+3), TEC_FLOAT(tec, L_TEC_DATA00+n+7),
	  TEC_FLOAT(tec, L_TEC_DATA00+n+11), TEC_FLOAT(tec, L_TEC_DATA00+n+15));
}



void
show_viewmat(Xgl_usgn32 *tec,int n)
{
	printf("[%f 0. 0.]\n", TEC_FLOAT(tec, L_TEC_DATA00+n+0));
	printf("[0. %f 0.]\n", TEC_FLOAT(tec, L_TEC_DATA00+n+2));
	printf("[0. 0. %f]\n", TEC_FLOAT(tec, L_TEC_DATA00+n+4));
	printf("[%f %f %f]\n", TEC_FLOAT(tec, L_TEC_DATA00+n+1),
	  TEC_FLOAT(tec, L_TEC_DATA00+n+3), TEC_FLOAT(tec, L_TEC_DATA00+n+5));
}
#endif	XGL_DBG
