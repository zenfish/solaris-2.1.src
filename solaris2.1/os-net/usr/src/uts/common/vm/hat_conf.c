
#ident	"@(#)hat_conf.c	1.7	92/07/14 SMI"

#include <sys/param.h>
#include <sys/t_lock.h>
#include <sys/systm.h>
#include <vm/hat.h>

#if defined(sun4) || defined(sun4c) || defined(sun4e)
extern struct hatops sunm_hatops;
#endif

#ifdef SRMMU
extern struct hatops srmmu_hatops;
#endif

#if 0
extern struct hatops iommu_hatops;
extern struct hatops dlx_hatops;
#endif

struct hatsw hattab[] = {
#if defined(sun4) || defined(sun4c) || defined(sun4e)
	"sunm", &sunm_hatops,
#endif

#ifdef SRMMU
	"srmmu", &srmmu_hatops,
#endif

#if 0
	"iommu", &iommu_hatops,
	"dlx", &dlx_hatops,
#endif

	0, 0,
	0, 0,
	0, 0
};

#define	NHATTAB	(sizeof (hattab) / sizeof (struct hatsw))

/*
 * hat_getops - for a hat identified by the given name string,
 *	return a hat ops vector if one exists, else return (NULL);
 */
struct hatops *
hat_getops(namestr)
	char *namestr;
{
	int i;

	for (i = 0; i < NHATTAB; i++) {
		if (hattab[i].hsw_name == NULL)
			break;
		if (strcmp(namestr, hattab[i].hsw_name) == 0)
			return (hattab[i].hsw_ops);
	}

	return (NULL);
}
