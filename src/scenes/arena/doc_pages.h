#ifndef RATOS_ARENA_DOC_PAGES_H
#define RATOS_ARENA_DOC_PAGES_H

/* The Arena's documentation (F4): the API, the rules and the concepts
 * the sector asks for, in Portuguese and English. Pages explain the
 * problem and the tools; they never hand over a finished strategy. */

int arena_doc_count(void);
int arena_doc_run(void); /* the page on runs */
int arena_doc_catalog(void); /* the glossary of the API */
const char *arena_doc_title(int page);
const char *arena_doc_body(int page);

#endif
