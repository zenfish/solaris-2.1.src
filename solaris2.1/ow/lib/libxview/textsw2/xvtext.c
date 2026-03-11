/*
 *	the start of the program to test the new textsw package
 */

#include <stdio.h>
#include <ctype.h>
#include <strings.h>
#include <sys/types.h>
#include <xview/attr.h>
#include <xview/defaults.h>
#include <xview/xview.h>
#include <xview/scrollbar.h>
#include <xview_private/txt2_impl.h>



#define	AllEvents	-1L

static 	struct pixrect 	*image;
static 	Frame 		base_frame;
static 	Textsw2		textsw2;
static	char		**nextline;
static	int		line;

main(argc, argv)
int argc;
char **argv;
{
        xv_init(NULL, XV_INIT_ARGC_PTR_ARGV, &argc, argv, 0);

        base_frame = xv_create(NULL, FRAME,
			WIN_HEIGHT,		600,
			WIN_WIDTH,		600,
			0);

	if( base_frame == NULL ) {
		printf("xv_create returned NULL pointer for base frame create!!!\n");
		exit(1);
	}

	text_debug_init();
/*	txt_action_debug = TRUE;
	txt_paint_debug	 = TRUE;
*/
        textsw2 = xv_create(base_frame, TEXTSW2,
			    WIN_CONSUME_EVENTS, 
			    WIN_NO_EVENTS, 
			    WIN_X_EVENT_MASK, AllEvents,
			    
/*			    WIN_ASCII_EVENTS,
			    WIN_UP_ASCII_EVENTS,
			    WIN_META_EVENTS,
			    WIN_UP_META_EVENTS,
			    WIN_UP_EVENTS,
			    WIN_SUNVIEW_FUNCTION_KEYS,
			    WIN_EDIT_KEYS,
			    WIN_IN_TRANSIT_EVENTS,
			    WIN_MOTION_KEYS,
			    WIN_TEXT_KEYS,
			    WIN_MOUSE_BUTTONS,
			    WIN_LEFT_KEYS,
			    WIN_TOP_KEYS,
			    WIN_RIGHT_KEYS,
			    WIN_MAP_EVENTS,
*/			    0,

/*			    XV_X,		100,
			    XV_Y,		100,
			    XV_WIDTH,		400,
			    XV_HEIGHT,		400,
			    WIN_HEIGHT,		400,
			    WIN_WIDTH,		400,

			    WIN_IS_CLIENT_PANE,
			    LOC_WINENTER, LOC_WINEXIT, 0, 
			    WIN_COLUMNS,	100,
			    WIN_ROWS,		100,
			    TEXTSW2_AUTO_INDENT, TRUE,
			    TEXTSW2_ADJUST_IS_PENDING_DELETE, TRUE,
			    TEXTSW2_AGAIN_RECORDING, TRUE,
			    TEXTSW2_AUTO_INDENT, TRUE,
			    TEXTSW2_AUTO_SCROLL_BY, TRUE,
			    TEXTSW2_BLINK_CARET, TRUE,
			    TEXTSW2_BROWSING, TRUE,
			    TEXTSW2_CHECKPOINT_FREQUENCY, TRUE,
			    TEXTSW2_CLIENT_DATA, TRUE,
			    TEXTSW2_CONFIRM_OVERWRITE, TRUE,
			    TEXTSW2_CONTENTS, TRUE,
			    TEXTSW2_CONTROL_CHARS_USE_FONT, TRUE,
			    TEXTSW2_DISABLE_CD, TRUE,
*/
			    0 );

	if( textsw2 == NULL ) {
		printf("xv_create returned NULL pointer for textsw create!!!\n");
		exit(1);
	}

/*	xv_set( textsw2, WIN_COLUMNS, 100, WIN_ROWS, 25, 0); */

	window_fit(textsw2);

	if( argc > 1 ) 
		xv_set( textsw2, TERMSW2_MODE, TTYSW_MODE_TYPE, 0); 
	else
		xv_set( textsw2, TEXTSW2_FILE, "testfile", 0);

	/* enter main dispatch */
        window_main_loop(base_frame);

        exit(0);
}




