#include "numerix.h"
#include <stdio.h>

int main(void)
{
    numerix_expression *expression = NULL;
    numerix_expression_callback_context context;
    numerix_options options;
    numerix_result result;
    numerix_error error;
    numerix_status status;

    status = numerix_expression_compile("sin(x)", &expression, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "compile failed: %s\n", error.message);
        return 1;
    }

    status = numerix_expression_callback_context_init(&context, expression, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "context init failed: %s\n", error.message);
        numerix_expression_destroy(expression);
        return 1;
    }

    numerix_options_init(&options);
    status = numerix_integrate_adaptive_simpson(
        numerix_expression_callback, &context, 0.0,
        3.14159265358979323846, &options, 24, &result, &error);

    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "integration failed: %s\n", error.message);
        numerix_expression_destroy(expression);
        return 1;
    }

    printf("Integral of sin(x) 0→pi: %.10f (expected 2.0000000000)\n", result.value);
    numerix_expression_destroy(expression);
    return 0;
}
