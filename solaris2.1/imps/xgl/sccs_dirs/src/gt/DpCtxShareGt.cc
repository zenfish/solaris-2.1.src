
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)DpCtxShareGt.cc 1.5 92/10/23"

#include <malloc.h>
#include <sys/mman.h>

#include <xgl/xgl.h>
#include <xgli/PrimData.h>
#include <xgli/StrokeGroup.h>
#include <xgli/RasterWin.h>
#include <xgli/LinePattern.h>
#include <xgli/Context.h>
#include <xgli/Cmap.h>
#include <xgli/Marker.h>
#include <xgli/Drawable.h>

#include "DpMgrGt.h"
#include "DpDevGt.h"
#include "GtUtils.h"
#include "GtCode.h"
#include "DpCtxShareGt.h"

typedef struct {
        int *buf;
        int baseWidth;
        int width;
        int height;
        int offset;
        int x;
        int y;
} DrawSaveStruct8;

typedef struct {
        int *buf;
        int baseWidth;
        int width;
        int height;
        int x;
        int y;
} DrawSaveStruct32;

#define Int2Float(x) ((float)(x) / 255.0)
#define Float2Int(x) (int)((x) * 255.0 + 0.5)

int
XglDpCtxShareGt::getPixel(Xgl_pt_i2d* pt, Xgl_color* col, Xgl_boolean *obscured)
{
    INTRACE("XglDpCtxShareGt::getPixel");

	EnsureSharedSpace (16, void, scratchPad, scratchPadSize)
 
    // tell gt to fill the buffer
    DrawSaveStruct8 arg8;
    DrawSaveStruct32 arg32;
 
    Xgl_usgn32 h = dpDev->device->getDrawable()->getWindowHeight();

	const Xgl_vdc_orientation orient = ctx->getVdcOrientation();

    if (colorMode == Index_8 || colorMode == Rgb_8) {
        arg8.buf = (int *)(hardware->gtInfo.scratchPad);
        arg8.height = 1;
        arg8.x = (int)pt->x;
		if (orient == XGL_Y_UP_Z_TOWARD)
        	arg8.y = (int)(h - 1 - pt->y);
		else
			arg8.y = (int)(pt->y);
        arg8.baseWidth = 4;
        arg8.width = 1;
        arg8.offset = 3;
        hardware->post((int)XGLI_DLX_OP(HK_OP_SAVE_IMAGE_8)
        |XGLI_DLX_AM_ABSOLUTE, sizeof (DrawSaveStruct8) >> 2,
        (int*)&arg8, TRUE);
 
        hardware->synchronize();
 
        Xgl_usgn32 pixIndex = (int)(*arg8.buf & 0xff);

		void (*inverseMap)(Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean);
    	inverseMap = dpDev->cMap->getInverseColorMapper();
		inverseMap((Xgl_cmap)dpDev->cMap, col, &pixIndex, TRUE);
    }
    else if (colorMode == Rgb_24) {
        arg32.buf = (int *)(hardware->gtInfo.scratchPad);
        arg32.x= (int)pt->x;
		if (orient == XGL_Y_UP_Z_TOWARD)
        	arg32.y = (int)(h - 1 - pt->y);
		else
			arg32.y = (int)(pt->y);
        arg32.baseWidth = arg32.width = arg32.height = 1;
 
        hardware->post((int)XGLI_DLX_OP(HK_OP_SAVE_IMAGE_32)
        |XGLI_DLX_AM_ABSOLUTE, sizeof (DrawSaveStruct32) >> 2,
        (int*)&arg32, TRUE);
 
        hardware->synchronize();
        col->rgb.b = Int2Float ((*(arg32.buf) >> 16) & 0xff);
        col->rgb.g = Int2Float ((*(arg32.buf) >>  8) & 0xff);
        col->rgb.r = Int2Float ((*(arg32.buf)      ) & 0xff);
    }
    // TODO: other modes
    *obscured = FALSE; // TODO: how to determine this?
    OUTRACE("XglDpCtxShareGt::getPixel Done");
    return 1;
}

int
XglDpCtxShareGt::setPixel(Xgl_pt_i2d *pt, Xgl_color *col)
{
    INTRACE("XglDpCtxShareGt::setPixel");

	EnsureSharedSpace (16, void, scratchPad, scratchPadSize)
 
    DrawSaveStruct8 arg8;
    DrawSaveStruct32 arg32;
 
    Xgl_usgn32 h= dpDev->device->getDrawable()->getWindowHeight();

    if (colorMode == Index_8) {
        arg8.buf = (int *)(hardware->gtInfo.scratchPad);
        arg8.height = 1;
        arg8.x= (int)pt->x;
        arg8.y = (int)(h - 1 - pt->y);
        arg8.baseWidth = 4;
        arg8.width = 1;
        arg8.offset = 3;

		void (*mapper)(Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean);
		mapper = dpDev->cMap->getColorMapper();
    	mapper (dpDev->cMap, col, (Xgl_usgn32*)(arg8.buf), TRUE);

        hardware->post((int)XGLI_DLX_OP(HK_OP_DRAW_IMAGE_8)
        |XGLI_DLX_AM_ABSOLUTE, sizeof (DrawSaveStruct8) >> 2,
        (int*)&arg8, FALSE);
    }
    else if (colorMode == Rgb_24) {
        arg32.buf = (int *)(hardware->gtInfo.scratchPad);
        arg32.x= (int)pt->x;
        arg32.y = (int)(h - 1 - pt->y);
        arg32.baseWidth = arg32.width = arg32.height = 1;

		*arg32.buf =
			Float2Int (col->rgb.r)
			| (Float2Int (col->rgb.g) << 8)
			| (Float2Int (col->rgb.b) << 16);
 
        hardware->post((int)XGLI_DLX_OP(HK_OP_DRAW_IMAGE_32)
        |XGLI_DLX_AM_ABSOLUTE, sizeof (DrawSaveStruct32) >> 2,
        (int*)&arg32, FALSE);
    }
    // TODO: other modes
    OUTRACE("XglDpCtxShareGt::setPixel Done");
    return 1;
}

int
XglDpCtxShareGt::setPixelRow(Xgl_usgn32 stcol, Xgl_usgn32 row,
	Xgl_usgn32 count, Xgl_color *colors)
{	// TODO: This can be optimized muchly
	Xgl_pt_i2d pt;
	pt.x = stcol;
	pt.y = row;
	while (count--) {
		if (!setPixel (&pt, colors++))
			return 0;
		pt.x++;
	}
	return 1;
}

int
XglDpCtxShareGt::setMultiPixel(Xgl_usgn32 count, Xgl_pt_i2d *pts,
	Xgl_color *colors)
{
	while (count--)
		if (!setPixel (pts++, colors++))
			return 0;
	return 1;
}

// TODO: XGL_BLEND_ADD_TO_BG -> ??? mapping
static int xgl2gtBlend[4] = 
			{HK_AA_NONE, HK_AA_ARBITRARY, HK_AA_CONSTANT, HK_AA_NONE};


XglDpCtxShareGt::XglDpCtxShareGt(XglDpDevGt *dev, XglContext *context)
{
	dpDev = dev;
    ctx = context;
	hardware = dev->hardware;
	id = ++(hardware->lastCtxID);
	updateStatus = 0;
	idx2Float = NULL;
	lastPointType = XGL_PT_I2D;
	postPts = XglDpCtxShareGt::posti2d;

	// set color mode
    Xgl_usgn32 depth = ((XglRasterWin*)(dev->ras))->getDepth();
    Xgl_color_type cType = ((XglDevice*)(dev->ras))->getColorType();
    if (depth == 8)
        if (cType == XGL_COLOR_INDEX) {
            colorMode = Index_8;
			colCvt = XglDpCtxShareGt::ccIdx8;
            resetIdx2Float();
        }
        else if (cType == XGL_COLOR_RGB) {
            colorMode = Rgb_8;
			colCvt = XglDpCtxShareGt::ccRgb8;
            resetIdx2Float();
		}
        else
            colorMode = Unsupported; // TODO: error
    else if (depth == 24)
        if (cType == XGL_COLOR_INDEX) {
            colorMode = Index_24;
			colCvt = XglDpCtxShareGt::ccIdx24;
		}
        else if (cType == XGL_COLOR_RGB) {
            colorMode = Rgb_24;
			colCvt = XglDpCtxShareGt::ccRgb24;
		}
        else
            colorMode = Unsupported; // TODO: error
    else
        colorMode = Unsupported; // TODO: error

	// TODO: use Ed Falks stuff when available
    if (colorMode == Index_8 || colorMode == Rgb_8) {
        Hk_plane_group planeGroup = HK_8BIT_RED; // or 3 (HK_8BIT_OVERLAY)?
        UpdateAttr (plane_group, HK_PLANE_GROUP, planeGroup);
    }
}

XglDpCtxShareGt::~XglDpCtxShareGt()
{
	if (idx2Float)
		free((char *)idx2Float);
}

void
XglDpCtxShareGt::handleChanges(
     Xgl_usgn32 grp,
     Xgl_usgn32 changeBits,
	 const XglStrokeGroup *curStroke,
     void (XglDpCtxShareGt::*hdlFunc)(Xgl_usgn32,
		const XglStrokeGroup*))
{ 
    if (id == hardware->curCtxID) { 
        if (updateStatus & grp) { 
                (this->*(hdlFunc))(changeBits, curStroke); 
        } 
        else { 
            (this->*(hdlFunc))(~0, curStroke); 
            updateStatus |= grp; 
        } 
    } 
    else { 
        (this->*(hdlFunc))(~0, curStroke); 
        updateStatus = grp; 
    } 
}

void
XglDpCtxShareGt::handleGeneralChanges(Xgl_usgn32 changeBits,
const XglStrokeGroup *)
{
	if (changeBits) {
        if (changeBits & XGLI_THRESHOLD_MASK) {
// TODO: Check what this is
        }
        if (changeBits & XGLI_PLANE_MASK_MASK) {
            const Xgl_usgn32 msk = ctx->getPlaneMask();
            UpdateState (plane_mask, HK_PLANE_MASK, msk);
        }
        if (changeBits & XGLI_ROP_MASK) {
            Hk_raster_op ropGt;
            switch (ctx->getRop()) {
                case XGL_ROP_CLEAR:
                    ropGt = HK_ROP_CLR;
                    break;
                case XGL_ROP_AND:
                    ropGt = HK_ROP_SRC_AND_DST;
                    break;
                case XGL_ROP_AND_REVERSE:
                    ropGt = HK_ROP_SRC_AND_NDST;
                    break;
                case XGL_ROP_COPY:
                    ropGt = HK_ROP_SRC;
                    break;
                case XGL_ROP_AND_INVERTED:
                    ropGt = HK_ROP_NSRC_AND_DST;
                    break;
                case XGL_ROP_NOOP:
                    ropGt = HK_ROP_DST;
                    break;
                case XGL_ROP_XOR:
                    ropGt = HK_ROP_SRC_XOR_DST;
                    break;
                case XGL_ROP_OR:
                    ropGt = HK_ROP_SRC_OR_DST;
                    break;
                case XGL_ROP_NOR:
                    // TODO: Check if ok
                    ropGt = HK_ROP_SRC_NOR_DST;
                    break;
                case XGL_ROP_EQUIV:
                    // TODO: Check if ok
                    ropGt = HK_ROP_SRC_XNOR_DST;
                    break;
                case XGL_ROP_INVERT:
                    ropGt = HK_ROP_NOT_DST;
                    break;
                case XGL_ROP_OR_REVERSE:
                    ropGt = HK_ROP_SRC_OR_NDST;
                    break;
                case XGL_ROP_COPY_INVERTED:
                    ropGt = HK_ROP_NOT_SRC;
                    break;
                case XGL_ROP_OR_INVERTED:
                    ropGt = HK_ROP_NSRC_OR_DST;
				    break;
                case XGL_ROP_NAND:
                    // TODO: Check if ok
                    ropGt = HK_ROP_SRC_NAND_DST;
                    break;
                default:
                    break;
            }         
            UpdateState (raster_op, HK_RASTER_OP, ropGt);
        }
		if (changeBits & XGLI_BACKGROUND_COLOR_MASK) {
// TODO: what about fast clear??
            Hk_rgb rgb;
			(this->*colCvt) (&ctx->getBackgroundColor(), &rgb);
            UpdateAttr (window_bg_color, HK_WINDOW_BG_COLOR, rgb);
        }
        if (changeBits & XGLI_NEW_FRAME_ACTION_MASK) {
            const Xgl_ctx_new_frame_action nfa = ctx->getNewFrameAction();
// TODO: Check with Dean
        }
        if (changeBits & XGLI_DEVICE_MASK) {
// TODO: Could this change?
        }
        if (changeBits & XGLI_DEFERRAL_MODE_MASK) {
            const Xgl_deferral_mode dMde = ctx->getDeferralMode();
// TODO: How do we handle??
        }
        if (changeBits & XGLI_RENDER_BUFFER_MASK) {
            const Xgl_render_mode rMde = ctx->getRenderBuffer();
// TODO: How do we handle??
        }
        if (changeBits & XGLI_GEOM_DATA_IS_VOLATILE_MASK) {
            const Xgl_boolean vol = ctx->getGeomDataIsVolatile();
// TODO: How do we handle??
        }
    }
}

void
XglDpCtxShareGt::handleLineChanges(Xgl_usgn32 changeBits,
	const XglStrokeGroup *)
{
    if (changeBits) {
    	// Get what has changed in the line group

        if (changeBits & XGLI_LINE_ALT_COLOR_MASK) {
			Hk_rgb rgb;
			(this->*colCvt) (&ctx->getLineAltColor(), &rgb);
			UpdateState (line_off_color, HK_LINE_OFF_COLOR, rgb);
        }
        if (changeBits & XGLI_LINE_CAP_MASK) {
			static Hk_line_cap xglCap2gt[3] =
			{HK_CAP_BUTT, HK_CAP_ROUND, HK_CAP_SQUARE};

			Hk_line_cap cap = xglCap2gt[ctx->getLineCap()];
			UpdateState (hki_line_cap, HK_LINE_CAP, cap);
        }
        if (changeBits & XGLI_LINE_COLOR_MASK) {
			Hk_rgb rgb;
			(this->*colCvt) (&ctx->getLineColor(), &rgb);
			UpdateState (hki_line_color, HK_LINE_COLOR, rgb);
        }
        if (changeBits & XGLI_LINE_JOIN_MASK) {
			static Hk_line_join xglJoin2gt[4] =
			{HK_JOIN_MITER, HK_JOIN_ROUND, HK_JOIN_BEVEL, HK_JOIN_BUTT};

			Hk_line_join join = xglJoin2gt[ctx->getLineJoin()];
			UpdateState (hki_line_join, HK_LINE_JOIN, join);
        }
        if (changeBits & XGLI_LINE_MITER_LIMIT_MASK) {
            const float lim = ctx->getLineMiterLimit();
			UpdateState (hki_line_miter_limit, HK_LINE_MITER_LIMIT, lim);
        }
        if (changeBits & XGLI_LINE_WIDTH_SCALE_FACTOR_MASK) {
            float width = ctx->getLineWidthScaleFactor();
            if (width == 0.0) width = 1.0;
			UpdateState (hki_line_width, HK_LINE_WIDTH, width);
        }
        if (changeBits & XGLI_LINE_STYLE_MASK
		|| changeBits & XGLI_LINE_PATTERN_MASK) {
			const Xgl_line_style lStyle = ctx->getLineStyle();
			Hk_line_style gtLStyle = HK_LINESTYLE_SOLID;
			if (lStyle != XGL_LINE_SOLID) {
				const XglLinePattern *lPat = ctx->getLinePattern();
				const Xgl_lpat_style lpatStyle = lPat->getStyle(); 
				if (lStyle == XGL_LINE_PATTERNED) {
					if (lpatStyle == XGL_LPAT_BALANCED_SEGMENT)
						gtLStyle = HK_LINESTYLE_BALANCE;
					else
						gtLStyle = HK_LINESTYLE_UNBALANCE;
				}
				else if (lStyle == XGL_LINE_ALT_PATTERNED) {
					if (lpatStyle == XGL_LPAT_BALANCED_SEGMENT)
						gtLStyle = HK_LINESTYLE_BALANCE_OFFCOLOR;
					else
						gtLStyle = HK_LINESTYLE_UNBALANCE_OFFCOLOR;
				}
				// set up pattern
				Xgl_usgn32 pSz = lPat->getActualDataSize();
				if (pSz & 0x1)
					pSz = sizeof(Hk_pattern) + (pSz << 3);
				else
					pSz = sizeof(Hk_pattern) + (pSz << 2);

				EnsureSharedSpace(pSz, Hk_pattern, pattern, patternSize)
				
				setPatternData (lPat->getActualDataSize(),
					lPat->getActualData(), hardware->gtInfo.pattern);

				hardware->post(XGLI_DLX_OP(HK_LINE_PATTERN)|
				XGLI_DLX_AM_ABSOLUTE, 1,
				(int*)&(hardware->gtInfo.pattern), FALSE);
			}
			UpdateState (hki_line_style, HK_LINE_STYLE, gtLStyle);
        }
		if (changeBits & XGLI_LINE_AA_BLEND_EQ_MASK) {
			UpdateState (hki_line_antialiasing, HK_LINE_ANTIALIASING,
				xgl2gtBlend[ctx->getLineAaBlendEq()]);
		}
		if (changeBits & XGLI_LINE_AA_FILTER_WIDTH_MASK) {
			const Xgl_usgn32 fWidth = ctx->getLineAaFilterWidth();
// TODO: ask Dean how to field this one
		}
		if (changeBits & XGLI_LINE_AA_FILTER_SHAPE_MASK) {
			const Xgl_filter_shape fShape = ctx->getLineAaFilterShape();
// TODO: ask Dean how to field this one
		}
		if (changeBits & XGLI_LINE_COLOR_SELECTOR_MASK) {
			const Xgl_line_color_sel colSel = ctx->getLineColorSelector();
// TODO: need to understand this
		}
    }
}


void
XglDpCtxShareGt::handleSTextChanges(Xgl_usgn32 changeBits,
const XglStrokeGroup *)
{
    if (changeBits) {

		if (changeBits & XGLI_STEXT_ANTI_ALIASING_MASK) {
// TODO: is this to remain?
		}
		if (changeBits & XGLI_SFONT_1_MASK) {
// TODO:
		}
		if (changeBits & XGLI_SFONT_2_MASK) {
// TODO:
		}
		if (changeBits & XGLI_SFONT_3_MASK) {
// TODO:
		}
		if (changeBits & XGLI_STEXT_CHAR_ENCODING_MASK) {
// TODO:
		}
		if (changeBits & XGLI_STEXT_CHAR_HEIGHT_MASK) {
			const float ht = ctx->getStextCharHeight();
			UpdateState(rtext_height, HK_RTEXT_HEIGHT, ht);
		}
		if (changeBits & XGLI_STEXT_CHAR_SPACING_MASK) {
			const float sp = ctx->getStextCharSpacing();
			UpdateState(hki_text_spacing, HK_TEXT_SPACING, sp);
		}
		if (changeBits & XGLI_STEXT_CHAR_EXPANSION_FACTOR_MASK) {
			const float xpan = ctx->getStextCharExpansionFactor();
			UpdateState(hki_text_expansion_factor,
				HK_TEXT_EXPANSION_FACTOR, xpan);
		}
		if (changeBits & XGLI_STEXT_CHAR_UP_VECTOR_MASK) {
			Hk_xy gtUpVec;
			gtUpVec.x = ctx->getStextCharUpVector().x;
			gtUpVec.y = ctx->getStextCharUpVector().y;
			UpdateState(rtext_up_vector, HK_RTEXT_UP_VEC, gtUpVec);
		}
		if (changeBits & XGLI_STEXT_CHAR_SLANT_ANGLE_MASK) {
			const float slant = ctx->getStextCharSlantAngle();
			UpdateState(rtext_slant, HK_RTEXT_SLANT, slant);
		}
		if (changeBits & XGLI_STEXT_PATH_MASK) {
			const Xgl_stext_path path = ctx->getStextPath();
			static xgl2gtPath[4] = 
			{HK_TP_RIGHT, HK_TP_LEFT, HK_TP_UP, HK_TP_DOWN};
			UpdateState(rtext_path, HK_RTEXT_PATH, xgl2gtPath[path]);
		}
		if ((changeBits & XGLI_STEXT_ALIGN_HORIZ_MASK)
		|| (changeBits & XGLI_STEXT_ALIGN_VERT_MASK)) {
			static Hk_text_h_alignment gtHAlign[4] = 
				{HK_AH_LEFT, HK_AH_CENTER, HK_AH_RIGHT, HK_AH_NORMAL};
			static Hk_text_v_alignment gtVAlign[6] = 
				{HK_AV_TOP, HK_AV_CAP, HK_AV_HALF, HK_AV_BASE, HK_AV_BOTTOM,
				HK_AV_NORMAL};
			Hk_text_alignment align;
			align.halign = gtHAlign[ctx->getStextAlignHoriz()];
			align.valign = gtVAlign[ctx->getStextAlignVert()];
			UpdateState(rtext_alignment, HK_RTEXT_ALIGNMENT, align);
		}
		if (changeBits & XGLI_STEXT_PRECISION_MASK) {
			// TODO: Aren't we always stroke precision?
		}
		if (changeBits & XGLI_STEXT_COLOR_MASK) {
			Hk_rgb rgb;
			(this->*colCvt) (&ctx->getStextColor(), &rgb);
			UpdateState(hki_text_color, HK_TEXT_COLOR, rgb);
		}
		if (changeBits & XGLI_STEXT_AA_BLEND_EQ_MASK) {
			UpdateState(hki_text_antialiasing, HK_TEXT_ANTIALIASING,
				xgl2gtBlend[ctx->getStextAaBlendEq()]);
		}
		if (changeBits & XGLI_STEXT_AA_FILTER_WIDTH_MASK) {
			// TODO: Check with Dean
		}
		if (changeBits & XGLI_STEXT_AA_FILTER_SHAPE_MASK) {
			// TODO: Check with Dean
		}
	}
}


void
XglDpCtxShareGt::handleATextChanges(Xgl_usgn32 changeBits,
const XglStrokeGroup *)
{
    if (changeBits) {
		if (changeBits & XGLI_ATEXT_CHAR_HEIGHT_MASK) {
			const float ht = ctx->getAtextCharHeight();
			UpdateState(atext_height, HK_ATEXT_HEIGHT, ht);
		}
		if (changeBits & XGLI_ATEXT_CHAR_UP_VECTOR_MASK) {
			Hk_xy upVec;
			upVec.x = ctx->getAtextCharUpVector().x;
			upVec.y = ctx->getAtextCharUpVector().y;
			UpdateState(atext_up_vector, HK_ATEXT_UP_VEC, upVec);
		}
		if (changeBits & XGLI_ATEXT_CHAR_SLANT_ANGLE_MASK) {
			const float slant = ctx->getAtextCharSlantAngle();
			UpdateState(atext_slant, HK_ATEXT_SLANT, slant);
		}
		if (changeBits & XGLI_ATEXT_STYLE_MASK) {
			static Hk_atext_style style[2] =
				{HK_ATEXT_NONE, HK_ATEXT_LEAD_LINE};
			UpdateState(atext_style, HK_ATEXT_STYLE,
				style[ctx->getAtextStyle()]);
		}
		if (changeBits & XGLI_ATEXT_PATH_MASK) {
			const Xgl_stext_path path = ctx->getAtextPath();
			static xgl2gtPath[4] = 
			{HK_TP_RIGHT, HK_TP_LEFT, HK_TP_UP, HK_TP_DOWN};
			UpdateState(atext_path, HK_ATEXT_PATH, xgl2gtPath[path]);
		}
		if ((changeBits & XGLI_ATEXT_ALIGN_HORIZ_MASK)
		|| (changeBits & XGLI_ATEXT_ALIGN_VERT_MASK)){
			static Hk_text_h_alignment gtHAlign[4] = 
				{HK_AH_LEFT, HK_AH_CENTER, HK_AH_RIGHT, HK_AH_NORMAL};
			static Hk_text_v_alignment gtVAlign[6] = 
				{HK_AV_TOP, HK_AV_CAP, HK_AV_HALF, HK_AV_BASE, HK_AV_BOTTOM,
				HK_AV_NORMAL};
			Hk_text_alignment align;
			align.halign = gtHAlign[ctx->getAtextAlignHoriz()];
			align.valign = gtVAlign[ctx->getAtextAlignVert()];
			UpdateState(atext_alignment, HK_ATEXT_ALIGNMENT, align);
		}
	}
}

void
XglDpCtxShareGt::resetIdx2Float ()
{
    INTRACE("XglDpCtxShareGt::resetIdx2Gt");
    const XglCmap *cMap = ((XglDevice*)(dpDev->ras))->getCmap();
    const Xgl_usgn32 cTabSize = cMap->getColorTableSize();
    if (idx2Float)
        idx2Float = (float *) realloc ((char *)idx2Float,
                (unsigned int)(cTabSize * sizeof (float)));
    else
        idx2Float =
        (float *) malloc ((unsigned int)(cTabSize * sizeof (float)));
// TODO: error
    const Xgl_usgn32 *p = dpDev->ras->getPixelMapping();
    float *q = idx2Float;
    for (int i = 0; i < cTabSize; i++)
        *q++ = HAWK_fIfIfI (*p++);
 
    OUTRACE("XglDpCtxShareGt::resetIdx2Gt Done");
}

void
XglDpCtxShareGt::handleCurveChanges(Xgl_usgn32 changeBits,
const XglStrokeGroup *)
{
    if (changeBits) {
        if (changeBits & XGLI_MIN_TESSELLATION_MASK) {
			const Xgl_usgn32 minTess = ctx->getMinTessellation();
			// TODO: check with Dean
		}
        if (changeBits & XGLI_MAX_TESSELLATION_MASK) {
			const Xgl_usgn32 maxTess = ctx->getMaxTessellation();
			// TODO: check with Dean
		}
	}
}

void
XglDpCtxShareGt::handleNurbsCurveChanges(Xgl_usgn32 changeBits,
const XglStrokeGroup *)
{
// TODO: check with Dean...
    if (changeBits) {
        if (changeBits & XGLI_NURBS_CURVE_APPROX_MASK) {
		}
        if (changeBits & XGLI_NURBS_CURVE_APPROX_VALUE_MASK) {
		}
	}
}

void
XglDpCtxShareGt::handleMarkerChanges(Xgl_usgn32 changeBits,
const XglStrokeGroup *)
{
    if (changeBits) {
        if (changeBits & XGLI_MARKER_ANTI_ALIASING_MASK) {
			// TODO:...
		}
        if (changeBits & XGLI_MARKER_COLOR_MASK) {
			Hk_rgb rgb;
			(this->*colCvt) (&ctx->getMarkerColor(), &rgb);
			UpdateState (hki_marker_color, HK_MARKER_COLOR, rgb);
		}
        if (changeBits & XGLI_MARKER_SCALE_FACTOR_MASK) {
			const float sFact = ctx->getMarkerScaleFactor();
			// TODO:...
		}
        if (changeBits & XGLI_MARKER_MASK) {
			const XglMarker *mrkr = ctx->getMarker();
			Xgl_pt_list_list desc;
			mrkr->getDescription(&desc);
			// TODO:...
		}
        if (changeBits & XGLI_MARKER_COLOR_SELECTOR_MASK) {
			const Xgl_marker_color_sel colSel = ctx->getMarkerColorSelector();
			// TODO:...
		}
        if (changeBits & XGLI_MARKER_AA_BLEND_EQ_MASK) {
			UpdateState (hki_marker_antialiasing, HK_MARKER_ANTIALIASING,
				xgl2gtBlend[ctx->getMarkerAaBlendEq()]);
		}
        if (changeBits & XGLI_MARKER_AA_FILTER_WIDTH_MASK) {
			const Xgl_usgn32 mWidth = ctx->getMarkerAaFilterWidth();
			// TODO:...
		}
        if (changeBits & XGLI_MARKER_AA_FILTER_SHAPE_MASK) {
			const Xgl_filter_shape fShape = ctx->getMarkerAaFilterShape();
			// TODO:...
		}
	}
}

void
XglDpCtxShareGt::handleEdgeChanges(Xgl_usgn32 changeBits,
const XglStrokeGroup *)
{
    if (changeBits) {
        if (changeBits & XGLI_EDGE_ANTI_ALIASING_MASK) {
			// TODO:...
		}
        if (changeBits & XGLI_EDGE_COLOR_MASK) {
			Hk_rgb rgb;
			(this->*colCvt) (&ctx->getEdgeColor(), &rgb);
			UpdateState (hki_edge_color, HK_EDGE_COLOR, rgb);
		}
        if ((changeBits & XGLI_EDGE_STYLE_MASK)
        || (changeBits & XGLI_EDGE_PATTERN_MASK)) {
			const Xgl_line_style lStyle = ctx->getEdgeStyle();
			Hk_line_style gtLStyle = HK_LINESTYLE_SOLID;
			if (lStyle != XGL_LINE_SOLID) {
				const XglLinePattern *lPat = ctx->getEdgePattern();
				const Xgl_lpat_style lpatStyle = lPat->getStyle(); 
				if (lStyle == XGL_LINE_PATTERNED) {
					if (lpatStyle == XGL_LPAT_BALANCED_SEGMENT)
						gtLStyle = HK_LINESTYLE_BALANCE;
					else
						gtLStyle = HK_LINESTYLE_UNBALANCE;
				}
				else if (lStyle == XGL_LINE_ALT_PATTERNED) {
					if (lpatStyle == XGL_LPAT_BALANCED_SEGMENT)
						gtLStyle = HK_LINESTYLE_BALANCE_OFFCOLOR;
					else
						gtLStyle = HK_LINESTYLE_UNBALANCE_OFFCOLOR;
				}
			}
			UpdateState (hki_edge_style, HK_LINE_STYLE, gtLStyle);
		}
        if (changeBits & XGLI_EDGE_ALT_COLOR_MASK) {
			Hk_rgb rgb;
			(this->*colCvt) (&ctx->getEdgeAltColor(), &rgb);
			UpdateState (edge_off_color, HK_EDGE_OFF_COLOR, rgb);
		}
        if (changeBits & XGLI_EDGE_WIDTH_SCALE_FACTOR_MASK) {
            float width = ctx->getEdgeWidthScaleFactor();
            if (width == 0.0) width = 1.0;
			UpdateState (hki_edge_width, HK_EDGE_WIDTH, width);
		}
        if (changeBits & XGLI_EDGE_AA_BLEND_EQ_MASK) {
			UpdateState (hki_edge_antialiasing, HK_EDGE_ANTIALIASING,
				xgl2gtBlend[ctx->getEdgeAaBlendEq()]);
		}
        if (changeBits & XGLI_EDGE_AA_FILTER_WIDTH_MASK) {
			const Xgl_usgn32 mWidth = ctx->getEdgeAaFilterWidth();
			// TODO:...
		}
        if (changeBits & XGLI_EDGE_AA_FILTER_SHAPE_MASK) {
			const Xgl_filter_shape fShape = ctx->getEdgeAaFilterShape();
			// TODO:...
		}
	}
}

void
XglDpCtxShareGt::handlePickChanges(Xgl_usgn32 changeBits,
const XglStrokeGroup *)
{
// TODO:...
    if (changeBits) {
        if (changeBits & XGLI_PICK_ID_1_MASK) {
		}
        if (changeBits & XGLI_PICK_ID_2_MASK) {
		}
        if (changeBits & XGLI_PICK_BUFFER_SIZE_MASK) {
		}
        if (changeBits & XGLI_PICK_ENABLE_MASK) {
		}
        if (changeBits & XGLI_PICK_STYLE_MASK) {
		}
        if (changeBits & XGLI_PICK_APERTURE_MASK) {
		}
        if (changeBits & XGLI_PICK_SURF_STYLE_MASK) {
		}
	}
}

void
XglDpCtxShareGt::handleRasterChanges(Xgl_usgn32 changeBits,
const XglStrokeGroup *)
{
// TODO:...
    if (changeBits) {
        if (changeBits & XGLI_RASTER_FILL_STYLE_MASK) {
		}
        if (changeBits & XGLI_RASTER_STIPPLE_COLOR_MASK) {
		}
        if (changeBits & XGLI_RASTER_FPAT_POSITION_MASK) {
		}
        if (changeBits & XGLI_RASTER_FPAT_MASK) {
		}
	}
}

void
XglDpCtxShareGt::handleSurfFrontChanges(Xgl_usgn32 changeBits,
const XglStrokeGroup *)
{
// TODO:...
    if (changeBits) {
        if (changeBits & XGLI_SURF_COLOR_MASK) {
		}
        if (changeBits & XGLI_SURF_FILL_STYLE_MASK) {
		}
        if (changeBits & XGLI_SURF_FPAT_POSITION_MASK) {
		}
        if (changeBits & XGLI_SURF_FPAT_MASK) {
		}
        if (changeBits & XGLI_SURF_COLOR_SELECTOR_MASK) {
		}
	}
}

void
XglDpCtxShareGt::handleSurfGeneralChanges(Xgl_usgn32 changeBits,
const XglStrokeGroup *)
{
// TODO:...
    if (changeBits) {
        if (changeBits & XGLI_SURF_INTERIOR_RULE_MASK) {
		}
        if (changeBits & XGLI_SURF_EDGE_FLAG_MASK) {
		}
        if (changeBits & XGLI_SURF_AA_BLEND_EQ_MASK) {
		}
        if (changeBits & XGLI_SURF_AA_FILTER_WIDTH_MASK) {
		}
        if (changeBits & XGLI_SURF_AA_FILTER_SHAPE_MASK) {
		}
	}
}

void
XglDpCtxShareGt::handleArcChanges(Xgl_usgn32 changeBits,
const XglStrokeGroup *)
{
// TODO:...
    if (changeBits) {
        if (changeBits & XGLI_ARC_FILL_STYLE_MASK) {
		}
	}
}



