#include "numerix.h"
#include <stdio.h>

int main(void) {
    numerix_matrix *a = NULL;
    numerix_vector *b = NULL, *x = NULL;
    numerix_error error;
    numerix_options options;
    double residual = 0.0;
    numerix_status status;

                                                            
    status = numerix_matrix_create(2, 2, &a, &error);
    if (status != NUMERIX_STATUS_SUCCESS) goto fail;
    status = numerix_vector_create(2, &b, &error);
    if (status != NUMERIX_STATUS_SUCCESS) goto fail;
    a->data[0] = 3; a->data[1] = 2;
    a->data[2] = 1; a->data[3] = 2;
    b->data[0] = 5; b->data[1] = 3;
    numerix_options_init(&options);
    status = numerix_linear_solve_gaussian(a, b, &options, &x, &residual, &error);
    if (status != NUMERIX_STATUS_SUCCESS) goto fail;
    printf("Gaussian elimination solution:\nx = %.8f\ny = %.8f\nResidual = %.3e\n", x->data[0], x->data[1], residual);
    numerix_vector_destroy(x); numerix_vector_destroy(b); numerix_matrix_destroy(a);
    return 0;
fail:
    fprintf(stderr, "Linear algebra error: %s\n", error.message);
    numerix_vector_destroy(x); numerix_vector_destroy(b); numerix_matrix_destroy(a);
    return 1;
}
