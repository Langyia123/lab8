
#define _GNU_SOURCE

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <errno.h>

#include "util.h"
#include "list.h"

void parse_file(FILE *f, int input[][2],
                int *n, int *PARTITION_SIZE) {

    // Read the initial memory partition size.
    if (fscanf(f, "%d", PARTITION_SIZE) != 1 ||
        *PARTITION_SIZE <= 0) {

        fprintf(stderr, "Error: Invalid partition size\n");
        exit(EXIT_FAILURE);
    }

    printf("PARTITION_SIZE = %d\n", *PARTITION_SIZE);

    // Read PID and requested block size.
    while (*n < 200 &&
           fscanf(f, "%d %d",
                  &input[*n][0],
                  &input[*n][1]) == 2) {

        *n += 1;
    }
}
