/*
 * Copyright (c) 1991-92 by Sun Microsystems, Inc.
 */

#ifndef _SYS_DBRIIO_H
#define	_SYS_DBRIIO_H

#pragma ident	"@(#)dbriio.h	1.5	92/08/24 SMI"

/*
 * DBRI specific ioctl descriptions
 */

#ifdef __cplusplus
extern "C" {
#endif

/*
 * DBRI-specific parameters for the ISDN_SET_PH_PARAM ioctl.
 */
	/*
	 * Set required application service interval.  If application
	 * does not service within this interval, then the device
	 * driver will assume that the upper layer software is no
	 * longer functioning and will behave as if power has been
	 * removed from the interface.
	 *
	 * The duration is expressed in milliseconds.
	 *
	 * A duration of zero millseconds disables the sanity timer.
	 * When the sanity timer is disabled, the applications is assumed
	 * to be sane whenever the interface's D-channel is open.
	 *
	 * The sanity timer is disabled by default.
	 */
#define	ISDN_PH_PARAM_SANITY_INTERVAL	ISDN_PARAM_VENDOR(1)
#define	ISDN_PH_PARAM_SANITY_INTERVAL_DISABLE	(0)

	/*
	 * Application executes this ioctl at least once every
	 * sanity timer interval in order to assure the driver of
	 * working upper layers.
	 */
#define	ISDN_PH_PARAM_SANITY_PING	ISDN_PARAM_VENDOR(2)

#ifdef __cplusplus
}
#endif

#endif /* _SYS_DBRIIO_H */
