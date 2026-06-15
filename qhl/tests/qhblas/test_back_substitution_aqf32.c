#if RUN_ON_HVX == 1
/**=============================================================================
@file
    test_forward_substitution_aqf32.c

@brief
    Accuracy test for qhblas_hvx_forward_substitution_aqf32 function

Copyright (c) 2021 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79

#include <stdio.h>
#include <stdlib.h>

#include "qhmath.h"
#include "qhblas_hvx.h"
#include "qhblas_test.h"
#include "hvx_internal.h"

#define M 300
#define TOLERANCE 0.001f

static float *input_mtx1;
static float *input_mtx2;
static float *output;
static float *ref_output;

void transpose(float *in, int row, int col)
{
    for(int i = 0; i < row; i++) {
        for(int j = 0; j < col; j++) {
            if(j>=i)
                continue;
            float temp = in[i*row+j];
            in[i*row+j] = in[j*row+i];
            in[j*row+i] = temp;
        }
    }
}


// generate m by m symmetric positive definite matrix
static void generate_input(uint32_t m)
{
    float lo = 1.0f;
    float hi = 2.0f;
    float random_value = 0;

    float *temp = (float*)malloc(sizeof(float)*M*M);


    for (size_t i = 0; i < m; i++)
    {
        for (size_t j = 0; j < m; j++)
        {
            if (j <= i)
            {
                random_value = (float)(lo + (hi - lo) * ((float)rand() / (float)RAND_MAX));
                temp[i * m + j] = random_value;
                temp[j * m + i] = random_value;
            }
        }
    }

    qhblas_hvx_cholesky_decomposition_af(temp, input_mtx1, m);
    transpose(input_mtx1, m, m);

    for(size_t i = 0; i < m; i++) {
        random_value = (float)(lo + (hi - lo) * ((float)rand() / (float)RAND_MAX));
        input_mtx2[i] = random_value;
    }
    free(temp);
}

static void generate_ref_output(uint32_t m)
{
  float s;

  for( int i = 0; i < m; i++) {
        s = 0;
        for( int j = 0; j < i; j++) {
            s = s + input_mtx1[i*m+j] * ref_output[j];
        }
        ref_output[ i] = ( input_mtx2[i] - s) / input_mtx1[i*m+i];
   }
}

static float convert_qf32_to_float_helper(qf32_t qf)
{
    qhl_hvx_vector_array temp_in;
    qhl_hvx_vector_array temp_out;
    temp_in.qf32_array[0] = qf;

    temp_out.vector = Q6_Vsf_equals_Vqf32(temp_in.vector);
    return temp_out.float32_array[0];
}

static qf32_t convert_float_to_qf32_helper(float sf)
{
    qhl_hvx_vector_array temp_in;
    qhl_hvx_vector_array temp_out;
    temp_in.float32_array[0] = sf;

    temp_out.vector = Q6_Vqf32_vadd_VsfVsf(temp_in.vector, Q6_V_vzero());
    return temp_out.qf32_array[0];
}


void convert_to_float(qf32_t *in, float *out, int row, int col)
{
    for(size_t i = 0; i < row; i++)
    {
        for(size_t j = 0; j < col; j++)
        {
            out[i*M+j] = convert_qf32_to_float_helper(in[i*M+j]);
        }
    }

}

void convert_to_qf32(float *in, qf32_t *out, int row, int col)
{
    for(size_t i = 0; i < row; i++)
    {
        for(size_t j = 0; j < col; j++)
        {
            out[i*M+j] = convert_float_to_qf32_helper(in[i*M+j]);
        }
    }

}

int main(void)
{
    float error = 0;
    uint32_t pass = 0;
    uint32_t fail = 0;

    float *in_mtx1 = (float*)malloc(sizeof(float) * M * M);
    float *in_mtx2 = (float*)malloc(sizeof(float)*M);
    float *op = (float*)malloc(sizeof(float)*M);
    float *ref_op = (float*)malloc(sizeof(float)*M);

    uint32_t *in_mtx1_qf32 = (uint32_t*)malloc(sizeof(uint32_t) * M * M);
    uint32_t *in_mtx2_qf32 = (uint32_t*)malloc(sizeof(uint32_t)*M);
    uint32_t *op_qf32 = (uint32_t*)malloc(sizeof(uint32_t)*M);

    input_mtx1 = in_mtx1;
    input_mtx2 = in_mtx2;
    output = op;
    ref_output = ref_op;

    printf("Test for qhblas_hvx_forward_substitution_aqf32 function:\n");

    for (uint32_t i = M; i <= M; ++i)
    {
        printf("Running accuracy tests for input matrix %dx%d...\n", i, i);

        generate_input(i);
        generate_ref_output(i);

        memset(output, 0, i * sizeof(uint32_t));
        convert_to_qf32(input_mtx1, in_mtx1_qf32, M, M);
        convert_to_qf32(input_mtx2, in_mtx2_qf32, 1, M);
        qhblas_hvx_back_substitution_aqf32(in_mtx1_qf32, in_mtx2_qf32, op_qf32, i);
        convert_to_float((uint32_t*)op_qf32, (float*)output, 1, M);

        for (uint32_t j = 0; j < i; ++j)
        {
            error = ref_output[j] - output[j];
            if (error < 0)
                error = -error;
            if (error > TOLERANCE)
            {
                printf("Error: qhblas_hvx_forward_substitution_aqf32(x) = %.7f | OK = %.7f "
                       "| matrix size = %u x %u | i = %u\n",
                       output[j], ref_output[j], i, i, j);
                ++fail;
            }
            else
            {
                ++pass;
            }
        }
        memset(output, 0, i * sizeof(float));
        memset(ref_output, 0, i * sizeof(float));
    }

    printf("%s ", (fail == 0) ? "PASSED" : "FAILED");
    printf("(%u tests passed, %u failed)\n", pass, fail);

    free(input_mtx1);
    free(input_mtx2);
    free(ref_output);
    free(output);

    free(in_mtx1_qf32);
    free(in_mtx2_qf32);
    free(op_qf32);

    return 0;
}

#else /* __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79 */
#include <stdio.h>
int main()
{
    printf("Not supported!\n");
    return 0;
}
#endif
#else
int main() { return 0; }
#endif
