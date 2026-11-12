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

    status = numerix_expression_compile("x^2 - 4", &expression, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "expression compile failed: %s\n", error.message);
        return 1;
    }
    status = numerix_expression_callback_context_init(&context, expression, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "context init failed: %s\n", error.message);
        numerix_expression_destroy(expression);
        return 1;
    }

    numerix_options_init(&options);
    status = numerix_root_brent(
        numerix_expression_callback, &context, 0.0, 3.0,
        &options, &result, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "expression solve failed: %s\n", error.message);
        numerix_expression_destroy(expression);
        return 1;
    }

    printf("Expression root: %.12f\n", result.value);
    numerix_expression_destroy(expression);
    return 0;
}
