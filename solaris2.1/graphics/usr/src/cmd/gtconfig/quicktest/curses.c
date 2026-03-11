#include <stdio.h>
#include <string.h>

int LINES;
char *stdscr;
/*WINDOW *stdscr;*/

clear() {
	fprintf(stderr, "In clear\n" );
}

printw(gurp)
char *gurp;
{
/*	fprintf(stderr, "gurp: \"%s\"\n", gurp ); */
	if( strstr( gurp, "object" ) != NULL )
		fprintf(stderr, "gurp: \"%s\"\n", gurp ); 
}
wclrtobot() {
	fprintf(stderr, "In wclrtobot\n" );
}
wmove() {
	return;
}
initscr32() {
	fprintf(stderr, "In initscr32\n" );
}
wstandend() {
	fprintf(stderr, "In wstandend\n" );
}
wstandout() {
	fprintf(stderr, "In wstandout\n" );
}
noraw() {
	fprintf(stderr, "In noraw\n" );
}
raw() {
	fprintf(stderr, "In raw\n" );
}
echo() {
	fprintf(stderr, "In echo\n" );
}
noecho() {
	fprintf(stderr, "In noecho\n" );
}
werase() {
	fprintf(stderr, "In werase\n" );
}
wgetch() {
	fprintf(stderr, "In wgetch\n" );
}
wrefresh() {
	fprintf(stderr, "In wrefresh\n" );
}
wclear() {
	fprintf(stderr, "In wclear\n" );
}
nocbreak() {
	fprintf(stderr, "In nocbreak\n" );
}
cbreak() {
	fprintf(stderr, "In cbreak\n" );
}
scrollok() {
	fprintf(stderr, "In scrollok\n" );
}
leaveok() {
	fprintf(stderr, "In leaveok\n" );
}
endwin() {
	fprintf(stderr, "In endwin\n" );
}

