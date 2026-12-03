
#define N 1000

int get_tanh(float* A, int* addr) {
  int i = 0;
  int address = 0;
  float result=0.0, beta=0.0;

  for (i = 0; i < N; i=i+1) {

    address = addr[i];
    beta = A[address];

    if (beta >= 1.0) {
      result = 1.0;
    } else {
      result = ((beta * beta + 19.52381) * beta * beta + 3.704762) * beta;
    }
    A[address] = result;
  }
  return 0;
}

// int main(void) {
//   inout_float_t A[1000];
//   in_int_t addr[1000];

//   for (int i = 0; i < 1000; ++i) {
//     A[i] = (float)i;
//     addr[i] = i;

//     if (i % 100 == 0)
//       A[i] = 0;
//   }

//   CALL_KERNEL(get_tanh, A, addr);
// }
