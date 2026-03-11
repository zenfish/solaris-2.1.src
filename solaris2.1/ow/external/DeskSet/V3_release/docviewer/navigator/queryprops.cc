#ident "@(#)queryprops.cc	1.61 91/10/29 Copyright 1990 Sun Microsystems, Inc."

#include "common.h"
#include "queryprops.h"
#include "searchdoc.h"
#include "query.h"
#include "searcher.h"
#include <locale.h>
#include <xview/notice.h>
#include <xview/font.h>
#include <doc/notify.h>

static void 	ClearList(Xv_opaque list);

#define	GetZones()	searcher->GetCollection(0)->GetZoneWeights()
#define	NumZones()	searcher->GetCollection(0)->GetNumWeights()
#define	GetKeys()	searcher->GetCollection(0)->GetSearchKeys()
#define	NumKeys()	searcher->GetCollection(0)->GetNumKeys()


QUERYPROPS::QUERYPROPS()
{
	DbgFunc("QUERYPROPS::QUERYPROPS\n");

	frame         = NULL;
	query         = NULL;
	searcher      = NULL;
	event_handler = NULL;
	client_data   = NULL;

#ifdef	DEBUG
	search_debug = BOOL_FALSE;
#endif

	is_inited = BOOL_FALSE;
}

QUERYPROPS::~QUERYPROPS()
{
	DbgFunc("QUERYPROPS::QUERYPROPS\n");

	if (frame)
		xv_destroy_safe(frame);
}

STATUS
QUERYPROPS::Init(Xv_opaque owner, QUERY *q, SEARCHER *s)
{
	int	x, y;
	int	width;
	STRING	full_search,
		partial_search,
		scope_of_search,
		text_and_titles,
		titles_only,
		type_of_search;


	assert(q != NULL  &&  s != NULL);
	DbgFunc("QUERYPROPS::Init\n");

	if (IsInited())
		return(STATUS_OK);


	query = q;
	searcher = s;


	/*
	 * Create popup properties frame.
	 */
	frame = xv_create(owner, FRAME_PROPS,
			XV_LABEL,		gettext("Search: Properties"),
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
			XV_HELP_DATA,		SEARCH_PROPS_HELP,
			PANEL_LAYOUT,		PANEL_VERTICAL,
			NULL);


	/*
	 * Create search scoping toggle.
	 */
	full_search = gettext("Full Search");
	partial_search = gettext("Partial Search");
	scope_of_search = gettext("Scope of Search:");
	scope_toggle = xv_create(panel, PANEL_CHOICE,
			XV_X,			xv_col(panel, 0),
	                XV_Y,			xv_row(panel, 0),
			PANEL_CHOICE_NROWS,	1,
			PANEL_CLIENT_DATA,	(caddr_t) this,
			PANEL_CHOICE_STRINGS,
				(char *) full_search,
				(char *) partial_search,
				NULL,
			PANEL_LABEL_STRING,	(char *) scope_of_search,
			PANEL_NOTIFY_PROC,	ScopeToggleEvent,
			XV_HELP_DATA,		SEARCH_PROPS_SCOPE_TOGGLE_HELP,
			NULL);


	/*
	 * Create search scope list.
	 */
  	scope_list = xv_create(panel, PANEL_LIST,
			XV_X,			xv_col(panel, 0),
	  		PANEL_CLIENT_DATA,	this,
			PANEL_LAYOUT,		PANEL_VERTICAL,
			PANEL_LABEL_STRING,
					gettext("Include in Partial Search:"),
	  		PANEL_LIST_DISPLAY_ROWS, 7,
	  		PANEL_READ_ONLY,	TRUE,
	  		PANEL_CHOOSE_ONE,	FALSE,
	  		PANEL_CHOOSE_NONE,	FALSE,
			PANEL_INACTIVE,		TRUE,
			XV_HELP_DATA,		SEARCH_PROPS_SCOPE_LIST_HELP,
	  		NULL);

	/*
	 * Create line separating scoping widgets from other widgets
	 * in the property sheet.
	 */
	divider = xv_create(panel, PANEL_TEXT,
			XV_X,			xv_col(panel, 0),
			PANEL_LAYOUT,		PANEL_HORIZONTAL,
			PANEL_VALUE_DISPLAY_LENGTH, 10,
			PANEL_LABEL_STRING,	"",
			PANEL_READ_ONLY,	TRUE,
			NULL);


	/*
	 * Create Search Type toggle.
	 */
	text_and_titles = gettext("Text and Titles");
	titles_only = gettext("Titles Only");
	type_of_search = gettext("Type of Search:");
	titles_toggle = xv_create(panel, PANEL_CHOICE,
			XV_X,			xv_col(panel, 0),
			PANEL_CHOICE_NROWS,	1,
			PANEL_CHOICE_STRINGS,
				(char *) text_and_titles,
				(char *) titles_only,
				NULL,
			PANEL_LABEL_STRING,	(char *) type_of_search,
			XV_HELP_DATA,	       SEARCH_PROPS_TITLES_TOGGLE_HELP,
			NULL);


	/*
	 * Create "Display first document" checkbox.
	 */
  	firstdoc_checkbox = xv_create(panel, PANEL_CHECK_BOX,
			XV_X,			xv_col(panel, 0),
	  		PANEL_CHOICE_NROWS,	1,
	  		PANEL_LABEL_STRING,
					gettext("Display 1st Document Found:"),
			XV_HELP_DATA,		SEARCH_PROPS_FIRST_DOC_HELP,
	  		NULL);

	/*
	 * Create "Enable TurboSearch Mode" checkbox.
	 */
	wildcard_checkbox = xv_create(panel, PANEL_CHECK_BOX,
			XV_X,			xv_col(panel, 0),
	  		PANEL_CHOICE_NROWS,	1,
	  		PANEL_LABEL_STRING,
					gettext("Use Special Characters:"),
			XV_HELP_DATA,		SEARCH_PROPS_WILDCARD_HELP,
	  		NULL);

	/*
	 * Create label that briefly describes TurboSearch mode.
	 * Position it closer to the checkbox than the default.
	 */
	Panel_item	turbo_label;

	turbo_label = xv_create(panel, PANEL_MESSAGE,
			XV_X,			xv_col(panel, 2),
	  		PANEL_LABEL_STRING,
					gettext("\"words in a phrase\"  (nearby words)  word-end*"),
			XV_HELP_DATA,		SEARCH_PROPS_WILDCARD_HELP,
	  		NULL);

	y  = (int) xv_get(turbo_label, PANEL_LABEL_Y);
	xv_set(turbo_label, PANEL_LABEL_Y, y - 10, NULL);


#ifdef	DEBUG
	/*
	 * If $SEARCHDEBUG is set, create debug widgets.
	 */
	if (getenv("SEARCHDEBUG")  != NULL  &&  InitDebug() == STATUS_OK) {
		search_debug = BOOL_TRUE;
	}
#endif	DEBUG


	/*
	 * Create Reset and Apply buttons.
	 */
	apply_button = xv_create(panel, PANEL_BUTTON,
			PANEL_LABEL_STRING,	gettext("Apply"),
			PANEL_CLIENT_DATA,	(caddr_t) this,
			PANEL_NOTIFY_PROC,	SearchApply,
			XV_HELP_DATA,		SEARCH_PROPS_APPLY_BUTTON_HELP,
			NULL);

	xv_set(panel, PANEL_LAYOUT, PANEL_HORIZONTAL, NULL);

	reset_button = xv_create(panel, PANEL_BUTTON,
			PANEL_LABEL_STRING,	gettext("Reset"),
			PANEL_CLIENT_DATA,	(caddr_t) this,
			PANEL_NOTIFY_PROC,	SearchReset,
			XV_HELP_DATA,		SEARCH_PROPS_RESET_BUTTON_HELP,
			NULL);


	/*
	 * Make sure it's all there.
	 */
	if (titles_toggle     == NULL  ||
	    firstdoc_checkbox == NULL  ||
	    wildcard_checkbox == NULL  ||
	    scope_list        == NULL  ||
	    apply_button      == NULL  ||
	    reset_button      == NULL) {
		notify->Warning(gettext("Out of memory"));
		return(STATUS_FAILED);
	}


	/*
	 * Fit panel and frame around props widgets.
	 */
	window_fit(panel);
	window_fit(frame);


	/*
	 * Set props sheet divider width.
	 */
	width = (int) xv_get(panel, WIN_COLUMNS) - 2;
	xv_set(divider, PANEL_VALUE_DISPLAY_LENGTH, width, NULL);


	/*
	 * Make the scope list as wide as the page.
	 */
	xv_set(scope_list,
		PANEL_LIST_WIDTH,	(int)xv_get(panel, XV_WIDTH) - 25,
		NULL);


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

#ifdef	DEBUG

STATUS
QUERYPROPS::InitDebug()
{
	ZONEWEIGHTS	*zw;
	Xv_opaque	*zs;
	STRING		profiling,
			enabled;


	assert(panel != NULL);
	DbgFunc("QUERYPROPS::InitDebug\n");


	if ((zone_sliders = new Xv_opaque[NumZones()])  ==  NULL)
		return(STATUS_FAILED);


	xv_set(panel, PANEL_LAYOUT, PANEL_VERTICAL, NULL);


	/*
	 * Create Profiling checkbox.
	 */
	profiling = gettext("Profiling:");
	enabled = gettext("Enabled");
  	profile_checkbox = xv_create(panel, PANEL_TOGGLE,
			PANEL_FEEDBACK,
			PANEL_MARKED,
                        PANEL_LAYOUT,           PANEL_HORIZONTAL,
			XV_X,			xv_col(panel,0),
	  		PANEL_CHOICE_NROWS,	1,
	  		PANEL_LABEL_STRING,	(char *) profiling,
	  		PANEL_CHOICE_STRING,	0, (char *) enabled,
	  		NULL);


	/*
	 * Create Debug slider.
	 */
	debug_slider = xv_create(panel, PANEL_SLIDER,
                        PANEL_VALUE_X,		xv_get(panel, XV_WIDTH) / 5,
                        PANEL_SLIDER_WIDTH,     150,
                        PANEL_LABEL_STRING,     gettext("Debug Level:"),
                        PANEL_LAYOUT,           PANEL_HORIZONTAL,
                        PANEL_SLIDER_END_BOXES, TRUE,
                        PANEL_SHOW_RANGE,       TRUE,
                        PANEL_SHOW_VALUE,       TRUE,
                        PANEL_MIN_VALUE,        0,
                        PANEL_MAX_VALUE,        5,
                        PANEL_TICKS,            6,
                        NULL);

	if (profile_checkbox == NULL  ||  debug_slider == NULL)
		return(STATUS_FAILED);


	/*
	 * Create Zone Weight slider for each zone.
	 */
	zs = zone_sliders;
	zw = GetZones();

	for (int i = 0; i < NumZones()  &&  zw->zone != -1 ; i++,zw++,zs++) {

		*zs = xv_create(panel, PANEL_SLIDER,
                        PANEL_VALUE_X,		xv_get(panel, XV_WIDTH) / 5,
	                PANEL_SLIDER_WIDTH,	150,
	                PANEL_LABEL_STRING,	zw->name,
	                PANEL_LAYOUT,		PANEL_HORIZONTAL,
	                PANEL_SLIDER_END_BOXES,	TRUE,
	                PANEL_SHOW_RANGE,	TRUE,
	                PANEL_SHOW_VALUE,	TRUE,
	                PANEL_MIN_VALUE,	0,
	                PANEL_MAX_VALUE,	100,
			PANEL_VALUE,		zw->weight,
	                PANEL_TICKS,		10,
			NULL);

		if (*zs == NULL)
			return(STATUS_FAILED);
	}


	return(STATUS_OK);
}
#endif	DEBUG

void
QUERYPROPS::Show()
{
	assert(IsInited());
	DbgFunc("QUERYPROPS::Show\n");
	EVENTLOG("search props");

	ResetProps();
	xv_set(frame, XV_SHOW, TRUE, NULL);
}

/*
 * Apply property settings to the query object.
 */
STATUS
QUERYPROPS::ApplyProps()
{
	int		title_state;
	int		firstdoc;
	int		wildcard;


	assert(IsInited());
	DbgFunc("QUERYPROPS::ApplyProps\n");


	/*
	 * Apply search mode.
	 */
	if ((int) xv_get(scope_toggle, PANEL_VALUE)  ==  0) {
		query->SetSearchMode(SEARCH_ALL);

	} else {

		/*
		 * Apply scoping list.
		 * Make sure at least one item in the scoping list
		 * is selected.
		 */
		if (ApplyScopeList() != STATUS_OK) {
			notify->Alert(gettext("Please select one or more items from the 'Include in Partial Search' list"));
			return(STATUS_FAILED);
		}

		query->SetSearchMode(SEARCH_SCOPED);
	}


	/*
	 * Set Text'n'Titles/Titles only state.
	 */
	title_state = (int) xv_get(titles_toggle, PANEL_VALUE);
	query->SetTitleState(title_state);


	/*
	 * Set 'Display First Doc' state.
	 */
	firstdoc = (int)xv_get(firstdoc_checkbox, PANEL_VALUE);
	query->SetFirstDoc(firstdoc);

	/*
	 * Set 'Search text operator' (wildcard) state.
	 */
	wildcard = (int)xv_get(wildcard_checkbox, PANEL_VALUE);
	query->SetWildCard(wildcard);


#ifdef	DEBUG

	/*
	 * Apply debug parameters.
	 */
	if (search_debug) {

		ZONEWEIGHTS	*zw = GetZones();
		Xv_opaque	*zs = zone_sliders;
		int		i;

		profile = (int) xv_get(profile_checkbox, PANEL_VALUE);
		debug   = (int) xv_get(debug_slider, PANEL_VALUE);

		for (i = 0; i < NumZones()  &&  zw->zone != -1 ; i++,zw++,zs++)
			zw->weight = (int) xv_get(*zs, PANEL_VALUE);
	}
#endif	DEBUG

	if (event_handler != NULL)
		(*event_handler)(QUERYPROPS_APPLY_EVENT, this, client_data);

	return(STATUS_OK);
}

/*
 * Set all of the panel items to match the settings in the query object.
 */
void
QUERYPROPS::ResetProps()
{
	int	title_state = query->GetTitleState();
	int	firstdoc = query->GetFirstDoc();
	int	wildcard = query->GetWildCard();


	assert(IsInited());
	DbgFunc("QUERYPROPS::ResetProps\n");


	/*
	 * Reset "Titles Only" toggle
	 * "Display First Document" checkbox,
	 * and "Search-Text operator" checkbox.
	 */
	xv_set(titles_toggle, PANEL_VALUE, title_state, NULL);
	xv_set(firstdoc_checkbox, PANEL_VALUE, firstdoc, NULL);
	xv_set(wildcard_checkbox, PANEL_VALUE, wildcard, NULL);


	/*
	 * Reset search mode toggle and scoping list.
	 */
	ResetScopeList();

	if (query->GetSearchMode() == SEARCH_ALL) {
		xv_set(scope_toggle, PANEL_VALUE, 0, NULL);
		xv_set(scope_list,   PANEL_INACTIVE, TRUE, NULL);
	} else {
		xv_set(scope_toggle, PANEL_VALUE, 1, NULL);
		xv_set(scope_list,   PANEL_INACTIVE, FALSE, NULL);
	}


#ifdef	DEBUG

	/*
	 * Reset search debug widgets.
	 */
	if (search_debug) {

		ZONEWEIGHTS	*zw = GetZones();
		Xv_opaque	*zs = zone_sliders;
		int		i;

		xv_set(profile_checkbox, PANEL_VALUE, profile, NULL);
		xv_set(debug_slider, PANEL_VALUE, debug, NULL);

		for (i = 0; i < NumZones()  &&  zw->zone != -1 ; i++,zw++,zs++)
			xv_set(*zs, PANEL_VALUE, zw->weight, NULL);
	}
#endif	DEBUG
}

/*
 * Apply scope list settings to the search engine.
 */
STATUS
QUERYPROPS::ApplyScopeList()
{
	SEARCH_KEY	*key_list;
	int		count, i;
	int		nselected = 0;


	assert(IsInited());
	assert(searcher != NULL);
	DbgFunc("QUERYPROPS::ApplyScopeList\n");


	count = (int) xv_get(scope_list, PANEL_LIST_NROWS);
	assert(count == NumKeys());

	key_list = GetKeys();

	for (i = 0; i < count; i++) {

		if ((int) xv_get(scope_list, PANEL_LIST_SELECTED, i) == TRUE) {
			key_list[i].Enable();
			++nselected;
		} else {
			key_list[i].Disable();
		}
	}

	return(nselected > 0  ?  STATUS_OK  :  STATUS_FAILED);
}

/*
 * Update the scope list to match the current collection selection.
 */
void
QUERYPROPS::ResetScopeList()
{
	int		nkeys;
	SEARCH_KEY	*keys;
	int		nrows;
	int		i;


	assert(IsInited());
	DbgFunc("QUERYPROPS::ResetScopeList\n");


	/*
	 * Turn off list to prevent flickering during updates.
	 */
	xv_set(scope_list, XV_SHOW, FALSE, NULL);


	/*
	 * Make sure list is empty to start with.
	 */
	nrows = (int) xv_get(scope_list, PANEL_LIST_NROWS);
	for (i = 0; i < nrows; i++)
		xv_set(scope_list, PANEL_LIST_DELETE, 0, NULL);


	/*
	 * Add keys to list.
	 */
	nkeys = NumKeys();
	keys  = GetKeys();

	for (i = 0; i < nkeys; i++ ) {
		xv_set(scope_list,
			PANEL_LIST_INSERT,	i,
			PANEL_LIST_STRING,	i, (char *)keys[i].GetTitle(),
			PANEL_LIST_SELECT,	i, keys[i].IsEnabled(),
			NULL);
	}


	/*
	 * Turn list back on.
	 */
	xv_set(scope_list, XV_SHOW, TRUE, NULL);
}

/*
 * Notify callback function for `scope_toggle'.
 */
void
ScopeToggleEvent(Panel_item toggle, int value, Event *)
{
	QUERYPROPS	*qp = (QUERYPROPS*) xv_get(toggle, PANEL_CLIENT_DATA);


	assert(qp != NULL);
	DbgFunc("ScopeToggleEvent\n");


	if (value == 0)
		xv_set(qp->scope_list, PANEL_INACTIVE, TRUE, NULL);
	else
		xv_set(qp->scope_list, PANEL_INACTIVE, FALSE, NULL);
}

/*
 * Notify callback function for `apply_button'.
 */
void
SearchApply(Panel_item button, Event *)
{
	QUERYPROPS	*qp = (QUERYPROPS*) xv_get(button, PANEL_CLIENT_DATA);

	assert(qp != NULL);
	DbgFunc("SearchApply\n");

	if (qp->ApplyProps() != STATUS_OK) {

		/*
		 * There was a problem applying the properties.
		 * By setting button's PANEL_NOTIFY_STATUS to XV_ERROR,
		 * we prevent XView from taking down the props sheet
		 * so that the user can resolve the problem.
		 */
		(void) xv_set(button, PANEL_NOTIFY_STATUS, XV_ERROR, NULL);
	}
}

/*
 * Notify callback function for `reset_button'.
 */
void
SearchReset(Panel_item button, Event *)
{
	QUERYPROPS	*qp = (QUERYPROPS*) xv_get(button, PANEL_CLIENT_DATA);

	assert(qp != NULL);
	DbgFunc("SearchReset\n");

	qp->ResetProps();

	/*
	 * By setting button's PANEL_NOTIFY_STATUS to XV_ERROR,
	 * we prevent XView from taking down the props sheet.
	 */
	(void) xv_set(button, PANEL_NOTIFY_STATUS, XV_ERROR, NULL);
}
