#define NI 5
#define NJ 5
#define NK 5
#define NL 5
#define NM 5
#define N 5

// #define NI 2
// #define NJ 2
// #define NK 2
// #define NL 2
// #define NM 2
// #define N 2

int A[NI][NK], B[NK][NJ], C[NJ][NM],
                 D[NM][NL],  E[NI][NJ],
                 F[NJ][NL],  G[NI][NL];

int kernel_3mm(int q) {
  int i=0,j=0,k=0,m=0,l=0;
  int add0 = 0, add1 = 0;
  for ( i = 0; i < NI; i=i+1) {
    for ( j = 0; j < NJ; j=j+1) {
      //E[i][j] = 0;
      add0 = 0;
      for ( k = 0; k < NK; k=k+1)
          add0 = add0 + A[i][k] * B[k][j];
      E[i][j] = add0;
    }
  }

  for ( j = 0; j < NJ; j=j+1) {
    for ( l = 0; l < NL; l=l+1) {
      //F[j][l] = 0;
      add1 = 0;
      for ( m = 0; m < NM; m=m+1)
          add1 = add1 + C[j][m] * D[m][l];
      F[j][l] = add1;
    }
  }

  for ( i = 0; i < NI; i=i+1) {
    for ( l = 0; l < NL; l=l+1) {
      //G[i][l] = 0;
      add0 = 0;
      for ( j = 0; j < NJ; j=j+1)
          add0 = add0 + E[i][j] * F[j][l];
      G[i][l] = add0;
    }
  }
  return 0;
}

// int main(void) {
//   in_int_t A[NI][NK];
//   in_int_t B[NK][NJ];
//   in_int_t C[NJ][NM];
//   in_int_t D[NM][NL];
//   inout_int_t E[NI][NJ];
//   inout_int_t F[NJ][NL];
//   inout_int_t G[NI][NL];

//   for (unsigned i = 0; i < NI; ++i) {
//     for (unsigned k = 0; k < NK; ++k)
//       A[i][k] = rand() % 10;
//     for (unsigned j = 0; j < NJ; ++j)
//       E[i][j] = rand() % 10;
//     for (unsigned l = 0; l < NL; ++l)
//       G[i][l] = rand() % 10;
//   }

//   for (unsigned j = 0; j < NJ; ++j) {
//     for (unsigned m = 0; m < NM; ++m)
//       C[j][m] = rand() % 10;
//     for (unsigned l = 0; l < NL; ++l)
//       F[j][l] = rand() % 10;
//   }

//   for (unsigned k = 0; k < NK; ++k) {
//     for (unsigned j = 0; j < NJ; ++j)
//       B[k][j] = rand() % 10;
//   }

//   for (unsigned m = 0; m < NM; ++m) {
//     for (unsigned l = 0; l < NL; ++l)
//       D[m][l] = rand() % 10;
//   }

//   CALL_KERNEL(kernel_3mm, A, B, C, D, E, F, G);
//   return 0;
// }
