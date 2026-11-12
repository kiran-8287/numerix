#include "numerix.h"
#include <stdio.h>

static double quadratic(double x, void *data)
{
    (void)data;
    return x * x - 4.0;
}

int main(void)
{
    numerix_options options;
    numerix_result result;
    numerix_error error;
    numerix_status status;

    numerix_options_init(&options);
    status = numerix_root_brent(
        quadratic, NULL, 0.0, 3.0, &options, &result, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "callback solve failed: %s\n", error.message);
        return 1;
    }

    printf("Callback root: %.12f\n", result.value);
    return 0;
}
