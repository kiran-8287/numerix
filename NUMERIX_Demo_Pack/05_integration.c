#include "numerix.h"
#include <stdio.h>
static double f(double x, void *data) { (void)data; return x*x; }
int main(void) {
    numerix_options options; numerix_result result; numerix_error error;
    numerix_options_init(&options);
    numerix_status status = numerix_integrate_simpson(f, NULL, 0.0, 1.0, 100, &options, &result, &error);
    if (status != NUMERIX_STATUS_SUCCESS) { fprintf(stderr, "Integration error: %s\n", error.message); return 1; }
    printf("Integral of x^2 from 0 to 1 (Simpson): %.12f\nExact value: %.12f\n", result.value, 1.0/3.0);
    return 0;
}
