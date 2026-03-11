/*static  char sccsid[] = "@(#)datefield.h 1.2 91/06/27 Copyr 1991 Sun Microsystems, Inc.";
 *      datefield.h
 */
extern void create_datefield();
extern void set_date_on_panel();
extern void set_date_labels();
extern char* get_date_str();

/* used by mbeditor and editor */
typedef struct {
        Panel_item      label_1;
        Panel_item      label_2;
        Panel_item      label_3;
        Panel_item      separator_1;
        Panel_item      separator_2;
} DateField;
