#include "numerix.h"
#include <math.h>
#include <stdio.h>

static double my_function(double x, void *user_data)
{
    (void)user_data;
    return x * x - 4.0;
}

static double my_derivative(double x, void *user_data)
{
    (void)user_data;
    return 2.0 * x;
}

int main(void)
{
    numerix_options options;
    numerix_result result;
    numerix_error error;
    numerix_status status;

    numerix_options_init(&options);
    options.maximum_iterations = 100;

    status = numerix_root_newton(
        my_function, my_derivative, NULL, 1.0,
        &options, &result, &error);

    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "Newton failed: %s\n", error.message);
        return 1;
    }

    printf("Newton root: %.12f\n", result.value);
    printf("Residual: %.3e\n", result.residual);
    printf("Iterations: %zu\n", result.iterations);
    printf("Evaluations: %zu\n", result.function_evaluations);
    printf("Algorithm: %s\n", result.algorithm ? result.algorithm : "(none)");
    return 0;
}
