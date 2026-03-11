/*
 * Copyright (c) 1991 Sun Microsystems, Inc.
 */

#ident	"@(#)obp_print.c	1.6	92/09/26 SMI"

#include <sys/types.h>
#include <sys/kmem.h>
#include <sys/promif.h>

extern char psname[];
extern char psreg[];
extern char psdevtype[];
extern char psranges[];
extern char psrange[];
extern char psdevid[];
extern char psint[];

char psint[] = "intr";

typedef struct regspec dev_reg_t;
typedef struct rangespec rangespec_t;

#if	0
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/ddi_impl.h>

typedef struct ddi_regspec dev_reg_t;
typedef struct ddi_regspec rangespec_t;

#define	rng_bustype	regspec_bustype
#define	rng_offset	regspec_addr
#define	rng_size	regspec_size
#endif	/* 0 */

static void
print_byname(int node_id, char *this)
{
	u_int prop_len = prom_getproplen(node_id, this);
	caddr_t prop_val = (caddr_t) kmem_zalloc(prop_len, KM_SLEEP);

	if (prop_val == 0) {
		printf("print_byname: kmem_zalloc failed\n");
		return;
	}

	(void) prom_getprop(node_id, this, prop_val);

	if (strcmp(this, psname) == 0) {
		return;
	} else if (strcmp(this, psreg) == 0) {
		return;
	} else if (strcmp(this, psdevtype) == 0) {
		char *devtype = (char *)prop_val;
		printf("\t<%s> value: <%s>\n",
			psdevtype, devtype);
		return;
	} else if (strcmp(this, psrange) == 0) {
		int nrange = prop_len / sizeof (rangespec_t);
		rangespec_t *ranges = (rangespec_t *)prop_val;
		int i;

		printf("\t<%s> nrange(%d)\n", psrange, nrange);
		for (i = 0; i < nrange; i++) {
			printf("\t\tchild=0x%x, 0x%08x",
				ranges[i].rng_cbustype,
				ranges[i].rng_coffset);
			printf(" parent=0x%x, 0x%08x",
				ranges[i].rng_bustype,
				ranges[i].rng_offset);
			printf(" size=0x%08x\n",
				ranges[i].rng_size);
		}
		return;
	} else if (strcmp(this, psint) == 0) {
		int nintr = prop_len / sizeof (int);
		int *intr = (int *)prop_val;
		int i;

		printf("\t<%s> value: <", psint);
		for (i = 0; i < nintr; i++) {
			printf(" %d", intr[i]);
		}
		printf(" >\n");
		return;
	} else if (strcmp(this, psdevid) == 0) {
		int *device_id = (int *)prop_val;
		printf("\t<%s> value: 0x%02x\n",
			psdevid, *device_id);
		return;
	}

	printf("\t<%s>", this);

	switch (prop_len) {
		case 0: {
			printf(" bool[true]\n");
			break;
		}
		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
		case 7:
		case 8: {
			char *value = (char *)prop_val;
			int i;

			printf(" size(%d) 0x", prop_len);
			for (i = 0; (i < prop_len); i++) {
				u_char byte = value[i];
				printf("%02x", byte);
			}
			printf("\n");
			break;
		}
		default: {
			int i;

			printf(" size(%d)\n\t<", prop_len);
			for (i = 0; (i < prop_len); i++) {
				u_char value = prop_val[i];
				if ((i != 0) && ((i & 0x7) == 0)) {
					printf(" >\n\t<");
				}
				printf(" %02x", value);
			}
			printf(" >\n");
			break;
		}
	}
}

static caddr_t
getlongprop(int id, char *name)
{
	u_int size = prom_getproplen(id, name);
	caddr_t value;

	if (size <= 0) {
		return (0);
	}

	value = (caddr_t) kmem_zalloc(size, KM_SLEEP);
	(void) prom_getprop(id, name, value);
	return (value);
}

static void
print_props(int nodeid)
{
	char *ident = "(anon)";
	dev_reg_t *addr = 0;
	caddr_t p = prom_nextprop(nodeid, 0);
	char *names[100];
	int last_prop = 0;
	int i;
	char *this;

	while (p != 0) {
		u_int prop_len = strlen(p) + 1;
		caddr_t prop_val = (caddr_t) kmem_zalloc(prop_len, KM_SLEEP);

		if (prop_val == 0) {
			printf("print_byname: kmem_zalloc failed\n");
			return;
		}

		bcopy(p, prop_val, prop_len);
		names[last_prop] = prop_val;
		last_prop++;
		p = prom_nextprop(nodeid, p);
	}

	for (i = 0; i < last_prop; i++) {
		this = names[i];

		if (strcmp(this, psname) == 0) {
			ident = getlongprop(nodeid, this);
			return;
		} else if (strcmp(this, psreg) == 0) {
			addr = (dev_reg_t *)getlongprop(nodeid, this);
			return;
		}
	}

	printf("<%s>", ident);
	if (addr) {
		printf("@0x%x,0x%08x",
			addr->regspec_bustype, addr->regspec_addr);
		if (0 == 0) printf(" len[%d]", addr->regspec_size);
	}
	printf("\n");

	for (i = 0; i < last_prop; i++) {
		this = names[i];
		print_byname(nodeid, this);
	}
	return;
}

void
print_tree(int node)
{

	while (node != 0) {
		int children = prom_childnode(node);

		if (children == 0) {
			print_props(node);
		} else {
			printf("\n>>> nexus begin <<<\n");
			print_props(node);
			print_tree(children);
			printf(">>> nexus end <<<\n");
		}

		node = prom_nextnode(node);
	}
}

void
obp_print()
{
	u_int root = prom_nextnode(0);

	print_tree(root);
}
