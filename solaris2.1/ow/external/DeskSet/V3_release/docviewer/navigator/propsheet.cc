/* Copyright 1991 Sun Microsystems, Inc. */
#ident "@(#)propsheet.cc	1.5 91/10/23 SMI"

#include <doc/abclient.h>
#include "common.h"
#include "propsheet.h"
#include <locale.h>
#include <doc/notify.h>


static STRING	&GetLanguageDisplayName(STRING &abbrev);


PROPSHEET::PROPSHEET()
{
	DbgFunc("PROPSHEET::PROPSHEET\n");

	frame = NULL;
	panel = NULL;

	language_list = NULL;

	event_handler = NULL;
	client_data   = NULL;

	is_inited = BOOL_FALSE;
}

PROPSHEET::~PROPSHEET()
{
	DbgFunc("PROPSHEET::PROPSHEET\n");

	if (frame)
		xv_destroy_safe(frame);
	if (language_list)
		delete(language_list);
}

STATUS
PROPSHEET::Init(Xv_opaque owner)
{
	int	x;


	DbgFunc("PROPSHEET::Init\n");

	if (IsInited())
		return(STATUS_OK);



	/*
	 * Create popup properties frame.
	 */
	frame = xv_create(owner, FRAME_PROPS,
			XV_LABEL,		gettext("Properties"),
			FRAME_SHOW_FOOTER,		TRUE,
			FRAME_SHOW_RESIZE_CORNER,	FALSE,
			NULL);

	if (frame == NULL)
		return(STATUS_FAILED);

	if ((panel = xv_get(frame, FRAME_CMD_PANEL))  ==  NULL)
		return(STATUS_FAILED);


	/*
	 * Initialize panel.
	 */
	xv_set(panel,
			XV_HELP_DATA,		PROPS_HELP,
			PANEL_LAYOUT,		PANEL_VERTICAL,
			NULL);


	/*
	 * Create Language list.
	 */
	language_choices = xv_create(panel, PANEL_CHOICE_STACK,
			XV_X,			xv_col(panel, 0),
			XV_Y,			xv_row(panel, 0),
			PANEL_LAYOUT,		PANEL_HORIZONTAL,
			PANEL_CHOICE_NROWS,	1,
			PANEL_LABEL_STRING,	gettext("Preferred Language:"),
			XV_HELP_DATA,		PROPS_LANGUAGE_CHOICES_HELP,
			NULL);



	/*
	 * Create Reset and Apply buttons.
	 */
	apply_button = xv_create(panel, PANEL_BUTTON,
			PANEL_LABEL_STRING,	gettext("Apply"),
			PANEL_CLIENT_DATA,	(caddr_t) this,
			PANEL_NOTIFY_PROC,	ApplyEvent,
			XV_HELP_DATA,		PROPS_APPLY_BUTTON_HELP,
			NULL);

	xv_set(panel, PANEL_LAYOUT, PANEL_HORIZONTAL, NULL);

	reset_button = xv_create(panel, PANEL_BUTTON,
			PANEL_LABEL_STRING,	gettext("Reset"),
			PANEL_CLIENT_DATA,	(caddr_t) this,
			PANEL_NOTIFY_PROC,	ResetEvent,
			XV_HELP_DATA,		PROPS_RESET_BUTTON_HELP,
			NULL);


	/*
	 * Make sure it's all there.
	 */
	if (apply_button      == NULL  ||
	    reset_button      == NULL) {
		notify->Warning(gettext("Out of memory"));
		return(STATUS_FAILED);
	}


	/*
	 * Fit panel and frame around props widgets.
	 */
	window_fit(panel);
	int fontsize = (int) xv_get(xv_get(panel, PANEL_FONT), FONT_SIZE);
	if (fontsize <= 0)	//XXX happens sometimes - don't know why
		fontsize = 12;
	int width  = (int) xv_get(panel, XV_WIDTH);
	width += fontsize *20;	// make it wide enough to accomodate lang names
	xv_set(panel, XV_WIDTH, width, NULL);
	window_fit(frame);


	/*
	 * Position the Apply and Reset buttons just where we want them.
	 */
	x  = (int) xv_get(panel, XV_WIDTH) / 3;
	x -= (int) xv_get(apply_button, XV_WIDTH) / 2;
	xv_set(apply_button, XV_X, x, NULL);

	x  = 2 * (int) xv_get(panel, XV_WIDTH) / 3;
	x -= (int) xv_get(reset_button, XV_WIDTH) / 2;
	xv_set(reset_button, XV_X, x, NULL);


	is_inited = BOOL_TRUE;
	return(STATUS_OK);
}

void
PROPSHEET::Show()
{
	assert(IsInited());
	DbgFunc("PROPSHEET::Show\n");
	EVENTLOG("navigator props");

	ResetProps();
	xv_set(frame, XV_SHOW, TRUE, NULL);
}

// Apply property settings to the Navigator.
//
STATUS
PROPSHEET::ApplyProps()
{
	assert(IsInited());
	DbgFunc("PROPSHEET::ApplyProps\n");

	if (event_handler != NULL)
		(*event_handler)(PROPS_APPLY_EVENT, this, client_data);

	return(STATUS_OK);
}

// Set all of the panel items to match the settings in the Navigator.
//
void
PROPSHEET::ResetProps()
{
	STRING	curr_language = answerbook->GetPrimaryLanguage();
	int	i;

	assert(IsInited());
	assert(answerbook != NULL);
	DbgFunc("PROPSHEET::ResetProps\n");


	// Notify anyone who's registered an event handler for this event.
	//
	if (event_handler != NULL)
		(*event_handler)(PROPS_RESET_EVENT, this, client_data);

	// If there's an old language list lying about, get rid of it.
	//
	if (language_list)
		delete(language_list);

	// Get the AnswerBook's list of available languages.
	// This is a null-terminated list of the ISO 639 standard
	// locale/territory abbreviations (e.g., fr, zh for French, Chinese).
	//
	if ((language_list = answerbook->GetLanguageList())  ==  NULL) {
		notify->Warning(
			gettext("Can't get list of available languages"));
		return;
	}

	// Set languages, current language in 'Preferred Language' choice item.
	//
	for (i = 0; language_list[i] != NULL_STRING; i++) {

		STRING	display_name;

		display_name = GetLanguageDisplayName(language_list[i]);

		xv_set(language_choices,
			PANEL_CHOICE_STRING, i, (char *)display_name,
			NULL);

		if (language_list[i] == curr_language)
			xv_set(language_choices, PANEL_VALUE, i, NULL);
	}
}

// Notify callback function for `apply_button'.
//
void
PROPSHEET::ApplyEvent(Panel_item button, Event *)
{
	PROPSHEET	*props = (PROPSHEET*)xv_get(button, PANEL_CLIENT_DATA);

	assert(props != NULL);
	DbgFunc("PROPSHEET::ApplyEvent\n");

	if (props->ApplyProps() != STATUS_OK) {

		// There was a problem applying the properties.
		// By setting button's PANEL_NOTIFY_STATUS to XV_ERROR,
		// we prevent XView from taking down the props sheet
		// so that the user can resolve the problem.
		//
		(void) xv_set(button, PANEL_NOTIFY_STATUS, XV_ERROR, NULL);
	}
}

// Notify callback function for `reset_button'.
//
void
PROPSHEET::ResetEvent(Panel_item button, Event *)
{
	PROPSHEET	*props = (PROPSHEET*)xv_get(button, PANEL_CLIENT_DATA);

	assert(props != NULL);
	DbgFunc("PROPSHEET::ResetEvent\n");

	props->ResetProps();

	// By setting button's PANEL_NOTIFY_STATUS to XV_ERROR,
	// we prevent XView from taking down the props sheet.
	//
	(void) xv_set(button, PANEL_NOTIFY_STATUS, XV_ERROR, NULL);
}

// Get current value of 'Preferred Language' choice item.
// Return value is a static string that is overwritten on subsequent calls.
//
STRING &
PROPSHEET::GetLanguageChoice()
{
	static STRING	language;
	int		index;

	assert(IsInited());

	index = (int) xv_get(language_choices, PANEL_VALUE);

	if (language_list)
		language = language_list[index];
	else
		language = NULL_STRING;

	DbgFunc("PROPSHEET::GetLanguageChoice: " << language << endl);

	return(language);
}

// Given the ISO 639 standard locale/territory abbreviation for a language,
// find its full name for display purposes.
// Return value is a static string that is overwritten on subsequent calls.
//
// The information in "lang_table" is from Appendix A,
// "Language and Territory Names" of the "Software Internationalization Guide"
// (Sun Micro, part number 800-5972-08).
// Note that the 'gettext()' calls within the table itself aren't real.
// They are there to allow the 'xgettext' utility to pick up the language
// names for localization purposes.
//
static STRING &
GetLanguageDisplayName(STRING &abbrev)
{
	static struct	LANG_ENTRY {
		char	*abbrev;
		char	*full_name;
	} lang_table[] = {
#define	gettext(s)	s
		"C",		gettext("English"),	//XXX
		"ar",		gettext("Arabic"),
		"bg",		gettext("Bulgarian"),
		"ca",		gettext("Catalan"),
		"co",		gettext("Corsican"),
		"cs",		gettext("Czech"),
		"cy",		gettext("Welsh"),
		"da",		gettext("Danish"),
		"de",		gettext("German"),
		"de_CH",	gettext("Swiss German"),
		"el",		gettext("Greek"),
		"en",		gettext("English"),
		"en_UK",	gettext("British English"),
		"en_US",	gettext("American English"),
		"eo",		gettext("Esperanto"),
		"es",		gettext("Spanish"),
		"eu",		gettext("Basque"),
		"fa",		gettext("Persian"),
		"fi",		gettext("Finnish"),
		"fr",		gettext("French"),
		"fr_BE",	gettext("Belgian French"),
		"fr_CA",	gettext("Canadian French"),
		"fr_CH",	gettext("Swiss French"),
		"fy",		gettext("Frisian"),
		"ga",		gettext("Irish"),
		"gd",		gettext("Scots Gaelic"),
		"hu",		gettext("Hungarian"),
		"is",		gettext("Icelandic"),
		"it",		gettext("Italian"),
		"iw",		gettext("Hebrew"),
		"ja",		gettext("Japanese"),
		"japanese",	gettext("Japanese"),	// used by JLE
		"ji",		gettext("Yiddish"),
		"kl",		gettext("Greenlandic"),
		"ko",		gettext("Korean"),
		"korean",	gettext("Korean"),	// used by HLE
		"lv",		gettext("Latvian"),
		"nl",		gettext("Dutch"),
		"no",		gettext("Norwegian"),
		"pl",		gettext("Polish"),
		"pt",		gettext("Portuguese"),
		"ro",		gettext("Romanian"),
		"ru",		gettext("Russian"),
		"sh",		gettext("Serbo-Croatian"),
		"sk",		gettext("Slovak"),
		"sr",		gettext("Serbian"),
		"sv",		gettext("Swedish"),
		"tr",		gettext("Turkish"),
		"zh",		gettext("Chinese"),
		"chinese",	gettext("Chinese"),	// used by CLE
		"zh_TW",	gettext("Taiwanese"),
		"tchinese",	gettext("Taiwanese"),	// used by CLE
#undef	gettext
	};
	static int	num_entries = sizeof(lang_table) / sizeof(LANG_ENTRY);
	static STRING	display_name;
	int		i;


	for (i = 0; i < num_entries; i++) {
		if (abbrev == lang_table[i].abbrev)
			break;
	}

	if (i < num_entries)
		display_name = gettext(lang_table[i].full_name);
	else
		display_name = gettext(abbrev);

	DbgFunc("GetLanguageDisplayName: "
		<< abbrev << " = " << display_name << endl);

	return(display_name);
}
