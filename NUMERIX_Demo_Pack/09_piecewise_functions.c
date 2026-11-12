#include "numerix.h"
#include <stdio.h>
int main(void) {
    numerix_piecewise_function *f = NULL; numerix_error error; numerix_options options; numerix_result result;
    numerix_status status = numerix_piecewise_create(&f, &error);
    if (status != NUMERIX_STATUS_SUCCESS) goto fail;
    status = numerix_piecewise_add_expression(f, 0.0, 1.0, 1, 0, "x^2", &error);
    if (status != NUMERIX_STATUS_SUCCESS) goto fail;
    status = numerix_piecewise_add_expression(f, 2.0, 1.0, 1, 0, "x^2", &error);
    if (status != NUMERIX_STATUS_SUCCESS) goto fail;
    numerix_options_init(&options);
    status = numerix_piecewise_integrate_trapezoid(f, 0.0, 2.0, 1000, &options, &result, &error);
    if (status != NUMERIX_STATUS_SUCCESS) goto fail;
    printf("Piecewise: x^2 on [0,1), 2x on [1,2]\nTrapezoidal integral: %.10f\nExact integral: %.10f\n", result.value, 10.0/3.0);
    numerix_piecewise_destroy(f); return 0;
fail:
    fprintf(stderr, "Piecewise error: %s\n", error.message);
    numerix_piecewise_destroy(f); return 1;
}
