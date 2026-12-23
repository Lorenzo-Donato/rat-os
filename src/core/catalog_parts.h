#ifndef RATOS_CATALOG_PARTS_H
#define RATOS_CATALOG_PARTS_H

#include "core/catalog.h"

/* The problems of the Competitive Catalog, a file for each difficulty.
 * catalog_at counts through them in this order. */
#define CATALOG_EASY 8
#define CATALOG_MEDIUM 8
#define CATALOG_HARD 4
_Static_assert(CATALOG_EASY + CATALOG_MEDIUM + CATALOG_HARD == CATALOG_PROBLEMS, "a problem is in no list");

extern const CatalogProblem catalog_easy[CATALOG_EASY];
extern const CatalogProblem catalog_medium[CATALOG_MEDIUM];
extern const CatalogProblem catalog_hard[CATALOG_HARD];

#endif
