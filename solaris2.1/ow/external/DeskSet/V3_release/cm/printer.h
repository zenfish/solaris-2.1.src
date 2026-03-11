/*	static char sccs id[] = "@(#)printer.h 2.1 90/06/27 Copyr 1986 Sun Micro";
*/


typedef struct {
	Frame		frame;
	Panel		panel;
	Panel_item	dest_choice;
	Panel_item	printer_label;
	Panel_item	directory_label;
	Panel_item	file_label;
	Panel_item	printer_name;
	Panel_item	directory_name;
	Panel_item	file_name;
	Panel_item	offset_height;
	Panel_item	offset_width;
	Panel_item	scale_height;
	Panel_item	scale_width;
	Panel_item	repeat_label;
	Panel_item	repeat_times;
	Panel_item	copies;
	int		dest_choiceVAL;
	char		printer_nameVAL[25];
	char		dir_nameVAL[80];
	char		file_nameVAL[80];
	char		heightVAL[10];
	char		widthVAL[10];
	char		xoffsetVAL[10];
	char		yoffsetVAL[10];
	char		repeatVAL[5];
	char		copiesVAL[5];
} Printopts;
	

