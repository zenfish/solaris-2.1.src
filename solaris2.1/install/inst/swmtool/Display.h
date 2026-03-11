#ident  "@(#)Display.h 1.1 92/06/23"

#include <X11/X.h>
#include <xview/svrimage.h>

#define	MAXNUMROW	10
#define	MAXNUMCOLUMN	20

/* One structure of this type is kept for each application */
struct app_info {
        char		*name;		/* pointer to module's name */
        int		width;		/* width of name in pixels */
        Server_image	simage;		/* server image for module's icon */
        Drawable	xid_simage;	/* drawable for icon */
	Module		*info;		/* pointer to module info */
	int		repaint;	/* repaint flag */
};
typedef struct app_info APP_INFO;

APP_INFO	Level_array[MAXNUMCOLUMN];	/* XXX */
