

int mergesort(int* a, int* temp, int asize) {
    int start, stop;
    int i, m, from, mid, to;
    //int temp[asize];
    int i0 = 0;
    int j0 = 0;
    int k0 = 0;
    int tmp_j = 0;
    int tmp_i = 0;
    int finalend = 0;
    i = 0;
    m = 0;
    from = 0;
    mid = 0;
    to = 0;
    start = 0;
    stop = asize;

    for (m = 1; m < stop - start; m = 2 * m) {
        for (i = start; i < stop; i = i + 2 * m) {
            from = i;
            mid = i + m - 1;
            to = i + 2 * m - 1;
            if (to < stop) {
                finalend = to;
            }
            else {
                finalend = stop;
            }
            
                //merge(a, from, mid, stop);
            for (i0 = from; i0 <= mid; i0 = i0 + 1) {
                temp[i0] = a[i0];
            }

            for (j0 = mid + 1; j0 <= finalend; j0 = j0 + 1) {
                temp[mid + 1 + finalend - j0] = a[j0];
            }

            i0 = from;
            j0 = finalend;

            for (k0 = from; k0 <= finalend; k0 = k0 + 1) {
                tmp_j = temp[j0];
                tmp_i = temp[i0];
                if (tmp_j < tmp_i) {
                    a[k0] = tmp_j;
                    j0 = j0 - 1;
                }
                else {
                    a[k0] = tmp_i;
                    i0 = i0 + 1;
                }
            }
        }
    }
	return 0;
}
