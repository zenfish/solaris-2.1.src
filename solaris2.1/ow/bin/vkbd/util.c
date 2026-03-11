#include <stdio.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <xview/xview.h>



/*
 * store a string of characters which represent the soft function labels on
 * the property "_OL_LABEL_HOLDER" in the specified window
 * 
 * Private Routine to XView
 */



void
store_sfk_labels(dpy, xvwin, string)
    Display        *dpy;
    Xv_opaque       xvwin;
    char           *string;

{


    XTextProperty  *text_prop;
    Atom            label_prop = XInternAtom(dpy, "_OL_LABEL_HOLDER", False);
    Window          sfk_win;
    Window          get_soft_key_win();
    Window          xwin = (Window) xv_get(xvwin, XV_XID);




    text_prop = (XTextProperty *) malloc(sizeof(XTextProperty));

    text_prop->value = (unsigned char *) string;
    text_prop->encoding = XA_STRING;
    text_prop->format = 8;
    text_prop->nitems = strlen(string);

    XSetTextProperty(dpy, xwin, text_prop, label_prop);
    XFree(text_prop);

    /*
     * Send a _OL_SOFTKEY_LABELS message , asking the soft key to update it
     * labels
     */

    sfk_win = get_soft_key_win(dpy);

    if (sfk_win != None)
	xv_send_message(xvwin, sfk_win, "_OL_SOFTKEY_LABELS", 32, &xwin, 4);

    return;

}


/*
 * Get the string of chars (soft key labels) stored off the propert
 * "OL_LABEL_HOLDER" from the specified window. Return "None" , if it is not
 * available
 */


char     *
get_fn_key_labels(dpy, xwin)
    Display        *dpy;
    XID             xwin;


{

    XTextProperty   text_prop;
    Atom            label_prop = XInternAtom(dpy, "_OL_LABEL_HOLDER", False);



    if (XGetTextProperty(dpy, xwin, &text_prop, label_prop))
	return ((char *) text_prop.value);
    else
	return NULL;

}



/*
 * Get the Soft Key Labels win through the selection mecahanism the Soft key
 * window owns the selction "_OL_SOFT_KEYS_PROCESS" By querying the owner of
 * this selection , we get hold of the soft key window
 */


Window
get_soft_key_win(dpy)
    Display        *dpy;

{

    Window          seln_owner;
    Atom            sfk_process_atom = XInternAtom(dpy, "_OL_SOFT_KEYS_PROCESS", False);


    seln_owner = XGetSelectionOwner(dpy, sfk_process_atom);

    return (seln_owner);

}
