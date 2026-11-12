#include "numerix.h"
#include <math.h>
#include <stdio.h>

static double my_function(double x, void *user_data)
{
    (void)user_data;
    return sin(x);
}

int main(void)
{
    numerix_options options;
    numerix_result result;
    numerix_error error;
    numerix_status status;

    numerix_options_init(&options);
    status = numerix_integrate_adaptive_simpson(
        my_function, NULL, 0.0, 3.14159265358979323846,
        &options, 24, &result, &error);

    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "integration failed: %s\n", error.message);
        return 1;
    }

    printf("Integral of sin(x) 0→pi: %.10f (expected 2.0000000000)\n", result.value);
    return 0;
}
