/*
 * @(#)time.h 1.1 91/03/06
 */

#ifndef	npsi_time_DEFINED
#define	npsi_time_DEFINED

#include <nucleus/time.h>

/*
 *  servertime <= sunOSTime
 */
extern TimeStamp timeCorrection;
extern int doTimeCorrection;
#define SunOSTimeToServerTime(suntime)	\
	((doTimeCorrection == 0) ?	\
		*((TimeStamp *)suntime) \
			: AddTimeStamps(&timeCorrection, (TimeStamp *)suntime))

extern TimeStamp time_longTimeOut;

#endif	npsi_time_DEFINED
