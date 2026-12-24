#ifndef RATOS_PARSER_PARTS_H
#define RATOS_PARSER_PARTS_H

/* What the files of the parser share. */

extern int parse_loops_open; /* around the statement being parsed */
extern int parse_switches_open;
int parse_block(void);
int parse_statement(void);

/* goto. Labels belong to the function, and may come after the jump. */
void begin_jumps(void);       /* before a function's body */
int parse_goto(void);
int parse_label(void);        /* at the name, with a ':' next */
void link_jumps(int body);    /* after it: every goto has its label */

#endif
