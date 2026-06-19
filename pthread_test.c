#include <pthread.h>
#include <stdio.h>

#include <sim_api.h>

void* worker(void* arg) {
  printf("hello from pthread %ld\n", (long)arg);
  return NULL;
}

int main() {
  SimRoiStart();
  pthread_t t1, t2;
  pthread_create(&t1, NULL, worker, (void*)1);
  pthread_create(&t2, NULL, worker, (void*)2);
  pthread_join(t1, NULL);
  pthread_join(t2, NULL);
  SimRoiEnd();
  return 0;
}
