#ident	"@(#)mkboot.c	1.3	92/07/14 SMI"

#include <sys/elf.h>
#include <sys/fcntl.h>

#define	BBSIZE	(15 * 512)

Elf32_Ehdr elfhdr;
Elf32_Phdr phdr, dphdr;
char buf[4096];

main(argc, argv)
	int argc;
	char **argv;
{
	int ifd, ofd;
	int text, data, bss;
	int count;
	int text_written = 0;
	int data_written = 0;

	if (argc < 3) {
		printf("usage: mkaout elf_file a.outfile \n");
		exit(1);
	}
	if ((ifd = open(argv[1], O_RDONLY)) ==  -1) {
		perror("open input");
		exit(1);
	}
	if (read(ifd, &elfhdr, sizeof(elfhdr)) < sizeof(elfhdr)) {
		perror("read elfhdr");
		exit(1);
	}
	if ((ofd = open(argv[2], O_RDWR | O_TRUNC | O_CREAT, 0777)) ==  -1) {
		perror("open aout");
		exit(1);
	}

	if (*(int *)(elfhdr.e_ident) != *(int *)(ELFMAG)){
		perror("elfmag");
		exit(1);
	}
	if (lseek(ifd, elfhdr.e_phoff, 0) == -1) {
		perror("lseek");
		exit(1);
	}
	if (read(ifd, &phdr, sizeof(phdr)) < sizeof(phdr)) {
		perror("read phdr");
		exit(1);
	}
	if (read(ifd, &dphdr, sizeof(dphdr)) < sizeof(dphdr)) {
		perror("read dphdr");
		exit(1);
	}
	text = dphdr.p_vaddr - phdr.p_vaddr;
	data = dphdr.p_filesz;
	bss = dphdr.p_memsz - dphdr.p_filesz;
	if (lseek(ifd, phdr.p_offset, 0) == -1) {
		perror("lseek text");
		exit(1);
	}
	/* do text section first */
	printf("%d", text);
	while (text_written < text && 
	    (count = read(ifd, buf, sizeof(buf))) > 0) {
		if (count > text - text_written)
			count = (text - text_written);
		if (write(ofd, buf, count) < count) {
			perror("write text file");
			exit(1);
		}
		text_written += count;
	}
	if (lseek(ifd, dphdr.p_offset, 0) == -1) {
		perror("lseek data");
		exit(1);
	}
	printf(" + %d (%d/0x%x)", data, text+data, text+data);
	while (data_written < data && 
	    (count = read(ifd, buf, sizeof(buf))) > 0) {
		if (count > data - data_written)
			count = (data - data_written);
		if (write(ofd, buf, count) < count) {
			perror("write data file");
			exit(1);
		}
		data_written += count;
	}
	printf(" + %d (%d/0x%x)\n", bss, text+data+bss, text+data+bss);
	close(ofd);
	close(ifd);
	if (text_written + data_written > BBSIZE) {
		printf("*** WARNING! ***\nDo not install this bootblock!\nBootblock image is %d bytes too big.\n",
		   (text_written + data_written) - BBSIZE);
		exit(1);
	} else {
		printf("Bootblock %d%% full. %d bytes to spare.\n",
		    (text_written + data_written) * 100 / BBSIZE, 
		    BBSIZE - (text_written + data_written));
		exit(0);
	}
}
