#define FFT_SIZE 256

int fft(double* real, double* img, double* real_twid, double* img_twid,int msize) {
    int even=0, odd=0, span=0,  rootindex=0;
    int l = 0;

    double temp=0;
    int log = 0;
    
    

    for (span = msize >> 1; span; span = span >> 1) {
        
        for (odd = span; odd < msize; odd=odd+1) {
            odd = odd | span;
            even = odd ^ span;

            temp = real[even] + real[odd];
            real[odd] = real[even] - real[odd];
            real[even] = temp;

            temp = img[even] + img[odd];
            img[odd] = img[even] - img[odd];
            img[even] = temp;
            
            rootindex = (even << log) & (msize - 1);
            if (rootindex) {
                temp = real_twid[rootindex] * real[odd] - img_twid[rootindex] * img[odd];
                img[odd] = real_twid[rootindex] * img[odd] + img_twid[rootindex] * real[odd];
                real[odd] = temp;
            }
            log = log + 1;
        }
        
    }
    return 0;
}