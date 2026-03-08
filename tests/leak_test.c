#include <stdio.h>
#include <stdlib.h>

void create_leak() {
  int *data = (int *)malloc(256);
  data[0] = 42;
  // Intentional memory leak by not freeing `data`
}

void double_free_example() {
  void *ptr = malloc(16);
  free(ptr);
  free(ptr); // Intentional double free
}

void invalid_free_example() {
  int x = 5;
  // We intentionally uncomment invalid free.
  // MemWatch should catch and skip system resolution using intercepts to
  // prevent abort.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfree-nonheap-object"
  free(&x);
#pragma GCC diagnostic pop
}

int main() {
  printf("Running MemWatch Test Program...\n");

  // Normal allocation (No leak)
  void *buffer = malloc(512);
  free(buffer);

  // Calling functions that trigger vulnerabilities
  create_leak();

  // Allocate another one to leak
  void *buffer2 = malloc(1024);

  // Double free and invalid free
  double_free_example();
  invalid_free_example();

  printf("Test program finished. MemWatch report will generate below.\n");
  return 0;
}
