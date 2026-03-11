/*
 *  Crowbar register structure definitions
 */

#pragma ident  "@(#)cbrreg.h	1.5 7/16/92"

#define NCBR 4

                    /* esc csr defines */
#define ESC_SCSI_INT    0x00000001  /* (r)  Interrupt pending        */
#define ESC_ERR_PEND    0x00000002  /* (r)  DVMA error               */ 
#define ESC_INT_EN      0x00000010  /* (rw) Interrupt enable         */ 
#define ESC_FLUSH       0x00000020  /* (w)  Reset DVMA state machine */ 
#define ESC_SLV_ERR     0x00000040  /* (r)  Slave error              */ 
#define ESC_RESET       0x00000080  /* (rw) ESC reset                */ 
#define ESC_WRITE       0x00000100  /* (rw) DVMA dir.; 0 to device   */ 
#define ESC_EN_DVMA     0x00000200  /* (rw) DVMA enable              */ 
#define ESC_REQ_PEND    0x00000400  /* (r)  DVMA active              */ 
#define ESC_BSIZE       0x00000800  /* (rw) Burst size; 0=32, 1=16   */ 
#define ESC_TCZERO      0x00001000  /* (r)  Terminal count reached   */ 
#define ESC_EN_TC       0x00002000  /* (rw) Enable TCZERO            */ 
#define ESC_INT_PEND    0x00004000  /* (r)  Int summary              */ 
#define ESC_PAR_EN      0x00008000  /* (rw) Parity enable            */ 
#define ESC_PAR_ERR     0x00010000  /* (r)  Parity error             */ 
#define ESC_DRAIN       0x00020000  /* (w)  Drain data in buffer     */ 
#define ESC_EN_AUTOD    0x00040000  /* (rw) Enable auto-drain        */ 

#define ESC_DVMA_DEFAULT (ESC_INT_EN | ESC_EN_TC | ESC_EN_AUTOD | ESC_EN_DVMA)

                    /* cbr cmd defines */
#define CBR_DVMA_SIDE   0x01        /* open/close scsi side of card  */
#define CBR_SLAVE_SIDE  0x02        /*  "    "   ether side of card  */
#define CBR_SLAVE_OFFSET 100		/* add 100 to get slave minor #  */
#define CBR_DEVICE_NAME "SUNW,cbr"

#define CBR_WRITE       0x08        /* Transfer direction            */
#define CBR_EN_INT      0x10        /* Enable Interrupt (force it)   */
#define CBR_EN_AUTOB    0x20        /* Enable Auto-Burst             */
#define CBR_EN_RELOAD   0x20        /* Enable Auto-Burst             */
#define CBR_EN_DVMA     0x40        /* Enable DVMA                   */

#define CBR_CMD_DEFAULT (CBR_EN_DVMA)

#define EMEM_SIZE ((128 * 1024) - 1)
#define SCSI_SIZE ((64 * 1024) - 1)
#define CBR_MAXPHYS (64 * 1024)

#define CBR_HILO_DEFAULT (SCSI_SIZE/2)

#define NAME_SIZE   24              /* For rootname strings          */

                    /* esc (DVMA) register structure */
volatile struct esc_reg {
	ulong_t    dma_csr;         /* control/status register       */
	ulong_t    dma_addr;        /*                               */
                                    /* DMA Address Register          */
                                    /*                               */
                                    /* Strictly speaking, the msb    */
                                    /* is an 8 bit register and the  */
                                    /* 24 lsbs are a counter.  This  */
                                    /* assumes that no transfer      */
                                    /* will cross a 16M boundary.    */
	ulong_t    dma_count;       /* count register; only the 24   */
                                    /* lsbs matter                   */
	ulong_t    dma_diag;        /* undefined - unused            */
};

                    /* cbr (pio) register structure */
volatile struct cbr_reg {
	uchar_t    cbr_xcnt_lo;     /* (rw) xsfer counter (lo byte)  */
                                       uchar_t _pad1, _pad2, _pad3;
	uchar_t    cbr_xcnt_hi;     /* (rw) xsfer counter (hi byte)  */
                                       uchar_t _pad5, _pad6, _pad7;
	uchar_t    cbr_cmd;         /* (rw) command register         */
                                       uchar_t _pad9, _pad10, _pad11;
	uchar_t    no_op;           /* (n/a) not sure about this     */
                                       uchar_t _pad13, _pad14, _pad15;
};



