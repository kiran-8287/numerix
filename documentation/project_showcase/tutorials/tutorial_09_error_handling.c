#include "numerix.h"

#include <math.h>
#include <stdio.h>


static double f(double x, void *user_data)
{
    (void)user_data;
    return x * x - 4.0;
}

int main(void)
{
    numerix_options options;
    numerix_result result;
    numerix_error error;
    numerix_status status;

    numerix_options_init(&options);


    status = numerix_root_brent(f, NULL, 3.0, 4.0, &options, &result, &error);
    if (status == NUMERIX_STATUS_SUCCESS)
    {
        fprintf(stderr, "Unexpected success: root = %.10f\n", result.value);
        return 1;
    }

    printf("Status:     %s\n", numerix_status_string(status));
    printf("Error code: %d\n", (int)error.code);
    printf("Message:    %s\n", error.message);




    puts("Failure handled correctly: no root was produced, no resources leaked.");


    puts("A silent failure would have printed a garbage root value instead of");
    puts("rejecting the invalid bracket. Always check the returned status.");

    return 0;
}
