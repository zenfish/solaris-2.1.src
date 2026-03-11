
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)GtUtils.h 1.13 92/10/23"

#ifndef _GTUTILS
#define _GTUTILS

#include <stdio.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <memory.h>
#include <sbusdev/gtreg.h>
#include "hk_public.h"
#include "GtMCB.h"
#include "GtCode.h"	// for XGLI_DLX_OP_SET_ATTR needed by PostAttr

#define PatStructSize(n) (8 + (n) << 2)

#define HAWK_fIfIfI(index) \
(((float)(index) + 0.5) / (float)GT_CMAP_SIZE)

// Common to 2d & 3d
#define    LineGroup               0x1
#define    NurbsCurveGroup         0x2
#define    NurbsSurfGroup          0x4
#define    GeneralCurvesGroup      0x8
#define    MarkerGroup             0x10
#define    StextGroup              0x20
#define    AtextGroup              0x40
#define    EdgeGroup               0x80
#define    PickGroup               0x100
#define    RasterGroup             0x200
#define    SurfFrontGroup          0x400
#define    SurfGeneralGroup        0x800
#define    ArcGroup                0x1000
#define    GeneralGroup            0x2000

// 3d
#define    General3dGroup	   	   0x4000
#define	   Line3dGroup			   0x8000
#define	   DCue3dGroup			   0x10000
#define    SurfBack3dGroup	   	   0x20000
#define    SurfFront3dGroup	   	   0x40000
#define    SurfGeneral3dGroup	   0x80000
#define    CurveGeneral3dGroup	   0x100000

// Misc.
#define    PixelMapping            0x200000
#define    WindowInited            0x400000

#ifdef XGL_DBG

extern int traceOn;   // bigger means more detailed tracing
extern int dbgLevel;  // should be renamed traceLevel

#define TRACE_INIT(tracing) (traceOn=tracing, dbgLevel=0)

#define Trace(s) \
if (traceOn > dbgLevel) { \
    for (int i = 0; i < dbgLevel; i++) \
        fprintf(stderr," "); \
    fprintf(stderr, "GT:"); \
    fprintf(stderr, s); \
    fprintf(stderr, "\n"); \
} else {/* nothing */}
// don't expect ; on the above, but expect one on all the following:
#define TRACE1(a, b) \
	do if (traceOn >= 10) fprintf(stderr, a, b); while(0)	/* expect ; */
#define INTRACE(s) Trace(s) do dbgLevel++; while(0)		/* expect ; */
#define OUTRACE(s) --dbgLevel; do Trace(s) while(0)		/* expect ; */
/*
 * If there is tracing when there should not be,
 * look for an INTRACE without an OUTTRACE.
 * If there is not tracing when there should be,
 * look for an OUTRACE without an INTTRACE.
 */

#else

#define Trace(dummy)
#define TRACE1(a, b)
#define INTRACE(dummy)
#define OUTRACE(dummy)

#endif

typedef struct {
    int        fd;      // Accelerator file descriptor
    Hkvc_umcb  *mcb;    // Pointer to VM Msg Ctl Blk
    Hk_context *ctx;    // Pointer to GT context
	Hk_context shadCtx; // Shadow GT context
    Hk_window_boundary *winBounds;
	Xgl_usgn32	patternSize;
	Hk_pattern	*pattern;// line pattern info
	int		    scratchPadSize;
	void	   *scratchPad;
    int     *dl;
    int     *volatile gtPC;
    int     *start, *mx, *loopCtrl, *flushLoc;
    struct gt_connect conn; // Structure used by hk_connect
} GtInfo;

typedef enum {
	Unsupported,
	Index_8,
	Rgb_8,
	Index_24,
	Rgb_24
} ColorMode;

#define PostAttr(attr, val) \
    hardware->post (XGLI_DLX_OP_SET_ATTR(attr), \
    sizeof (val) >> 2, (const int*)&(val), FALSE)

#define UpdateAttr(field, attr, val) \
if (memcmp((void*)&(hardware->gtInfo.shadCtx.field), \
	(const void*)&(val), (size_t)sizeof((val)))) { \
    PostAttr(attr, val); \
    memcpy((void*)&(hardware->gtInfo.shadCtx.field), \
	(const void*)&(val), (size_t)sizeof((val))); \
}

#define UpdateState(field, attr, val) UpdateAttr(s.field, attr, val)

#define EnsureSharedSpace(nBytes, typeField, field, sizeField) \
    if (hardware->gtInfo.sizeField < nBytes) { \
        if (hardware->gtInfo.sizeField) \
            munmap ((caddr_t)(hardware->gtInfo.field), \
                (size_t)(hardware->gtInfo.sizeField)); \
        hardware->gtInfo.field = (typeField*)mmap ((char *) 0, \
            (unsigned int)nBytes, PROT_READ | PROT_WRITE, MAP_SHARED, \
            hardware->gtInfo.fd, 0); \
        if ((int)(hardware->gtInfo.field) == -1) { \
            /* TODO: error check */ \
        } \
        hardware->gtInfo.sizeField = (int) nBytes; \
    }

extern void gtIdentity (Hk_dmatrix);
extern void initDefltGtCtx (Hk_context*);
extern void setPatternData (const Xgl_usgn32 dSize, const float data[],
    Hk_pattern *pattern);
extern Xgl_boolean cmpXForm(const double *s, double *d);
extern void cpyXForm(const double *src, double *dst);
extern double setScale(const Hk_dmatrix matrix);
#ifdef XGL_DBG
extern void dmpMat(double m[][4]);
#endif // XGL_DBG

#endif // _GTUTILS

