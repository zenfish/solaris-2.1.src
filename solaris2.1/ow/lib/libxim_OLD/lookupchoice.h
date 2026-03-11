/*
 *
 *
 *
 */
#include	<X11/Xresource.h>

#define		LUC_KEY			777
#define		XIM_UNKNOW_KEYSYM	0x77777777
#define		XIM_UNDETERMINED	0x77777776

#define		LUC_KEY_NUM		1
#define		LUC_KEY_UPPER		2
#define		LUC_KEY_LOWER		3
#define		LUC_KEY_RETURN		4
#define		LUC_KEY_SPACE		5
#define 	LUC_KEY_ARROW		6

#define		LUC_MAX_LABEL_LEN	4

#define LUC_UDATA_INFO(udata)   ((LucInfo *)(*(Xv_opaque *)udata))

/*** !!!!!!!! for test   ***/
#define	XimNFocusWindow		1


typedef	enum {
	LUC_ALPHABETIC,
	LUC_NUMERIC,
}  LcKeyKind;

typedef	enum {
	LUC_1_DIMENSIONAL,
	LUC_2_DIMENSIONAL,
	LUC_HORIZONTAL,
	LUC_VERTICAL,
}  LcDispForm;

/*** !!!!!!!!!!  for test ****
typedef	struct _InputContext {
	Window		win;
	Xv_Window	xv_win;
	XrmDatabase	db;
}  InputContext;
*/

typedef	struct	{
	/*   eliminated after talking with Nelson
	IMString	*label;
	*/
	IMString	*value;
}  ChoiceObject;

typedef	struct {
	ChoiceObject	*choices;
	int		max_len;
	int		n_choices;
	int		choice_per_window;
}  XIMChoices;

