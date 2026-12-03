//#include "nw.h"

#define MATCH_SCORE 1
#define MISMATCH_SCORE -1
#define GAP_SCORE -1

#define ALIGN '\\'
#define SKIPA '^'
#define SKIPB '<'

#define MAX(A,B) ( ((A)>(B))?(A):(B) )

void needwun(char* SEQA, char* SEQB, char* alignedA, char* alignedB, int* M, char* ptr, int ALEN, int BLEN) {

    int score, up_left, up, left, max;
    int row, row_up, r;
    int a_idx, b_idx;
    int a_str_idx, b_str_idx;
    char sq = 0;

    init_row: for(a_idx=0; a_idx<(ALEN+1); a_idx++){
        M[a_idx] = a_idx * GAP_SCORE;
    }
    init_col: for(b_idx=0; b_idx<(BLEN+1); b_idx++){
        M[b_idx*(ALEN+1)] = b_idx * GAP_SCORE;
    }

    // Matrix filling loop
    fill_out: for(b_idx=1; b_idx<(BLEN+1); b_idx++){
        fill_in: for(a_idx=1; a_idx<(ALEN+1); a_idx++){
            if(SEQA[a_idx-1] == SEQB[b_idx-1]){
                score = MATCH_SCORE;
            } else {
                score = MISMATCH_SCORE;
            }

            row_up = (b_idx-1)*(ALEN+1);
            row = (b_idx)*(ALEN+1);

            up_left = M[row_up + (a_idx-1)] + score;
            up      = M[row_up + (a_idx  )] + GAP_SCORE;
            left    = M[row    + (a_idx-1)] + GAP_SCORE;

            max = MAX(up_left, MAX(up, left));

            M[row + a_idx] = max;
            char cs = 0;
            if(max == left){
                cs = SKIPB;
            } else if(max == up){
                cs = SKIPA;
            } else{
                cs = ALIGN;
            }
            ptr[row + a_idx] = cs;
        }
    }

    // TraceBack (n.b. aligned sequences are backwards to avoid string appending)
    a_idx = ALEN;
    b_idx = BLEN;
    a_str_idx = 0;
    b_str_idx = 0;

trace: while (a_idx > 0 || b_idx > 0) {
        r = b_idx*(ALEN+1);
        sq = ptr[r + a_idx];
        char ac = 0;
        char bc = 0;
        ac = SEQA[a_idx - 1];
        bc = SEQB[b_idx - 1];
        if (sq == ALIGN){
            /*ac = SEQA[a_idx-1];
            bc = SEQB[b_idx-1];*/
            a_idx--;
            b_idx--;
        }
        else if (sq == SKIPB){
            //ac = SEQA[a_idx-1];
            bc = '-';
            a_idx--;
        }
        else{ // SKIPA
            ac = '-';
            //bc = SEQB[b_idx-1];
            b_idx--;
        }
        alignedA[a_str_idx++] = ac;
        alignedB[b_str_idx++] = bc;
    }

    // Pad the result
    pad_a: for( ; a_str_idx<ALEN+BLEN; a_str_idx++ ) {
      alignedA[a_str_idx] = '_';
    }
    pad_b: for( ; b_str_idx<ALEN+BLEN; b_str_idx++ ) {
      alignedB[b_str_idx] = '_';
    }
}
