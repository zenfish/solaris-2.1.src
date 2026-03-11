/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.
 */

#ifndef	_admsec_errmsg_h
#define	_admsec_errmsg_h

#pragma ident	"@(#)admsec_errmsg.h	1.5	92/01/30 SMI"

/*
 * FILE:  admsec_errmsg.h
 *
 *	Admin Framework security information command line interface
 *	message format text string array.
 */

/*
 * -----------------------------------------------------------------------
 * ADMSEC MESSAGE FORMAT TEXT STRINGS
 * -----------------------------------------------------------------------
 */

	static
	char *admsec_errmsgs[] = {
	/*  0 */
	"admsec successful",
	/*  1 */
	"Usage:	admsec	set	 <target>  <source>\n"
	"		setacl	 <target>  <ACL info>\n"
	"		setauth  <target>  <auth info>\n"
	"		setid	 <target>  <identity info>\n"
	"		editacl	 <target>  <edit_opt> <ACL info>\n"
	"		list	 <target>\n"
	"		listacl	 <target>\n"
	"		listauth <target>\n"
	"		listid	 <target>",
	/*  2 */
	"Usage:	admsec	set {-file <filename>			}\n"
	"		    {<class_method>  -use <class_method>}\n\n"
	"class_method:	-class <class> [-version <vers>] [{-method <method>}]\n"
	"						 [{-default	    }]",
	/*  3 */
	"Usage:	admsec	setacl  <class_method>	{-on } <ACL_entry> ...\n"
	"					{-off}\n\n"
	"class_method:	-class <class> [-version <vers>] [{-method <method>}]\n"
	"						 [{-default	    }]",
	/*  4 */
	"Usage:	admsec	setauth	<class_method>	<type> [<flavor> ...]\n\n"
	"class_method:	-class <class> [-version <vers>] [{-method <method>}]\n"
	"						 [{-default	    }]",
	/*  5 */
	"Usage:	admsec	setid   <class_method>	{<user> <group> }\n"
	"					{-sid	{client}}\n"
	"						{agent }}\n\n"
	"class_method:	-class <class> [-version <vers>] [{-method <method>}]\n"
	"						 [{-default	    }]",
	/*  6 */
	"Usage:	admsec	editacl	<class_method>	{-a <ACL_entry> ...}\n"
	"					{-m <ACL_entry> ...}\n"
	"					{-r <ACL_entry> ...}\n"
	"					{-x		   }\n"
	"					{-on		   }\n"
	"					{-off		   }\n\n"
	"class_method:	-class <class> [-version <vers>] [{-method <method>}]\n"
	"						 [{-default	    }]",
	/*  7 */
	"Usage:	admsec	%s	<class_method>\n\n"
	"class_method:	-class <class> [-version <vers>] [{-method <method>}]\n"
	"						 [{-default	    }]",
	/*  8 */
	"ADMSEC_ERR_8",
	/*  9 */
	"ADMSEC_ERR_9",
	/* 10 */
	"Internal error condition %d",
	/* 11 */
	"Invalid syntax for target specification",
	/* 12 */
	"Invalid syntax for source specification",
	/* 13 */
	"Invalid syntax, additional arguments starting at %s",
	/* 14 */
	"Invalid command option syntax",
	/* 15 */
	"Invalid set identity syntax",
	/* 16 */
	"Invalid command; command: %s",
	/* 17 */
	"Invalid ACL flag option; option: %s",
	/* 18 */
	"ACL entry arguments cause internal buffer overflow; at entry: %s",
	/* 19 */
	"Authentication entry argument causes internal buffer overflow; "
	"entry: %s",
	/* 20 */
	"Invalid set identity option; option: %s",
	/* 21 */
	"Set identity entry argument causes internal buffer overflow; "
	"entry: %s",
	/* 22 */
	"Invalid edit command option; option: %s",
	/* 23 */
	"Missing ACL entry arguments",
	/* 24 */
	"Missing authentication entry arguments",
	/* 25 */
	"Missing set identity entry arguments",
	/* 26 */
	"Invalid handle to security information entry",
	/* 27 */
	"Error %d opening source file %s",
	/* 28 */
	"Error %s reading source file while processing %s information",
	/* 29 */
	"Error %s reading source file while trying to find %s information",
	/* 30 */
	"Unable to find Admin Object identification line in source file",
	/* 31 */
	"Invalid or missing %s field in Admin Object identification line",
	/* 32 */
	"Invalid authentication type entry in source file: %s",
	/* 33 */
	"Invalid authentication flavor entry in source file: %s",
	/* 34 */
	"Invalid set identity user entry in source file: %s",
	/* 35 */
	"Invalid set identity group entry in source file: %s",
	/* 36 */
	"" };

#endif /* !_admsec_errmsg_h */
