int kernel(int* array, int len){
    int sum = 0;
    for(int i = 0; i < len; i++){
        sum = array[array[sum]];
    }
    return sum;
}