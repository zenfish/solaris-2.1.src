/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)install_check.c	1.4	92/10/16 SMI"	/* SOURCE	*/


#include <xview/xview.h>
#include <xview/frame.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <X11/Xutil.h>
#include <xgl/xgl.h>
#include <signal.h>
#include <string.h>

/* 
 * install_check.c:
 * Performs a few simple tests to see if XGL is installed correctly.
 * 	1) Uses XGL stroke text to see if the font directory is accessible.
 * 	2) Generates an error to see if the error message file is accessible.
 * 	3) Prints out the result of xgl_inquire to give information about
 *         the hardware device.
 * 
 */
static void          dump_opts ();
static void          inst_chk_argprocess ();
static void          xlib_get_best_visual ();
static Visual	     *xlib_getpseudocolorvisual ();
static Visual	     *xlib_gettruecolorvisual ();
static Visual	     *xlib_getdirectcolorvisual ();

static void          repaint_proc ();
static void          resize_proc ();
static void	     sigint_proc ();
static Notify_value  quit_proc ();

static Xgl_2d_ctx    ctx;
static Xgl_win_ras   ras;
static Xgl_sys_state sys_st;
static int	     dga_avail;

#define MAXLINES    30

typedef struct {
    char	*left;
    char	*right;
} String_list;

static String_list	inq_strings[MAXLINES];
static int		num_inq_strings;

static void	    my_error_func();
static void	    (*orig_error_func)();
static int	    build_inq_strings();

static int	    error_msg_generated;
static int	    expected_error = 2;

static Xgl_sgn32	inst_chk_depth;
static Xgl_sgn32	inst_chk_visual_class;
static Xgl_color_type	inst_chk_color_type;


main (argc, argv)
    int                  argc;
    char                *argv[];
{

    Frame               frame;
    Canvas              canvas;
    Xgl_sfont           sfont;
    Display             *display;
    Window              canvas_window;
    Xv_window           pw;
    Xgl_X_window	xgl_x_win;
    Xgl_obj_desc	obj_desc;
    Xgl_inquire		*inq_info;
    int			proto = XGL_WIN_X_PROTO_DEFAULT;
    Xgl_sgn32		num_bufs = 0;
    int			i;
    
    for (i = 0; i < MAXLINES; i++) {
	inq_strings[i].left = NULL;
	inq_strings[i].right = NULL;
    }
    
    (void)xv_init(XV_INIT_ARGS, argc, argv, 0);

    /* get test options - canvas depth & raster color type */
    inst_chk_argprocess(argc, argv);

    if (argc > 1) {
	if (strcmp(argv[1], "-p") == 0) {
	    if (strcmp(argv[2], "Xlib") == 0) {
		proto = XGL_WIN_X_PROTO_XLIB;
            }
	    else if (strcmp(argv[2], "DGA") == 0) {
		proto = XGL_WIN_X_PROTO_DGA;
            }
        }
    }
	
    /*
     * Create a Frame and a Canvas
     *	Set "repaint_proc" as the repaint procedure to call on repaint events.
     */

    frame = (Frame) xv_create (NULL, FRAME,
				OPENWIN_AUTO_CLEAR,	FALSE,
				CANVAS_RETAINED, 	FALSE,
				FRAME_NO_CONFIRM,	TRUE,
				WIN_SHOW,		TRUE,
				FRAME_LABEL, "XGL Installation Checker",
				XV_WIDTH, 1025,
				XV_HEIGHT, 600,
				NULL);

    canvas = (Canvas) xv_create (frame, CANVAS,
                                 WIN_DEPTH,		inst_chk_depth,
                                 XV_VISUAL_CLASS,	inst_chk_visual_class, 
				 XV_X,			0,
				 CANVAS_AUTO_CLEAR,	FALSE,
				 CANVAS_RETAINED,	FALSE,
				 CANVAS_FIXED_IMAGE,	FALSE,
				 CANVAS_REPAINT_PROC, 	repaint_proc,
				 CANVAS_RESIZE_PROC,	resize_proc,
				 NULL);
    
    (void) notify_interpose_destroy_func(frame, quit_proc);

    (void) signal(SIGINT, sigint_proc);

    display = (Display *) xv_get (frame, XV_DISPLAY);

    pw = (Xv_Window) canvas_paint_window (canvas);
    canvas_window = (Window) xv_get (pw, XV_XID);


    xgl_x_win.X_display = (void *) XV_DISPLAY_FROM_WINDOW(pw);
    xgl_x_win.X_window = (Xgl_usgn32) canvas_window;
    xgl_x_win.X_screen = (int) DefaultScreen(display);

    /*
     * Open XGL, create a Raster and a Context.
     *	Attach the raster as the Context's Devive.
     *	Initialize the context text attributes to render the text.
     */

    sys_st = xgl_open (XGL_SYS_ST_ERROR_DETECTION, TRUE,
		       NULL);
    xgl_object_get(sys_st,
                   XGL_SYS_ST_ERROR_NOTIFICATION_FUNCTION, &orig_error_func);
    xgl_object_set(sys_st,
                   XGL_SYS_ST_ERROR_NOTIFICATION_FUNCTION, my_error_func,
		   NULL);

    obj_desc.win_ras.type = XGL_WIN_X | proto;
    obj_desc.win_ras.desc = &xgl_x_win;

    inq_info = (Xgl_inquire *)xgl_inquire(sys_st, &obj_desc);
    if (!inq_info) {
        fprintf(stderr, "Could not get inquire data.\n");
        exit(1);
    }
    /* open a Window Raster and use INDEX color model */
    obj_desc.win_ras.type = XGL_WIN_X;
    ras = xgl_object_create(sys_st, XGL_WIN_RAS, &obj_desc,
			    XGL_DEV_COLOR_TYPE, inst_chk_color_type,
			    NULL);

    if (!ras) {
	fprintf(stderr, "could not create Window Raster.\n");
	exit(1);
    }

    /* try requesting two buffers, then restore */
    xgl_object_set(ras, XGL_WIN_RAS_BUFFERS_REQUESTED, 2, 0);
    xgl_object_get(ras, XGL_WIN_RAS_BUFFERS_ALLOCATED, &num_bufs);
    xgl_object_set(ras, XGL_WIN_RAS_BUFFERS_REQUESTED, 1, 0);

    /* interrogate inquire info */
    num_inq_strings = build_inq_strings(inq_strings, inq_info, num_bufs);

    /* we don't need inq_info anymore */
    free((char*)inq_info);
    
    /* create stroke font object to be used for display */
    obj_desc.sfont_name = "Roman_M.phont";			    
    sfont = xgl_object_create(sys_st, XGL_SFONT, &obj_desc, NULL);

    if (!sfont) {
	fprintf(stderr, "Could not open font.\n");
	exit(1);
    }
			    
    ctx = xgl_object_create(sys_st, XGL_2D_CTX, NULL, 
			    XGL_CTX_DEFERRAL_MODE, XGL_DEFER_ASAP,
			    XGL_CTX_SFONT_0, sfont,
			    XGL_CTX_SFONT_CHAR_HEIGHT, 13.0,
			    XGL_CTX_SFONT_CHAR_SPACING, 0.1,
    			    XGL_CTX_DEVICE, ras,
			    NULL);
    
    /* generate an error to see if the error message file is accessible */
    inq_strings[num_inq_strings++].left = strdup("");
    inq_strings[num_inq_strings++].left = strdup("");
    inq_strings[num_inq_strings++].left = 
	    strdup("Generate an error to verify error handling."); 
/*
    inq_strings[num_inq_strings++].left = 
	strdup("Error number 2: Invalid parameter for attribute-value pair #");
    inq_strings[num_inq_strings++].left = strdup("");
    inq_strings[num_inq_strings++].left = strdup("Error message:");
*/
    
    error_msg_generated = FALSE;
    xgl_object_set(ctx, XGL_CTX_DEFERRAL_MODE, -1, NULL);

    if (error_msg_generated == FALSE) {
	inq_strings[num_inq_strings++].left = strdup("");
	inq_strings[num_inq_strings++].left = strdup("");
	inq_strings[num_inq_strings++].left = 
	    strdup("Warning: Error message file is not found!");
    }
    
    /*
     * Let the window system handle the events.
     */
    xv_main_loop (frame);

}


static void
my_error_func(type, num, msg, op_name, obj_name, operand)
Xgl_error_type	type;
int		num;
char		*msg, *op_name, *obj_name, *operand;
{
    error_msg_generated = TRUE;

    inq_strings[num_inq_strings++].left = strdup("");
    inq_strings[num_inq_strings++].left = strdup("");

    inq_strings[num_inq_strings++].left =
        strdup("Correct error handler called");

/*
    char	buf[80];

    if (num != expected_error) {
	fprintf(stderr, "Unexpected error number : %d\n", num);
	fprintf(stderr, "%s\n", msg);
	return;
    }
    
    sprintf(buf, "Error number %d: %d", num, num);
    
    if (!strcmp(msg, buf)) {
	return;
    }

    error_msg_generated = TRUE;
    inq_strings[num_inq_strings++].left = strdup("");
    inq_strings[num_inq_strings++].left = strdup("");

    inq_strings[num_inq_strings++].left = strdup(msg);
    if (op_name)
	inq_strings[num_inq_strings++].left = strdup(op_name);
    if (obj_name)
	inq_strings[num_inq_strings++].left = strdup(obj_name);
    if (operand)
	inq_strings[num_inq_strings++].left = strdup(operand);
*/
}


static int
build_inq_strings(strs, inq, bufs)
String_list	strs[];
Xgl_inquire 	*inq;
Xgl_sgn32   	bufs;
{
		char    str[80];
		char	*vers;
    register	int	str_num;
    register	int	first_one;
    
    str_num = 0;

    xgl_object_get(sys_st, XGL_SYS_ST_VERSION, &vers);
    
    sprintf(str, "Using XGL version \"%s\"", vers);
    strs[str_num++].left = strdup(str);
    
    sprintf(str, "");
    strs[str_num++].left = strdup(str);

    sprintf(str, "      xgl_inquire(), for visual of depth %d, returns:", inst_chk_depth);
    strs[str_num++].left = strdup(str);

    sprintf(str, "");
    strs[str_num++].left = strdup(str);
    
    strs[str_num].left = strdup("Device name:");
    sprintf(str, "%s", inq->name);
    strs[str_num++].right = strdup(str);

    strs[str_num].left = strdup("DGA available:");
    strs[str_num++].right = strdup((inq->dga_flag ? "Yes": "No"));
    
    strs[str_num].left = strdup("Size; Depth:");
    sprintf(str, "%d x %d; %d", inq->width, inq->height, inq->depth);
    strs[str_num++].right = strdup(str);
    
    strs[str_num].left = strdup("Number of buffers:");
    sprintf(str, "%d", bufs);    
    strs[str_num++].right = strdup(str);
    
    strs[str_num].left = strdup("HLHSR support:");
    sprintf(str, "%s", 
	    (inq->hlhsr == XGL_INQ_SOFTWARE ?
	     "Software Zbuffer" : "Hardware Zbuffer"));
    strs[str_num++].right = strdup(str);
    
    strs[str_num].left = strdup("Hardware Color Type:");
    sprintf(str, "");
    first_one = TRUE;
    if (inq->color_type.index) {
	first_one = FALSE;
	strcat(str, "INDEX");
    }
    if (inq->color_type.rgb) {
	if (!first_one)
	    strcat(str, ", ");
	first_one = FALSE;
	strcat(str, "RGB");
    }
    if (first_one)
	strcat(str, "None!?");
    strs[str_num++].right = strdup(str);
    
    strs[str_num].left = strdup("Accelerated point dimension:");
    sprintf(str, "");
    first_one = TRUE;
    if (inq->pt_type.pt_dim_2d) {
	first_one = FALSE;
	strcat(str, "2D");
    }
    if (inq->pt_type.pt_dim_3d) {
	if (!first_one)
	    strcat(str, ", ");
	first_one = FALSE;
	strcat(str, "3D");
    }
    if (first_one)
	strcat(str, "None");
    strs[str_num++].right = strdup(str);
    
    strs[str_num].left = strdup("Accelerated point data type:");
    sprintf(str, "");
    first_one = TRUE;
    if (inq->pt_type.pt_type_int) {
	first_one = FALSE;
	strcat(str, "int");
    }
    if (inq->pt_type.pt_type_float) {
	if (!first_one)
	    strcat(str, ", ");
	first_one = FALSE;
	strcat(str, "float");
    }
    if (inq->pt_type.pt_type_double) {
	if (!first_one)
	    strcat(str, ", ");
	first_one = FALSE;
	strcat(str, "double");
    }
    if (first_one)
	strcat(str, "None");
    strs[str_num++].right = strdup(str);
    
    return(str_num);
}

static void
resize_proc () 
{   
    if (ras)
	xgl_window_raster_resize(ras);
}


static void
draw_strings(num, strs)
int		num;
String_list	strs[];
{
		Xgl_pt_f2d	    text_pos;
		Xgl_bounds_f2d	    rect;
		Xgl_pt_f2d	    cat_pt;
		float		    y_size;
    register	int		    i;

    xgl_stroke_text_extent(ctx, "Test string", &rect, &cat_pt);
    y_size = (rect.ymax - rect.ymin) + 0.1;
    

    text_pos.y =  50.0;

    for (i = 0; i < num; i++) {
	if (strs[i].left) {
	    text_pos.x =  50.0;
	    xgl_stroke_text(ctx, strs[i].left,
                            (Xgl_pt_f3d*)&text_pos, NULL);
	}
	if (strs[i].right) {
	    text_pos.x =  500.0;
	    xgl_stroke_text(ctx, strs[i].right,
                            (Xgl_pt_f3d*)&text_pos, NULL);
	}
	text_pos.y += y_size;
    }
}
static void 
repaint_proc ()
{

    /* clear the display */
    xgl_context_new_frame (ctx);

    draw_strings(num_inq_strings, inq_strings);
	
}


                        
static Notify_value
quit_proc(frame, status)
Frame           frame;
Destroy_status  status;
{
    if (status == DESTROY_CHECKING)
        xgl_close(sys_st);
    
    return(notify_next_destroy_func(frame, status));
}
    
static
void
sigint_proc()
{   
    xgl_close(sys_st);
    
    exit(0);
}

/* -------------------------------------------------------------- 
 *
 * The following functions were borrowed from xglut (the unreleased
 * xgl utilities library.
 *
 * -------------------------------------------------------------- */

static void
dump_opts(progname)
char *progname;
{
    printf("%s options are as follows:\n", progname);
    printf("\t-color [RGB] [INDEX]\n");
    printf("\t-depth [24] [8]\n");
}


static void
inst_chk_argprocess(argc, argv)
int        argc;
char       **argv;
{
    int         i;
    Display     *display;
 
    display = XOpenDisplay(NULL);
    if (!display) {
        inst_chk_depth = 8;
        inst_chk_color_type = XGL_COLOR_INDEX;
    }
    else {
        /*
         * setup inst_chk_color_type, inst_chk_depth and inst_chk_visual_class
         * according to the "most accelerated" visual on the current display
         */
        xlib_get_best_visual(display);
    }
 
    /*
     * Now check out what the command line says.
     */
    i = 1;
    while (i < argc) {
        if (strcasecmp(argv[i], "-color") == 0 ||
            strcasecmp(argv[i], "-c") == 0) {
            if (strcasecmp(argv[i+1], "RGB") == 0)
                inst_chk_color_type = XGL_COLOR_RGB;
            else if (strcasecmp(argv[i+1], "INDEX") == 0)
                inst_chk_color_type = XGL_COLOR_INDEX;
            else
                dump_opts(argv[0]);
            i += 2;
        }
        else if (strcasecmp(argv[i], "-depth") == 0 ||
            strcasecmp(argv[i], "-d") == 0) {
            if (strcmp(argv[i+1], "24") == 0)
                inst_chk_depth = 24;
            else if (strcmp(argv[i+1], "8") == 0)
                inst_chk_depth = 8;
            else
                dump_opts(argv[0]);
            i += 2;
        }
        else {
            i++;
        }
    }
       
#ifdef XGL_DBG
    if (inst_chk_color_type == XGL_COLOR_INDEX && inst_chk_depth == 24) {
        printf("inst_chk_argprocess: can't set depth > 8 with INDEX color type\n");
	printf("inst_chk_argprocess: resetting depth to 8\n");
        inst_chk_depth = 8;
    }
#endif

 
    if (inst_chk_depth == 8)
        inst_chk_visual_class = PseudoColor;
    else
        inst_chk_visual_class = TrueColor;
 
    return;
}

/*
 * get the best visual for XGL accelerated colors
 * This should be called instead of inst_chk_argprocess if you
 * don't want your user to be able to select the color type
 * and visual of inst_chk.
 */
void
xlib_get_best_visual(display)
    Display	*display;
{
    Visual	*vis;

    vis = xlib_gettruecolorvisual(display, DefaultScreen(display), 24);
    if (vis == NULL) {
	vis = xlib_getdirectcolorvisual(display, DefaultScreen(display), 24);
	if (vis == NULL) {
            vis = xlib_getpseudocolorvisual(display, DefaultScreen(display), 8); 
	    if (vis == NULL) {
	        printf("can't get visual info\n");
	        exit(1);
	    }
	    else {
		inst_chk_depth = 8;
	        inst_chk_color_type = XGL_COLOR_INDEX;
	   	inst_chk_visual_class = PseudoColor;
	    }
	}
	else {
	    inst_chk_depth = 24;
	    inst_chk_color_type = XGL_COLOR_RGB;
	    inst_chk_visual_class = DirectColor;
	}
    }
    else {
	inst_chk_depth = 24;
	inst_chk_color_type = XGL_COLOR_RGB;
	inst_chk_visual_class = TrueColor;
    }
}

/*
 * get a PseudoColor visual
 */
Visual *
xlib_getpseudocolorvisual(display, screen, depth)
    Display	*display;
    int		screen;
    int		depth;
{
    XVisualInfo template;
    XVisualInfo *visuals, *v;
    Visual	*vis = NULL;
    int		nvisuals;
    int		i;

	  template.screen = screen;
	  template.depth = depth;

	  visuals = XGetVisualInfo(display, VisualScreenMask | VisualDepthMask,
			&template, &nvisuals);

	  for (v = visuals, i = 0; i < nvisuals; v++, i++)
		if (v->class == PseudoColor) {
			vis = v->visual;
			break;						
		}

	return(vis);
}

/*
 * get a TrueColor visual
 */
Visual *
xlib_gettruecolorvisual(display, screen, depth)
    Display	*display;
    int		screen;
    int		depth;
{
    XVisualInfo template;
    XVisualInfo *visuals, *v;
    Visual	*vis = NULL;
    int		nvisuals;
    int		i;

	  template.screen = screen;
	  template.depth = depth;

	  visuals = XGetVisualInfo(display, VisualScreenMask | VisualDepthMask,
			&template, &nvisuals);

	  for (v = visuals, i = 0; i < nvisuals; v++, i++)
		if (v->class == TrueColor) {
			vis = v->visual;
			break;						
		}

	return(vis);
}

/*
 * get a DirectColor visual
 */
Visual *
xlib_getdirectcolorvisual(display, screen, depth)
    Display	*display;
    int		screen;
    int		depth;
{
    XVisualInfo template;
    XVisualInfo *visuals, *v;
    Visual	*vis = NULL;
    int		nvisuals;
    int		i;

	  template.screen = screen;
	  template.depth = depth;

	  visuals = XGetVisualInfo(display, VisualScreenMask | VisualDepthMask,
			&template, &nvisuals);

	  for (v = visuals, i = 0; i < nvisuals; v++, i++)
		if (v->class == DirectColor) {
			vis = v->visual;
			break;						
		}

	return(vis);
}


