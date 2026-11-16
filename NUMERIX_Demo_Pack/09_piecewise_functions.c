
#include "numerix.h"
#include <stdio.h>

int main(void)
{
    numerix_piecewise_function *f = NULL;
    numerix_error error;
    numerix_options options;
    numerix_result result;
    numerix_status status;

    status = numerix_piecewise_create(&f, &error);

    if (status != NUMERIX_STATUS_SUCCESS)
        goto fail;

    status = numerix_piecewise_add_expression(
        f, 0.0, 1.0, 1, 0, "x - 0.5", &error
    );

    if (status != NUMERIX_STATUS_SUCCESS)
        goto fail;

    status = numerix_piecewise_add_expression(
        f, 1.0, 2.0, 1, 0, "x - 1.5", &error
    );

    if (status != NUMERIX_STATUS_SUCCESS)
        goto fail;

    status = numerix_piecewise_add_expression(
        f, 2.0, 3.0, 1, 1, "x - 2.5", &error
    );

    if (status != NUMERIX_STATUS_SUCCESS)
        goto fail;

    numerix_options_init(&options);

    printf("NUMERIX: Piecewise Root Finding\n\n");

    status = numerix_root_brent(
        numerix_piecewise_callback,
        f, 0.0, 1.0,
        &options, &result, &error
    );

    if (status != NUMERIX_STATUS_SUCCESS)
        goto fail;

    printf("Root 1: %.10f\n", result.value);

    status = numerix_root_brent(
        numerix_piecewise_callback,
        f, 1.0, 2.0,
        &options, &result, &error
    );

    if (status != NUMERIX_STATUS_SUCCESS)
        goto fail;

    printf("Root 2: %.10f\n", result.value);

    status = numerix_root_brent(
        numerix_piecewise_callback,
        f, 2.0, 3.0,
        &options, &result, &error
    );

    if (status != NUMERIX_STATUS_SUCCESS)
        goto fail;

    printf("Root 3: %.10f\n", result.value);

    numerix_piecewise_destroy(f);
    return 0;

fail:
    fprintf(stderr, "Piecewise root-finding error: %s\n",
            error.message);

    numerix_piecewise_destroy(f);
    return 1;
}
