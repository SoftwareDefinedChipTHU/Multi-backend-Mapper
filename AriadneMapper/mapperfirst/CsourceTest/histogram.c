int histogram(int* feature, float* weight,float* hist, int n) {
    int i = 0;
    int m = 0;
    for ( i = 0; i < n; i=i+1) {
        m = feature[i];
        hist[m] = hist[m] + weight[i];
    }
    return 0;
}