#include <stdio.h>
#include <stdlib.h>
#include <sim_api.h>

int main(int argc, char *argv[]){
    if(argc < 2){
        printf("usage: %s <log_2 of graph size>\n", argv[0]);
        exit(1);
    }

    int s = atoi(argv[1]);

    if(s > 30){
        puts("too large");
        exit(1);
    }

    int size = 1 << s;

    int comp[size];
    for(int i = 0; i < size; i++){
        comp[i] = i + 1;
    }
    comp[size-1] = size-1;

    SimRoiStart();

    for(int i = 0; i < size; i++){
        while(comp[i] != comp[comp[i]]){
            comp[i] = comp[comp[i]];
        }
    }

    SimRoiEnd();

    int checksum=0;

    for(int i = 0; i < size; i++){
        checksum += comp[i];
    }

    printf("checksum: %d\n", checksum);

    return 0;
}
