/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

#ifndef _YYLEX_H
#define _YYLEX_H

#pragma ident "@(#)yylex.h	1.2 92/06/28	SMI"

extern void	error(struct node *enode, const char *msg);
extern void	yyerror(const char *msg);
extern int	yylex(void);

#endif /* _YYLEX_H */
