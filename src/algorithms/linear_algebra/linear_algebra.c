#include "numerix.h"
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static numerix_status bad(numerix_error *error, numerix_status status,
                          const char *message)
{
    numerix_error_set(error, status, message);
    return status;
}
static int vecok(const numerix_vector *vector)
{
    size_t index;

    if (vector == NULL || vector->data == NULL || vector->size == 0U) {
        return 0;
    }
    for (index = 0; index < vector->size; ++index) {
        if (!isfinite(vector->data[index])) {
            return 0;
        }
    }
    return 1;
}

static int matok(const numerix_matrix *matrix)
{
    size_t index;
    size_t element_count;

    if (matrix == NULL || matrix->data == NULL || matrix->rows == 0U ||
        matrix->columns == 0U || matrix->rows > SIZE_MAX / matrix->columns) {
        return 0;
    }
    element_count = matrix->rows * matrix->columns;
    for (index = 0; index < element_count; ++index) {
        if (!isfinite(matrix->data[index])) {
            return 0;
        }
    }
    return 1;
}

numerix_status numerix_vector_create(
    size_t size, numerix_vector **out, numerix_error *error)
{
    numerix_vector *vector;

    if (out == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "vector output required");
    }
    *out = NULL;
    if (size == 0U || size > SIZE_MAX / sizeof(double)) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "invalid vector size");
    }

    vector = malloc(sizeof(*vector));
    if (vector == NULL) {
        return bad(error, NUMERIX_STATUS_ALLOCATION_FAILURE,
                   "vector allocation failed");
    }
    vector->data = calloc(size, sizeof(double));
    if (vector->data == NULL) {
        free(vector);
        return bad(error, NUMERIX_STATUS_ALLOCATION_FAILURE,
                   "vector data allocation failed");
    }

    vector->size = size;
    *out = vector;
    numerix_error_clear(error);
    return NUMERIX_STATUS_SUCCESS;
}

void numerix_vector_destroy(numerix_vector *vector)
{
    if (vector != NULL) {
        free(vector->data);
        free(vector);
    }
}

numerix_status numerix_vector_copy(
    const numerix_vector *source, numerix_vector **out,
    numerix_error *error)
{
    numerix_status status;

    if (out == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "vector output required");
    }
    *out = NULL;
    if (!vecok(source)) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "invalid vector");
    }

    status = numerix_vector_create(source->size, out, error);
    if (status == NUMERIX_STATUS_SUCCESS) {
        memcpy((*out)->data, source->data, source->size * sizeof(double));
    }
    return status;
}

static numerix_status vbin(
    const numerix_vector *left, const numerix_vector *right,
    numerix_vector **out, numerix_error *error, double sign)
{
    size_t index;
    numerix_status status;

    if (out == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "vector output required");
    }
    *out = NULL;
    if (!vecok(left) || !vecok(right) || left->size != right->size) {
        return bad(error, NUMERIX_STATUS_INVALID_DIMENSIONS,
                   "vectors must be valid and have equal sizes");
    }

    status = numerix_vector_create(left->size, out, error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        return status;
    }
    for (index = 0; index < left->size; ++index) {
        (*out)->data[index] = left->data[index] + sign * right->data[index];
        if (!isfinite((*out)->data[index])) {
            numerix_vector_destroy(*out);
            *out = NULL;
            return bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                       "vector operation overflow");
        }
    }
    return NUMERIX_STATUS_SUCCESS;
}

numerix_status numerix_vector_add(
    const numerix_vector *left, const numerix_vector *right,
    numerix_vector **out, numerix_error *error)
{
    return vbin(left, right, out, error, 1.0);
}

numerix_status numerix_vector_subtract(
    const numerix_vector *left, const numerix_vector *right,
    numerix_vector **out, numerix_error *error)
{
    return vbin(left, right, out, error, -1.0);
}

numerix_status numerix_vector_scale(
    const numerix_vector *source, double scalar, numerix_vector **out,
    numerix_error *error)
{
    size_t index;
    numerix_status status;

    if (out == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "vector output required");
    }
    *out = NULL;
    if (!vecok(source) || !isfinite(scalar)) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "invalid vector or scalar");
    }

    status = numerix_vector_create(source->size, out, error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        return status;
    }
    for (index = 0; index < source->size; ++index) {
        (*out)->data[index] = source->data[index] * scalar;
        if (!isfinite((*out)->data[index])) {
            numerix_vector_destroy(*out);
            *out = NULL;
            return bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                       "vector scaling overflow");
        }
    }
    return NUMERIX_STATUS_SUCCESS;
}

numerix_status numerix_vector_dot(
    const numerix_vector *left, const numerix_vector *right, double *out,
    numerix_error *error)
{
    size_t index;
    double sum = 0.0;
    double compensation = 0.0;
    double adjusted_value;
    double next_sum;

    if (!vecok(left) || !vecok(right) || left->size != right->size ||
        out == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_DIMENSIONS,
                   "invalid vectors or output");
    }
    for (index = 0; index < left->size; ++index) {
        adjusted_value = left->data[index] * right->data[index] - compensation;
        next_sum = sum + adjusted_value;
        compensation = (next_sum - sum) - adjusted_value;
        sum = next_sum;
    }
    if (!isfinite(sum)) {
        return bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                   "dot product overflow");
    }

    *out = sum;
    numerix_error_clear(error);
    return NUMERIX_STATUS_SUCCESS;
}
double numerix_vector_norm2(const numerix_vector *vector)
{
    size_t index;
    double scale = 0.0;
    double sum_squares = 1.0;

    if (!vecok(vector)) {
        return NAN;
    }
    for (index = 0; index < vector->size; ++index) {
        double value = fabs(vector->data[index]);

        if (value != 0.0) {
            if (scale < value) {
                double ratio = scale / value;

                sum_squares = 1.0 + sum_squares * ratio * ratio;
                scale = value;
            } else {
                double ratio = value / scale;

                sum_squares += ratio * ratio;
            }
        }
    }
    return scale == 0.0 ? 0.0 : scale * sqrt(sum_squares);
}
double numerix_vector_norm_inf(const numerix_vector *vector)
{
    size_t index;
    double maximum = 0.0;

    if (!vecok(vector)) {
        return NAN;
    }
    for (index = 0; index < vector->size; ++index) {
        if (fabs(vector->data[index]) > maximum) {
            maximum = fabs(vector->data[index]);
        }
    }
    return maximum;
}

numerix_status numerix_matrix_create(
    size_t rows, size_t columns, numerix_matrix **out,
    numerix_error *error)
{
    numerix_matrix *matrix;
    size_t element_count;

    if (out == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "matrix output required");
    }
    *out = NULL;
    if (rows == 0U || columns == 0U || rows > SIZE_MAX / columns ||
        (element_count = rows * columns) > SIZE_MAX / sizeof(double)) {
        return bad(error, NUMERIX_STATUS_INVALID_DIMENSIONS,
                   "invalid matrix dimensions");
    }

    matrix = malloc(sizeof(*matrix));
    if (matrix == NULL) {
        return bad(error, NUMERIX_STATUS_ALLOCATION_FAILURE,
                   "matrix allocation failed");
    }
    matrix->data = calloc(element_count, sizeof(double));
    if (matrix->data == NULL) {
        free(matrix);
        return bad(error, NUMERIX_STATUS_ALLOCATION_FAILURE,
                   "matrix data allocation failed");
    }

    matrix->rows = rows;
    matrix->columns = columns;
    *out = matrix;
    numerix_error_clear(error);
    return NUMERIX_STATUS_SUCCESS;
}

void numerix_matrix_destroy(numerix_matrix *matrix)
{
    if (matrix != NULL) {
        free(matrix->data);
        free(matrix);
    }
}

numerix_status numerix_matrix_copy(
    const numerix_matrix *source, numerix_matrix **out,
    numerix_error *error)
{
    numerix_status status;

    if (out == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "matrix output required");
    }
    *out = NULL;
    if (!matok(source)) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "invalid matrix");
    }

    status = numerix_matrix_create(source->rows, source->columns, out, error);
    if (status == NUMERIX_STATUS_SUCCESS) {
        memcpy((*out)->data, source->data,
               source->rows * source->columns * sizeof(double));
    }
    return status;
}

static numerix_status mbin(
    const numerix_matrix *left, const numerix_matrix *right,
    numerix_matrix **out, numerix_error *error, double sign)
{
    size_t index;
    size_t element_count;
    numerix_status status;

    if (out == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "matrix output required");
    }
    *out = NULL;
    if (!matok(left) || !matok(right) || left->rows != right->rows ||
        left->columns != right->columns) {
        return bad(error, NUMERIX_STATUS_INVALID_DIMENSIONS,
                   "matrices must have equal dimensions");
    }

    status = numerix_matrix_create(left->rows, left->columns, out, error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        return status;
    }
    element_count = left->rows * left->columns;
    for (index = 0; index < element_count; ++index) {
        (*out)->data[index] = left->data[index] + sign * right->data[index];
        if (!isfinite((*out)->data[index])) {
            numerix_matrix_destroy(*out);
            *out = NULL;
            return bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                       "matrix operation overflow");
        }
    }
    return NUMERIX_STATUS_SUCCESS;
}

numerix_status numerix_matrix_add(
    const numerix_matrix *left, const numerix_matrix *right,
    numerix_matrix **out, numerix_error *error)
{
    return mbin(left, right, out, error, 1.0);
}

numerix_status numerix_matrix_subtract(
    const numerix_matrix *left, const numerix_matrix *right,
    numerix_matrix **out, numerix_error *error)
{
    return mbin(left, right, out, error, -1.0);
}

numerix_status numerix_matrix_scale(
    const numerix_matrix *source, double scalar, numerix_matrix **out,
    numerix_error *error)
{
    size_t index;
    size_t element_count;
    numerix_status status;

    if (out == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "matrix output required");
    }
    *out = NULL;
    if (!matok(source) || !isfinite(scalar)) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "invalid matrix or scalar");
    }

    status = numerix_matrix_create(source->rows, source->columns, out, error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        return status;
    }
    element_count = source->rows * source->columns;
    for (index = 0; index < element_count; ++index) {
        (*out)->data[index] = source->data[index] * scalar;
        if (!isfinite((*out)->data[index])) {
            numerix_matrix_destroy(*out);
            *out = NULL;
            return bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                       "matrix scaling overflow");
        }
    }
    return NUMERIX_STATUS_SUCCESS;
}

numerix_status numerix_matrix_multiply(
    const numerix_matrix *left, const numerix_matrix *right,
    numerix_matrix **out, numerix_error *error)
{
    size_t row;
    size_t column;
    size_t inner;
    size_t element_count;
    numerix_status status;

    if (out == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "matrix output required");
    }
    *out = NULL;
    if (!matok(left) || !matok(right) || left->columns != right->rows) {
        return bad(error, NUMERIX_STATUS_INVALID_DIMENSIONS,
                   "incompatible matrix dimensions");
    }

    status = numerix_matrix_create(left->rows, right->columns, out, error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        return status;
    }
    for (row = 0; row < left->rows; ++row) {
        for (inner = 0; inner < left->columns; ++inner) {
            for (column = 0; column < right->columns; ++column) {
                (*out)->data[row * right->columns + column] +=
                    left->data[row * left->columns + inner] *
                    right->data[inner * right->columns + column];
            }
        }
    }

    element_count = left->rows * right->columns;
    for (row = 0; row < element_count; ++row) {
        if (!isfinite((*out)->data[row])) {
            numerix_matrix_destroy(*out);
            *out = NULL;
            return bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                       "matrix product overflow");
        }
    }
    return NUMERIX_STATUS_SUCCESS;
}

numerix_status numerix_matrix_transpose(
    const numerix_matrix *source, numerix_matrix **out,
    numerix_error *error)
{
    size_t row;
    size_t column;
    numerix_status status;

    if (out == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "output required");
    }
    *out = NULL;
    if (!matok(source)) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "invalid matrix");
    }

    status = numerix_matrix_create(source->columns, source->rows, out, error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        return status;
    }
    for (row = 0; row < source->rows; ++row) {
        for (column = 0; column < source->columns; ++column) {
            (*out)->data[column * source->rows + row] =
                source->data[row * source->columns + column];
        }
    }
    return NUMERIX_STATUS_SUCCESS;
}

numerix_status numerix_matrix_vector_multiply(
    const numerix_matrix *matrix, const numerix_vector *vector,
    numerix_vector **out, numerix_error *error)
{
    size_t row;
    size_t column;
    numerix_status status;

    if (out == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT, "output required");
    }
    *out = NULL;
    if (!matok(matrix) || !vecok(vector) || matrix->columns != vector->size) {
        return bad(error, NUMERIX_STATUS_INVALID_DIMENSIONS,
                   "incompatible matrix and vector");
    }

    status = numerix_vector_create(matrix->rows, out, error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        return status;
    }
    for (row = 0; row < matrix->rows; ++row) {
        for (column = 0; column < matrix->columns; ++column) {
            (*out)->data[row] +=
                matrix->data[row * matrix->columns + column] *
                vector->data[column];
        }
        if (!isfinite((*out)->data[row])) {
            numerix_vector_destroy(*out);
            *out = NULL;
            return bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                       "matrix-vector product overflow");
        }
    }
    return NUMERIX_STATUS_SUCCESS;
}

static numerix_status lu_raw(const numerix_matrix *matrix, double absolute_tolerance,
                             numerix_lu *lu, numerix_error *error)
{
    size_t dimension;
    size_t row;
    size_t column;
    size_t pivot_column;
    size_t pivot_row;
    double *row_scale = NULL;
    double relative_threshold;
    numerix_status status = NUMERIX_STATUS_SUCCESS;
    const char *failure_message;

    (void)absolute_tolerance;
    memset(lu, 0, sizeof(*lu));
    if (!matok(matrix) || matrix->rows != matrix->columns) {
        return bad(error, NUMERIX_STATUS_INVALID_DIMENSIONS,
                   "LU requires a square matrix");
    }
    dimension = matrix->rows;
    if (dimension > SIZE_MAX / sizeof(double) ||
        dimension > SIZE_MAX / sizeof(size_t) ||
        dimension > SIZE_MAX / dimension ||
        dimension * dimension > SIZE_MAX / sizeof(double)) {
        return bad(error, NUMERIX_STATUS_INVALID_DIMENSIONS, "matrix too large");
    }
    lu->data = malloc(dimension * dimension * sizeof(double));
    lu->permutation = malloc(dimension * sizeof(size_t));
    row_scale = malloc(dimension * sizeof(double));
    if (lu->data == NULL || lu->permutation == NULL || row_scale == NULL) {
        free(row_scale);
        numerix_lu_destroy(lu);
        return bad(error, NUMERIX_STATUS_ALLOCATION_FAILURE, "LU allocation failed");
    }
    memcpy(lu->data, matrix->data, dimension * dimension * sizeof(double));
    lu->size = dimension;
    lu->sign = 1;
    relative_threshold = DBL_EPSILON * (double)dimension;
    lu->threshold = relative_threshold;
    for (row = 0; row < dimension; ++row) {
        row_scale[row] = 0.0;
        lu->permutation[row] = row;
        for (column = 0; column < dimension; ++column) {
            double magnitude = fabs(matrix->data[row * dimension + column]);

            if (magnitude > row_scale[row]) {
                row_scale[row] = magnitude;
            }
        }
    }
    for (pivot_column = 0; pivot_column < dimension; ++pivot_column) {
        double best_quality = row_scale[pivot_column] == 0.0 ? 0.0 :
            fabs(lu->data[pivot_column * dimension + pivot_column]) /
                row_scale[pivot_column];

        pivot_row = pivot_column;
        for (row = pivot_column + 1U; row < dimension; ++row) {
            double quality = row_scale[row] == 0.0 ? 0.0 :
                fabs(lu->data[row * dimension + pivot_column]) / row_scale[row];

            if (quality > best_quality) {
                best_quality = quality;
                pivot_row = row;
            }
        }
        if (best_quality <= relative_threshold) {
            status = NUMERIX_STATUS_SINGULAR_MATRIX;
            failure_message = "matrix has a zero or numerically negligible scaled pivot";
            goto cleanup;
        }
        if (pivot_row != pivot_column) {
            size_t permutation;
            double scale;

            for (column = 0; column < dimension; ++column) {
                double element = lu->data[pivot_column * dimension + column];

                lu->data[pivot_column * dimension + column] =
                    lu->data[pivot_row * dimension + column];
                lu->data[pivot_row * dimension + column] = element;
            }
            permutation = lu->permutation[pivot_column];
            lu->permutation[pivot_column] = lu->permutation[pivot_row];
            lu->permutation[pivot_row] = permutation;
            scale = row_scale[pivot_column];
            row_scale[pivot_column] = row_scale[pivot_row];
            row_scale[pivot_row] = scale;
            lu->sign = -lu->sign;
        }
        for (row = pivot_column + 1U; row < dimension; ++row) {
            double multiplier = lu->data[row * dimension + pivot_column] /
                lu->data[pivot_column * dimension + pivot_column];

            if (!isfinite(multiplier)) {
                status = NUMERIX_STATUS_NUMERICAL_FAILURE;
                failure_message = "non-finite LU elimination multiplier";
                goto cleanup;
            }
            lu->data[row * dimension + pivot_column] = multiplier;
            for (column = pivot_column + 1U; column < dimension; ++column) {
                double product = multiplier *
                    lu->data[pivot_column * dimension + column];
                double updated = lu->data[row * dimension + column] - product;

                if (!isfinite(product) || !isfinite(updated)) {
                    status = NUMERIX_STATUS_NUMERICAL_FAILURE;
                    failure_message = "non-finite LU factor during elimination";
                    goto cleanup;
                }
                lu->data[row * dimension + column] = updated;
            }
        }
    }
    free(row_scale);
    numerix_error_clear(error);
    return NUMERIX_STATUS_SUCCESS;

cleanup:
    free(row_scale);
    numerix_lu_destroy(lu);
    return bad(error, status, failure_message);
}
void numerix_lu_destroy(numerix_lu *lu)
{
    if (lu != NULL) {
        free(lu->data);
        free(lu->permutation);
        memset(lu, 0, sizeof(*lu));
    }
}

numerix_status numerix_lu_decompose(
    const numerix_matrix *matrix, const numerix_options *options,
    numerix_lu *lu, numerix_error *error)
{
    numerix_options normalized_options;
    numerix_status status;

    if (lu == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "LU output is required");
    }
    memset(lu, 0, sizeof(*lu));
    if (options != NULL) {
        normalized_options = *options;
    } else {
        numerix_options_init(&normalized_options);
    }

    status = numerix_options_validate(&normalized_options, error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        return status;
    }
    return lu_raw(matrix, normalized_options.absolute_tolerance, lu, error);
}
numerix_status numerix_lu_solve(const numerix_lu *lu, const numerix_vector *right,
                               numerix_vector **solution, numerix_error *error)
{
    size_t row;
    size_t column;
    size_t dimension;
    numerix_status status;

    if (solution == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT, "solution output required");
    }
    *solution = NULL;
    if (lu == NULL || lu->data == NULL || lu->permutation == NULL ||
        !vecok(right) || right->size != lu->size) {
        return bad(error, NUMERIX_STATUS_INVALID_DIMENSIONS,
                   "invalid LU decomposition or right-hand side");
    }
    dimension = lu->size;
    for (row = 0; row < dimension; ++row) {
        if (lu->permutation[row] >= dimension) {
            return bad(error, NUMERIX_STATUS_INVALID_INPUT, "invalid LU permutation");
        }
    }
    status = numerix_vector_create(dimension, solution, error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        return status;
    }
    for (row = 0; row < dimension; ++row) {
        double value = right->data[lu->permutation[row]];

        for (column = 0; column < row; ++column) {
            value -= lu->data[row * dimension + column] * (*solution)->data[column];
        }
        (*solution)->data[row] = value;
    }
    for (row = dimension; row-- > 0U;) {
        double value = (*solution)->data[row];

        for (column = row + 1U; column < dimension; ++column) {
            value -= lu->data[row * dimension + column] * (*solution)->data[column];
        }
        if (lu->data[row * dimension + row] == 0.0) {
            numerix_vector_destroy(*solution);
            *solution = NULL;
            return bad(error, NUMERIX_STATUS_SINGULAR_MATRIX, "singular LU diagonal");
        }
        if (!isfinite(lu->data[row * dimension + row])) {
            numerix_vector_destroy(*solution);
            *solution = NULL;
            return bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                       "non-finite LU diagonal");
        }
        (*solution)->data[row] = value / lu->data[row * dimension + row];
        if (!isfinite((*solution)->data[row])) {
            numerix_vector_destroy(*solution);
            *solution = NULL;
            return bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE, "non-finite solution");
        }
    }
    numerix_error_clear(error);
    return NUMERIX_STATUS_SUCCESS;
}
static numerix_status residual_norm(
    const numerix_matrix *matrix, const numerix_vector *solution,
    const numerix_vector *right, double *out, numerix_error *error)
{
    size_t row;
    size_t column;
    double norm = 0.0;

    if (out == NULL) {
        return NUMERIX_STATUS_SUCCESS;
    }
    for (row = 0; row < matrix->rows; ++row) {
        double value = -right->data[row];

        for (column = 0; column < matrix->columns; ++column) {
            value += matrix->data[row * matrix->columns + column] *
                     solution->data[column];
        }
        if (fabs(value) > norm) {
            norm = fabs(value);
        }
    }
    *out = norm;
    if (!isfinite(norm)) {
        return bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                   "residual overflow");
    }
    return NUMERIX_STATUS_SUCCESS;
}

numerix_status numerix_linear_solve_gaussian(
    const numerix_matrix *matrix, const numerix_vector *right,
    const numerix_options *options, numerix_vector **solution,
    double *residual, numerix_error *error)
{
    numerix_lu lu;
    numerix_options normalized_options;
    numerix_status status;

    if (solution == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "solution output required");
    }
    *solution = NULL;
    if (!matok(matrix) || !vecok(right) || matrix->rows != matrix->columns ||
        right->size != matrix->rows) {
        return bad(error, NUMERIX_STATUS_INVALID_DIMENSIONS,
                   "linear system must be square and dimensionally compatible");
    }
    if (options != NULL) {
        normalized_options = *options;
    } else {
        numerix_options_init(&normalized_options);
    }

    status = numerix_options_validate(&normalized_options, error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        return status;
    }
    status = lu_raw(matrix, normalized_options.absolute_tolerance, &lu, error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        return status;
    }
    status = numerix_lu_solve(&lu, right, solution, error);
    numerix_lu_destroy(&lu);
    if (status == NUMERIX_STATUS_SUCCESS) {
        status = residual_norm(matrix, *solution, right, residual, error);
    }
    return status;
}
numerix_status numerix_linear_solve_gauss_jordan(const numerix_matrix *matrix,
                                                 const numerix_vector *right,
                                                 const numerix_options *options,
                                                 numerix_vector **solution,
                                                 double *residual,
                                                 numerix_error *error)
{
    numerix_matrix *work = NULL;
    numerix_vector *values = NULL;
    numerix_options configured;
    double *row_scale = NULL;
    double relative_threshold;
    size_t dimension;
    size_t row;
    size_t column;
    size_t pivot_column;
    numerix_status status;

    if (solution == NULL) {
        return bad(error, NUMERIX_STATUS_INVALID_ARGUMENT,
                   "solution output required");
    }
    *solution = NULL;
    if (!matok(matrix) || !vecok(right) || matrix->rows != matrix->columns ||
        right->size != matrix->rows) {
        return bad(error, NUMERIX_STATUS_INVALID_DIMENSIONS,
                   "linear system must be square and dimensionally compatible");
    }
    if (options != NULL) {
        configured = *options;
    } else {
        numerix_options_init(&configured);
    }
    status = numerix_options_validate(&configured, error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        return status;
    }
    dimension = matrix->rows;
    status = numerix_matrix_create(dimension, dimension, &work, error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        return status;
    }
    status = numerix_vector_copy(right, &values, error);
    if (status != NUMERIX_STATUS_SUCCESS) {
        numerix_matrix_destroy(work);
        return status;
    }
    row_scale = malloc(dimension * sizeof(double));
    if (row_scale == NULL) {
        status = bad(error, NUMERIX_STATUS_ALLOCATION_FAILURE,
                     "Gauss-Jordan row-scale allocation failed");
        goto cleanup;
    }
    memcpy(work->data, matrix->data,
           dimension * dimension * sizeof(double));
    relative_threshold = DBL_EPSILON * (double)dimension;
    for (row = 0; row < dimension; ++row) {
        row_scale[row] = 0.0;
        for (column = 0; column < dimension; ++column) {
            double magnitude = fabs(matrix->data[row * dimension + column]);

            if (magnitude > row_scale[row]) {
                row_scale[row] = magnitude;
            }
        }
    }
    for (pivot_column = 0; pivot_column < dimension; ++pivot_column) {
        size_t pivot_row = pivot_column;
        double best_quality = row_scale[pivot_row] == 0.0 ? 0.0 :
            fabs(work->data[pivot_row * dimension + pivot_column]) /
                row_scale[pivot_row];
        double pivot;

        for (row = pivot_column + 1U; row < dimension; ++row) {
            double quality = row_scale[row] == 0.0 ? 0.0 :
                fabs(work->data[row * dimension + pivot_column]) / row_scale[row];

            if (quality > best_quality) {
                best_quality = quality;
                pivot_row = row;
            }
        }
        if (best_quality <= relative_threshold) {
            status = bad(error, NUMERIX_STATUS_SINGULAR_MATRIX,
                         "singular or numerically negligible scaled pivot in Gauss-Jordan elimination");
            goto cleanup;
        }
        if (pivot_row != pivot_column) {
            double scale;
            double value;

            for (column = 0; column < dimension; ++column) {
                value = work->data[pivot_column * dimension + column];
                work->data[pivot_column * dimension + column] =
                    work->data[pivot_row * dimension + column];
                work->data[pivot_row * dimension + column] = value;
            }
            value = values->data[pivot_column];
            values->data[pivot_column] = values->data[pivot_row];
            values->data[pivot_row] = value;
            scale = row_scale[pivot_column];
            row_scale[pivot_column] = row_scale[pivot_row];
            row_scale[pivot_row] = scale;
        }
        pivot = work->data[pivot_column * dimension + pivot_column];
        if (!isfinite(pivot) || pivot == 0.0) {
            status = bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                         "invalid Gauss-Jordan pivot");
            goto cleanup;
        }
        for (column = 0; column < dimension; ++column) {
            work->data[pivot_column * dimension + column] /= pivot;
            if (!isfinite(work->data[pivot_column * dimension + column])) {
                status = bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                             "non-finite Gauss-Jordan normalized row");
                goto cleanup;
            }
        }
        values->data[pivot_column] /= pivot;
        if (!isfinite(values->data[pivot_column])) {
            status = bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                         "non-finite Gauss-Jordan right-hand side");
            goto cleanup;
        }
        for (row = 0; row < dimension; ++row) {
            double factor;

            if (row == pivot_column) {
                continue;
            }
            factor = work->data[row * dimension + pivot_column];
            for (column = 0; column < dimension; ++column) {
                double updated = work->data[row * dimension + column] -
                    factor * work->data[pivot_column * dimension + column];

                if (!isfinite(updated)) {
                    status = bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                                 "non-finite Gauss-Jordan elimination value");
                    goto cleanup;
                }
                work->data[row * dimension + column] = updated;
            }
            values->data[row] -= factor * values->data[pivot_column];
            if (!isfinite(values->data[row])) {
                status = bad(error, NUMERIX_STATUS_NUMERICAL_FAILURE,
                             "non-finite Gauss-Jordan solution value");
                goto cleanup;
            }
        }
    }
    *solution = values;
    values = NULL;
    status = residual_norm(matrix, *solution, right, residual, error);

cleanup:
    free(row_scale);
    numerix_matrix_destroy(work);
    numerix_vector_destroy(values);
    return status;
}
