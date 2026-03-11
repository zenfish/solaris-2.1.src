#ifndef lint
static	char sccsid[] = "@(#)test.c 23.1 90/03/22 Copyright 1988 Sun Micro";
#endif

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */


#include "stdrules.hace"

$replace foo(1,$1); $with foo1($1);
$replace foo($c1,$c2); $with $1+$2;
$replace KZIN; $with 1;

static void
foo()
{
    a = $tradeoff(f(x), c*d*e*f*g*h*i*j);
    $switchout(a, aval, (1,8))
	foo(a,b);
    $alwayspullout(a<0) a=a<0;
    ap = $let($0+$0,3*$0,$let(i,2,i+i)); /* should be 6 */
    ap = $let(PUPPETEER,1,foo(PUPPETEER,2));
    a=foo(1,2);
    ak = foo(KZIN, 2);
    if (i == i)
	k--;
    while (i > 5)
	k--;
    while (0)
	bar();
    switch (2) {
    case 1:
	one();
	break;
    case 2:
	two();
	moreoftwo();
	break;
    case 3:
	three();
	moreofthree();
    default:
	def();
    }
    {
	int i;
	foo(i);
    }
    {
	bar(j);
    }
    for (I = 0; stuff > 3; stuff--)
	blast();
    do {
	k++;
    }
    while (0);
    if (!(a == 3 && !(b > 7)))
	k++;
    hello = world;
    f += 2 + 2 - (a == 3 ? 5 : 1);
    i = k * 0;
    j = k++ * 0;
    bar((a, b), c);
    xyzzy((a, 2));
    a = (2 + 2) + (3 + 0);
    if (i = 7) {
	if (i == 7) {
	    k += 1;
	}
    }
    else {
	foo = 1, bar = 2;
    }
    foo += (3.5 - 7) * 2;
    a = "Hi!";
    a == 1 ? a++ : a--;
    $let(a == 1, 1, a == 1 ? a++ : a--);
    $LET(a == 1, 1) {
	if (a == 1)
	    true();
	else
	    false();
    };
    a == 1 ? a++ : a--;
    $pullout(a > 0) {
	for (i = 0; i++; i < 10)
	    if (a > 0)
		v[i]++;
	    else
		v[i]--;
    }
    $pullout(a <= 0) {
	for (i = 0; i++; i < 10)
	    if (a > 0)
		v[i]++;
	    else
		v[i]--;
    }
    $pullout(a == 5)
	$pullout(a > 0) {
	for (i = 0; i++; i < 10)
	    if (a > 0)
		v[i]++;
	    else
		v[i]--;
	}
    for(a=0; a&&b; a++);
    a = (short) j;
    b = (char *) k + (short) p->q - (short) (p->q) + ((short) p)->q;;
    *p++ = *p->q - (*p)++;
    *(p++) = *(p->q);
    *(*p)++ = (*p)->q;
    a = b = c;
    a = (b = c);
    (a = b) = c;
    {
	register unsigned int i,
	           *j;
	i = j--;
    }
    foo();
    {
	int         i,
	            (*j)[10],
	           *(k[10]),
	           *l[10];
	i = (*j)[i] + *(j[i]) + *j[i];
    }
    {
	int         i;
	int         (*j) () = (int (*) ()) 4;
	i = (*j) ();
    }
    *--p = *--p;
    *p++ = *p + --p + p--;
    {
	    double X, Y, Z;
	register struct point {
	    double X, Y, Z;
	    int         x, y, z;
	}          *p;
	struct spoint { short x, y;};
	struct spoint P;
	p->x = p->y;
    }
    i = sizeof i;
    i = sizeof(struct foo)-3;
    i = sizeof *j-1;
    p->q->r = (p->q)->r = (*(*p).q).r+1;
    (--p)->q = --(p->q);
}
int i;
static char *p;
int k=23;
int p();
int (*p)();

typedef struct path_item PATH_ITEM_TYPE;
typedef long COLOR;
typedef double POINT;

PATH_ITEM_TYPE item;
typedef union
  {
   PATH_ITEM_TYPE *pi_type;
   COLOR 	  *pi_color;
   POINT 	  *pi_point;
  } PATH_ITEM;

static
expand_strbuf(n)
{
	if (buflen<=n)
	    return;
	$switchout(depth,ras->ras_DEPTH,(1,8,24)) {
	    if (depth==1) mask<<=1;
	    else ptr++;
	    mask = mask>>1;
	    mask = mask << 3;
	    mask = mask<<(depth-1);
	};
}

static char *lastc()
	enum{x,y,z} *a;
{
    while (*a++);
    return a[-2];
    ((struct point *) p)->x = (short)(p->y);
    (a=b,c=d,foo(bar),e=f);
    b=foo(2,1);
}

struct node {
    short       type;
    short       line;
    short       file;
    short       flags;
    long        hash;
    struct node *next;
    struct node *comment;
    union {
	struct {
	    short       length;
	    struct template *templates;
	    struct node *prefixproc;
	    char        str[1];
	}           name;
	struct {
	    struct node *left,
	               *right;
	}           bin;
	long        integer;
	double      real;
    }           u;
};

typedef int *ptr;
int j;
ptr k;

int j;
