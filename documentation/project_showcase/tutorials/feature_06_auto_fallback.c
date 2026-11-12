#include "numerix.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static double f(double x, void *d) { (void)d; return (x - 1.0) * (x - 1.0) * (x - 1.0) + 0.5; }
static double df(double x, void *d) { (void)d; return 3.0 * (x - 1.0) * (x - 1.0); }

int main(void)
{
    numerix_recommendation_request request;
    numerix_root_selection_options selection;
    numerix_root_selection_report report;
    numerix_result result;
    numerix_error error;
    numerix_status status;

    memset(&request, 0, sizeof(request));
    request.category = NUMERIX_PROBLEM_ROOT_FINDING;
    request.representation = NUMERIX_REPRESENTATION_CALLBACK;
    request.function = f;
    request.derivative = df;
    request.problem.root.lower = 0.0;
    request.problem.root.upper = 2.0;
    request.problem.root.initial = 1.0;
    request.problem.root.has_bracket = 1;
    request.problem.root.has_initial = 1;

    selection.mode = NUMERIX_SELECTION_EXPLICIT;
    selection.explicit_algorithm = NUMERIX_ALGORITHM_NEWTON;
    selection.enable_fallback = 1;

    status = numerix_root_solve_auto(&request, &selection, &result, &report, &error);
    if (status == NUMERIX_STATUS_SUCCESS) {
        printf("Fallback used after %s; final method %s found %.12f\n",
               numerix_algorithm_name(report.initially_selected),
               numerix_algorithm_name(report.final_algorithm),
               result.value);
    } else {
        fprintf(stderr, "auto solve failed: %s\n", error.message);
        return 1;
    }
    return 0;
}
