#
#ident	"@(#)tz_params.t	1.5	92/08/14 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#


# Lists of supported timezone regions and timezones.
# These are the constants that contain displayable text.  For
# internationalization, these are the defaults associated with the
# default OS.  You may change these if necessary, in order to make the
# UI easier to understand.

# Timezone regions
set AFRICA			{Africa}
set WESTERN_ASIA		{Western Asia}
set EASTERN_ASIA		{Eastern Asia}
set AUSTRALIA_NEWZEALAND	{Australia / New Zealand}
set CANADA			{Canada}
set EUROPE			{Europe}
set CENTRAL_AMERICA		{Central America}
set SOUTH_AMERICA		{South America}
set UNITED_STATES		{United States}
set GMT_OFFSET			{offset from GMT}
set TZ_CUSTOM			{Custom}


# Timezones
set EGYPT			{Egypt}
set LIBYA			{Libya}
set TURKEY			{Turkey}
set WESTERN_USSR		{Western Soviet Union}
set IRAN			{Iran}
set ISRAEL			{Israel}
set SAUDI_ARABIA		{Saudi Arabia}
set CHINA			{People's Republic of China}
set TAIWAN			{Republic of China / Taiwan}
set HONGKONG			{Hong Kong}
set JAPAN			{Japan}
set KOREA			{Republic of Korea}
set SINGAPORE			{Singapore}
set TASMANIA			{Tasmania}
set QUEENSLAND			{Queensland}
set NORTH			{North}
set SOUTH			{South}
set WEST			{West}
set VICTORIA			{Victoria}
set NEW_SOUTH_WALES		{New South Wales}
set BROKEN_HILL			{Broken Hill}
set STURT			{Sturt}
set YANCOWINNA			{Yancowinna}
set LHI				{LHI}
set NEW_ZEALAND			{New Zealand}
set NEWFOUNDLAND		{Newfoundland}
set ATLANTIC			{Atlantic}
set EASTERN			{Eastern}
set CENTRAL			{Central}
set EAST_SASKATCHEWAN		{East Saskatchewan}
set MOUNTAIN			{Mountain}
set PACIFIC			{Pacific}
set YUKON			{Yukon}
set BRITAIN_AND_EIRE		{Great Britain and Eire}
set ICELAND			{Iceland}
set POLAND			{Poland}
set WESTERN_EUROPE		{Western Europe}
set MIDDLE_EUROPE		{Middle Europe}
set EASTERN_EUROPE		{Eastern Europe}
set MEXICO_BAJA_NORTE		{Mexico / Baja Norte}
set MEXICO_BAJA_SUR		{Mexico / Baja Sur}
set MEXICO_GENERAL		{Mexico / General}
set CUBA			{Cuba}
set BRAZIL_EAST			{Brazil East}
set BRAZIL_WEST			{Brazil West}
set BRAZIL_ACRE			{Brazil Acre}
set BRAZIL_DE_NORONHA		{Brazil De Noronha}
set CHILE_CONTINENTAL		{Chile Continental}
set CHILE_EASTER_ISLAND		{Chile Easter Island}
set USA_EASTERN			{Eastern}
set USA_CENTRAL			{Central}
set USA_MOUNTAIN		{Mountain}
set USA_OLD_PACIFIC		{Pacific}
set USA_YUKON			{Yukon}
set USA_EAST_INDIANA		{East-Indiana}
set USA_ARIZONA			{Arizona}
set USA_MICHIGAN		{Michigan}
set USA_SAMOA			{Samoa}
set USA_ALEUTIAN		{Aleutian}
set USA_HAWAII			{Hawaii}



############ INITIALIZE LISTS ###############



# TIMEZONES:

# Because there are over 60 possible time zone values, the user must
# first select a geographic region, and then select a time zone within
# that region.  Alternatively, instead of selecting a specific region,
# we allow the user to select to enter an offset from GMT.
# 
# Too bad there isn't a nice logical grouping via use of the
# filesystem, that way we could just read the filesystem.  Maybe
# someday, but for now, we gotta hardcode the regions/timezones.
# 
# For each region, there is a choice list of displayable text, and a
# list of corresponding tokens that are recognized by methods.  Each
# choice/token list pair MUST be in a 1-1 correspondence with each
# other; ie, the ordinal position of the displayable text for a
# timezone MUST be identical to the ordinal position of its associated
# token.
# 
# Tokens must be pathname to the timezone file, *RELATIVE* to
# /usr/lib/locale/TZ.

set TZ_africa_choices		[concat $EGYPT $LIBYA ]
set TZ_africa_tokens		[concat africa africa ]

set TZ_western_asia_choices	[concat \
	[list $TURKEY]	\
	[list $WESTERN_USSR] \
	[list $IRAN] \
	[list $ISRAEL] \
	[list $SAUDI_ARABIA] \
]
set TZ_western_asia_tokens 	[concat \
	Turkey \
	W-SU \
	asia \
	Israel	\
	solar89 \
]

set TZ_eastern_asia_choices	[concat \
	[list $CHINA] 	\
	[list $TAIWAN]	\
	[list $HONGKONG] \
	[list $JAPAN] \
	[list $KOREA] 	\
	[list $SINGAPORE] \
]
set TZ_eastern_asia_tokens 	[concat \
	PRC 	\
	ROC 	\
	Hongkong \
	Japan \
	ROK \
	Singapore \
]

set TZ_australia_nz_choices 	[concat \
	[list $TASMANIA] \
	[list $QUEENSLAND] \
	[list $NORTH] 	\
	[list $WEST] \
	[list $SOUTH] 	\
	[list $VICTORIA] \
	[list $NEW_SOUTH_WALES] \
	[list $BROKEN_HILL] \
	[list $STURT] 	\
	[list $YANCOWINNA] \
	[list $LHI $NEW_ZEALAND] \
]
set TZ_australia_nz_tokens 	[concat \
	Australia/Tasmania \
	Australia/Queensland \
	Australia/North \
	Australia/West \
	Australia/South \
	Australia/Victoria \
	Australia/NSW 	\
	Australia/Broken-Hill \
	Australia/Sturt \
	Australia/Yancowinna \
	Australia/LHI \
	NZ \
]

set TZ_canada_choices 		[concat \
	[list $NEWFOUNDLAND] \
	[list $ATLANTIC] \
	[list $EASTERN] \
	[list $CENTRAL] \
	[list $EAST_SASKATCHEWAN] \
	[list $MOUNTAIN] \
	[list $PACIFIC] \
	[list $YUKON] \
]
set TZ_canada_tokens		[concat \
	Canada/Newfoundland \
	Canada/Atlantic \
	Canada/Eastern 	\
	Canada/Central \
	Canada/East-Saskatchewan \
	Canada/Mountain \
	Canada/Pacific \
	Canada/Yukon \
]

set TZ_europe_choices		[concat \
	[list $BRITAIN_AND_EIRE] \
	[list $ICELAND] \
	[list $POLAND] \
	[list $WESTERN_EUROPE] \
	[list $MIDDLE_EUROPE] 	\
	[list $EASTERN_EUROPE] \
]
set TZ_europe_tokens 		[concat \
	GB-Eire \
	Iceland \
	Poland 	\
	WET \
	MET \
	EET \
]

set TZ_central_america_choices	[concat \
	[list $MEXICO_BAJA_NORTE] \
	[list $MEXICO_BAJA_SUR] \
	[list $MEXICO_GENERAL] \
	[list $CUBA] \
]
set TZ_central_america_tokens 	[concat \
	Mexico/BajaNorte \
	Mexico/BajaSur \
	Mexico/General \
	northamerica \
]

set TZ_south_america_choices	[concat \
	[list $BRAZIL_EAST] \
	[list $BRAZIL_WEST] \
	[list $BRAZIL_ACRE] \
	[list $BRAZIL_DE_NORONHA] \
	[list $CHILE_CONTINENTAL] \
	[list $CHILE_EASTER_ISLAND] \
]
set TZ_south_america_tokens 	[concat \
	Brazil/East \
	Brazil/West \
	Brazil/Acre \
	Brazil/DeNoronha \
	Chile/Continental \
	Chile/EasterIsland \
]

set TZ_united_states_choices	[concat \
	[list $USA_EASTERN] \
	[list $USA_CENTRAL] \
	[list $USA_MOUNTAIN] \
	[list $USA_OLD_PACIFIC] \
	[list $USA_YUKON] \
	[list $USA_EAST_INDIANA] \
	[list $USA_ARIZONA] \
	[list $USA_MICHIGAN] \
	[list $USA_SAMOA] \
	[list $USA_ALEUTIAN] \
	[list $USA_HAWAII] \
]
set TZ_united_states_tokens 	[concat \
	US/Eastern \
	US/Central \
	US/Mountain \
	US/Pacific \
	US/Yukon \
	US/East-Indiana \
	US/Arizona \
	US/Michigan \
	US/Samoa \
	US/Aleutian \
	US/Hawaii \
]

set TZ_gmt_offset_tokens	[concat \
	GMT-12 GMT-11 GMT-10 GMT-9 GMT-8 GMT-7 GMT-6 GMT-5 GMT-4 \
	GMT-3 GMT-2 GMT-1 GMT GMT+1 GMT+2 GMT+3 GMT+4 GMT+5 GMT+6 \
	GMT+7 GMT+8 GMT+9 GMT+10 GMT+11 GMT+12 GMT+13 \
]




### IMPORTANT:  These 3 lists MUST be in a 1-1 correspondence, so
###		that timezones are in the same ordinal position
###		as their parent region.
set TZ_REGION_CHOICES 	[concat \
	[list $AFRICA]	\
	[list $AUSTRALIA_NEWZEALAND] \
	[list $CANADA] \
	[list $EASTERN_ASIA] \
	[list $EUROPE] \
	[list $CENTRAL_AMERICA] \
	[list $SOUTH_AMERICA] \
	[list $UNITED_STATES] \
	[list $WESTERN_ASIA] \
	[list $GMT_OFFSET] \
]
set TZ_TIMEZONE_CHOICES	[concat \
	[list $TZ_africa_choices ] \
	[list $TZ_australia_nz_choices ] \
	[list $TZ_canada_choices ] \
	[list $TZ_eastern_asia_choices ] \
	[list $TZ_europe_choices ] \
	[list $TZ_central_america_choices ] \
	[list $TZ_south_america_choices ] \
	[list $TZ_united_states_choices ] \
	[list $TZ_western_asia_choices ] \
	[list {}] \
]
set TZ_TIMEZONE_TOKENS		[concat \
	[list $TZ_africa_tokens ] \
	[list $TZ_australia_nz_tokens ] \
	[list $TZ_canada_tokens ] \
	[list $TZ_eastern_asia_tokens ] \
	[list $TZ_europe_tokens ] \
	[list $TZ_central_america_tokens ] \
	[list $TZ_south_america_tokens ] \
	[list $TZ_united_states_tokens] \
	[list $TZ_western_asia_tokens ] \
	[list $TZ_gmt_offset_tokens ] \
]


set tz_externs \
{global	TZ_REGION_CHOICES \
	TZ_TIMEZONE_CHOICES \
	TZ_TIMEZONE_TOKENS \
	GMT_OFFSET \
	TZ_CUSTOM \
}


##################### REVERSE_TIMEZONE ###########################
#
#	Given a timezone string, return both region and
#	timezone-within-region, both as both indices and strings.
#
#	Result is returned as a two-element list of two-element lists:
#	{{region-index region-string}{timezone-index timezone-string}}
#
#	If unsuccessful, return {{-1 "Custom"}{-1 "<actual_tz_name"}}
#	This means that a) there are no menu indices we can use
#	to get back this value, yet b) the strings that describe
#	the current value are always displayable and meaningful 
#	no matter what.
#
proc reverse_timezone {tz_name} {

	global tz_externs;	eval $tz_externs
	global method_externs;	eval $method_externs

	set found -1
	set i 0
	foreach region $TZ_TIMEZONE_TOKENS {
		set j [lsearch $region $tz_name]
		if {$j >= 0} {
			set found 1
			break
		}
		incr i
	}

	if {$found <= 0} {
		return [list [list -1 $TZ_CUSTOM] [list -1 $tz_name]]
	}

	set region_string [lindex $TZ_REGION_CHOICES $i]
	set temp [lindex $TZ_TIMEZONE_CHOICES $i]
	if { [llength $temp] > 0 } {
		set timezone_string [lindex $temp $j]
	} else {
		set timezone_string $tz_name
	}
	return [list [list $i $region_string] [list $j $timezone_string]]
}
