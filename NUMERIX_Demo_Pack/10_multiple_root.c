
#include "numerix.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#define MAX_ROOTS 100
#define SCAN_STEPS 1000
#define ROOT_TOLERANCE 1e-10
#define DUPLICATE_TOLERANCE 1e-7

                                                          
static void add_root(double roots[], size_t *root_count, double root)
{
    for (size_t i = 0; i < *root_count; i++) {
        if (fabs(roots[i] - root) < DUPLICATE_TOLERANCE) {
            return;
        }
    }

    if (*root_count < MAX_ROOTS) {
        roots[(*root_count)++] = root;
    }
}

int main(void)
{
    char equation[256];
    double lower, upper;

    numerix_expression *expression = NULL;
    numerix_expression_callback_context context;
    numerix_options options;
    numerix_result result;
    numerix_error error;

    double roots[MAX_ROOTS];
    size_t root_count = 0;

                                          
    printf("====================================\n");
    printf("       NUMERIX MULTIPLE ROOT FINDER\n");
    printf("====================================\n");

    printf("Enter equation (example: (x-1)*(x-2)*(x-3)): ");

    if (fgets(equation, sizeof(equation), stdin) == NULL) {
        printf("Error reading equation.\n");
        return 1;
    }

    equation[strcspn(equation, "\n")] = '\0';

                                              
    numerix_status status =
        numerix_expression_compile(equation, &expression, &error);

    if (status != NUMERIX_STATUS_SUCCESS) {
        printf("Expression error: %s\n", error.message);
        return 1;
    }

                                   
    printf("Enter lower limit: ");

    if (scanf("%lf", &lower) != 1) {
        printf("Invalid lower limit.\n");
        numerix_expression_destroy(expression);
        return 1;
    }

    printf("Enter upper limit: ");

    if (scanf("%lf", &upper) != 1 || lower >= upper) {
        printf("Invalid interval.\n");
        numerix_expression_destroy(expression);
        return 1;
    }

                                                     
    status = numerix_expression_callback_context_init(
        &context, expression, &error
    );

    if (status != NUMERIX_STATUS_SUCCESS) {
        printf("Callback initialization error: %s\n", error.message);
        numerix_expression_destroy(expression);
        return 1;
    }

                                          
    numerix_options_init(&options);

                                                    
    double step = (upper - lower) / SCAN_STEPS;

    double a = lower;
    double fa = numerix_expression_callback(a, &context);

    status = numerix_expression_callback_status(&context);

    int have_previous = (status == NUMERIX_STATUS_SUCCESS);

                                   
    if (have_previous && fabs(fa) < ROOT_TOLERANCE) {
        add_root(roots, &root_count, a);
    }

                                               
    for (int i = 1; i <= SCAN_STEPS; i++) {

        double b = lower + i * step;

                                                           
        double fb = numerix_expression_callback(b, &context);

        status = numerix_expression_callback_status(&context);

                                                            
        if (status != NUMERIX_STATUS_SUCCESS) {
            have_previous = 0;
            continue;
        }

                                                               
        if (fabs(fb) < ROOT_TOLERANCE) {
            add_root(roots, &root_count, b);
        }

                                                                       
        if (have_previous &&
            ((fa < 0.0 && fb > 0.0) ||
             (fa > 0.0 && fb < 0.0))) {

                                                       
            status = numerix_root_brent(
                numerix_expression_callback,
                &context,
                a,
                b,
                &options,
                &result,
                &error
            );

            if (status == NUMERIX_STATUS_SUCCESS) {
                add_root(roots, &root_count, result.value);
            }
        }

                                             
        a = b;
        fa = fb;
        have_previous = 1;
    }

                              
    printf("\n====================================\n");
    printf("             RESULTS\n");
    printf("====================================\n");

    printf("Equation: %s\n", equation);
    printf("Search interval: [%.6f, %.6f]\n", lower, upper);
    printf("Roots found: %zu\n\n", root_count);

    for (size_t i = 0; i < root_count; i++) {
        printf("Root %zu: %.10f\n", i + 1, roots[i]);
    }

    if (root_count == 0) {
        printf("No roots detected in the given interval.\n");
    }

    printf("\n====================================\n");

                                   
    numerix_expression_destroy(expression);

    return 0;
}
