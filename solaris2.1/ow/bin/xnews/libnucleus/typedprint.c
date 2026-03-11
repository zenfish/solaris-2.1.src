#ident "@(#)typedprint.c	24.8 91/07/07 LIBNUCLEUS SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <NeWS/PostScript.h>
#include <NeWS/encoding.h>
#include <nucleus/compile.h>

#if defined(vax)
struct ieee_single {
    unsigned int    mant:23;
    unsigned int    exp:8;
    unsigned int    sign:1;
};
#endif

void
printobj(o, f)
    struct object o;
    register PSFILE *f;
{
    switch (o.type) {
    case integer_type: {
        register int n;
        register int an;

        n = o.value.integer;
        an = n < 0 ? -n : n;

        if (an < 0) {
            assert(n == 0x80000000);
            psio_putc((unsigned char)(enc_int+3), f);
            psio_putc((unsigned char)0x80, f);
            psio_putc((unsigned char)0x00, f);
            psio_putc((unsigned char)0x00, f);
            psio_putc((unsigned char)0x00, f);
            break;
        }

        if (an <= 0x7f) {
            psio_putc((unsigned char)enc_int, f);
        } else {
            if (an <= 0x7fff) {
                psio_putc((unsigned char)(enc_int + 1), f);
            } else {
                if (an <= 0x7fffff) {
                    psio_putc((unsigned char)(enc_int + 2), f);
                } else {
                    assert(an <= 0x7fffffff);                    
                    psio_putc((unsigned char)(enc_int + 3), f);
                    psio_putc((unsigned char)(n >> 24), f);
                }
                psio_putc((unsigned char)(n >> 16), f);
            }
            psio_putc((unsigned char)(n >> 8), f);
	}

	psio_putc((unsigned char)n, f);
	} break;
    case real_type: {
        union {
            float f;
            unsigned char b[4];
#if defined(vax)
            struct ieee_single ieee_f;
#endif
        } u;

        psio_putc((unsigned char)enc_IEEEfloat, f);

#if defined(vax)
        vax_ieee_float(&o.value.real, &u.ieee_f);
#else
        u.f = o.value.real;
#endif

#if defined(mc68000) || defined(sparc)
        psio_putc(u.b[0], f);
        psio_putc(u.b[1], f);
        psio_putc(u.b[2], f);
        psio_putc(u.b[3], f);
#endif
#if defined(vax) || defined(i386)
        psio_putc(u.b[3], f);
        psio_putc(u.b[2], f);
        psio_putc(u.b[1], f);
        psio_putc(u.b[0], f);
#endif
	} break;
    case boolean_type: {
        register unsigned char bool_value;

        bool_value = (o.value.boolean ? 1 : 0);

	psio_putc(enc_boolean, f);
        psio_putc(bool_value, f);
        } break;
    CaseArrayType:
    CasePackedarrayType: {
        register struct corpus *c;
        register int n;
        struct object null_obj;

        c = corpus_of(o);
        n = o.value.subarray.length;

        clear_object(&null_obj);

        if (o.executable) {
            psio_putc(enc_earray, f);
        } else {
            psio_putc(enc_larray, f);
        }

        psio_putc((unsigned char)(n >> 8), f);
        psio_putc((unsigned char)n, f);

        if (ispacked_array_corpus(c)) {
            register unsigned char *ip;

            ip = (unsigned char *) c->corpus.array.objects;

            while (*ip != packed_terminator) {
                struct object tmp;

                switch (*ip) {
                case packed_executable_name: {
                    unpacked_addr addr;
                    unpack_addr(&addr, &ip[1]);
                    set_executable_name_from_address(&tmp, addr);
                    ip += (1 + sizeof_packed_addr);
                    } break;
                case packed_name: {
                    unpacked_addr addr;
                    unpack_addr(&addr, &ip[1]);
                    set_name_from_address(&tmp, addr);
                    ip += (1 + sizeof_packed_addr);
                    } break;
                case unpacked_object:
                    unpack_object(&tmp, &ip[1]);
                    ip += (1 + sizeof_packed_object);
                    break;
                default:
                    if (unpacked_objects[*ip].type == maximum_type) {
                        ip++;
                        continue;
                    }
                    tmp = unpacked_objects[*ip];
                    ip++;
                    break;
                }

                if (tmp.type <= name_type
                        || is_string_type(tmp.type)
                        || tmp.type == orphan_canvas_type
                        || tmp.type == xn_canvas_type) {
                    printobj(tmp, f);
                } else {
                    printobj(null_obj, f);
                }
            }
        } else {
            register struct object *a;

            a = c->corpus.array.objects + o.value.subarray.start;

            while (n > 0) {
                if (a->type <= name_type
                        || is_string_type(a->type)
                        || a->type == orphan_canvas_type
                        || a->type == xn_canvas_type) {
                    printobj(*a, f);
                } else {
                    printobj(null_obj, f);
                }

                a++;
                n--;
            }
        }
        } break;
    CaseStringType: {
        register struct corpus *c;
        register unsigned char *s;
        register int n;

        c = corpus_of(o);
        s = c->corpus.string.chars + o.value.substring.start;
        n = o.value.substring.length;

        if (n <= 15) {
            psio_putc((unsigned char)(enc_short_string + n), f);
        } else {
            if (n <= 255) {
                psio_putc((unsigned char)(enc_string + 0), f);
            } else {
                psio_putc((unsigned char)(enc_string + 1), f);
                psio_putc((unsigned char)(n >> 8), f);
            }

            psio_putc((unsigned char)n, f);
        }

        while (--n >= 0) {
            psio_putc(*s++, f);
        }

	} break;
    default:
	psio_putc(enc_nonobject, f);
	break;
    }
}


#if defined(vax)
/* Vax single precision floating point */
struct	vax_single {
	unsigned int	mant1:7;
	unsigned int	exp:8;
	unsigned int	sign:1;
	unsigned int	mant2:16;
};

#define VAX_SNG_BIAS	0x81
#define IEEE_SNG_BIAS	0x7f

static struct sgl_limits {
	struct vax_single s;
	struct ieee_single ieee;
} sgl_limits[2] = {
	{{ 0x7f, 0xff, 0x0, 0xffff },	/* Max Vax */
	{ 0x0, 0xff, 0x0 }},		/* Max IEEE */
	{{ 0x0, 0x0, 0x0, 0x0 },	/* Min Vax */
	{ 0x0, 0x0, 0x0 }}		/* Min IEEE */
};

/*
 *	The value rfp is a return value only. It will generally be
 * the same pointer as 'fp'. This is done since functions can not return
 * compound types (like struct ieee_single).
 */
static
vax_ieee_float(fp, rfp)
	float *fp;
	struct ieee_single *rfp;
{
	struct ieee_single is;
	struct vax_single vs;
	struct sgl_limits *lim;
	int i;

	vs = *((struct vax_single *)fp);
	for (i = 0, lim = sgl_limits;
		i < sizeof(sgl_limits)/sizeof(struct sgl_limits);
		i++, lim++) {
		if ((vs.mant2 == lim->s.mant2) &&
			(vs.exp == lim->s.exp) &&
			(vs.mant1 == lim->s.mant1)) {
			is = lim->ieee;
			goto returnit;
		}
	}
	is.exp = vs.exp - VAX_SNG_BIAS + IEEE_SNG_BIAS;
	is.mant = (vs.mant1 << 16) | vs.mant2;
returnit:
	is.sign = vs.sign;
	rfp->mant = is.mant;
	rfp->exp = is.exp;
	rfp->sign = is.sign;
}
#endif /* vax */


void
initialize_typedprint()
{
}
