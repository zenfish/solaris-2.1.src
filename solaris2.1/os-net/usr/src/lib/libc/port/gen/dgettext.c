/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF Sun Microsystems	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)dgettext.c	1.2	92/07/14 SMI"	/* SVr4.0 1.9	*/

char
*dgettext(domainname, msgid)
char	*domainname;
char	*msgid;
{
	char    *gettext();
	char	*msg;
	char	domain_name[255];

	(void) strcpy(&domain_name, textdomain(""));
	(void) textdomain(domainname);
	msg = gettext(msgid);
	(void) textdomain(&domain_name);
	return(msg);
}
