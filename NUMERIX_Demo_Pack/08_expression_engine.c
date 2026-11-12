
#include "numerix.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    char equation[256];
    double lower, upper;

    numerix_expression *expression = NULL;
    numerix_expression_callback_context context;
    numerix_options options;
    numerix_result result;
    numerix_error error;

                                  
    printf("Enter equation: ");

    if (fgets(equation, sizeof(equation), stdin) == NULL)
    {
        printf("Input error.\n");
        return 1;
    }

    equation[strcspn(equation, "\n")] = '\0';

                                
    numerix_status status = numerix_expression_compile(
        equation, &expression, &error
    );

    if (status != NUMERIX_STATUS_SUCCESS)
    {
        printf("Expression error: %s\n", error.message);
        return 1;
    }

                                  
    printf("Enter lower limit: ");
    if (scanf("%lf", &lower) != 1)
    {
        printf("Invalid lower limit.\n");
        numerix_expression_destroy(expression);
        return 1;
    }

    printf("Enter upper limit: ");
    if (scanf("%lf", &upper) != 1)
    {
        printf("Invalid upper limit.\n");
        numerix_expression_destroy(expression);
        return 1;
    }

                           
    if (lower >= upper)
    {
        printf("Invalid interval.\n");
        numerix_expression_destroy(expression);
        return 1;
    }

                                        
    status = numerix_expression_callback_context_init(
        &context, expression, &error
    );

    if (status != NUMERIX_STATUS_SUCCESS)
    {
        printf("Callback error: %s\n", error.message);
        numerix_expression_destroy(expression);
        return 1;
    }

                                      
    numerix_options_init(&options);

                                        
    status = numerix_root_brent(
        numerix_expression_callback,
        &context,
        lower,
        upper,
        &options,
        &result,
        &error
    );

    if (status == NUMERIX_STATUS_SUCCESS)
    {
        printf("\nEquation: %s\n", equation);
        printf("Root found: %.10f\n", result.value);
        printf("Residual: %.10e\n", result.residual);
        printf("Iterations: %zu\n", result.iterations);
    }
    else
    {
        printf("Root finding failed: %s\n", error.message);
    }

                                  
    numerix_expression_destroy(expression);

    return status == NUMERIX_STATUS_SUCCESS ? 0 : 1;
}
















