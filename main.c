#include "numerix.h"

#include <stdio.h>

static double example_function(double x, void *user_data)
{
    (void)user_data;
    return (x - 1.0) * (x - 2.0) * (x - 4.0);
}

int main(void)
{
    numerix_recommendation_request request = {0};
    numerix_root_discovery_options options;
    numerix_root_search_report report;
    numerix_error error;
    numerix_status status;
    size_t index;

    request.category = NUMERIX_PROBLEM_ROOT_FINDING;
    request.representation = NUMERIX_REPRESENTATION_CALLBACK;
    request.function = example_function;

    numerix_root_discovery_options_init(&options);
    options.initial_panels = 48U;

    puts("NUMERIX multiple-root search");
    puts("f(x) = (x - 1)(x - 2)(x - 4), interval [0, 5]");

    status = numerix_root_find_all(
        &request, 0.0, 5.0, &options, &report, &error);

    printf("Search status: %s\n", numerix_status_string(status));
    if (status != NUMERIX_STATUS_SUCCESS &&
        status != NUMERIX_STATUS_LIMIT_REACHED) {
        fprintf(stderr, "Root search failed: %s\n", error.message);
        numerix_root_search_report_destroy(&report);
        return 1;
    }

    printf("Roots found: %zu\n", report.root_count);
    for (index = 0; index < report.root_count; ++index) {
        const numerix_discovered_root *root = &report.roots[index];

        printf("  root %zu: x = %.12g, residual = %.3g\n",
               index + 1U,
               root->result.value,
               root->result.residual);
    }

    printf("Function evaluations: %zu\n", report.function_evaluations);
    if (report.unresolved_count > 0U) {
        printf("Unresolved intervals: %zu\n", report.unresolved_count);
    }
    if (report.search_inconclusive) {
        puts("Search is inconclusive; completeness is not guaranteed.");
    }

    numerix_root_search_report_destroy(&report);
    return status == NUMERIX_STATUS_SUCCESS ? 0 : 1;
}
