#ifndef RATOS_PARSER_PARTS_H
#define RATOS_PARSER_PARTS_H

/* What the files of the parser share. */

extern int parse_loops_open; /* around the statement being parsed */
extern int parse_switches_open;
int parse_block(void);

#endif
