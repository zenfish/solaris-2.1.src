#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/openpromio.h>

#ifndef OPROMGETBOOTARGS
#define OPROMGETBOOTARGS	(OIOC|12)	/* Get boot arguments */
#endif

main(argc, argv)
int argc; char **argv;
{
	int fd;
	char foo[256], filename[128];
	struct openpromio *op = (struct openpromio *) foo;

	op->oprom_size = 128;

	if (argc == 2)
		strcpy(filename, argv[1]);
	else
		strcpy(filename, "/dev/openprom");

	if ((fd = open(filename, O_RDONLY)) == -1) {
		perror("Bad open");
		exit(1);
	}


	if (ioctl(fd, OPROMGETBOOTARGS, (caddr_t)op) == -1) {
		perror("Bad ioctl call");
		exit(1);
	}

	printf("%s\n", op->oprom_array);
}
