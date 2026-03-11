/*static  char sccsid[] = "@(#)find.h 1.5 91/07/15 Copyr 1991 Sun Microsystems, Inc.";
	find.h
*/

typedef struct {
	Frame          	frame;
        Panel		panel;
        Panel_item	months;
        Panel_item	ff_button;
        Panel_item	apptstr;
	int 		no_months;
}Find;

extern caddr_t make_find();
