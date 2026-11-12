#include "numerix.h"
#include <stdio.h>

int main(void)
{
    numerix_vector *vector = NULL;
    numerix_error error;
    numerix_status status = numerix_vector_create(3, &vector, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "vector creation failed: %s\n", error.message);
        return 1;
    }

    puts("Created a 3-element NUMERIX vector.");
    numerix_vector_destroy(vector);
    puts("Destroyed the vector.");
    return 0;
}
