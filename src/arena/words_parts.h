#ifndef RATOS_WORDS_PARTS_H
#define RATOS_WORDS_PARTS_H

#include <stddef.h>

#include "arena/api_words.h"

/* The words of the API by subject, a file for each. Inside a file they are
 * in the order that reads best; api_words() puts them in the host's. */
typedef struct {
    const ApiWord *words;
    size_t count;
} WordTopic;

extern const WordTopic words_rat;
extern const WordTopic words_map;
extern const WordTopic words_acts;
extern const WordTopic words_colony;
extern const WordTopic words_works;
extern const WordTopic words_items;
extern const WordTopic words_wilds;
extern const WordTopic words_rounds;
extern const WordTopic words_callbacks;

#endif
