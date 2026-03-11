
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)DpMgrGt.cc 1.15 92/10/23"

#include <memory.h>
#include <fcntl.h>
#include <sbusdev/gtreg.h>
#include <sys/mman.h>
#include <signal.h>
#include <xgl/xgl.h>
#include "DpDevGt.h"
#include "DpMgrGt.h" 
#include "GtCode.h"
#include "GtMCB.h"
#include <xgli/utils.h>		// for XGLI_ASSERT

#ifdef _SOLARIS1

#    include <sys/ioctl.h>
#    include <unistd.h>    // for ioctl() & getpid()
#    include <sun/fbio.h>  // for ioctl()

#else // __SVR4__

#    include <sys/types.h>
#    include <sysent.h> // for SRV4 equivalent of getpagesize()
#    include <unistd.h>    // for ioctl() & getpid()
#    include <sys/fbio.h> // for ioctl()
#    include <sys/ioccom.h> // for FB_CONNECT stuff

#endif

#define GT_DEVICE_NAME  "/dev/gta0"
#define MAX_VM_SIZE     0x40000 // Max size for DL + Stack (4 byte words)
#define STACK            0x1000

static char *devName = GT_DEVICE_NAME;
    
static Hkvc_umcb *mcb;
static unsigned *gt_psvcr;

XglDpDev* XglDpMgrGt::createDpDev (XglDevice* device, Xgl_obj_desc*)
{ 
    return new XglDpDevGt(device, this); 
}

void XglDpMgrGt::inquire(XglDrawable*, Xgl_inquire *p)
{
    p->name = devName;
    p->dga_flag = TRUE;
    p->color_type.index = FALSE;
    p->color_type.rgb = TRUE;
    p->depth = 24;
    p->width = 0; // TODO..
    p->height = 0; // TODO..
    p->maximum_buffer = 1; // for now...
    p->db_buffer_is_copy = FALSE;
    p->pt_type.pt_dim_2d = TRUE;
    p->pt_type.pt_dim_3d = TRUE;
    p->pt_type.pt_type_int = FALSE;
    p->pt_type.pt_type_float = TRUE;
    p->pt_type.pt_type_double = FALSE;
    p->hlhsr_mode = XGL_HLHSR_Z_BUFFER;
    p->picking = XGL_INQ_HARDWARE;
    p->double_buffer = XGL_INQ_NOT_SUPPORTED; // TODO...
    p->indexed_color = XGL_INQ_NOT_SUPPORTED; // TODO...
    p->true_color = XGL_INQ_HARDWARE;
    p->depth_cueing = XGL_INQ_HARDWARE;
    p->lighting = XGL_INQ_HARDWARE;
    p->shading = XGL_INQ_HARDWARE;
    p->hlhsr = XGL_INQ_HARDWARE;
    p->antialiasing = XGL_INQ_HARDWARE;
}

static int			/* returns 0 if Hawk responds & clears *vcom */
wait_for_vcom(
    unsigned    *vcom, 
    unsigned     seconds) 
{
#ifdef	EVER_NEED_PRECISION // we don't, because we never "expect" signals
    unsigned	 	hundredths; 
    struct timeval	sleep_interval;

    sleep_interval.tv_sec = 0;
    sleep_interval.tv_usec = 10 * 1000;
    /* one hundredth of a second is 10 milliseconds or 10,000 microseconds. */

    for(hundredths = seconds * 100; (*vcom != 0) && (hundredths > 0);
	hundredths--)
	    (void)select( 32, (int*)0, (int*)0, (int*)0, &sleep_interval);
#else
    while( (*vcom != 0) && seconds-- )
	    sleep(1);
#endif

    return (*vcom != 0);
}

// Errors "never should happen", but we'll deal with them.
// TODO: do I18n on these strings (somehow).
static int	// return nonzero if we should exit
DealWithError(unsigned error)
{
    XGLI_ASSERT(*gt_psvcr == 0);
    /* Flush context to memory for examination and possible changing */
    mcb->command = HKUVC_FLUSH_RENDERING_PIPE
	| HKUVC_FLUSH_FULL_CONTEXT | HKUVC_PAUSE_WITHOUT_INTERRUPT;
    /* Tell Front End to do it */
    *gt_psvcr = 1;

    /* While we're waiting, print a more useful message */
    unsigned* trap_dpc = (unsigned*)mcb->dpc - 1; // subtract 1 WORD
    (void) fprintf(stderr,
	    "%s caused by instruction %#08x %s address %#08x\n",
		(error == HKERR_ILLEGAL_OP_CODE) ? "Illegal GT Op Code" :
		(error == HKERR_ILLEGAL_ATTRIBUTE) ? "Illegal GT Attribute" :
		"",
		    mcb->trap_instruction,
	    (error == HKERR_ILLEGAL_OP_CODE
	    || error == HKERR_ILLEGAL_ATTRIBUTE) ? "at" : "near",
	    trap_dpc);

    unsigned trap_instruction = *trap_dpc;
    if( (error == HKERR_ILLEGAL_OP_CODE || error == HKERR_ILLEGAL_ATTRIBUTE) &&
	(mcb->trap_instruction != trap_instruction) )
	(void) fprintf(stderr, "Host saw instruction %#08x there;\n\
either the instruction changed or the kernel mis-mapped that page.\n",
				trap_instruction);

    if( wait_for_vcom( gt_psvcr, 60) )
	(void) fprintf(stderr, "GT didn't react after error notification\n");

    if( getenv("XGL_GT_SOFT_ERROR") ) {
	fprintf(stderr, "Sleeping, attach debugger to pid %d\n", getpid());
	(void) fflush(stderr);	/* Make sure messaged are actually seen */
	/* wait an hour (what the heck...) */
	for (int i = 0; i < 3600; i++)
	    sleep(1);
    }
    return(1);	/* no use continuing */
}

// TODO: handler errors correctly
static void
userSignalHandler(void)
{
    unsigned status;
    unsigned dpc;
    unsigned error;
    unsigned op;
    unsigned code;
    unsigned count;

    status = mcb->status;
    dpc = mcb->dpc;
    error = mcb->errorcode;

    if (status & HKUVS_DONE_WITH_REQUEST) {
        // Now what did I ask it to do?  (return from interrupt)
    }
    else if (status & HKUVS_ERROR_CONDITION) {
        fprintf(stderr, "Unexpected GT Error %d at: 0x%.8X\n", error, dpc);
	int exit_code = DealWithError(error);
	if (exit_code)
		exit(exit_code);
    }
    else if (status & HKUVS_INSTRUCTION_TRAP) {
        // Decode instruction which caused the trap
 
        op = HK_EXTRACT_OP(mcb->trap_instruction);
        switch (op) {
            case HK_OP_TRAP:
                code = HK_EXTRACT_TCODE(mcb->trap_instruction);
                count = HK_EXTRACT_VCOUNT(mcb->trap_instruction);
                fprintf(stderr, "Unexpected GT trap %#x, %#x\n", code, count);
                break;
 
            case HK_OP_TRAP_DRAW:
                code = HK_EXTRACT_TCODE(mcb->trap_instruction);
                count = HK_EXTRACT_VCOUNT(mcb->trap_instruction);
                fprintf(stderr, "Unexpected GT trap_draw %#x, %#x\n", code, count);
                // Flush everything to allow access to context
		XGLI_ASSERT(*gt_psvcr == 0);
                mcb->command = HKUVC_FLUSH_RENDERING_PIPE
                    | HKUVC_FLUSH_FULL_CONTEXT | HKUVC_PAUSE_WITHOUT_INTERRUPT;
                *gt_psvcr = 1;               // Tell Front End to do it
		wait_for_vcom( gt_psvcr, 60);	// Wait for completion
 
            // Continue by returning from interrupt
            break;
 
            default:
                fprintf(stderr, "unrecognized GT trap: 0x%.8X\n",
                    mcb->trap_instruction);
        }
    }
}

// Sets up active fence
static int*
setFence (register int *dl, int *pcLoc, int **loopLoc)
{
	// Store gt pc value
    *dl++ =
	XGLI_DLX_OP_JMPR | XGLI_DLX_AM_IMMEDIATE | XGLI_DLX_REG_R5;
    *dl++ = 0;
    *dl++ =
	XGLI_DLX_OP_STU | XGLI_DLX_AM_ABSOLUTE | XGLI_DLX_REG_R5;
    *dl++ = (int)(pcLoc);
	// setup loop
    *dl++ =
	XGLI_DLX_OP_LDU | XGLI_DLX_AM_IMMEDIATE | XGLI_DLX_REG_R0;
	*loopLoc = dl;
    *dl++ = -1;
    *dl++ = XGLI_DLX_OP_BLEG | XGLI_DLX_REG_R0;
    *dl++ = -24;
    *dl++ = 0;
    *dl++ = 0;
	return dl;
}

#define OpCodeSize    2
#define FenceSize    10
#define JumpSize      2

#ifdef TRACE1
#	undef TRACE1
#	define TRACE1(dummy, dum2)
#endif

#define AwaitSpace \
    while (avail < need) { \
        gt = (int *)(*gtInfo.gtPC);  \
TRACE1("dl %x\n", dl); \
TRACE1("gt %x\n", gt); \
TRACE1("avail %d\n", avail); \
TRACE1("need  %d\n", need); \
        if (dl <= gt) { \
            avail = gt - dl; \
TRACE1("gt ahead. avail %d\n", avail); \
        } \
        else { \
            avail = gtInfo.mx - dl - FenceSize - JumpSize; \
TRACE1("dl ahead. avail %d\n", avail); \
            if (avail < need) { \
                if (avail <= 0xFFFF) { \
                    *dl = (int)(XGLI_DLX_OP_NOPD | (avail - 1)); \
                } \
                else { \
                    *dl++ = \
                    XGLI_DLX_OP_JMPL | XGLI_DLX_AM_ABSOLUTE | XGLI_DLX_REG_R5; \
                    *dl = (int)(gtInfo.mx - FenceSize - JumpSize); \
                } \
                dl = gtInfo.mx - FenceSize - JumpSize; \
                lastLoop = gtInfo.loopCtrl; \
                dl = setFence (dl, gtInfo.gtPC, &gtInfo.loopCtrl); \
                *dl++ = XGLI_DLX_OP_JMPL | XGLI_DLX_AM_ABSOLUTE | \
                        XGLI_DLX_REG_R5; \
                *dl++ = (int)(gtInfo.start); \
                *lastLoop = 0; \
                dl = gtInfo.start; \
            } \
        } \
    }

void
XglDpMgrGt::post (int opCode, int nItems, const int *items, int goFlag)
{
    INTRACE("post");
    int *lastLoop, *gt, *dl = gtInfo.dl;
    int avail = 0, need = OpCodeSize + nItems + FenceSize;
    while (avail < need) {
        gt = (int *)(*gtInfo.gtPC); 
TRACE1("dl %x\n", dl);
TRACE1("gt %x\n", gt);
TRACE1("avail %d\n", avail);
TRACE1("need  %d\n", need);
        if (dl <= gt) {
            avail = gt - dl;
TRACE1("gt ahead. avail %d\n", avail);
        }
        else {
            avail = gtInfo.mx - dl - FenceSize - JumpSize;
TRACE1("dl ahead. avail %d\n", avail);
            if (avail < need) {
                if (avail <= 0xFFFF) {
                    *dl = XGLI_DLX_OP_NOPD | (avail - 1);
                }
                else {
                    *dl++ =
                    XGLI_DLX_OP_JMPL | XGLI_DLX_AM_ABSOLUTE | XGLI_DLX_REG_R5;
                    *dl = (int)(gtInfo.mx - FenceSize - JumpSize);
                }
                dl = gtInfo.mx - FenceSize - JumpSize;
                lastLoop = gtInfo.loopCtrl;
                dl = setFence (dl, gtInfo.gtPC, &gtInfo.loopCtrl);
                *dl++ = XGLI_DLX_OP_JMPL | XGLI_DLX_AM_ABSOLUTE |
                        XGLI_DLX_REG_R5;
                *dl++ = (int)(gtInfo.start);
                *lastLoop = 0;
                dl = gtInfo.start;
            }
        }
    }
	*dl++ = (int)opCode;
    memcpy(dl, items, nItems << 2);
    dl += nItems;
    if (goFlag) {
        lastLoop = gtInfo.loopCtrl;
        dl = setFence (dl, gtInfo.gtPC, &gtInfo.loopCtrl);
        *lastLoop = 0;
    }
    gtInfo.dl = dl;
    OUTRACE("post Done");
}

#define Prolog(nGTWords) \
    int *lastLoop, *gt, *dl = gtInfo.dl; \
    Xgl_usgn32 avail = 0; \
    Xgl_usgn32 need = OpCodeSize + (nGTWords) + FenceSize; \
	AwaitSpace \
	*dl++ = (int)opCode; \
	register float *fp = (float *)dl

#define Epilog \
	dl = (int*)fp; \
    if (goFlag) { \
        lastLoop = gtInfo.loopCtrl; \
        dl = setFence (dl, gtInfo.gtPC, &gtInfo.loopCtrl); \
        *lastLoop = 0; \
    } \
    gtInfo.dl = dl

void
XglDpMgrGt::post (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
const Xgl_usgn32 *items, Xgl_boolean goFlag)
{
    INTRACE("post Xgl_usgn32");
	Prolog (nItems);
    memcpy(fp, items, (unsigned int)(nItems << 2));
	fp += nItems;
	Epilog;
    OUTRACE("post Done");
}

void
XglDpMgrGt::post2d (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
const Xgl_pt_i2d *items, Xgl_boolean goFlag)
{
    INTRACE("post2d Xgl_pt_i2d");
	Prolog ((nItems * sizeof (Xgl_pt_f3d)) >> 2);
    while (nItems--) {
		*fp++ = items->x;
		*fp++ = items->y;
		*fp++ = 0.0;
		items++;
	}
	Epilog;
    OUTRACE("post2d Done");
}

void
XglDpMgrGt::post2d (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
const Xgl_pt_color_i2d *items, Xgl_boolean goFlag)
{
    INTRACE("post2d Xgl_pt_color_i2d");
	Prolog ((nItems * sizeof (Xgl_pt_color_f3d)) >> 2);
    while (nItems--) {
		*fp++ = items->x;
		*fp++ = items->y;
		*fp++ = 0.0;
		*fp++ = items->color.rgb.r;
		*fp++ = items->color.rgb.g;
		*fp++ = items->color.rgb.b;
		items++;
	}
	Epilog;
    OUTRACE("post2d Done");
}
void
XglDpMgrGt::post2d (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
const Xgl_pt_f2d *items, Xgl_boolean goFlag)
{
    INTRACE("post2d Xgl_pt_f2d");
	Prolog ((nItems * sizeof (Xgl_pt_f3d)) >> 2);
    while (nItems--) {
		*fp++ = items->x;
		*fp++ = items->y;
		*fp++ = 0.0;
		items++;
	}
	Epilog;
    OUTRACE("post2d Done");
}

void
XglDpMgrGt::post2d (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
const Xgl_pt_color_f2d *items, Xgl_boolean goFlag)
{
    INTRACE("post2d Xgl_pt_color_f2d");
	Prolog ((nItems * sizeof (Xgl_pt_color_f3d)) >> 2);
    while (nItems--) {
		*fp++ = items->x;
		*fp++ = items->y;
		*fp++ = 0.0;
		*fp++ = items->color.rgb.r;
		*fp++ = items->color.rgb.g;
		*fp++ = items->color.rgb.b;
		items++;
	}
	Epilog;
    OUTRACE("post2d Done");
}

void
XglDpMgrGt::post3d (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
const Xgl_pt_f3d *items, Xgl_boolean goFlag)
{
    INTRACE("post Xgl_pt_f3d");
	Prolog ((nItems * sizeof (Xgl_pt_f3d)) >> 2);
    memcpy(dl, items, (int)((nItems * sizeof (Xgl_pt_f3d)) >> 2));
	fp += (nItems * sizeof (Xgl_pt_f3d)) >> 2;
	Epilog;
    OUTRACE("post Done");
}

void
XglDpMgrGt::post3d (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
const Xgl_pt_color_f3d *items, Xgl_boolean goFlag)
{
    INTRACE("post Xgl_pt_color_f3d");
	Prolog ((nItems * sizeof (Xgl_pt_color_f3d)) >> 2);
    memcpy(dl, items, (int)((nItems * sizeof (Xgl_pt_color_f3d)) >> 2));
	fp += (nItems * sizeof (Xgl_pt_color_f3d)) >> 2;
	Epilog;
    OUTRACE("post Done");
}

void
XglDpMgrGt::post3d (Xgl_usgn32 opCode, Xgl_usgn32 nItems,
const Xgl_pt_normal_f3d *items, Xgl_boolean goFlag)
{
    INTRACE("post Xgl_pt_normal_f3d");
	Prolog ((nItems * sizeof (Xgl_pt_f3d)) >> 2);
    while (nItems--) {
		*fp++ = items->x;
		*fp++ = items->y;
		*fp++ = items->z;
		items++;
	}
	Epilog;
    OUTRACE("post Done");
}

// Generic functions:

void
XglDpMgrGt::synchronize ()
{
    INTRACE("XglDpMgrGt::synchronize");
	int *lastLoop;
    Xgl_boolean wrap = assureContigSpace (FenceSize);
   	// erect fence
   	lastLoop = gtInfo.loopCtrl;
   	gtInfo.dl = setFence (gtInfo.dl, gtInfo.gtPC, &gtInfo.loopCtrl);
   	// tear down old fence
   	*lastLoop = 0;
   	// wait for GT to catch up
	int q = (int)(gtInfo.loopCtrl);
	int p = (int)(*(gtInfo.gtPC));
	while (abs(p - q) > 12) // 3 words
		p = (int)(*(gtInfo.gtPC));
    OUTRACE("XglDpMgrGt::synchronize Done");
}

// Waits if necessary for nWords contiguous space to be available.
// Returns TRUE if wrapped around the circular buffer else FALSE.

Xgl_boolean
XglDpMgrGt::assureContigSpace (Xgl_usgn32 nWords)
{
	int *lastLoop, *gt;
    Xgl_usgn32 avail = 0, need = OpCodeSize + nWords + FenceSize;
	Xgl_boolean retStatus = FALSE;

	while (avail < need) {
        gt = (int *)(*gtInfo.gtPC);
        if (gtInfo.dl <= gt)
            avail = gt - gtInfo.dl;
        else {
            avail = gtInfo.mx - gtInfo.dl - FenceSize - JumpSize;
            if (avail < need) {
                if (avail <= 0xFFFF)
                    *gtInfo.dl = (int)(XGLI_DLX_OP_NOPD | (avail - 1));
                else {
                    *gtInfo.dl++ = XGLI_DLX_OP_JMPL |
						XGLI_DLX_AM_ABSOLUTE | XGLI_DLX_REG_R5;
                    *gtInfo.dl = (int)(gtInfo.mx-FenceSize-JumpSize);
                }
                gtInfo.dl = gtInfo.mx - FenceSize - JumpSize;
                lastLoop = gtInfo.loopCtrl;
                gtInfo.dl = setFence (gtInfo.dl, gtInfo.gtPC, &gtInfo.loopCtrl);
				retStatus = TRUE;
                *gtInfo.dl++ = XGLI_DLX_OP_JMPL | XGLI_DLX_AM_ABSOLUTE |
                        XGLI_DLX_REG_R5;
                *gtInfo.dl++ = (int)(gtInfo.start);
                *lastLoop = 0;
                gtInfo.dl = gtInfo.start;
            }
        }
    }
	return retStatus;
}

#define OddWord(x) (((int)(x)) & 0x7)

Xgl_usgn32*
XglDpMgrGt::postOpCode (Xgl_usgn32 opCode, Alignment align)
{
	switch (align) {
		case DontCare:
			*gtInfo.dl = (int)opCode;
		break;
		case OddWord:
			if (!OddWord (gtInfo.dl))
				*gtInfo.dl++ = XGLI_DLX_OP_NOPD;
			*gtInfo.dl = (int)opCode;
		break;
		case EvenWord:
			if (OddWord (gtInfo.dl))
				*gtInfo.dl++ = XGLI_DLX_OP_NOPD;
			*gtInfo.dl = (int)opCode;
		break;
	}
	Xgl_usgn32 *retVal = (Xgl_usgn32 *)gtInfo.dl;
	gtInfo.dl++;
	return retVal;
}

void
XglDpMgrGt::postMove (Hk_vertex *v)
{
	register float *fp = (float *) gtInfo.dl;
	*((int *)(fp)) = HK_LINE_MOVE;
	*++fp = v->x; *++fp = v->y; *++fp = v->z;
	gtInfo.dl = (int *) ++fp;
}

void
XglDpMgrGt::postMove (Hk_rgb_vertex *v)
{
	register float *fp = (float *) gtInfo.dl;
	*((int *)(fp)) = HK_LINE_MOVE;
	*++fp = v->x; *++fp = v->y; *++fp = v->z;
	*++fp = v->r; *++fp = v->g; *++fp = v->b;
	gtInfo.dl = (int *) ++fp;
}

void
XglDpMgrGt::postDraw (Hk_vertex *v)
{
	register float *fp = (float *) gtInfo.dl;
	*((int *)(fp)) = HK_LINE_DRAW;
	*++fp = v->x; *++fp = v->y; *++fp = v->z;
	gtInfo.dl = (int *) ++fp;
}

void
XglDpMgrGt::postDraw (Hk_rgb_vertex *v)
{
	register float *fp = (float *) gtInfo.dl;
	*((int *)(fp)) = HK_LINE_DRAW;
	*++fp = v->x; *++fp = v->y; *++fp = v->z;
	*++fp = v->r; *++fp = v->g; *++fp = v->b;
	gtInfo.dl = (int *) ++fp;
}

void
XglDpMgrGt::postPoint (Hk_vertex *v)
{
	register float *fp = (float *) gtInfo.dl;
	*fp++ = v->x; *fp++ = v->y; *fp++ = v->z;
	gtInfo.dl = (int *) fp;
}

void
XglDpMgrGt::postPoint (Hk_rgb_vertex *v)
{
	register float *fp = (float *) gtInfo.dl;
	*fp++ = v->x; *fp++ = v->y; *fp++ = v->z;
	*fp++ = v->r; *fp++ = v->g; *fp++ = v->b;
	gtInfo.dl = (int *) fp;
}

void
XglDpMgrGt::post (Xgl_usgn32 nItems, double *items)
{
	register double *dp = (double *) gtInfo.dl;
	while (nItems--)
		*dp++ = *items++;
	gtInfo.dl = (int *) dp;
}

static const int GtLag = FenceSize * 100; /* fence = 1% of lag size */

void
XglDpMgrGt::concludePrim (Xgl_boolean mustFlush)
{
	int *lastLoop = gtInfo.loopCtrl;
    // flush if ASAP or if GT is far behind, or if we've wrapped.
    if ( mustFlush || ((gtInfo.dl - lastLoop) > GtLag) ||
		(lastLoop > gtInfo.dl) )
		{
			gtInfo.dl = setFence (gtInfo.dl,gtInfo.gtPC,&gtInfo.loopCtrl);
			*lastLoop = 0; // release previous fence
		}
}


XglDpMgrGt::XglDpMgrGt()
{
    INTRACE("XglDpMgrGt::XglDpMgrGt");

    // any basic setting of XglDpMgrGt state should go here:
    lastCtxID = curCtxID = 0;
	gtInfo.scratchPadSize = 0;
    gtInfo.scratchPad = NULL;
    gtInfo.patternSize = 0;
    gtInfo.pattern = NULL;

    // Open Hawk (get the kernel connections) TODO: get from xgl di
    gtInfo.fd = open(devName, O_RDWR); // TODO error check

    // Allocate the required virtual memory

    // Set up an MCB and a context TODO: error check
    gtInfo.mcb = (Hkvc_umcb *) mmap ((char *) 0, sizeof(Hkvc_umcb),
         PROT_READ | PROT_WRITE, MAP_SHARED, gtInfo.fd, 0);

TRACE1("mcb: %x\n", (int)gtInfo.mcb);

    unsigned *ptr = (unsigned *) gtInfo.mcb;
    for (int i = 0; i < (sizeof(Hkvc_umcb) / sizeof(unsigned)); i++)
        *ptr++ = 0;  // Clear out all words

    // set up win bounds
    // TODO: error check
    gtInfo.winBounds = (Hk_window_boundary *)mmap((char *) 0, 
    sizeof(Hk_window_boundary), PROT_READ | PROT_WRITE, MAP_SHARED, 
    gtInfo.fd, 0);
TRACE1("winBounds: %x\n",(int)(gtInfo.winBounds));
    // stick some values in it
    gtInfo.winBounds->xleft = gtInfo.winBounds->ytop = 0;
    gtInfo.winBounds->width = gtInfo.winBounds->height = 256;
    
    gtInfo.dl = NULL;

    int *base = (int *) mmap ((char *) 0, MAX_VM_SIZE << 2, // TODO: error check
         PROT_READ | PROT_WRITE, MAP_SHARED, gtInfo.fd, 0);

    gtInfo.gtPC = base++;
    *gtInfo.gtPC = 0;
TRACE1("gtPC: %x\n", (int)gtInfo.gtPC);
base++;
    gtInfo.start = gtInfo.dl = base;
TRACE1("start: %x\n", (int)gtInfo.start);

    gtInfo.mx = gtInfo.gtPC + MAX_VM_SIZE - 2 - STACK;
TRACE1("max: %x\n", (int)gtInfo.mx);

    // put a jump to start at end of buffer
    //*gtInfo.mx = XGLI_DLX_OP_JMPL | XGLI_DLX_AM_ABSOLUTE | XGLI_DLX_REG_R5;
    //*(gtInfo.mx + 1) = (int)(gtInfo.start);

    gtInfo.mcb->magic = HK_UMCB_MAGIC;
    gtInfo.mcb->version = HK_UMCB_VERSION;

    // create a gt context
    // TODO error check
    gtInfo.ctx = (Hk_context *)mmap((char *) 0, sizeof(Hk_context),
    PROT_READ | PROT_WRITE, MAP_SHARED, gtInfo.fd, 0);
    initDefltGtCtx (gtInfo.ctx);
    initDefltGtCtx (&gtInfo.shadCtx);

    gtInfo.mcb->context = (unsigned *)gtInfo.ctx;

    // Initialize the stack pointer and DPC etc
    gtInfo.ctx->risc_regs[HK_RISC_SP] = (int) gtInfo.gtPC + MAX_VM_SIZE;
    gtInfo.ctx->dpc = ((unsigned) gtInfo.dl);
    gtInfo.ctx->ptr_window_boundary = gtInfo.winBounds;

    // Initialize window boundaries
    gtInfo.winBounds->xleft = gtInfo.winBounds->ytop = 0;
    gtInfo.winBounds->width = gtInfo.winBounds->height = 600;

    // Connect to fesim and pass initial information
    gtInfo.conn.gt_pmsgblk = gtInfo.mcb;

    // Set up a signal handler (must come before hk_connect)
    mcb = gtInfo.mcb;
    gt_psvcr = gtInfo.conn.gt_psvcr;
    signal(SIGXCPU, (SIG_PF)userSignalHandler);

    // initialize stream
    gtInfo.dl = setFence (gtInfo.dl, gtInfo.gtPC, &gtInfo.loopCtrl);

    if (ioctl(gtInfo.fd, FB_CONNECT, &gtInfo.conn)) {
        TRACE( "ioctl failed.");
        exit(1);
    }
    // Load the context
    while (*gtInfo.conn.gt_puvcr) ; // Make sure Hawk is ready

    gtInfo.mcb->command = HKUVC_LOAD_CONTEXT | HKUVC_PAUSE_WITHOUT_INTERRUPT;
    *gtInfo.conn.gt_puvcr = 1;
    gtInfo.mcb->command = 0;
    OUTRACE("XglDpMgrGt::XglDpMgrGt Done");
}

XglDpMgrGt::~XglDpMgrGt()
{
    INTRACE("XglDpMgrGt::~XglDpMgrGt");
	if (gtInfo.fd >= 0)
		close (gtInfo.fd);
	if (gtInfo.mcb)
		munmap ((caddr_t)gtInfo.mcb, (int)sizeof (Hkvc_umcb));
	if (gtInfo.winBounds)
		munmap ((caddr_t)gtInfo.winBounds,
		(int)sizeof (Hk_window_boundary));
	if (gtInfo.gtPC)
		munmap ((caddr_t)gtInfo.gtPC, (int)(MAX_VM_SIZE << 2));
	if (gtInfo.ctx)
		munmap ((caddr_t)gtInfo.ctx, (int)sizeof(Hk_context));
	if (gtInfo.scratchPad)
		munmap ((caddr_t)gtInfo.scratchPad, (int)gtInfo.scratchPadSize);
	if (gtInfo.pattern)
		munmap ((caddr_t)gtInfo.pattern, (int)gtInfo.patternSize);
    OUTRACE("XglDpMgrGt::~XglDpMgrGt Done");
}

