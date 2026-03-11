#ident "@(#)ui_timezone.c 1.3 91/12/10 SMI"

/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */


/*
 *	File:		ui_timezone.c
 *
 *	Description:	This file contains the routines needed to prompt
 *			the user the system timezone.
 */

#include <menu.h>
#include <form.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <ctype.h>
#include "tthostmgr.h"

extern	int	return_to_main;

/*
 * prompt_timezone:
 *
 *	This routine is the interface routine used for
 *	retrieving the desired timezone for the system being added.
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
 * the actual filename path *RELATIVE* to /usr/lib/locale/TZ.
 */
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
	{TAG(BROKEN_HILL),		"Australia/Broken-hill"},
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
	{TAG(USA_OLD_PACIFIC),		"US/Pacific"},
	{TAG(USA_NEW_PACIFIC),		"US/Pacific-New"},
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
	{TAG(HOURS_OFFSET), NULL, OFFSET,  OFFSET, -12, 13, O_AUTOSKIP},
};


int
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
	int	i, n;
	Info_header     header_info;
	char	offset[OFFSET+1];

	/* Keep looping until a timezone was selected */
	timezone[0] = NULL;
	while (timezone[0] == NULL) {

		/* Display regions menu */
        	header_info.numstr = 1;
        	header_info.substrings[0].msgid = TAG(PLEASE_SELECT_REGION);

        	n = do_menu(TAG(BLANK_LINE), regions,
                	sizeof (regions) / sizeof (Menu_desc),
                	TAG(SHORT_MENU_INTERACTION),
                	*region_itemp,
                	header_info);

		if(return_to_main == TRUE)
			return(RETURN_TO_MAIN);
		if (n != *region_itemp) {
			*tz_itemp = 0;
		}
		*region_itemp = n;

		/* Check what was selected */
		switch (regions[*region_itemp].msgid) {

		case TAG(GMT_OFFSET):

			/* Prompt for user to enter offset from GMT */
			gmt_offsets[0].value = offset;
        		header_info.numstr = 1;
        		header_info.substrings[0].msgid = TAG(PLEASE_ENTER_THE_GMT_OFFSET);

        		do_form(TAG(BLANK_LINE), gmt_offsets,
                		sizeof (gmt_offsets) / sizeof (Field_desc),
                		TAG(SINGLE_FIELD_INTERACTION),
                		header_info);
			if(return_to_main == TRUE)
                        	return(RETURN_TO_MAIN);

			/* Check if anything entered */
			if (offset[0] != NULL) {

				/* Enter "GMT", then append the offset */
				strcpy(timezone, regions[*region_itemp].token);
				i = atoi(offset);
				if (i != 0) {
					if (i > 0)
						strcat(timezone, "+");
					strcat(timezone, offset);
				}
			}
			break;

		default :

			/*
			 * A region was selected.  Display the timezones for
			 * that region.
			 */
	        	header_info.numstr = 1;
        		header_info.substrings[0].msgid = TAG(PLEASE_SELECT_TIMEZONE);

        		*tz_itemp = do_menu(TAG(BLANK_LINE), timezones[n].tz,
				timezones[n].tz_size,
                		TAG(STANDARD_MENU_INTERACTION),
                		*tz_itemp,
                		header_info);
			if(return_to_main == TRUE)
                        	return(RETURN_TO_MAIN);

			/*
			 * If valid timezone was selected, copy the token
			 * into the timezone buffer.  This value will be
			 * returned.
			 */
			if (timezones[*region_itemp].tz[*tz_itemp].msgid !=
			    TAG(RETURN_TO_REGIONS_MENU))
				strcpy(timezone,
				   timezones[*region_itemp].tz[*tz_itemp].token);
			break;
		}
	}
	return(CONTINUE);
}
