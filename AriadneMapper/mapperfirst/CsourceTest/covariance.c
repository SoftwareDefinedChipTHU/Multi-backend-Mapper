
#define AMOUNT_OF_TEST 1
#define N 32

int data[N][N];
int symmat[N][N];
int mean[N];

int covariance(int q) {
  int i=0, j=0, j1=0, j2=0;
  int x = 0;
  int float_n = N;

  /* Determine mean of column vectors of input data matrix */
  for (j = 0; j < N; j=j+1) {
    x = 0;
    for (i = 0; i < N; i=i+1)
      x = x + data[i][j];
    mean[j] = x / float_n;
  }

  /* Center the column vectors. */
  for (i = 0; i < N; i=i+1)
    for (j = 0; j < N; j=j+1)
      data[i][j] = data[i][j] - mean[j];

  /* Calculate the m * m covariance matrix. */
  for (j1 = 0; j1 < N;  j1=j1+1)
    for (j2 = j1; j2 < N;  j2=j2+1) {
      x = 0;
      for (i = 0; i < N; i=i+1)
        x = x + data[i][j1] * data[i][j2];

      symmat[j1][j2] = x;
      symmat[j2][j1] = x;
    }
    return 0;
}

// int main(void) {
//   inout_int_t data[N][N];
//   out_int_t symmat[N][N];
//   out_int_t mean[N];

//   for (int i = 0; i < N; ++i) {
//     for (int j = 0; j < N; ++j) {
//       data[i][j] = rand() % 100;
//     }
//   }

//   CALL_KERNEL(covariance, data, symmat, mean);
// }
