#define N 100

int x[N];
int y[N];
int a[N][N];

int triangular(int n) {
  int i=0,k=0;
  int add0=0;
  for (i = N - 1; i >= 1; i = i - 1) {
      add0 = y[i];
      //if (i - 1 >= 0) {
          for (k = i - 1; k >= 0; k = k - 1)
              add0 = add0 - a[k][i] * x[i];
      //}
      y[i] = add0;
  }
  return 0;
}

// int main(void) {
//   in_int_t x[N];
//   in_int_t n;
//   inout_int_t a[N][N];

//   n = N;
//   for (int i = 0; i < N; ++i) {
//     x[i] = rand() % 100;
//     for (int y = 0; y < N; ++y)
//       a[y][i] = rand() % 100;
//   }

//   CALL_KERNEL(triangular, x, n, a);
//   return 0;
// }
