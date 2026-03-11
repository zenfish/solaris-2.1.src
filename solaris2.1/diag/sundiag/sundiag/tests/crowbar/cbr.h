/*
 *       @(#)cbr.h 1.1 92/05/21 Copyright(c) Sun Microsystems, Inc.
 */
#define NCBR 4

#define ESC_SCSI_INT	0x00000001	/* (r)	 Interrupt pending	*/
#define ESC_ERR_PEND	0x00000002	/* (r)	 DVMA error		*/
#define ESC_INT_EN	0x00000010	/* (rw)	 Interrupt enable	*/
#define ESC_FLUSH	0x00000020	/* (w)	 Reset DVMA state mach	*/
#define ESC_SLV_ERR	0x00000040	/* (r)	 Slave error		*/
#define ESC_RESET	0x00000080	/* (rw)	 ESC reset		*/
#define ESC_WRITE	0x00000100	/* (rw)	 DVMA dir.; 0 to device	*/
#define ESC_EN_DVMA	0x00000200	/* (rw)	 DVMA enable		*/
#define ESC_REQ_PEND	0x00000400	/* (r)	 DVMA active		*/
#define ESC_BSIZE	0x00000800	/* (rw)	 Burst size; 0=32, 1=16	*/
#define ESC_TCZERO	0x00001000	/* (r)	 Terminal count reached	*/
#define ESC_EN_TC	0x00002000	/* (rw)	 Enable TCZERO		*/
#define ESC_INT_PEND	0x00004000	/* (r)	 Int summary		*/
#define ESC_PAR_EN	0x00008000	/* (rw)	 Parity enable		*/
#define ESC_PAR_ERR	0x00010000	/* (r)	 Parity error		*/
#define ESC_DRAIN	0x00020000	/* (w)	 Drain data in buffer	*/
#define ESC_EN_AUTOD	0x00040000	/* (rw)	 Enable auto-drain	*/

#if 0
#define ESC_DVMA_DEFAULT (ESC_INT_EN | ESC_EN_AUTOD | ESC_EN_DVMA | ESC_BSIZE)
#endif
#define ESC_DVMA_DEFAULT (ESC_INT_EN | ESC_EN_TC | ESC_EN_AUTOD | ESC_EN_DVMA |ESC_BSIZE)

#define CBR_MASTER_SIDE	0x01		/* open/close master side of card	*/
#define CBR_SLAVE_SIDE	0x02		/*  "    "    slave side of card	*/
#define CBR_SLAVE_OFFSET 100		/* master < 100				*/

#define CBR_DEVICE_NAME "SUNW,cbr"

#define CBR_WRITE	0x08		/* Transfer direction			*/
#define CBR_EN_INT	0x10		/* Enable Interrupt (force it)		*/
#define CBR_EN_AUTOB	0x20		/* Enable Auto-Burst			*/
#define CBR_EN_RELOAD	0x20		/* Enable Reload; above is misnomer	*/
#define CBR_EN_DVMA	0x40		/* Enable DVMA				*/

#define CBR_CMD_DEFAULT (CBR_EN_DVMA)

#define EMEM_SIZE ((128 * 1024) - 1)	/* Not used anywhere, just fyi	*/
#define SCSI_SIZE ((64 * 1024) - 1)

#define CBR_HILO_DEFAULT (SCSI_SIZE/2)

					/* Structure for ioctls		*/
struct cbr_io {
	u_long data;
	u_long long_mask;
	u_char char_mask;
};

#define	CBR_INTHIGH	7
#define	CBR_INTLOW	1

#define CBR_DEFAULT	_IOW(c,  0, struct cbr_io)
#define CBR_CBRXCNT	_IOW(c,  1, struct cbr_io)
#define CBR_CBRCMD	_IOW(c,  2, struct cbr_io)
#define CBR_ESCCSR	_IOW(c,  3, struct cbr_io)
#define CBR_USEHIMEM	_IOW(c,  4, struct cbr_io)
#define CBR_ESCADDROFF	_IOW(c,  5, struct cbr_io)
#define CBR_ARBENREG	_IOW(c,  6, struct cbr_io)
#define CBR_SBUSREG	_IOW(c,  7, struct cbr_io)
#define CBR_IOMMU	_IOW(c,  8, struct cbr_io)
#define CBR_FLUSHTLB	_IOW(c,  9, struct cbr_io)
#define CBR_CACHE	_IOW(c, 10, struct cbr_io)
#define CBR_SYSENAREG	_IOW(c, 11, struct cbr_io)
#define CBR_DVMA_HOG	_IOW(c, 12, struct cbr_io)
#define CBR_SET_IPL	_IOW(c, 13, struct cbr_io)
#define CBR_SET_SPL	_IOW(c, 14, struct cbr_io)

			/* The macro below executes	*/
			/* the following logic:		*/
			/* Arbiter Enable Register	*/
			/* rd old value, keep rsvd bits */
			/* load mask			*/
			/* clear bits 31 & 16-19	*/
			/* load user defined mask	*/
			/* or mask w/ retained bits	*/
			/* update register.		*/

#define	ARBITER_ENABLE(m)	 \
	set	0xE0001008, %o0		;\
	lda	[%o0]0x2f, %o1		;\
	set	0x7ff0ffff, %g1		;\
	and	%o1, %g1, %o1		;\
	set	m, %g1			;\
	or	%o1, %g1, %o1		;\
	sta	%o1, [%o0]0x2f
 
#define CBR_ARB_SAFETY_MASK 0x800f0000	/* mask to protect bits		*/

