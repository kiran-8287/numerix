#include "numerix.h"
#include <stdio.h>
static double f(double x, void *data) { (void)data; return x*x + 3.0*x + 2.0; }
int main(void) {
    numerix_options options; numerix_result result; numerix_error error;
    numerix_options_init(&options);
    numerix_status status = numerix_diff_central(f, NULL, 2.0, 1e-4, &options, &result, &error);
    if (status != NUMERIX_STATUS_SUCCESS) { 
        fprintf(stderr, "Differentiation error: %s\n", error.message); 
        return 1; }
    printf("f(x) = x^2 + 3x + 2 at x=2\nCentral difference derivative: %.10f\nExact derivative: 7\n", result.value);
    return 0;
}
