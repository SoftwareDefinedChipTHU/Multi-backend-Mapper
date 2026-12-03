/*
Implementation based on http://www-igm.univ-mlv.fr/~lecroq/string/node8.html
*/

//#include "kmp.h"

//inline void CPF(char pattern[PATTERN_SIZE], int32_t kmpNext[PATTERN_SIZE]) {
//    int32_t k, q;
//    k = 0;
//    kmpNext[0] = 0;
//
//    c1 : for(q = 1; q < PATTERN_SIZE; q++){
//        c2 : while(k > 0 && pattern[k] != pattern[q]){
//            k = kmpNext[q];
//        }
//        if(pattern[k] == pattern[q]){
//            k++;
//        }
//        kmpNext[q] = k;
//    }
//}
#define PATTERN_SIZE 4
#define STRING_SIZE 8
#define int32_t int

int kmp(char pattern[PATTERN_SIZE], char input[STRING_SIZE], int32_t kmpNext[PATTERN_SIZE], int32_t n_matches[1], int *i, int *q) {
    //int32_t i, q;
    n_matches[0] = 0;

    //CPF(pattern, kmpNext);
    int32_t k;
    k = 0;
    kmpNext[0] = 0;

c1: for (*q = 1; *q < PATTERN_SIZE; (*q)++) {
        int pan = 0;
        //pan = k > 0 && pattern[k] != pattern[q];
        c2: while (k > 0 && pattern[k] != pattern[*q]) {
            k = kmpNext[*q];
            //pan = k > 0 && pattern[k] != pattern[q];
        }
        if (pattern[k] == pattern[*q]) {
            k++;
        }
        kmpNext[*q] = k;
    }

    *q = 0;
k1 : for(*i = 0; *i < STRING_SIZE; (*i)++){
        int pan = 0;
        //pan = q > 0 && pattern[q] != input[i];
        k2 : while (*q > 0 && pattern[*q] != input[*i]){
            *q = kmpNext[*q];
            //pan = q > 0 && pattern[q] != input[i];
        }
        if (pattern[*q] == input[*i]){
            (*q)++;
        }
        if (*q >= PATTERN_SIZE){
            n_matches[0]++;
            *q = kmpNext[*q - 1];
        }
    }
    return 0;
}
