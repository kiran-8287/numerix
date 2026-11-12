#include "numerix.h"
#include <stdio.h>
static double objective(double x, void *data) { (void)data; return (x - 3.0)*(x - 3.0) + 2.0; }
int main(void) {
    numerix_options options; numerix_result result; numerix_error error;
    numerix_options_init(&options);
    numerix_status status = numerix_optimize_golden_section(objective, NULL, 0.0, 6.0, &options, &result, &error);
    if (status != NUMERIX_STATUS_SUCCESS) { fprintf(stderr, "Optimization error: %s\n", error.message); return 1; }
    printf("Minimize g(x)=(x-3)^2+2 on [0,6]\nMinimum location: %.10f\nMinimum value: %.10f\n", result.value, objective(result.value, NULL));
    return 0;
}
