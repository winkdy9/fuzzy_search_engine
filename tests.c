#include <assert.h>
#include <stdio.h>

#include "fuzzy.h"
#include "index.h"

void testLevenshtein(void) {

    assert(levenshteinDistance("python", "python") == 0);
    assert(levenshteinDistance("python", "pythn") == 1);
    assert(levenshteinDistance("sort", "sport") == 1);
    assert(levenshteinDistance("tree", "three") == 1);
    assert(levenshteinDistance("abc", "xyz") == 3);

    printf("testLevenshtein passed\n");
}

void testFuzzyCandidates(void) {

    Index* idx = createIndex(TREE_AVL);

    const char* t1[] = {"python"};
    const char* t2[] = {"sorting"};
    const char* t3[] = {"trees"};

    indexDocument(idx, 1, "Python tutorial", t1, 1);
    indexDocument(idx, 2, "Sorting arrays", t2, 1);
    indexDocument(idx, 3, "AVL trees", t3, 1);

    Vector* cands = fuzzyFindCandidates(idx, "pythn", 1);

    assert(cands != NULL);
    assert(cands->size > 0);

    int found = 0;

    for (size_t i = 0; i < cands->size; i++) {
        FuzzyCandidate* c = getVectorItem(cands, i);

        if (strcmp(c->term, "python") == 0) {
            found = 1;
            assert(c->distance == 1);
        }
    }

    assert(found);

    vectorFree(cands);

    freeIndex(idx);

    printf("testFuzzyCandidates passed\n");
}

void testFuzzySearch(void) {

    Index* idx = createIndex(TREE_AVL);

    const char* d1[] = {"python", "sort"};
    const char* d2[] = {"tree", "rotation"};
    const char* d3[] = {"python", "list"};

    indexDocument(idx, 1, "Python sort tutorial", d1, 2);

    indexDocument(idx, 2, "AVL rotation", d2, 2);

    indexDocument(idx, 3, "Python list guide", d3, 2);

    SearchResults* sr = fuzzySearch(idx, "pythn srot", 2);

    assert(sr != NULL);
    assert(sr->results->size > 0);

    int found = 0;

    for (size_t i = 0; i < sr->results->size; i++) {
        SearchResult* r = getVectorItem(sr->results, i);

        if (r->doc_id == 1) {
            found = 1;
        }
    }

    assert(found);

    freeSearchResults(sr);
    freeIndex(idx);

    printf("testFuzzySearch passed\n");
}

void testNoResults(void) {

    Index* idx = createIndex(TREE_AVL);

    const char* d1[] = {"python"};

    indexDocument(idx, 1, "Python tutorial", d1, 1);

    SearchResults* sr = fuzzySearch(idx, "qwertyuiop", 1);

    assert(sr != NULL);
    assert(sr->results->size == 0);

    freeSearchResults(sr);
    freeIndex(idx);

    printf("testNoResults passed\n");
}

int main(void) {

    testLevenshtein();
    testFuzzyCandidates();
    testFuzzySearch();
    testNoResults();

    printf("EEEE all tests passed\n");

    return 0;
}