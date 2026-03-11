#include <sys/param.h>

char *rindex();

getrpath(path, npath, fname, size)
char    *path, *npath, **fname;
int     size;
{
        int ret;
	char buf[MAXPATHLEN+100];
	char *c;

        strcpy(buf, path);
        strcpy(npath, path);

        while ((ret = readlink(buf, buf, size)) != -1) {
                buf[ret] = '\0';
		if ((c = rindex(npath, '/')) == NULL)
			c = npath;
		else
			c++;
		strcpy(c, buf);
	}	

        if ((*fname = rindex(npath, '/')) == NULL)
                *fname = npath;
        else    (*fname)++;
}


