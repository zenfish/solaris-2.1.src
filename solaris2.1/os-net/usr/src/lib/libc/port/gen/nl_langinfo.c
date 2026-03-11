/*
 * Copyright (c) 1991, Sun Microsystems, Inc.
 */
#pragma ident "@(#)nl_langinfo.c 1.10	92/08/25 SMI"

#pragma weak nl_langinfo = _nl_langinfo

#include "synonyms.h"
#include <stdlib.h>
#include <limits.h>
#include <nl_types.h>
#include <langinfo.h>
#include <locale.h>
#include <time.h>
#include <string.h>
#include "_strftime.h"
#define	MAXANSLENGTH 128
extern unsigned char	_numeric[2];

char *
nl_langinfo(item)
	nl_item item;
{
	static char	*langinfobuf=NULL;
	struct lconv	*lconv;

	if (langinfobuf==NULL){ /* First call. */
		if ((langinfobuf=malloc(MAXANSLENGTH))==NULL) return "";
	}

	switch (item) {
	case DAY_1: case DAY_2: case DAY_3: case DAY_4:
	case DAY_5: case DAY_6: case DAY_7:
		_settime();
		return ((char *)__time[Sun+(item-DAY_1)]);

	case ABDAY_1: case ABDAY_2: case ABDAY_3: case ABDAY_4:
	case ABDAY_5: case ABDAY_6: case ABDAY_7:
		_settime();
		return ((char *)__time[aSun+(item-ABDAY_1)]);

	case MON_1: case MON_2: case MON_3: case MON_4:
	case MON_5: case MON_6: case MON_7: case MON_8:
	case MON_9: case MON_10: case MON_11: case MON_12:
		_settime();
		return ((char *)__time[Jan+(item-MON_1)]);

	case ABMON_1: case ABMON_2: case ABMON_3: case ABMON_4:
	case ABMON_5: case ABMON_6: case ABMON_7: case ABMON_8:
	case ABMON_9: case ABMON_10: case ABMON_11: case ABMON_12:
		_settime();
		return ((char *)__time[aJan+(item-ABMON_1)]);

	case AM_STR :
		_settime();
		return ((char *)__time[AM]);

	case PM_STR :
		_settime();
		return ((char *)__time[PM]);

	case T_FMT :
		_settime();
		return ((char *)__time[Local_time]);	/* %X */

	case D_FMT :
		_settime();
		return ((char *)__time[Local_date]);	/* %x */

	case D_T_FMT:
		_settime();
		return ((char *)__time[DFL_FMT]);	/* %c */

	case YESSTR:
		return ((char *)_dgettext("SYS_LANGINFO", "yes"));

	case NOSTR:
		return ((char *)_dgettext("SYS_LANGINFO", "no"));

	case CRNCYSTR:
		/*
		 * There is a subtle difference between the semantics of
		 * localeconv() and that of nl_langinfo().
		 * The code here tries to simulate
		 * the nl_langinfo() using the information made for
		 * localeconv().  Thus there are following limitations:
		 *	o nl_langinfo(), by definition, doesn't support
		 *	  a monetary format where the position of currency
		 *	  symbol differes depending on the sign of the value.
		 *	  nl_langinfo() only reflects the currency symbol
		 *	  position for the non-negative values.
		 *	o This implementation of nl_langinfo() cannot
		 *	  represents a monetary format in which the currency
		 *	  symbol comes where the decimal point should be.
		 *	  This is because the database is built for
		 *	  localeconv() which doesn't support such a format.
		 */
		lconv=localeconv();
		if (lconv->p_cs_precedes == CHAR_MAX ||
		    *(lconv->currency_symbol) == '\0'){
			return ("");
		}else{
			langinfobuf[0]=(lconv->p_cs_precedes==1)?'-':'+';
			strncpy(langinfobuf+1, lconv->currency_symbol,
				MAXANSLENGTH-1);
			return (langinfobuf);
		}

	case RADIXCHAR:
		langinfobuf[0]=(char)_numeric[0];
		langinfobuf[1]=(char)0;
		return (langinfobuf);

	case THOUSEP:
		langinfobuf[0]=(char)_numeric[1];
		langinfobuf[1]=(char)0;
		return (langinfobuf);

	default:
		return ("");
	}
}
