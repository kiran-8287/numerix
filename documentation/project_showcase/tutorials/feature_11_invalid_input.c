#include "numerix.h"
#include <stdio.h>

static double f(double x, void *d) { (void)d; return x * x - 2.0; }

int main(void)
{
    numerix_options options;
    numerix_result result;
    numerix_error error;
    numerix_status status;

    numerix_options_init(&options);

    status = numerix_root_bisection(f, NULL, 2.0, 1.0, &options, &result, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        printf("Correctly rejected: %s (%s)\n",
               numerix_status_string(status), error.message);
    }
    return 0;
}
