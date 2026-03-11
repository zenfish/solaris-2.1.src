/*
 * Crowbar ioctl related declarations
 */

#pragma ident  "@(#)cbrio.h	1.1  31 Jan 1992"

			   /* Structure for ioctls */
struct cbr_io {
	ulong_t data;
	ulong_t long_mask;
	uchar_t char_mask;
};


               /* ioctl command definitions */
#define CBR_DEFAULT      _IOW('c', 0, struct cbr_io)
#define CBR_CBRXCNT      _IOW('c', 1, struct cbr_io)
#define CBR_CBRCMD       _IOW('c', 2, struct cbr_io)
#define CBR_ESCCSR       _IOW('c', 3, struct cbr_io)
#define CBR_USEHIMEM     _IOW('c', 4, struct cbr_io)
#define CBR_ESCADDROFF   _IOW('c', 5, struct cbr_io)


               /* globals for use with ioctls */
static ulong_t esc_dvma_mask = ESC_DVMA_DEFAULT;
static uchar_t cbr_cmd_mask = CBR_CMD_DEFAULT;
static ushort_t cbr_hilo_addr = CBR_HILO_DEFAULT;
static int cbr_iommu_enable = 0;
static int cbr_arbiter_enable = 1;
