
#include "numerix.h"
#include <stdio.h>
#include <math.h>

static double pw_function(double x, void *data)
{
    numerix_piecewise_function *f = data;
    double value = NAN;
    numerix_error error;

    numerix_status status =
        numerix_piecewise_evaluate(f, x, &value, &error);

    if (status != NUMERIX_STATUS_SUCCESS)
        return NAN;

    return value;
}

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
        f, 0.0, 1.0, 1, 0, "x - 0.5", &error);
    if (status != NUMERIX_STATUS_SUCCESS)
        goto fail;

    status = numerix_piecewise_add_expression(
        f, 1.0, 2.0, 1, 0, "x - 1.5", &error);
    if (status != NUMERIX_STATUS_SUCCESS)
        goto fail;

    status = numerix_piecewise_add_expression(
        f, 2.0, 3.0, 1, 1, "x - 2.5", &error);
    if (status != NUMERIX_STATUS_SUCCESS)
        goto fail;

    numerix_options_init(&options);

    printf("NUMERIX: Piecewise Root Finding\n\n");

    double lower[] = {0.1, 1.1, 2.1};
    double upper[] = {0.9, 1.9, 2.9};

    for (size_t i = 0; i < 3; i++)
    {
        status = numerix_root_brent(
            pw_function,
            f,
            lower[i],
            upper[i],
            &options,
            &result,
            &error
        );

        if (status != NUMERIX_STATUS_SUCCESS)
            goto fail;

        printf("Root %zu: %.10f\n", i + 1, result.value);
    }

    numerix_piecewise_destroy(f);
    return 0;

fail:
    fprintf(stderr, "Piecewise error: %s\n", error.message);
    numerix_piecewise_destroy(f);
    return 1;
}
