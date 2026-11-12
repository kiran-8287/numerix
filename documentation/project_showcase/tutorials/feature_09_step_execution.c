#include "numerix.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static double f(double x, void *d) { (void)d; return x * x - 2.0; }

static void on_step(numerix_managed_execution *exec,
                    const numerix_execution_step *step, void *ud)
{
    (void)exec; (void)ud;
    printf("step %zu: interval=[%.6f, %.6f], midpoint=%.6f, f=%.3e\n",
           step->number, step->interval_lower, step->interval_upper,
           step->midpoint, step->residual);
}

int main(void)
{
    numerix_recommendation_request request;
    numerix_managed_execution_options options;
    numerix_managed_execution *execution = NULL;
    numerix_execution_summary summary;
    numerix_error error;
    numerix_status status;

    memset(&request, 0, sizeof(request));
    request.category = NUMERIX_PROBLEM_ROOT_FINDING;
    request.representation = NUMERIX_REPRESENTATION_CALLBACK;
    request.function = f;
    request.problem.root.lower = 0.0;
    request.problem.root.upper = 2.0;
    request.problem.root.has_bracket = 1;

    memset(&options, 0, sizeof(options));
    options.root_selection.mode = NUMERIX_SELECTION_EXPLICIT;
    options.root_selection.explicit_algorithm = NUMERIX_ALGORITHM_BISECTION;
    options.step_callback = on_step;

    status = numerix_managed_execution_create(&request, &options, &execution, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "create failed: %s\n", error.message);
        return 1;
    }
    status = numerix_managed_execution_run(execution, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "run failed: %s\n", error.message);
        numerix_managed_execution_destroy(execution);
        return 1;
    }
    status = numerix_managed_execution_resume(execution, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "resume failed: %s\n", error.message);
        numerix_managed_execution_destroy(execution);
        return 1;
    }
    status = numerix_managed_execution_get_summary(execution, &summary, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "summary failed: %s\n", error.message);
        numerix_managed_execution_destroy(execution);
        return 1;
    }
    printf("root %.12f, %zu iterations, %zu evaluations\n",
           summary.result.value, summary.iterations, summary.function_evaluations);
    numerix_managed_execution_destroy(execution);
    return 0;
}
