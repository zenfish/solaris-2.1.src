/*
 *	"@(#)brd_dscp.h 1.3 5/28/92 Copyright 1984 Sun Micro";
 */

typedef	int		(*FUNC)() ;

#define		NULL 		0


#define		GO_ON		0
#define		NL		1
#define		QUIT_IF_FAIL	2
#define		QUIT_IF_SUCED	3
#define		END		4

typedef struct {
	FUNC		qualify ;
	unsigned	mask ;
	char 		*header ;
	char		**meaning ;
	int		bad_val ;
	int		go_on ;
} BIT_DESCRIPTION ;
