
// #define NX 2
// #define NY 2
// #define N 2
#define NX 20
#define NY 20
#define N 20

int A[N][N];

int atax(int* x, int* y,
          int* tmp) {
  int i=0, j=0;
  int t =0;

  for (i = 0; i < NX; i=i+1) {
    t = tmp[i];
    for (j = 0; j < NY; j=j+1)
    {
      t = t + A[i][j] * x[j];
    }
    for (j = 0; j < NY; j=j+1)
    {
      y[j] = y[j] + A[i][j] * t;
    }
    tmp[i] = t;
  }
  // for (i = 0; i < NX; i=i+1) {
  //   t = tmp[i];
  //   for (j = 0; j < NY; j=j+1)
  //   {
  //     t = t + x[j];
  //   }
  //   for (j = 0; j < NY; j=j+1)
  //   {
  //     y[j] = y[j] + t;
  //   }
  //   tmp[i] = t;
  // }
  return 0;
}

// int main(void) {
//   in_int_t A[N][N];
//   in_int_t x[N];
//   inout_int_t y[N];
//   inout_int_t tmp[N];

//   for (int i = 0; i < N; ++i) {
//     x[i] = rand() % 100;
//     y[i] = 0;
//     tmp[i] = 0;
//     for (int j = 0; j < N; ++j) {
//       A[i][j] = rand() % 100;
//     }
//   }

//   CALL_KERNEL(atax, A, x, y, tmp);
//   return 0;
// }
