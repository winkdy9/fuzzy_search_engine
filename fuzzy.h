#ifndef FUZZY_H
#define FUZZY_H

#include "../lab3/vector/generic.h"
#include "index.h"
#include "search.h"


typedef struct {
    char    term[256];
    int     distance;
    Vector* postings;
} FuzzyCandidate;

/* Список кандидатов — Vector с элементами FuzzyCandidate */
Vector* fuzzyFindCandidates(Index* idx, const char* term, int max_distance);

/* Нечёткий поиск с ранжированием */
SearchResults* fuzzySearch(Index* idx, const char* query, int max_distance);

int levenshteinDistance(const char* s1, const char* s2);
#endif