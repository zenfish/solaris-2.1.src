#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_string.c 1.6 90/11/30";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 *	txt_string.c	-- misc support routines needed for strings.
 *
 *	this is actually the file that is used as the glue to the str()
 *	library calls out there. This is used because there will be a
 *	time when I18N needs to do 16bit or wider strings. Am splitting
 *	now in preparation for that time.
 *
 *	Jim Becker	Sept 20, 1990
 */

extern	void	strcpy(),  strncpy(), strcat(), bzero(), strncat();
extern	char	*strchr();
extern	int	strncmp(), strcmp(),  strlen();


/*
 *	for the native world, we are just using the native routines 
 */
extern	int
txt_strlen( str )
char	*str;
{
	return strlen( str );
}

extern	void
txt_strcat( stra, strb )
char	*stra;
char	*strb;
{
	strcat( stra, strb );
}

extern	void
txt_strcpy( stra, strb )
char	*stra;
char	*strb;
{
	strcpy( stra, strb );
}

extern	void
txt_strncpy( stra, strb, len )
char	*stra;
char	*strb;
int	len;
{
	strncpy( stra, strb, len );
}

extern	int
txt_strcmp( stra, strb )
char	*stra;
char	*strb;
{
	return (strcmp( stra, strb ));
}

extern	int
txt_strncmp( stra, strb, len )
char	*stra;
char	*strb;
int	len;
{
	return (strncmp( stra, strb, len ));
}

extern	void
txt_bzero( buf, buf_size )
char		*buf;
int		buf_size;
{
	bzero( buf, buf_size );
}


extern	char*
txt_strchr( str, c )
char		*str;
int		c;
{
	return (strchr( str, c));
}
