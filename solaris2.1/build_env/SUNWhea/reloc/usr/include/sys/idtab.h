#ifndef _SYS_IDTAB_H
#define	_SYS_IDTAB_H

#pragma ident	"@(#)idtab.h	1.10"

#ifdef	__cplusplus
extern "C" {
#endif

/*
 *
 *    defines for uid/gid translation.
 *
 */
#define	MAXSNAME	20
#define	CFREE		0
#define	CINUSE		1
#define	CINTER		2
#define	GLOBAL_CH	'.'	/* name of the "global" table	*/
#define	UID_DEV		0	/* minor device number for uid device	*/
#define	GID_DEV		1	/* minor device number for gid device	*/
#define	UID_MAP		UID_DEV
#define	GID_MAP		GID_DEV

struct idtab	{
	uid_t		i_rem;
	uid_t		i_loc;
};
#define	i_defval i_rem
#define	i_tblsiz i_loc

struct idhead {
	uid_t		i_default;
	uid_t		i_size;
	unsigned long	i_cend;
	unsigned long	i_next;
	unsigned long	i_tries;
	unsigned long	i_hits;
};
#define	HEADSIZE \
	((sizeof (struct idhead) + sizeof (struct idtab) -1) / \
	sizeof (struct idtab))

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_IDTAB_H */
