
/*
 * Copyright (c) by 1990, 1991 Sun Microsystems, Inc.
 */

#ifndef	_SYS_DDITYPES_H
#define	_SYS_DDITYPES_H

#pragma ident	"@(#)dditypes.h	1.5	92/07/14 SMI"	/* SVr4.0 */

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * DMA types
 */

typedef	void *	ddi_dma_handle_t;	/* DMA object handle */
typedef struct {
	union {
		u_longlong_t	_dmac_ll;	/* 64 bit dma address */
		unsigned long	_dmac_la[2];    /* 2x32 bit addres */
	} _dmu;
	u_int		dmac_size;	/* 32 bit size */
	u_int		dmac_type;	/* bus specific type bits */
} ddi_dma_cookie_t;

#define	dmac_laddress	_dmu._dmac_ll
#define	dmac_notused	_dmu._dmac_la[0]
#define	dmac_address	_dmu._dmac_la[1]

/*
 * Interrupt types
 */

typedef void *	ddi_iblock_cookie_t;	/* lock initialization type */
typedef union {
	struct {
		u_short	_idev_vector;	/* vector - bus dependent */
		u_short	_idev_priority;	/* priority - bus dependent */
	} idu;
	u_long	idev_softint;	/* Soft interrupt register bit(s) */
} ddi_idevice_cookie_t;
#define	idev_vector	idu._idev_vector
#define	idev_priority	idu._idev_priority

/*
 * Other types
 */

typedef void *	ddi_regspec_t;		/* register specification for now  */
typedef void *	ddi_intrspec_t;		/* interrupt specification for now */
typedef void *	ddi_softintr_t;		/* soft interrupt id */
typedef void *	dev_info_t;		/* opaque device info handle */
typedef void *  ddi_devmap_data_t;	/* Mapping cookie for devmap(9E) */

/*
 * Define ddi_devmap_cmd types. This should probably be elsewhere.
 */

typedef enum {
	DDI_DEVMAP_VALIDATE = 0		/* Check mapping, but do nothing */
} ddi_devmap_cmd_t;

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_DDITYPES_H */
