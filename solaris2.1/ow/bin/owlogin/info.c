#ident "@(#)info.c	1.6 91/04/19 OWLOGIN SMI"


#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/font.h>
#include "misc.h"

#include <fcntl.h>
#include <string.h>


void ClearMessage();
void setfocus();
void login_activate();

static Xv_opaque donebutton;

void
info_activate()
{
    Xv_opaque panel;

    xv_set(GR.infoframe, XV_SHOW, True, NULL);
    panel = xv_get(donebutton, XV_OWNER);
    setfocus(panel);
    xv_set(panel, PANEL_CARET_ITEM, donebutton, NULL);
    return;
}


static void
infodone_callback()
{
    login_activate();
    xv_set(GR.infoframe, XV_SHOW, False, NULL);
    return;
}


#define BORDER 20
#define VERTGAP 5
#define HORZGAP 10

static void
AddMessage(panel, key, value, yp, index, ret_val)
    Panel panel;
    char *key;
    char *value;
    int *yp;
    int index;
    Xv_opaque ret_val[];
{
    Xv_opaque one, two;

    one = xv_create(panel, PANEL_MESSAGE,
	PANEL_LABEL_STRING, key,
	PANEL_LABEL_BOLD, TRUE,
	XV_X, 0,
	XV_Y, *yp,
	NULL);

    two = xv_create(panel, PANEL_MESSAGE,
	PANEL_LABEL_STRING, value,
	NULL);

    (*yp) += MAX(xv_get(one, XV_HEIGHT), xv_get(two, XV_HEIGHT)) + VERTGAP;
    ret_val[index] = one;
    ret_val[index+1] = two;
    return;
}


static void
BuildInfoPanel(panel)
    Panel panel;
{
    char buf[BUFSIZ];
    int current_y;
    Xv_opaque messages[100], motdmessage;
    int messagecount;
    Xv_opaque panetitle, consoletitle, motdtitle;
    int i, width, maxwidth, maxlabelwidth;
    int slen, line_start;


    /*
     * Window title
     */
    current_y = 0;
    panetitle = xv_create(panel, PANEL_MESSAGE,
	PANEL_LABEL_STRING, GR.InfoTitle,
	PANEL_LABEL_FONT, GR.bigfont,
	XV_X, 0,
	XV_Y, current_y,
	NULL);
    width = xv_get(panetitle, XV_WIDTH);
    maxwidth = width;

    /*
     * workstation information messages
     */
    messagecount = 0;
    current_y += xv_get(panetitle, XV_HEIGHT) + VERTGAP;
    AddMessage(panel, GR.WSName, GR.hostname,
	&current_y, messagecount, messages);
    messagecount += 2;
    AddMessage(panel, GR.WSType, GR.workstationtype,
	&current_y, messagecount, messages);
    messagecount += 2;
    AddMessage(panel, GR.NetDomain, GR.domainname,
	&current_y, messagecount, messages);
    messagecount += 2;
    AddMessage(panel, GR.InetAddr, GR.inetaddr,
	&current_y, messagecount, messages);
    messagecount += 2;
    sprintf(buf, "%x", GR.hostid);
    AddMessage(panel, GR.HostID, buf,
	&current_y, messagecount, messages);
    messagecount += 2;
    AddMessage(panel, GR.OpSysName, GR.osrelease,
	&current_y, messagecount, messages);
    messagecount += 2;
    AddMessage(panel, GR.WinSysName, GR.windowsystem,
	&current_y, messagecount, messages);
    messagecount += 2;

    maxlabelwidth = 0;
    for (i = 0; i < messagecount; i += 2) {
	maxlabelwidth = MAX(maxlabelwidth, xv_get(messages[i], XV_WIDTH));
    }

    for (i = 0; i < messagecount; i += 2) {
	width = xv_get(messages[i], XV_WIDTH);
	xv_set(messages[i],
	    XV_X, maxlabelwidth - width + 2*BORDER,
	    NULL);
	width = xv_get(messages[i+1], XV_WIDTH);
	xv_set(messages[i+1],
	    XV_X, maxlabelwidth + 2*BORDER + HORZGAP,
	    NULL);
	maxwidth = MAX(maxwidth, maxlabelwidth + width + 2*BORDER + HORZGAP);
    }

    /*
     * motd
     */
    current_y += BORDER;
    motdtitle = xv_create(panel, PANEL_MESSAGE,
	PANEL_LABEL_STRING, GR.MotdMsg,
	PANEL_LABEL_FONT, GR.bigfont,
	XV_X, 0,
	XV_Y, current_y,
	NULL);
    width = xv_get(motdtitle, XV_WIDTH);
    maxwidth = MAX(width, maxwidth);

    current_y += xv_get(motdtitle, XV_HEIGHT) + VERTGAP;
    slen = strlen(GR.motd);
    line_start = 0;
    for (i = 0; i < slen; i++) {
	buf[i] = GR.motd[i];
	if (buf[i] == '\n') {
	    buf[i] = '\0';
	    motdmessage = xv_create(panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, &buf[line_start],
		XV_X, 2 * BORDER,
		XV_Y, current_y,
		NULL);
	    width = xv_get(motdmessage, XV_WIDTH) + 2 * BORDER;
	    maxwidth = MAX(width, maxwidth);
	    current_y += xv_get(motdmessage, XV_HEIGHT);
	    line_start = i + 1;
	}
    }

    /*
     * Console messages title
     */
    current_y += BORDER;
    consoletitle = xv_create(panel, PANEL_MESSAGE,
	PANEL_LABEL_STRING, GR.ConsoleMsg,
	PANEL_LABEL_FONT, GR.bigfont,
	XV_X, 0,
	XV_Y, current_y,
	NULL);
    width = xv_get(consoletitle, XV_WIDTH);
    maxwidth = MAX(width, maxwidth);
    current_y += xv_get(consoletitle, XV_HEIGHT);

    xv_set(panel,
	XV_WIDTH, maxwidth,
	XV_HEIGHT, current_y,
	NULL);
    return;
}


static void
BuildDonePanel(panel)
    Panel panel;
{
    donebutton = xv_create(panel, PANEL_BUTTON,
	PANEL_LABEL_STRING, GR.InfoDone,
	PANEL_NOTIFY_PROC, infodone_callback,
	XV_FOCUS_RANK, XV_FOCUS_PRIMARY,
	NULL);
    window_fit(panel);
    return;
}


void
InitWorkstationInfo(frame)
    Frame frame;
{
    Panel infopanel, donepanel;
    Textsw textsw;
    int width, current_y;
    int maxwidth;
    int fd;
    char *mktemp();

    GR.consolelogfile = mktemp("/tmp/consoleXXXXXX");
    fd = open(GR.consolelogfile, O_CREAT | O_TRUNC | O_RDWR, 0600);
    close(fd);

    current_y = BORDER;
    maxwidth = 0;

    /*
     * workstation information panel
     */
    infopanel = xv_create(frame, PANEL,
	XV_X, BORDER,
	XV_Y, current_y,
	NULL);
    BuildInfoPanel(infopanel);
    current_y += xv_get(infopanel, XV_HEIGHT);
    maxwidth = MAX(maxwidth, xv_get(infopanel, XV_WIDTH));

    /*
     * console messages textsw
     */
    textsw = xv_create(frame, TEXTSW,
	TEXTSW_DISABLE_CD, TRUE,
	TEXTSW_DISABLE_LOAD, TRUE,
	TEXTSW_AGAIN_RECORDING, FALSE,
	TEXTSW_BROWSING, TRUE,
	TEXTSW_READ_ONLY, TRUE,
	TEXTSW_WRAPAROUND_SIZE, 0,
	TEXTSW_HISTORY_LIMIT, 0,
	TEXTSW_MEMORY_MAXIMUM, GR.ConsoleLogSize,
	TEXTSW_FILE, GR.consolelogfile,
	XV_X, BORDER,
	XV_Y, current_y,
	WIN_COLUMNS, 80,
	WIN_ROWS, 10,
	NULL);
    GR.console_log = textsw;
    InitConsole();
    current_y += xv_get(textsw, XV_HEIGHT) + (2 * VERTGAP);
    maxwidth = MAX(maxwidth, xv_get(textsw, XV_WIDTH));

    donepanel = xv_create(frame, PANEL,
	XV_FOCUS_RANK, XV_FOCUS_PRIMARY,
	NULL);
    BuildDonePanel(donepanel);
    width = xv_get(donepanel, XV_WIDTH);
    maxwidth = MAX(maxwidth, width);
    xv_set(donepanel,
	XV_X, BORDER + ((maxwidth - width) / 2),
	XV_Y, current_y,
	NULL);
    current_y += xv_get(donepanel, XV_HEIGHT) + BORDER;

    xv_set(frame,
	XV_WIDTH, maxwidth + 2 * BORDER,
	XV_HEIGHT, current_y,
	NULL);
    return;
}
