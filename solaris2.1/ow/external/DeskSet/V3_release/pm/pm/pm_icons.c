#ident "@(#)pm_icons.c	3.3 18 Jun 1991 SMI"

/*
 Copyright (c) 1990, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
 Use, duplication, or disclosure by the Government is subject to
 restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
 Technical Data and Computer Software clause at DFARS 52.227-7013 and
 in similar clauses in the FAR and NASA FAR Supplement.
*/

#include <stdio.h>
#include <xview/xview.h>

#include "pm_ui.h"

Server_image MessageImage, MessageMask;
Server_image ProcessImage, ProcessMask;
Server_image InvMessageImage;

enum WhichIcon {
    No_Icon, Message_Icon, InvMessage_Icon, Process_Icon
} CurrentIcon = No_Icon;

void
pm_InitIcons()
{
    static unsigned short MessageIconBits[] = {
#include "Message.icon"
    };

    static unsigned short InvMessageIconBits[] = {
#include "InvMessage.icon"
    };

    static unsigned short MessageMaskBits[] = {
#include "Message-Mask.icon"
    };

    static unsigned short ProcessIconBits[] = {
#include "Process.icon"
    };

    static unsigned short ProcessMaskBits[] = {
#include "Process-Mask.icon"
    };

    MessageImage = xv_create(XV_NULL, SERVER_IMAGE,
			    SERVER_IMAGE_BITS, MessageIconBits,
			    SERVER_IMAGE_DEPTH, 1,
			    XV_WIDTH, 64,
			    XV_HEIGHT, 64,
			    NULL);

    MessageMask = xv_create(XV_NULL, SERVER_IMAGE,
			    SERVER_IMAGE_BITS, MessageMaskBits,
			    SERVER_IMAGE_DEPTH, 1,
			    XV_WIDTH, 64,
			    XV_HEIGHT, 64,
			    NULL);
    InvMessageImage = xv_create(XV_NULL, SERVER_IMAGE,
			    SERVER_IMAGE_BITS, InvMessageIconBits,
			    SERVER_IMAGE_DEPTH, 1,
			    XV_WIDTH, 64,
			    XV_HEIGHT, 64,
			    NULL);


    ProcessImage = xv_create(XV_NULL, SERVER_IMAGE,
			    SERVER_IMAGE_BITS, ProcessIconBits,
			    SERVER_IMAGE_DEPTH, 1,
			    XV_WIDTH, 64,
			    XV_HEIGHT, 64,
			    NULL);

    ProcessMask = xv_create(XV_NULL, SERVER_IMAGE,
			    SERVER_IMAGE_BITS, ProcessMaskBits,
			    SERVER_IMAGE_DEPTH, 1,
			    XV_WIDTH, 64,
			    XV_HEIGHT, 64,
			    NULL);
    
}

void
useProcessIcon(frame)
    Frame frame;
{
    if (CurrentIcon != Process_Icon) {
	xv_set(xv_get(frame, FRAME_ICON),
	       ICON_IMAGE, ProcessImage,
	       ICON_MASK_IMAGE, ProcessMask,
	       NULL);
	CurrentIcon = Process_Icon;
    }
}

void
useMessageIcon(frame)
    Frame frame;
{
    if (CurrentIcon != Message_Icon) {
	xv_set(xv_get(frame, FRAME_ICON),
	       ICON_IMAGE, MessageImage,
	       ICON_MASK_IMAGE, MessageMask,
	       NULL);
	CurrentIcon = Message_Icon;
    }
}

void
useInvMessageIcon(frame)
    Frame frame;
{
    if (CurrentIcon != InvMessage_Icon) {
	xv_set(xv_get(frame, FRAME_ICON),
	       ICON_IMAGE, InvMessageImage,
	       ICON_MASK_IMAGE, MessageMask,
	       NULL);
	CurrentIcon = InvMessage_Icon;
    }
}

