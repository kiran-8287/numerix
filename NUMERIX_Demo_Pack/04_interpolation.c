#include "numerix.h"
#include <stdio.h>
int main(void) {
    const double x[] = {0.0, 1.0, 2.0, 3.0};
    const double y[] = {1.0, 3.0, 5.0, 7.0};
    numerix_result result; numerix_error error;
    numerix_status status = numerix_interp_lagrange(x, y, 4, 1.5, 0, &result, &error);
    if (status != NUMERIX_STATUS_SUCCESS) { fprintf(stderr, "Interpolation error: %s\n", error.message); return 1; }
    printf("Data: (0,1), (1,3), (2,5), (3,7)\nInterpolated value at x=1.5: %.10f\nExpected: 4\n", result.value);
    return 0;
}
