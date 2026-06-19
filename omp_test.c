#include <omp.h>
#include <stdio.h>
#include <sim_api.h>

int main() {
  SimRoiStart();

  #pragma omp parallel
  {
    printf("hello from thread %d / %d\n",
           omp_get_thread_num(), omp_get_num_threads());
  }
  SimRoiEnd();
  printf("Outside of roi\n");
  return 0;
}
