#include "numerix.h"
#include <math.h>
#include <stdio.h>

int main(void)
{
    numerix_piecewise_function *function = NULL;
    numerix_piecewise_boundary_report report;
    numerix_result result;
    numerix_error error;
    numerix_status status;
    double value;

    status = numerix_piecewise_create(&function, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "create failed: %s\n", error.message);
        return 1;
    }

    status = numerix_piecewise_add_expression(
        function, -INFINITY, 0.0, 0, 0, "x^2", &error);
    if (status == NUMERIX_STATUS_SUCCESS) {
        status = numerix_piecewise_add_expression(
            function, 0.0, INFINITY, 1, 0, "2*x", &error);
    }
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "add segment failed: %s\n", error.message);
        numerix_piecewise_destroy(function);
        return 1;
    }

    status = numerix_piecewise_evaluate(function, -2.0, &value, &error);
    if (status == NUMERIX_STATUS_SUCCESS) printf("f(-2) = %.6f\n", value);
    status = numerix_piecewise_evaluate(function, 0.0, &value, &error);
    if (status == NUMERIX_STATUS_SUCCESS) printf("f(0) = %.6f\n", value);

    status = numerix_piecewise_analyze_boundary(function, 0.0, NULL, &report, &error);
    if (status == NUMERIX_STATUS_SUCCESS) {
        printf("Boundary x=0: type=%d confidence=%d\n",
               (int)report.type, (int)report.confidence);
    }

    status = numerix_piecewise_integrate_trapezoid(
        function, -2.0, 2.0, 100, NULL, &result, &error);
    if (status == NUMERIX_STATUS_SUCCESS) {
        printf("Integral on [-2, 2] = %.8f\n", result.value);
    }

    numerix_piecewise_destroy(function);
    return 0;
}
