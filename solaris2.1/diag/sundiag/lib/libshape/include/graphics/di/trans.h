/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/*
 * TRANSFORM_INT.H - Internal TRANSFORM data
 */

#ifndef	_SH_TRANS_INT

/*
 * COPY_MTX(m1, m2)
 * Copies general data (4x4 words) from m1 to m2
 *
 * COPY_MTX_FLT(m1, m2)
 * Copies MTX_FLT data (4x4 floating) from m1 to m2
 */
struct sh_matrix_flt { float sh_matrix_flt[16]; };

#define	COPY_MTX(m1, m2)\
	(*((struct sh_matrix_flt *) (m2)) = *((struct sh_matrix_flt *) (m1)))
#define	COPY_MTX_FLT(m1, m2)\
	(*((struct sh_matrix_flt *) (m2)) = *((struct sh_matrix_flt *) (m1)))

#define	IsTrans_Bin(m) (!(Get_Transform(m, TRANS_TYPE) & TRANS_FLT))
#define	IsTrans_Flt(m) (Get_Transform(m, TRANS_TYPE) & TRANS_FLT)

#define	IsTrans_TypeBin(t)	(!((t)&TRANS_FLT))
#define	IsTrans_TypeFlt(t)	((t)&TRANS_FLT)


/*
 * Transform flags.
 * Information is also maintained as to the state of the transform.
 * Most of these are only used by the hardware accelerator implementation.
 */
#define TRANS_FLAG_SET 0x01    /* transform has been set */
#define TRANS_FLAG_DINV 0x02    /* transform in-memory data invalid */
#define TRANS_FLAG_IVAL 0x04    /* transform inverse valid */

/****
 *
 * UpdCtm(ctm)
 * Transform is selected to apply to path construction
 * (CTX_PIPELINE has CTX_APPLY_CONSTRUCT enabled).
 * Operations which change the current transform must first
 * apply the current transform to any pending points in the
 * current path of the context the CTM is associated with.
 *
 ****/
#define	UpdCtm(ctx) \
	Update_Path(ctx->CTX_PATH, ctx); \
	ctx->ctx_pipe_flags |= CTX_TRANS_CHANGED

/****
 *
 * UpdRtm(ctm)
 * Transform is selected to apply to path rendering
 * (CTX_PIPELINE has CTX_APPLY_CONSTRUCT enabled).
 ****/
#define	UpdRtm(ctx) ctx->ctx_pipe_flags |= CTX_TRANS_CHANGED

/****
 *
 * Update(ctm)
 * Applies side effect of construction or rendering transform
 *
 ****/
#define	Update(ctm) { \
	FAST CONTEXT ctx = ctm->trans_ctx; \
	if (ctm->trans_mode & CTM_CONSTRUCT) { UpdCtm(ctx); } }

#define	_SH_TRANS_INT
#endif	/* _SH_TRANS_INT */
