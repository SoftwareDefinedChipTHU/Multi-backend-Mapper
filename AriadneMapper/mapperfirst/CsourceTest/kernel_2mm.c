#define NI 10
#define NJ 10
#define NK 10
#define NL 10

// #define NI 2
// #define NJ 2
// #define NK 2
// #define NL 2
int tmp[NI][NJ];
int A[NI][NK]; 
int B[NK][NJ]; 
int C[NK][NL];
int D[NI][NL];

int kernel_2mm(int alpha, int beta) {
  int i=0,j=0,l=0,k=0;
  int add0 = 0, add1 = 0;
  for (i = 0; i < NI; i=i+1) {
    for ( j = 0; j < NJ; j=j+1) {
      //tmp[i][j] = 0;
      add0 = 0;
      for ( k = 0; k < NK; k=k+1)
          add0 = add0 + alpha * A[i][k] * B[k][j];
      tmp[i][j] = add0;
    }
  }

  for ( i = 0; i < NI; i=i+1) {
    for ( l = 0; l < NL; l=l+1) {
      //D[i][l] = D[i][l]*beta;
      add1= D[i][l] * beta;
      for ( k = 0; k < NJ; k=k+1)
          add1 = add1 + tmp[i][k] * C[k][l];
      D[i][l] = add1;
    }
  }
  return 0;
}

// int main(void) {
//   in_int_t alpha;
//   in_int_t beta;
//   inout_int_t tmp[NI][NJ];
//   in_int_t A[NI][NK];
//   in_int_t B[NK][NJ];
//   in_int_t C[NK][NL];
//   inout_int_t D[NI][NL];

//   alpha = rand();
//   beta = rand();
//   for (unsigned i = 0; i < NI; ++i) {
//     for (unsigned k = 0; k < NK; ++k)
//       A[i][k] = rand() % 100;
//     for (unsigned l = 0; l < NL; ++l)
//       D[i][l] = rand() % 100;
//   }

//   for (unsigned k = 0; k < NK; ++k) {
//     for (unsigned j = 0; j < NJ; ++j)
//       B[k][j] = rand() % 100;
//     for (unsigned l = 0; l < NL; ++l)
//       C[k][l] = rand() % 100;
//   }

//   CALL_KERNEL(kernel_2mm, alpha, beta, tmp, A, B, C, D);
//   return 0;
// }
