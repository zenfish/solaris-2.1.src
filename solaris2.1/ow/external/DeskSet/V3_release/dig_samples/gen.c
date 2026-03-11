#include <stdio.h>
#include <sys/types.h>
#include <fcntl.h>
typedef struct _dig_header
{
  int id;
} dig_header;

main(unsigned int argc, char **argv)
{
int fo,fi;
char data[1024];
int size;
dig_header dh;
dh.id = 666;
fo = open("data.df",O_CREAT|O_WRONLY);
fi = open(argv[1],O_RDONLY);
write(fo,&dh,sizeof(dig_header));
while(size = read(fi,&data,1024))
  write(fo,data,size);
close(fi);
close(fo);
}
