#include <stdio.h>
#include <stthint.h> 

int main(void){
    int arr[10000];
    shint(arr, 10000 * sizeof(int));
    for(int i = 0; i < 10000; i++)
        arr[i] = i * 2 + 1;
    int s = 0;
    for(int i = 0; i < 10000; i++)
        s += arr[i];
    sunhint(arr);
    printf("checksum: %d\n", s);
}