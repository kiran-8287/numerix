#include "numerix.h"
#include <stdio.h>
#include <string.h>

static double f(double x, void *d) { (void)d; return (x - 1.0) * (x - 2.0) * (x - 4.0); }

int main(void)
{
    numerix_recommendation_request request;
    numerix_root_discovery_options options;
    numerix_root_search_report report;
    numerix_error error;
    numerix_status status;
    size_t i;

    memset(&request, 0, sizeof(request));
    request.category = NUMERIX_PROBLEM_ROOT_FINDING;
    request.representation = NUMERIX_REPRESENTATION_CALLBACK;
    request.function = f;

    numerix_root_discovery_options_init(&options);
    options.initial_panels = 48;

    status = numerix_root_find_all(&request, 0.0, 5.0, &options, &report, &error);
    if (status != NUMERIX_STATUS_SUCCESS && status != NUMERIX_STATUS_LIMIT_REACHED) {
        fprintf(stderr, "search failed: %s\n", error.message);
        return 1;
    }

    printf("%zu roots found\n", report.root_count);
    for (i = 0; i < report.root_count; ++i) {
        printf("  x = %.12g, |f(x)| = %.3g\n",
               report.roots[i].result.value,
               report.roots[i].diagnostics.absolute_residual);
    }
    if (report.unresolved_count > 0)
        printf("%zu unresolved intervals\n", report.unresolved_count);
    if (report.search_inconclusive)
        puts("Completeness is not guaranteed for arbitrary functions.");

    numerix_root_search_report_destroy(&report);
    return 0;
}
