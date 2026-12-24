#ifndef RATOS_CATALOG_PARTS_H
#define RATOS_CATALOG_PARTS_H

#include "core/catalog.h"

/* The problems of the Competitive Catalog, two files for each difficulty:
 * the first twenty and the ones that came later. catalog_at counts through
 * them from easy to hard. */
#define CATALOG_EASY 8
#define CATALOG_EASY_MORE 12
#define CATALOG_MEDIUM 8
#define CATALOG_MEDIUM_MORE 12
#define CATALOG_HARD 4
#define CATALOG_HARD_MORE 6
_Static_assert(CATALOG_EASY + CATALOG_EASY_MORE + CATALOG_MEDIUM + CATALOG_MEDIUM_MORE + CATALOG_HARD +
               CATALOG_HARD_MORE == CATALOG_PROBLEMS, "a problem is in no list");

extern const CatalogProblem catalog_easy[CATALOG_EASY];
extern const CatalogProblem catalog_easy_more[CATALOG_EASY_MORE];
extern const CatalogProblem catalog_medium[CATALOG_MEDIUM];
extern const CatalogProblem catalog_medium_more[CATALOG_MEDIUM_MORE];
extern const CatalogProblem catalog_hard[CATALOG_HARD];
extern const CatalogProblem catalog_hard_more[CATALOG_HARD_MORE];

#endif
