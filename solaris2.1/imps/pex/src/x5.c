/* This file contains the two functions XESetPrintErrorValues
   and XESetWireToError which are X11R5 specific functions

   This file can be removed when openwin supports X11R5
*/

#include <X11/Xlibint.h>
#include <X11/Xos.h>
#include <stdio.h>

extern Bool _XUnknownWireEvent();
extern Bool _XDefaultWireError();

static _XExtension *XLookupExtension (dpy, extension)
        register Display *dpy;  /* display */
        register int extension; /* extension number */
{
        register _XExtension *ext = dpy->ext_procs;
        while (ext != NULL) {
                if (ext->codes.extension == extension) return (ext);
                ext = ext->next;
        }
        return (NULL);
}


void (*XESetPrintErrorValues(dpy, extension, proc))()
        Display *dpy;           /* display */
        int extension;          /* extension number */
        void (*proc)();         /* routine to call to print */
{
        register _XExtension *e;        /* for lookup of extension */
        register void (*oldproc)();

        if ((e = XLookupExtension (dpy, extension)) == NULL) 
	    return (NULL);
        LockDisplay(dpy);

/*	error_values is R5 specific attribute 
 */
/*
        oldproc = e->error_values;
        e->error_values = proc;
*/
        UnlockDisplay(dpy);
/*
        return (oldproc);
*/
	return (NULL);
}

Bool (*XESetWireToError(dpy, error_number, proc))()
        Display *dpy;           /* display */
        Bool (*proc)();         /* routine to call when converting error */
        int error_number;       /* error routine to replace */
{
#if 0
	/* error_vec in display is R5 specific, so we will not
	   be able to support this function in R4. So the OC
	   errors will not display the number of OC processed
	 */
        register Bool (*oldproc)();
        if (proc == NULL) proc = _XDefaultWireError;
        LockDisplay (dpy);
        if (!dpy->error_vec) {
            int i;
            dpy->error_vec = (Bool (**)())Xmalloc(256 * sizeof(oldproc));
            for (i = 1; i < 256; i++)
                dpy->error_vec[i] = _XDefaultWireError;
        }
        if (dpy->error_vec) {
            oldproc = dpy->error_vec[error_number];
            dpy->error_vec[error_number] = proc;
        }     
        UnlockDisplay (dpy);
        return (oldproc);
#endif
}


