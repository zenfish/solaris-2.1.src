
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 *	File:		timezone.c
 *
 *	Description:	This file contains the routines needed to prompt
 *			the user the system timezone.
 */

#pragma	ident	"@(#)timezone.c	1.11	92/04/23 SMI"

#include <menu.h>
#include <form.h>
#include <stdlib.h>
#include <string.h>
#include <tzfile.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <ctype.h>
#include "sysidtool.h"


/*
 * Check that a timezone name is valid (i.e. it has an entry in
 * /usr/share/lib/zoneinfo.
 */

static
boolean_t

#ifdef __STDC__

tz_valid(char *tz_name)

#else

tz_valid(tz_name)
	char *tz_name;

#endif

{
	char tzpath[MAXPATHLEN+1];
	struct stat stat_buf;

	strcpy(tzpath, TZDIR);
	strcat(tzpath, "/");
	strcat(tzpath, tz_name);
	if (stat(tzpath, &stat_buf) == 0) {
		return(B_TRUE);
	} else {
		return(B_FALSE);
	}
}

/*
 * prompt_timezone:
 *
 *	This routine is the client interface routine used for
 *	retrieving the desired timezone the installing system will
 *	be configured for.
 *
 *	Because there are over 60 possible time zone values, the user
 *	is first asked to specify a geographic region, and then is asked
 *	to specify a time zone within that region.  Instead of selecting
 * 	a specific region, we allow the user to select to enter an offset
 *	from GMT.
 *
 *	Too bad there isn't a nice logical grouping via use of the filesystem,
 *	that way we could just read the filesystem.  Maybe someday, but for
 *	now, we gotta hardcode the regions/timezones.
 *
 *	The timezone value returned must be a pathname to the timezone file,
 *	relative to /usr/lib/locale/TZ.
 *
 *	Input:  pointer to character buffer in which to place
 *		the name of the timezone.
 *
 *		Addresses of two integers holding the default region
 *		and timezone menu selections.  These integers are
 *		updated to the user's actual selections.
 */


/*
 * List all possible timezones within given regions.
 * Note that the 2nd argument for each timezone must be
 * the actual filename path *RELATIVE* to /usr/share/lib/zoneinfo.
 */

#define MAX_SIZE_TZ 50

static	Menu_desc	TZ_africa[] = {
	{TAG(EGYPT),			"africa"},
	{TAG(LIBYA),			"africa"},
	{TAG(RETURN_TO_REGIONS_MENU), 	NULL},
};
#define	SIZE_TZ_AFRICA	\
	(sizeof (TZ_africa) / sizeof (Menu_desc))

static	Menu_desc	TZ_western_asia[] = {
	{TAG(TURKEY),			"Turkey"},
	{TAG(WESTERN_USSR),		"W-SU"},
	{TAG(IRAN),			"asia"},
	{TAG(ISRAEL),			"Israel"},
	{TAG(SAUDI_ARABIA),		"solar89"},
	{TAG(RETURN_TO_REGIONS_MENU), 	NULL},
};
#define	SIZE_TZ_WESTERN_ASIA	\
	(sizeof (TZ_western_asia) / sizeof (Menu_desc))

static	Menu_desc	TZ_eastern_asia[] = {
	{TAG(CHINA),			"PRC"},
	{TAG(TAIWAN),			"ROC"},
	{TAG(HONGKONG),			"Hongkong"},
	{TAG(JAPAN),			"Japan"},
	{TAG(KOREA),			"ROK"},
	{TAG(SINGAPORE),		"Singapore"},
	{TAG(RETURN_TO_REGIONS_MENU), 	NULL},
};
#define	SIZE_TZ_EASTERN_ASIA	\
	(sizeof (TZ_eastern_asia) / sizeof (Menu_desc))

static	Menu_desc	TZ_australia_newzealand[] = {
	{TAG(TASMANIA),			"Australia/Tasmania"},
	{TAG(QUEENSLAND),		"Australia/Queensland"},
	{TAG(NORTH),			"Australia/North"},
	{TAG(WEST),			"Australia/West"},
	{TAG(SOUTH),			"Australia/South"},
	{TAG(VICTORIA),			"Australia/Victoria"},
	{TAG(NEW_SOUTH_WALES),		"Australia/NSW"},
	{TAG(BROKEN_HILL),		"Australia/Broken-Hill"},
	{TAG(STURT),			"Australia/Sturt"},
	{TAG(YANCOWINNA),		"Australia/Yancowinna"},
	{TAG(LHI),			"Australia/LHI"},
	{TAG(NEW_ZEALAND),		"NZ"},
	{TAG(RETURN_TO_REGIONS_MENU), 	NULL},
};
#define	SIZE_TZ_AUSTRALIA_NEWZEALAND	\
	(sizeof (TZ_australia_newzealand) / sizeof (Menu_desc))

static	Menu_desc	TZ_canada[] = {
	{TAG(NEWFOUNDLAND),		"Canada/Newfoundland"},
	{TAG(ATLANTIC),			"Canada/Atlantic"},
	{TAG(EASTERN),			"Canada/Eastern"},
	{TAG(CENTRAL),			"Canada/Central"},
	{TAG(EAST_SASKATCHEWAN),	"Canada/East-Saskatchewan"},
	{TAG(MOUNTAIN),			"Canada/Mountain"},
	{TAG(PACIFIC),			"Canada/Pacific"},
	{TAG(YUKON),			"Canada/Yukon"},
	{TAG(RETURN_TO_REGIONS_MENU), 	NULL},
};
#define	SIZE_TZ_CANADA	\
	(sizeof (TZ_canada) / sizeof (Menu_desc))

static	Menu_desc	TZ_europe[] = {
	{TAG(BRITAIN_AND_EIRE),		"GB-Eire"},
	{TAG(ICELAND),			"Iceland"},
	{TAG(POLAND),			"Poland"},
	{TAG(WESTERN_EUROPE),		"WET"},
	{TAG(MIDDLE_EUROPE),		"MET"},
	{TAG(EASTERN_EUROPE),		"EET"},
	{TAG(RETURN_TO_REGIONS_MENU), 	NULL},
};
#define	SIZE_TZ_EUROPE	\
	(sizeof (TZ_europe) / sizeof (Menu_desc))

static	Menu_desc	TZ_central_america[] = {
	{TAG(MEXICO_BAJA_NORTE),	"Mexico/BajaNorte"},
	{TAG(MEXICO_BAJA_SUR),		"Mexico/BajaSur"},
	{TAG(MEXICO_GENERAL),		"Mexico/General"},
	{TAG(CUBA),			"northamerica"},
	{TAG(RETURN_TO_REGIONS_MENU), 	NULL},
};
#define	SIZE_TZ_CENTRAL_AMERICA	\
	(sizeof (TZ_central_america) / sizeof (Menu_desc))

static	Menu_desc	TZ_south_america[] = {
	{TAG(BRAZIL_EAST),		"Brazil/East"},
	{TAG(BRAZIL_WEST),		"Brazil/West"},
	{TAG(BRAZIL_ACRE),		"Brazil/Acre"},
	{TAG(BRAZIL_DE_NORONHA),	"Brazil/DeNoronha"},
	{TAG(CHILE_CONTINENTAL),	"Chile/Continental"},
	{TAG(CHILE_EASTER_ISLAND),	"Chile/EasterIsland"},
	{TAG(RETURN_TO_REGIONS_MENU), 	NULL},
};
#define	SIZE_TZ_SOUTH_AMERICA	\
	(sizeof (TZ_south_america) / sizeof (Menu_desc))

static	Menu_desc	TZ_united_states[] = {
	{TAG(USA_EASTERN),		"US/Eastern"},
	{TAG(USA_CENTRAL),		"US/Central"},
	{TAG(USA_MOUNTAIN),		"US/Mountain"},
	{TAG(USA_PACIFIC),		"US/Pacific"},
	{TAG(USA_YUKON),		"US/Yukon"},
	{TAG(USA_EAST_INDIANA),		"US/East-Indiana"},
	{TAG(USA_ARIZONA),		"US/Arizona"},
	{TAG(USA_MICHIGAN),		"US/Michigan"},
	{TAG(USA_SAMOA),		"US/Samoa"},
	{TAG(USA_ALEUTIAN),		"US/Aleutian"},
	{TAG(USA_HAWAII),		"US/Hawaii"},
	{TAG(RETURN_TO_REGIONS_MENU), 	NULL},
};
#define	SIZE_TZ_UNITED_STATES	\
	(sizeof (TZ_united_states) / sizeof (Menu_desc))

/* List of supported regions */
static	Menu_desc	regions[] = {
	{TAG(AFRICA),			"Africa"},
	{TAG(WESTERN_ASIA),		"Westasia"},
	{TAG(EASTERN_ASIA),		"asia"},
	{TAG(AUSTRALIA_NEWZEALAND), 	"australasia"},
	{TAG(CANADA),			"Canada"},
	{TAG(EUROPE),			"Europe"},
	{TAG(CENTRAL_AMERICA),		"centralamerica"},
	{TAG(SOUTH_AMERICA),		"southamerica"},
	{TAG(UNITED_STATES),		"US"},
	{TAG(GMT_OFFSET),		"GMT"},
	{TAG(TZ_FILE_NAME),		"FILE_NAME"},
};

struct	tzlist	{
	Menu_desc	*tz;
	int		tz_size;
};

static	struct tzlist	timezones[] = {
	{TZ_africa,			SIZE_TZ_AFRICA},
	{TZ_western_asia,		SIZE_TZ_WESTERN_ASIA},
	{TZ_eastern_asia,		SIZE_TZ_EASTERN_ASIA},
	{TZ_australia_newzealand,	SIZE_TZ_AUSTRALIA_NEWZEALAND},
	{TZ_canada,			SIZE_TZ_CANADA},
	{TZ_europe,			SIZE_TZ_EUROPE},
	{TZ_central_america,		SIZE_TZ_CENTRAL_AMERICA},
	{TZ_south_america,		SIZE_TZ_SOUTH_AMERICA},
	{TZ_united_states,		SIZE_TZ_UNITED_STATES},
};

static	Field_desc	gmt_offsets[] = {
#define	OFFSET	3
	{TAG(HOURS_OFFSET), NULL, OFFSET,  OFFSET, -12, 13, O_AUTOSKIP, NULL},
};

static	Field_desc	tz_filename[] = {
#define	TZ_NAME_SIZE	(MAXPATHLEN - sizeof(TZDIR) - 1)
	{TAG(TZ_FILE), NULL, 32, TZ_NAME_SIZE,  -1, -1, O_AUTOSKIP, NULL},
};

void
#ifdef __STDC__
prompt_timezone(
	char	*timezone,
	int	*region_itemp,
	int	*tz_itemp)

#else

prompt_timezone(timezone, region_itemp, tz_itemp)
	char	*timezone;
	int	region_itemp;
	int	tz_itemp;

#endif

{
	int	  i, n;
	char	  tzname[MAXPATHLEN+1];
	char	  offset[OFFSET+1];
	char	  offstr[OFFSET+2];
	Menu_desc tz_menu[MAX_SIZE_TZ];
	int	  tz_entries;

	tzname[0] = NULL;
	offset[0] = NULL;

	/* Keep looping until a timezone is selected */
	timezone[0] = NULL;
	while (timezone[0] == NULL) {

		/* Display regions menu */
		n = do_menu(TAG(PLEASE_SELECT_REGION), regions,
			sizeof (regions) / sizeof (Menu_desc), *region_itemp);
		if (n != *region_itemp) {
			*tz_itemp = 0;
		}
		*region_itemp = n;

		/* Check what was selected */
		switch (regions[*region_itemp].msgid) {

		case TAG(GMT_OFFSET):

			/* Prompt for user to enter offset from GMT */
			gmt_offsets[0].value = offset;
			(void) do_form(TAG(PLEASE_ENTER_THE_GMT_OFFSET),
				gmt_offsets,
				sizeof (gmt_offsets) / sizeof (Field_desc),
				0, NULL);

			/* Check if anything entered */
			if (offset[0] != NULL) {

				/* Enter "GMT", then append the offset */
				strcpy(timezone, regions[*region_itemp].token);
				i = atoi(offset);
				if (i != 0) {
					if (i > 0)
						strcat(timezone, "+");
					sprintf(offstr, "%d", i);
					strcat(timezone, offstr);
				}
			}
			break;

		case TAG(TZ_FILE_NAME):

			/* Prompt for the rules file name */
			tz_filename[0].value = tzname;
			if (tz_filename[0].field_length >
			    tz_filename[0].value_length) {
				tz_filename[0].field_length =
				tz_filename[0].value_length;
			}
			(void) do_form(TAG(PLEASE_ENTER_RULES_FILE_NAME),
				tz_filename,
				sizeof(tz_filename) / sizeof(Field_desc),
				0, NULL);
			if (tzname[0] != NULL) {
			    if (!tz_valid(tzname)) {
				prompt_error(SYSID_BAD_TZ_FILE_NAME,
					tzname);
			    } else {
				strcpy(timezone, tzname);
			    }
			}
			break;

		default :

			/*
			 * A region was selected.  Display the timezones for
			 * that region.  Validate timezones before displaying
			 * them.
			 */
			
			tz_entries = 0;
			i = 0;
			do {
			    if ((timezones[n].tz[i].token == NULL) ||
				(tz_valid(timezones[n].tz[i].token))) {
				tz_menu[tz_entries++] = timezones[n].tz[i];
			    }
			} while (timezones[n].tz[i++].token != NULL);
			if (*tz_itemp >= tz_entries) {
				*tz_itemp = 0;
			}
			*tz_itemp = do_menu(TAG(PLEASE_SELECT_TIMEZONE),
				tz_menu, tz_entries, *tz_itemp);

			/*
			 * If valid timezone was selected, copy the token
			 * into the timezone buffer.  This value will be
			 * returned.
			 */
			if (tz_menu[*tz_itemp].msgid !=
			    TAG(RETURN_TO_REGIONS_MENU))
				strcpy(timezone, tz_menu[*tz_itemp].token);
			break;
		}
	}
}
