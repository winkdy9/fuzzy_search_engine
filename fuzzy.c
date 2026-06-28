#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fuzzy.h"

#include "../avl/avl.h"
#include "../rbtree/rbtree.h"
#include "../btree/btree.h"

typedef struct {
    const char* query;
    int         max_distance;
    Vector*     candidates;
} FuzzyContext;

typedef struct {
    int  doc_id;
    char title[256];

    int matched_terms;
    int total_distance;
} TempResult;

static int min3(int a, int b, int c) {
    int m = a;
    if (b < m) {
        m = b;
    }
    if (c < m) {
        m = c;
    }
    return m;
}

int levenshteinDistance(const char* s1, const char* s2) {

    int n = strlen(s1);
    int m = strlen(s2);

    int** dp = malloc((n + 1) * sizeof(int*));

    for (int i = 0; i <= n; i++) {
        dp[i] = malloc((m + 1) * sizeof(int));
    }

    for (int i = 0; i <= n; i++) {
        dp[i][0] = i;
    }
    for (int j = 0; j <= m; j++) {
        dp[0][j] = j;
    }

    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= m; j++) {

            int cost;
            if (s1[i - 1] == s2[j - 1]) {
                cost = 0;
            } else {
                cost = 1;
            }

            dp[i][j] = min3(dp[i - 1][j] + 1, dp[i][j - 1] + 1,dp[i - 1][j - 1] + cost);
        }
    }

    int result = dp[n][m];

    for (int i = 0; i <= n; i++) {
        free(dp[i]);
    }

    free(dp);

    return result;
}

static void fuzzyVisit(const char* key, Vector* postings, void* ctx_ptr)
{
    FuzzyContext* ctx = ctx_ptr;

    int dist = levenshteinDistance(ctx->query, key);

    if (dist <= ctx->max_distance) {
        FuzzyCandidate fc;

        strncpy(fc.term, key, 255);
        fc.term[255] = '\0';

        fc.distance = dist;
        fc.postings = clonePostingList(postings);

        appendVectorItem(ctx->candidates, &fc);
    }
}

Vector* fuzzyFindCandidates(Index* idx, const char* term, int max_distance)
{
    Vector* result = createVector(sizeof(FuzzyCandidate));

    FuzzyContext ctx;

    ctx.query = term;
    ctx.max_distance = max_distance;
    ctx.candidates = result;

    switch (idx->type) {

        case TREE_AVL:
            avlTraverse((AVLTree*)idx->tree, fuzzyVisit, &ctx);
            break;

        case TREE_RB:
            rbTraverse((RBTree*)idx->tree, fuzzyVisit, &ctx);
            break;

        case TREE_BTREE:
            btreeTraverse((BTree*)idx->tree, fuzzyVisit, &ctx);
            break;
    }

    return result;
}

static TempResult* findTempResult(Vector* v, int doc_id)
{
    for (size_t i = 0; i < v->size; i++) {
        TempResult* tr = getVectorItem(v, i);

        if (tr->doc_id == doc_id) {
            return tr;
        }
    }

    return NULL;
}

SearchResults* fuzzySearch(Index* idx, const char* query, int max_distance)
{
    SearchResults* sr = malloc(sizeof(SearchResults));

    sr->results = createVector(sizeof(SearchResult));
    sr->total = 0;
    sr->time_ms = 0;

    Vector* temp = createVector(sizeof(TempResult));

    char copy[1024];
    strncpy(copy, query, 1023);
    char* token = strtok(copy, " ");

    while (token) {

        Vector* candidates = fuzzyFindCandidates(idx, token, max_distance);

        for (size_t i = 0; i < candidates->size; i++) {
            FuzzyCandidate* fc = getVectorItem(candidates, i);

            for (size_t j = 0; j < fc->postings->size; j++) {
                PostingEntry* pe = getVectorItem(fc->postings, j);

                TempResult* tr = findTempResult(temp, pe->doc_id);

                if (!tr) {
                    TempResult new_tr;
                    new_tr.doc_id = pe->doc_id;

                    strcpy(new_tr.title, pe->title);
                    new_tr.matched_terms = 1;

                    new_tr.total_distance = fc->distance;

                    appendVectorItem(temp, &new_tr);
                }
                else {
                    tr->matched_terms++;

                    tr->total_distance += fc->distance;
                }
            }
        }

        token = strtok(NULL, " ");
    }

    for (size_t i = 0; i < temp->size; i++) {

        TempResult* tr = getVectorItem(temp, i);
        SearchResult r;

        r.doc_id = tr->doc_id;

        strcpy(r.title, tr->title);

        double avg_dist = (double)tr->total_distance / tr->matched_terms;
        r.score = tr->matched_terms * 10 - avg_dist;

        appendVectorItem(sr->results, &r);
    }

    sr->total = sr->results->size;
    vectorFree(temp);

    return sr;
}