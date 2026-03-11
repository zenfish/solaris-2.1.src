/*
 *  Crowbar var declarations
 */

#pragma ident  "@(#)cbrvar.h	1.4  5/1/92"

#define MAXINTR 7                       /* maximum interrupt levels     */

static struct cbr_softc {
	char unit_open;                     /* tested with minor(dev)       */
	char open_inhibit;                  /* attach()/modload() use this  */
	int openflags;                      /* not currently used           */
	kmutex_t umutex;                    /* locking structure            */
	dev_info_t *dev_p;
	struct esc_reg *escp;
	struct cbr_reg *cbrp;
	caddr_t slave_mem_p;
	int slave_mem_size;
	struct buf *buf;
	ddi_dma_handle_t dma_handle;
	ddi_iblock_cookie_t block_cookie[MAXINTR];
	ddi_idevice_cookie_t device_cookie[MAXINTR];
	uchar_t use_esc;
	uchar_t dvma_offset;
	uchar_t dragon;                     /* flag for esc bug workaround  */
	int tries;			    /* counter for error recovery   */
};


static void *cbr_state;                 /* handle for soft state struct */
extern struct map *dvmamap;
