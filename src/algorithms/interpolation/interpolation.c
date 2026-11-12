#include "numerix.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
static numerix_status fail(numerix_error *error, numerix_status status,
                           const char *message)
{
    numerix_error_set(error, status, message);
    return status;
}
typedef struct scaled_number {
    double significand;
    int exponent;
} scaled_number;

static scaled_number scaled_difference(double left, double right)
{
    scaled_number result = {0.0, 0};
    double scale = fmax(fabs(left), fabs(right));

    if (scale != 0.0) {
        int scale_exponent;
        int difference_exponent;
        double normalized_left;
        double normalized_right;
        double normalized_difference;

        (void)frexp(scale, &scale_exponent);
        normalized_left = scalbn(left, -scale_exponent);
        normalized_right = scalbn(right, -scale_exponent);
        normalized_difference = normalized_left - normalized_right;
        result.significand = frexp(normalized_difference,
                                   &difference_exponent);
        result.exponent = scale_exponent + difference_exponent;
    }
    return result;
}

static scaled_number scaled_product(scaled_number left, double right)
{
    scaled_number result = {0.0, 0};
    int right_exponent;
    int product_exponent;
    double right_significand;

    if (left.significand == 0.0 || right == 0.0) {
        return result;
    }
    right_significand = frexp(right, &right_exponent);
    result.significand = frexp(left.significand * right_significand,
                               &product_exponent);
    result.exponent = left.exponent + right_exponent + product_exponent;
    return result;
}

static scaled_number scaled_sum(scaled_number left, scaled_number right)
{
    scaled_number result;
    int exponent;
    int adjustment;
    double sum;

    if (left.significand == 0.0) {
        return right;
    }
    if (right.significand == 0.0) {
        return left;
    }
    exponent = left.exponent > right.exponent ? left.exponent : right.exponent;
    sum = scalbn(left.significand, left.exponent - exponent) +
          scalbn(right.significand, right.exponent - exponent);
    if (sum == 0.0) {
        result.significand = 0.0;
        result.exponent = 0;
        return result;
    }
    result.significand = frexp(sum, &adjustment);
    result.exponent = exponent + adjustment;
    return result;
}

static double scaled_quotient(scaled_number numerator,
                              scaled_number denominator)
{
    double quotient_significand;
    int quotient_exponent;

    if (numerator.significand == 0.0) {
        return 0.0;
    }
    quotient_significand = frexp(numerator.significand / denominator.significand,
                                 &quotient_exponent);
    return scalbn(quotient_significand,
                  numerator.exponent - denominator.exponent + quotient_exponent);
}
static numerix_status validate(
    const double *x, const double *y, size_t count, double query,
    int allow_extrapolation, numerix_error *error,
    double *minimum, double *maximum)
{
    size_t index;
    size_t previous;

    if (x == NULL || y == NULL || count < 2U || !isfinite(query)) {
        return fail(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                    "at least two finite data points and a finite query are required");
    }

    *minimum = x[0];
    *maximum = x[0];
    for (index = 0; index < count; ++index) {
        if (!isfinite(x[index]) || !isfinite(y[index])) {
            return fail(error, NUMERIX_STATUS_INVALID_INPUT,
                        "interpolation data must be finite");
        }
        if (x[index] < *minimum) {
            *minimum = x[index];
        }
        if (x[index] > *maximum) {
            *maximum = x[index];
        }
        for (previous = 0; previous < index; ++previous) {
            if (x[index] == x[previous]) {
                return fail(error, NUMERIX_STATUS_INVALID_INPUT,
                            "duplicate interpolation abscissas");
            }
        }
    }

    if (!allow_extrapolation &&
        (query < *minimum || query > *maximum)) {
        return fail(error, NUMERIX_STATUS_INVALID_INPUT,
                    "query outside data range; enable extrapolation explicitly");
    }
    return NUMERIX_STATUS_SUCCESS;
}

numerix_status numerix_interp_linear(double x0, double y0, double x1, double y1,
                                     double x, numerix_result *result,
                                     numerix_error *error)
{
    scaled_number denominator;
    scaled_number left_term;
    scaled_number right_term;
    scaled_number numerator;
    double value;

    if (result == NULL) {
        return fail(error, NUMERIX_STATUS_INVALID_ARGUMENT, "result required");
    }
    memset(result, 0, sizeof(*result));
    result->estimated_error = NAN;
    result->residual = NAN;
    result->algorithm = "linear_interpolation";
    if (!isfinite(x0) || !isfinite(x1) || !isfinite(y0) || !isfinite(y1) ||
        !isfinite(x) || x0 == x1) {
        result->status = NUMERIX_STATUS_INVALID_ARGUMENT;
        return fail(error, result->status,
                    "finite data and distinct abscissas required");
    }

    denominator = scaled_difference(x1, x0);
    left_term = scaled_product(scaled_difference(x1, x), y0);
    right_term = scaled_product(scaled_difference(x, x0), y1);
    numerator = scaled_sum(left_term, right_term);
    value = scaled_quotient(numerator, denominator);
    result->value = value;
    if (!isfinite(value)) {
        result->status = NUMERIX_STATUS_NUMERICAL_FAILURE;
        return fail(error, result->status, "interpolation result is not representable");
    }
    result->status = NUMERIX_STATUS_SUCCESS;
    result->function_evaluations = 0U;
    numerix_error_clear(error);
    return NUMERIX_STATUS_SUCCESS;
}
numerix_status numerix_interp_lagrange(
    const double *x, const double *y, size_t count, double query,
    int allow_extrapolation, numerix_result *result, numerix_error *error)
{
    size_t index;
    size_t other;
    double minimum;
    double maximum;
    double sum = 0.0;
    double compensation = 0.0;
    numerix_status status;

    if (result == NULL) {
        return fail(error, NUMERIX_STATUS_INVALID_ARGUMENT, "result required");
    }
    memset(result, 0, sizeof(*result));
    result->estimated_error = NAN;
    result->residual = NAN;
    result->algorithm = "lagrange_interpolation";

    status = validate(x, y, count, query, allow_extrapolation,
                      error, &minimum, &maximum);
    if (status != NUMERIX_STATUS_SUCCESS) {
        result->status = status;
        return status;
    }

    for (index = 0; index < count; ++index) {
        double term = y[index];
        double adjusted_term;
        double next_sum;

        for (other = 0; other < count; ++other) {
            if (other != index) {
                term *= (query - x[other]) / (x[index] - x[other]);
            }
        }
        adjusted_term = term - compensation;
        next_sum = sum + adjusted_term;
        compensation = (next_sum - sum) - adjusted_term;
        sum = next_sum;
    }

    if (!isfinite(sum)) {
        result->status = NUMERIX_STATUS_NUMERICAL_FAILURE;
        return fail(error, result->status,
                    "interpolating polynomial overflow");
    }
    result->value = sum;
    result->status = NUMERIX_STATUS_SUCCESS;
    result->iterations = count;
    numerix_error_clear(error);
    return NUMERIX_STATUS_SUCCESS;
}

numerix_status numerix_interp_newton_create(
    const double *x, const double *y, size_t count,
    numerix_interpolant *interpolant, numerix_error *error)
{
    size_t order;
    size_t index;
    double minimum;
    double maximum;
    numerix_status status;

    if (interpolant == NULL) {
        return fail(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                    "interpolant output required");
    }
    memset(interpolant, 0, sizeof(*interpolant));
    status = validate(x, y, count, x != NULL ? x[0] : NAN, 1,
                      error, &minimum, &maximum);
    if (status != NUMERIX_STATUS_SUCCESS) {
        return status;
    }
    if (count > SIZE_MAX / sizeof(double)) {
        return fail(error, NUMERIX_STATUS_INVALID_DIMENSIONS,
                    "too many data points");
    }

    interpolant->x = malloc(count * sizeof(double));
    interpolant->coefficients = malloc(count * sizeof(double));
    if (interpolant->x == NULL || interpolant->coefficients == NULL) {
        numerix_interpolant_destroy(interpolant);
        return fail(error, NUMERIX_STATUS_ALLOCATION_FAILURE,
                    "interpolant allocation failed");
    }
    memcpy(interpolant->x, x, count * sizeof(double));
    memcpy(interpolant->coefficients, y, count * sizeof(double));
    interpolant->size = count;
    interpolant->minimum = minimum;
    interpolant->maximum = maximum;

    for (order = 1; order < count; ++order) {
        for (index = count; index-- > order;) {
            double denominator = x[index] - x[index - order];

            interpolant->coefficients[index] =
                (interpolant->coefficients[index] -
                 interpolant->coefficients[index - 1U]) / denominator;
            if (!isfinite(interpolant->coefficients[index])) {
                numerix_interpolant_destroy(interpolant);
                return fail(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                            "divided difference overflow");
            }
        }
    }

    numerix_error_clear(error);
    return NUMERIX_STATUS_SUCCESS;
}

numerix_status numerix_interp_newton_evaluate(
    const numerix_interpolant *interpolant, double query,
    int allow_extrapolation, numerix_result *result, numerix_error *error)
{
    size_t index;
    double value;

    if (result == NULL) {
        return fail(error, NUMERIX_STATUS_INVALID_ARGUMENT, "result required");
    }
    memset(result, 0, sizeof(*result));
    result->estimated_error = NAN;
    result->residual = NAN;
    result->algorithm = "newton_divided_difference";

    if (interpolant == NULL || interpolant->x == NULL ||
        interpolant->coefficients == NULL || interpolant->size < 2U ||
        !isfinite(query)) {
        result->status = NUMERIX_STATUS_INVALID_ARGUMENT;
        return fail(error, result->status, "invalid interpolant or query");
    }
    if (!allow_extrapolation &&
        (query < interpolant->minimum || query > interpolant->maximum)) {
        result->status = NUMERIX_STATUS_INVALID_INPUT;
        return fail(error, result->status, "query outside data range");
    }

    value = interpolant->coefficients[interpolant->size - 1U];
    for (index = interpolant->size - 1U; index-- > 0U;) {
        value = value * (query - interpolant->x[index]) +
                interpolant->coefficients[index];
    }
    if (!isfinite(value)) {
        result->status = NUMERIX_STATUS_NUMERICAL_FAILURE;
        return fail(error, result->status, "polynomial evaluation overflow");
    }

    result->value = value;
    result->iterations = interpolant->size - 1U;
    result->status = NUMERIX_STATUS_SUCCESS;
    numerix_error_clear(error);
    return NUMERIX_STATUS_SUCCESS;
}

void numerix_interpolant_destroy(numerix_interpolant *interpolant)
{
    if (interpolant != NULL) {
        free(interpolant->x);
        free(interpolant->coefficients);
        memset(interpolant, 0, sizeof(*interpolant));
    }
}
