BEGIN {
  die = 0;

  nstates = 1;
  states["S0"] = 0;

  chars["LDELIM"] = "%/(){}<>[]";

  chars["LWHITE"] = " \\t\\n\\r\\f\\365";
  chars["LCR"] = "\\r";
  chars["LLF"] = "\\n";

  chars["LPERCENT"] = "%";
  chars["LSLASH"] = "/";
  chars["LLPAREN"] = "(";
  chars["LRPAREN"] = ")";
  chars["LLBRACE"] = "{";
  chars["LRBRACE"] = "}";
  chars["LLANGLE"] = "<";
  chars["LRANGLE"] = ">";
  chars["LLBRACKET"] = "[";
  chars["LRBRACKET"] = "]";

  chars["LMAGIC"] = "\\200";
  chars["LEOF"] = "\\201";
  chars["LDEFAULT"] = "\\202";

  chars["LBSLASH"] = "\\\\";
  chars["LLOWER"] = "abcdefghijklmnopqrstuvwxyz";
  chars["LUPPER"] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  chars["LOCT"] = "01234567";
  chars["LDEC"] = "0123456789";
  chars["LHEX"] = "0123456789ABCDEFabcdef";

  chars["LPLUS"] = "+";
  chars["LMINUS"] = "-";
  chars["LDOT"] = ".";
  chars["LE"] = "E";
  chars["Le"] = "e";
  chars["LHASH"] = "#";
}

/LCOMMENT/ {
  next;
}

/^$/ {
  next;
}

/initmoves/ {
  state = $1
  if (states[state] <= 0) {
    states[state] = nstates;
    states_n[nstates] = state;
    nstates = nstates + 1;
  } else {
    print "*** Error: state " state " multiply defined.";
    exit;
  }
  next;
}

/drawmoves/ {
  next;
}

/fillmoves/ {
  ma = $1;

  i = 2;
  j = index(ma,",");
  k = index(ma,")");

  move = "S" substr(ma,2,j-2);
  action = substr(ma,j+1,k-(j+1));

  if (states[move] == 0) {
    states[move] = 0;
  }

  default_moves[state] = move;
  default_actions[state] = action;

  next;
}

/\[/ {
  start = 2;
  end = start;
  while (end < NF) {
    if ($end == "]") break;
    end++;
  }

  ma = $(end+1);

  i = 2;
  j = index(ma,",");
  k = index(ma,")");

  move = "S" substr(ma,2,j-2);
  action = substr(ma,j+1,k-(j+1));

  if (states[move] == 0) {
    states[move] = 0;
  }

  for (i=start;i<end;i++) {
    class = $i;
    
    if (chars[class] == "") {
      printf "  chars[\"%s\"] = \"?\";\n",class;
      chars[class] = "?";
      die = 1;
    }

    moves[state "." class] = move;
    actions[state "." class] = action;
  }

  next;
}

{
  class = $1;
  ma = $2;

  i = 2;
  j = index(ma,",");
  k = index(ma,")");

  move = "S" substr(ma,2,j-2);
  action = substr(ma,j+1,k-(j+1));

  if (states[move] == 0) {
    states[move] = 0;
  }

  if (chars[class] == "") {
    printf "  chars[\"%s\"] = \"?\";\n",class;
    chars[class] = "?";
    die = 1;
  }

  moves[state "." class] = move;
  actions[state "." class] = action;

  next;
}

END {
  if (die) exit;

  nclasses = 0;
  for (i in chars) nclasses = nclasses + 1;

  printf "#define NSTATES %s\n",nstates-1;
  printf "#define NCLASSES %s\n",nclasses;
  printf "#define NCHARS 130\n";
  printf "#define chMAGIC 128\n";
  printf "#define chEOF 129\n";
  printf "#define chDEFAULT 130\n";

  printf "\n";

  for (i=1;i<nstates;i++) {
    state = states_n[i];
    state_n = i-1;
    printf "#define %s %s\n",state,state_n;
  }

  printf "\n";

  for (i in chars) {
    printf "#define %s \"%s\"\n",i,chars[i];
  }

  printf "\n";

  printf "struct move_desc {\n";
  printf "  char *chars;\n";
  printf "  int move;\n";
  printf "};\n";
  printf "\n";

  printf "struct action_desc {\n";
  printf "  char *chars;\n";
  printf "  int action;\n";
  printf "};\n";
  printf "\n";

  printf "struct move_desc moves[NSTATES][NCLASSES] = {\n";

  for (i=1;i<nstates;i++) {
    state = states_n[i];
    state_n = i-1;

    printf "  { /* %s */\n",state;

    for (sc in moves) {
      j = index(sc,".");

      s = substr(sc,1,j-1);
      c = substr(sc,j+1);

      if (s != state) continue;

      move = moves[sc];
      printf "    { %s , %s },\n",c,move;
    }

    move = default_moves[state];
    printf "    { %s , %s }\n","LDEFAULT",move;

    printf "  }, /* %s */\n",state;
  }

  printf "};\n";

  printf "\n";

  printf "struct action_desc actions[NSTATES][NCLASSES] = {\n";

  for (i=1;i<nstates;i++) {
    state = states_n[i];
    state_n = i-1;

    printf "  { /* %s */\n",state;

    for (sc in actions) {
      j = index(sc,".");

      s = substr(sc,1,j-1);
      c = substr(sc,j+1);

      if (s != state) continue;

      action = actions[sc];
      printf "    { %s , %s },\n",c,action
    }

    action = default_actions[state];
    printf "    { %s , %s }\n","LDEFAULT",action;

    printf "  }, /* %s */\n",state;
  }

  printf "};\n";

  printf "#include \"fsm.h\"\n";
  printf "\n"
}
