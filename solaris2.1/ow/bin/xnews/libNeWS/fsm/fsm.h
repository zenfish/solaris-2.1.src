#define MAGIC_NULL 0365
main ()
{
	int i, j, k;
	unsigned char *chars;
	int move;
	int action;
	int len;
	unsigned char ch;
	int table[NCHARS];
	int dflt;

	printf("#define NSTATES %d\n",NSTATES);
	printf("#define NCHARS %d\n",NCHARS);
	printf("#define chEOF %d\n",chEOF);
	printf("#define chMAGIC %d\n",chMAGIC);
	printf("\n");

	printf("static unsigned char moves[NSTATES][NCHARS] = {\n");
	for (i=0;i<NSTATES;i++) {
		dflt = -1;

		for (j=0;j<NCHARS;j++) {
			table[j] = -1;
		}

		for (j=0;j<NCLASSES;j++) {
			chars = (unsigned char *) moves[i][j].chars;
			move = moves[i][j].move;
			if (chars == 0) break;
			len = strlen(chars);
			for (k=0;k<len;k++) {
				ch = chars[k];
                                if (ch == MAGIC_NULL)
                                    ch = 0;
				if (ch != chDEFAULT) {
					table[ch] = move;
				} else {
					dflt = move;
				}
			}
		}

		if (dflt >= 0) for (j=0;j<NCHARS;j++) {
			if (table[j] < 0) table[j] = dflt;
		}

		if (i > 0) printf(",\n");
		printf("{");
		for (j=0;j<NCHARS;j++) {
			if (j > 0) printf(",");
			printf("%d",table[j]);
		}
		printf("}");
	}

	printf("};\n");
	printf("\n");

	printf("static unsigned char actions[NSTATES][NCHARS] = {\n");
	for (i=0;i<NSTATES;i++) {
		dflt = -1;

		for (j=0;j<NCHARS;j++) {
			table[j] = -1;
		}

		for (j=0;j<NCLASSES;j++) {
			chars = (unsigned char *) actions[i][j].chars;
			action = actions[i][j].action;
			if (chars == 0) break;
			len = strlen(chars);
			for (k=0;k<len;k++) {
				ch = chars[k];
                                if (ch == MAGIC_NULL)
                                    ch = 0;
				if (ch != chDEFAULT) {
					table[ch] = action;
				} else {
					dflt = action;
				}
			}
		}

		if (dflt >= 0) for (j=0;j<NCHARS;j++) {
			if (table[j] < 0) table[j] = dflt;
		}

		if (i > 0) printf(",\n");
		printf("{");
		for (j=0;j<NCHARS;j++) {
			if (j > 0) printf(",");
			printf("%d",table[j]);
		}
		printf("}");
	}

	printf("};\n");
	printf("\n");

	exit (0);
}
