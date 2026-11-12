#include "numerix.h"
#include <stdio.h>
static numerix_status rhs(double x, const double *y, size_t dimension, double *dydx, void *data) {
    (void)x; (void)data;
    if (dimension != 1) return NUMERIX_STATUS_INVALID_ARGUMENT;
    dydx[0] = y[0];                                      
    return NUMERIX_STATUS_SUCCESS;
}
int main(void) {
    const double y0[] = {1.0}; numerix_ode_solution solution; numerix_error error;
    numerix_status status = numerix_ode_rk4(rhs, NULL, 0.0, y0, 1, 0.1, 10, &solution, &error);
    if (status != NUMERIX_STATUS_SUCCESS) { fprintf(stderr, "ODE error: %s\n", error.message); return 1; }
    size_t last = solution.points - 1;
    printf("ODE: dy/dx = y, y(0)=1\nRK4 approximation y(1): %.10f\nExact y(1): %.10f\nFunction evaluations: %zu\n", solution.y[last], 2.718281828459045, solution.function_evaluations);
    numerix_ode_solution_destroy(&solution);
    return 0;
}
