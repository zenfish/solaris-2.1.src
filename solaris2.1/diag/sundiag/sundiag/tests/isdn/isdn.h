#ident   "@(#)isdn.h 1.15 92/10/15 SMI"

/*
 * Copyright (C) 1992 by Sun Microsystems, Inc.
 */



/*
 * sundiag exit code
 */
#define	BYE	1


#define	MAX_READERS	6
#define	MAX_WRITERS	6
#define	MAX_DEVICES	8
#define	MAX_CHANNELS	6
#define	MAX_MANAGERS	2
#define	MAX_MESSAGE	200

#define	BIT_8		256


/*
 * first dimension offsets into the event[][] array
 */
#define	TE	0
#define	NT	1


/*
 * second dimension offsets into the event[][] array
 * !!! THIS IS DEPENDENT UPON isdn_message_type_t defined in isdnio.h !!!
 */
#define	MAX_EVENTS	12


/*
 * reader states
 */
typedef	enum {
 	NOT_USED = 0,
 	IDLE,
 	RUNNING,
 	PASSED,
 	FAILED
}reader_state_t;


/*
 * indexes into file descriptor array
 * MUST BE COMPATIBLE WITH "*dn[]" in globals.c
 */
enum {
        TE_D,
        NT_D,
        TE_B1,
        NT_B1,
        TE_B2,
        NT_B2,
        TE_MGT,
        NT_MGT
};
 
 
/*
 * global information 
 */
typedef struct	{
	isdn_mode_t	data_mode;
	int	packet_size;
	int	packet_count;
} global_info_t;


/*
 * reader information
 */
typedef struct	{
	reader_state_t	state;
	int		packets_read;
	char		error_msg[MAX_MESSAGE];
} reader_info_t;


/*
 * random number shifter
 */
typedef union  {
        struct {
                unsigned int
                        :23,
                        eight:1,
                        :4,
                        three:1,
                        :3;
        }bit;
        unsigned int    word32;
}shifter_t;
