#include "numerix.h"
#include <stdio.h>
#include <string.h>

static double f(double x, void *data) { (void)data; return x*x - 5.0; }
static double df(double x, void *data) { (void)data; return 2.0*x; }

int main(void) {
    numerix_recommendation_request request;
    numerix_recommendation recommendation;
    numerix_root_selection_report report;
    numerix_result result;
    numerix_error error;
    numerix_status status;

    memset(&request, 0, sizeof(request));
    request.category = NUMERIX_PROBLEM_ROOT_FINDING;
    request.representation = NUMERIX_REPRESENTATION_CALLBACK;
    request.function = f;
    request.derivative = df;
    request.problem.root.lower = 2.0;
    request.problem.root.upper = 3.0;
    request.problem.root.initial = 2.5;
    request.problem.root.has_bracket = 1;
    request.problem.root.has_initial = 1;

    puts("NUMERIX: automatic root-finding recommendation");
    puts("Problem: f(x) = x^2 - 5, bracket [2, 3]");
    puts("User-selected algorithm: none\n");

    status = numerix_recommend_algorithm(&request, &recommendation, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "Recommendation error: %s\n", error.message); return 1;
    }
    printf("Recommended: %s\n", numerix_algorithm_name(recommendation.recommended_algorithm));
    printf("Reason: %s\n", recommendation.reason[0]);
    printf("Limitation: %s\n\n", recommendation.limitation[0]);

    status = numerix_root_solve_auto(&request, NULL, &result, &report, &error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        fprintf(stderr, "Automatic solve error: %s\n", error.message); return 1;
    }
    printf("Selected method: %s\n", numerix_algorithm_name(report.final_algorithm));
    printf("Root: %.12f\n", result.value);
    printf("Residual: %.3e\n", result.residual);
    printf("Iterations: %zu\n", report.total_iterations);
    printf("Function evaluations: %zu\n", report.total_function_evaluations);
    printf("Fallback used: %s\n", report.fallback_used ? "yes" : "no");
    return 0;
}
