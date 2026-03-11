#ident	"@(#)x_pw_circle.c 1.1 92/09/23 SMI"
/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */
#include "dialtest.h"

static void
put(Pixwin *pw, int cx, int cy, int x, int y, int color)
{
	int i, j, k, tmp;

	for(i = 0; i < 2; i++)
	{
		for(j = 0; j < 2; j++)
		{
			for(k = 0; k < 2; k++)
			{
				pw_put(pw, x + cx, y + cy, color);
				x = (-x);
			}
			y = (-y);
		}
		tmp = x;
		x = y;
		y = tmp;
	}
}

void
pw_circle(Pixwin *pw, int cx, int cy, int r, int color)
{
	int x, y, s;
	struct rect rect;
	
	x = 0;
	y = r;
	s = 3 - (2 * y);

	rect.r_left = cx - r;
	rect.r_top = cy - r;
	rect.r_width = rect.r_height = 2 * r;

	while(y > x) 
	{
		put(pw, cx, cy, x, y, color);
		if(s < 0) s += 4 * (x++) + 6;
		else s += 4 *((x++) - (y--)) + 10;
	}
	if (x == y) put(pw, cx, cy, x, y, color);
}
