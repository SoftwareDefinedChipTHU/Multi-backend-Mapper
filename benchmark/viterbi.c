#define N_STATES  3
#define N_OBS     6
#define N_TOKENS  3
// #define N_STATES  64
// #define N_OBS     140
// #define N_TOKENS  64
int llike[N_OBS][N_STATES];
// int viterbi( int obs[N_OBS], int init[N_STATES], int transition[N_STATES*N_STATES], int emission[N_STATES*N_TOKENS], int path[N_OBS] )
int viterbi( int* obs, int* init, int* transition, int* emission, int* path)
{
  
  int t=0;
  int prev=0, curr=0;
  int min_p=0, p=0;
  int min_s=0, s=0;
  // All probabilities are in -log space. (i.e.: P(x) => -log(P(x)) )
 
  // Initialize with first observation and initial probabilities
  for( s=0; s<N_STATES; s=s+1 ) {
    llike[0][s] = init[s] + emission[s*N_TOKENS+obs[0]];
  }

  // Iteratively compute the probabilities over time
  for( t=1; t<N_OBS; t=t+1 ) {
    for( curr=0; curr<N_STATES; curr=curr+1 ) {
      // Compute likelihood HMM is in current state and where it came from.
      prev = 0;
      min_p = llike[t-1][prev] +
              transition[prev*N_STATES+curr] +
              emission[curr*N_TOKENS+obs[t]];
      for( prev=1; prev<N_STATES; prev=prev+1 ) {
        p = llike[t-1][prev] +
            transition[prev*N_STATES+curr] +
            emission[curr*N_TOKENS+obs[t]];
        if( p<min_p ) {
          min_p = p;
        }
      }
      llike[t][curr] = min_p;
    }
  }

  // Identify end state
  min_s = 0;
  min_p = llike[N_OBS-1][min_s];
  for( s=1; s<N_STATES; s=s+1 ) {
    p = llike[N_OBS-1][s];
    if( p<min_p ) {
      min_p = p;
      min_s = s;
    }
  }
  path[N_OBS-1] = min_s;

  // Backtrack to recover full path
  for( t=N_OBS-2; t>=0; t=t-1 ) {
    min_s = 0;
    min_p = llike[t][min_s] + transition[min_s*N_STATES+path[t+1]];
    for( s=1; s<N_STATES; s=s+1 ) {
      p = llike[t][s] + transition[s*N_STATES+path[t+1]];
      if( p<min_p ) {
        min_p = p;
        min_s = s;
      }
    }
    path[t] = min_s;
  }

  return 0;
}

