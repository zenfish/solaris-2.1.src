/* @(#)submission.h       2.3 - 92/01/12 */

/* defines externally visible objects to mail system */

/* folder.h, msg.h and attach.h must be included */

#ifndef	__submission_h__
#define	__submission_h__

struct __submission_methods {
	struct submission *(*sub_create)( /* char *errf */ );
	int (*sub_set)(
		/* struct submission *, Sub_attr attr, caddr_t arg1, arg2 */ );

	int (*sub_done)( /* struct submission *, struct msg * */ );
	void (*sub_destroy)( /* struct submission * */ );
};

extern struct __submission_methods submission_methods;

typedef enum {
	SUB_RECORD	=	0,	/* char * record_file	*/
	SUB_TMPFILE	=	1,	/* char * tmp_file	*/
	SUB_WAIT	=	2,	/* bool			*/
	SUB_DEADLETTER	=	3,	/* char * dead_letter	*/
#ifdef PEM
	SUB_PEM_NONE	=	4,	/* no PEM */
	SUB_PEM_INT	=	5,	/* PEM with integrity */
	SUB_PEM_CONF	=	6,	/* PEM with confidentiality */
	SUB_PEM_PRIV	=	7,	/* PEM with privacy */
#endif PEM
} Sub_attr;

struct link_obj {
	caddr_t		l_value;
	struct link_obj *l_next;
};

struct submission {
	char	*sub_tmpfile;		/* temporary file for submission */
	char	*sub_errfile;		/* error file for submission */
	char	*sub_deadletter;	/* dead letter for submission */
	struct link_obj	*sub_to;	/* to: */
	struct link_obj	*sub_cc;	/* cc: */
	struct link_obj	*sub_bcc;	/* bcc: */
	struct link_obj	*sub_rec;	/* +file, /path */
	struct link_obj	*sub_prog;	/* | program */
	int	sub_wait;		/* wait for completion */
#ifdef PEM
	int	sub_pem_flags;		/* flags for PEM */
#endif PEM
};


#endif	!__submission_h__
