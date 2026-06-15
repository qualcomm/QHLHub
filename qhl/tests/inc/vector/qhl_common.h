/**=============================================================================
@file
    qhl_common.h

@brief
    Common datatypes and macros used in QHL libraries.

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#ifndef _QHL_COMMON_H
#define _QHL_COMMON_H

#include <stdint.h>

#ifdef RUN_ON_ADSP
#   define NR_OF_ITERATIONS 1//10000
#elif defined(RUN_ON_ARM)
#   define NR_OF_ITERATIONS 1//10000
#else
#   define NR_OF_ITERATIONS 1//100
#endif

#define ARR_LEN 1024
#define TOL 0.0001f
#define MATRIX_N 3
#define NUMBER_OF_MATRIX_ITERATIONS 1000
#define VEC_LEN 10
#define VEC_MAX_ARR_LEN 100000

typedef struct
{
  __fp16 lo;  // Lowest value
  __fp16 hi;  // Highest value
} range_float16_t;


typedef struct
{
  float lo;  // Lowest value
  float hi;  // Highest value
} range_float_t;

typedef struct
{
  int8_t lo;  // Lowest value
  int8_t hi;  // Highest value
} range_int8_t;

typedef struct
{
  int16_t lo;  // Lowest value
  int16_t hi;  // Highest value
} range_int16_t;

typedef struct
{
    uint16_t lo;  // Lowest value
    uint16_t hi;  // Highest value
} range_uint16_t;

typedef struct
{
  int32_t lo;  // Lowest value
  int32_t hi;  // Highest value
} range_int32_t;

typedef struct
{
  uint32_t lo;  // Lowest value
  uint32_t hi;  // Highest value
} range_uint32_t;

#define TCALL(FNAME) test_##FNAME(NR_OF_ITERATIONS)

#if __hexagon__
#define _F_COMPLEX_(re, im) ((float complex){re, im})
#else
#define _F_COMPLEX_(re, im) (re+  im*_Complex_I)
#endif

#if __hexagon__
#define ABSF(x) 	qhmath_abs_f( (x) )
#else
#define ABSF(x) 	fabsf( (x) )
#endif

//------------------------------------------------------------------
//------------------------------------------------------------------
//------------------------------------------------------------------

#define CYCLES_PER_CALL(NR_TRIES, NR_CYCLES) ((double) (NR_CYCLES)) / ((double) (NR_TRIES))

typedef struct measurement_t
{
    uint64_t start;
    uint64_t stop;
    uint64_t elapsed;
} measurement_t;

static measurement_t upcycle;
static measurement_t utimer;

#ifdef RUN_ON_ADSP

inline static uint64_t read_pcycles(void)
{
    uint64_t pcyc;
    __asm__ __volatile__ ( " %0 = UPCYCLE \n" : "=r"(pcyc));
    return pcyc;
}

inline static uint64_t read_timer(void)
{
    uint64_t ret;
    __asm__ __volatile__ ( " %0 = UTIMER \n" : "=r"(ret));
    return ret;
}

static const double tick_timer_freq_MHz = (double) 19.2;

#elif defined(RUN_ON_ARM)

#include <sys/resource.h>

inline static uint64_t read_pcycles(void)
{
    uint64_t pcyc = 0L;
    return pcyc;
}

inline static uint64_t read_timer(void)
{
    uint64_t ret;
    struct rusage _rusage;

    getrusage(RUSAGE_SELF, &_rusage);

    ret = 1e6 * (_rusage.ru_utime.tv_sec + _rusage.ru_stime.tv_sec)
        + _rusage.ru_utime.tv_usec + _rusage.ru_stime.tv_usec;

    return ret;
}

static const double tick_timer_freq_MHz = (double) 1.0;

#else // RUN_ON_SIM
#   include <hexagon_sim_timer.h>
#   define read_pcycles() hexagon_sim_read_pcycles()

inline static uint64_t read_timer(void)
{
    return 0;
}

static const double tick_timer_freq_MHz = (double) 0.5; // 500 MHz

#endif // RUN_ON_ADSP


//------------------------------------------------------------------
//------------------------------------------------------------------
//------------------------------------------------------------------

#ifdef RUN_ON_ADSP

#include "AEEStdDef.h"
#include "HAP_power.h"
#include <string.h>

static HAP_power_request_t request;

static int __attribute__((unused)) performance_high(void)
{
    int retVal;

    memset(&request, 0, sizeof(HAP_power_request_t)); //Important to clear the structure if only selected fields are updated.

    request.type = HAP_power_set_DCVS_v2;

    request.dcvs_v2.dcvs_enable = TRUE;

    request.dcvs_v2.dcvs_option = HAP_DCVS_V2_PERFORMANCE_MODE;

    request.dcvs_v2.set_latency = TRUE;

    request.dcvs_v2.latency = 100;

    request.dcvs_v2.set_dcvs_params = TRUE;

    request.dcvs_v2.dcvs_params.min_corner = HAP_DCVS_VCORNER_MAX;

    request.dcvs_v2.dcvs_params.max_corner = HAP_DCVS_VCORNER_MAX;

    request.dcvs_v2.dcvs_params.target_corner = HAP_DCVS_VCORNER_MAX;

    /* Call HAP_power_set API with the updated request structure */

    retVal = HAP_power_set(NULL, &request);

    return retVal;
}

static int __attribute__((unused)) performance_normal(void)
{
    int retVal;

    //To remove the vote keeping DCVS enabled.

    memset(&request, 0, sizeof(HAP_power_request_t)); //Remove all votes.

    request.type = HAP_power_set_DCVS_v2;

    request.dcvs_v2.dcvs_enable = TRUE;

    request.dcvs_v2.dcvs_option = HAP_DCVS_V2_PERFORMANCE_MODE; //Enable DCVS

    retVal = HAP_power_set(NULL, &request);

    return retVal;
}

#else // RUN_ON_ADSP

static inline int __attribute__((unused)) performance_high(void) { return 0; }
static inline int __attribute__((unused)) performance_normal(void) { return 0; }

#endif // RUN_ON_ADSP

//------------------------------------------------------------------
//------------------------------------------------------------------
//------------------------------------------------------------------

inline static void measurement_start(void)
{
    upcycle.start = read_pcycles();
    utimer.start = read_timer();
}

inline static void measurement_finish(void)
{
    upcycle.stop = read_pcycles();
    utimer.stop = read_timer();

    upcycle.elapsed = upcycle.stop - upcycle.start;
    utimer.elapsed = utimer.stop - utimer.start;
}

inline static uint64_t measurement_get_cycles(void)
{
    return upcycle.elapsed;
}

inline static double measurement_get_us(void)
{
    double us = utimer.elapsed;
    us /= tick_timer_freq_MHz;

    return us;
}

inline static double measurement_get_cpc(uint64_t funct_calls)
{
    return CYCLES_PER_CALL(funct_calls, measurement_get_cycles());
}

inline static double measurement_get_mps(uint64_t funct_calls)
{
    double mps = (double) funct_calls;
    mps /= measurement_get_us();

    return mps;
}

static double cpc = 0.0;
static double mps = 0.0;

inline static void measurement_acc_clr(void)
{
    cpc = 0.0;
    mps = 0.0;
}

inline static void measurement_acc(uint64_t nr_of_iterations)
{
    cpc += measurement_get_cpc(nr_of_iterations);
    mps += measurement_get_mps(nr_of_iterations);
}

inline static void measurement_acc_prn(const char *fname, uint64_t range_cnt, uint64_t arr_len)
{
    cpc /= (double) range_cnt; // average
    mps /= (double) range_cnt; // average

    double cpcpm = cpc / (double) arr_len;
    double mpspm = mps * (double) arr_len;

    printf("  %-8s:  %7.4f CPC | %7.4f MPS (per member)"
        " || whole array (size= %lld)= %7.4f CPC | %7.4f MPS\n",
        fname, cpcpm, mpspm, arr_len, cpc, mps);
}

inline static void measurement_print(void)
{
    printf("    [num cycles]:\t%llu CPC | %7.4f MPS << divide by nr of exec. \n", measurement_get_cycles(), measurement_get_mps(1));
}

/** Calculate cycles per call and print (CPC) */
inline static void measurement_print_f(const char *fname, uint64_t n, uint64_t arr_len)
{
    double nr_tries = n * arr_len;

    printf("  %-8s:  %7.4f CPC | %7.4f MPS\n",
            fname,
            measurement_get_cpc(nr_tries),
            measurement_get_mps(nr_tries));
}

/** Calculate both CPC and million execution per second (MPS) and print */
inline static void measurement_print_af(const char *fname, uint64_t n, uint64_t arr_len)
{
    double cpc = measurement_get_cpc(n);
    double cpm = cpc / (double) arr_len;
    printf("  %-8s:  %7.4f CPC | %7.4f CPM | %7.4f MPS\n",
            fname,
            cpc,
            cpm,
            measurement_get_mps(n));
}


/* Macro to initialize int16_t input array. */
#define INIT_INPUT_INT16_INDEX(ARR, ARR_LEN, RANGES, RANGE_CNT, RAND_MAX, START_INDEX)                                       \
    do                                                                                                                       \
    {                                                                                                                        \
        for (uint32_t i = START_INDEX; i < ARR_LEN; ++i)                                                                     \
        {                                                                                                                    \
            uint32_t range_index = i % RANGE_CNT;                                                                            \
            int16_t lo = RANGES[range_index].lo;                                                                             \
            int16_t hi = RANGES[range_index].hi;                                                                             \
                                                                                                                             \
            ARR[i] = lo + ((int16_t) (((float) (hi - lo)) * (((float)rand() / (float)RAND_MAX))));                           \
        }                                                                                                                    \
    }                                                                                                                        \
    while(0);                                                                                                                \

/* Macro to initialize int16_t input array from the beginning. */
#define INIT_INPUT_INT16(ARR, ARR_LEN, RANGES, RANGE_CNT, RAND_MAX)                                                          \
    INIT_INPUT_INT16_INDEX(ARR, ARR_LEN, RANGES, RANGE_CNT, RAND_MAX, 0)                                                     \

/* Macro to initialize int32_t input array. */
#define INIT_INPUT_INT32_INDEX(ARR, ARR_LEN, RANGES, RANGE_CNT, RAND_MAX, START_INDEX)                                       \
    do                                                                                                                       \
    {                                                                                                                        \
        for (uint32_t i = START_INDEX; i < ARR_LEN; ++i)                                                                     \
        {                                                                                                                    \
            uint32_t range_index = i % RANGE_CNT;                                                                            \
            int32_t lo = RANGES[range_index].lo;                                                                             \
            int32_t hi = RANGES[range_index].hi;                                                                             \
                                                                                                                             \
            ARR[i] = lo + ((int32_t) (((float) (hi - lo)) * (((float)rand() / (float)RAND_MAX))));                           \
        }                                                                                                                    \
    }                                                                                                                        \
    while(0);                                                                                                                \

/* Macro to initialize int32_t input array from the beginning. */
#define INIT_INPUT_INT32(ARR, ARR_LEN, RANGES, RANGE_CNT, RAND_MAX)                                                          \
    INIT_INPUT_INT32_INDEX(ARR, ARR_LEN, RANGES, RANGE_CNT, RAND_MAX, 0)

/* Macro to initialize float input array. */
#define INIT_INPUT_FLOAT_INDEX(ARR, ARR_LEN, RANGES, RANGE_CNT, RAND_MAX, START_INDEX)                                       \
    do                                                                                                                       \
    {                                                                                                                        \
        for (uint32_t i = START_INDEX; i < ARR_LEN; ++i)                                                                     \
        {                                                                                                                    \
            uint32_t range_index = i % RANGE_CNT;                                                                            \
            float lo = RANGES[range_index].lo;                                                                               \
            float hi = RANGES[range_index].hi;                                                                               \
                                                                                                                             \
            ARR[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);                                                     \
        }                                                                                                                    \
    }                                                                                                                        \
    while(0);                                                                                                                \

/* Macro to initialize float input array from the beginning. */
#define INIT_INPUT_FLOAT(ARR, ARR_LEN, RANGES, RANGE_CNT, RAND_MAX)                                                          \
    INIT_INPUT_FLOAT_INDEX(ARR, ARR_LEN, RANGES, RANGE_CNT, RAND_MAX, 0)                                                     \


/* Macro to initialize float16 input array. */
#define INIT_INPUT_FLOAT16_INDEX(ARR, ARR_LEN, RANGES, RANGE_CNT, RAND_MAX, START_INDEX)                                     \
    do                                                                                                                       \
    {                                                                                                                        \
        for (uint32_t i = START_INDEX; i < ARR_LEN; ++i)                                                                     \
        {                                                                                                                    \
            uint32_t range_index = i % RANGE_CNT;                                                                            \
            float lo = RANGES[range_index].lo;                                                                               \
            float hi = RANGES[range_index].hi;                                                                               \
                                                                                                                             \
            ARR[i] = (__fp16)(lo + (hi - lo) * ((float)rand() / (float)RAND_MAX));                                           \
        }                                                                                                                    \
    }                                                                                                                        \
    while(0);                                                                                                                \

/* Macro to initialize float input array from the beginning. */
#define INIT_INPUT_FLOAT16(ARR, ARR_LEN, RANGES, RANGE_CNT, RAND_MAX)                                                        \
    INIT_INPUT_FLOAT16_INDEX(ARR, ARR_LEN, RANGES, RANGE_CNT, RAND_MAX, 0)


/* Macro to call a benchmark function. */
#define BENCH_TCALL(FNAME, NR_OF_ITERATIONS, LENGTHS_OF_ARRAYS, VEC_LEN)                                                     \
    test_##FNAME(NR_OF_ITERATIONS, LENGTHS_OF_ARRAYS, VEC_LEN);                                                              \

/* Macro to create a benchmark for QHBLAS functions. */
#define BENCH_TFUN(FNAME, PARAMS...)                                                                                         \
    void test_##FNAME(uint64_t n_iter, uint32_t* lengths_of_arrays, uint32_t vec_len)                                        \
    {                                                                                                                        \
        performance_high();                                                                                                  \
        printf("Benchmark for %s function:\n", #FNAME);                                                                      \
                                                                                                                             \
        double cpc_sum = 0.0;                                                                                                \
        double cpm_sum = 0.0;                                                                                                \
        double uspc_sum = 0.0;                                                                                               \
        double uspm_sum = 0.0;                                                                                               \
        uint64_t length_sum = 0;                                                                                             \
        for (uint32_t i = 0; i < vec_len; ++i)                                                                               \
        {                                                                                                                    \
            double cpc = 0.0;                                                                                                \
            double cpm = 0.0;                                                                                                \
            double uspc = 0.0;                                                                                               \
            double uspm = 0.0;                                                                                               \
            uint32_t length = lengths_of_arrays[i];                                                                          \
            for (uint32_t j = 0; j < n_iter; ++j)                                                                            \
            {                                                                                                                \
                clear_cache(length);                                                                                         \
                measurement_start();                                                                                         \
                FNAME(PARAMS, length);                                                                                       \
                measurement_finish();                                                                                        \
                cpc += measurement_get_cycles();                                                                             \
                uspc += measurement_get_us();                                                                                \
            }                                                                                                                \
                                                                                                                             \
            cpc /= (double) n_iter;                                                                                          \
            cpm = cpc / (double) length;                                                                                     \
            uspc /= (double)n_iter;                                                                                          \
            uspm = uspc / (double)length;                                                                                    \
            length_sum += length;                                                                                            \
            cpc_sum += cpc;                                                                                                  \
            uspc_sum += uspc;                                                                                                \
            printf("  %11.4f CPC %11.4f MPS |  %11.4f CPM  %11.4f MPSpm | vector length = %lu\n",                            \
                   cpc, 1.0 / uspc, cpm, 1.0 / uspm, length);                                                                \
        }                                                                                                                    \
                                                                                                                             \
        cpm_sum = cpc_sum / (double) length_sum;                                                                             \
        uspm_sum = uspc_sum / (double)length_sum;                                                                            \
        printf("\nSummary:\n");                                                                                              \
        printf("  %11.4f CPC %11.4f MPS | %11.4f CPM %11.4f MPSPM | vector length = %llu\n",                                 \
               cpc_sum, 1.0 / uspc_sum, cpm_sum, 1.0 / uspm_sum, length_sum);                                                \
        performance_normal();                                                                                                \
    }                                                                                                                        \


/* Macro to initialize lengths of vector. */
#define BENCH_VECTOR_INIT_INPUT(ARR, ARR_LEN, RANGES, RANGE_CNT, RAND_MAX)                                                   \
    do                                                                                                                       \
    {                                                                                                                        \
        for (uint32_t i = 0; i < ARR_LEN; ++i)                                                                               \
        {                                                                                                                    \
            uint32_t range_index = i % RANGE_CNT;                                                                            \
            uint32_t lo = RANGES[range_index].lo;                                                                            \
            uint32_t hi = RANGES[range_index].hi;                                                                            \
                                                                                                                             \
            ARR[i] = lo + ((uint32_t) (((float) (hi - lo)) * (ABSF((float)rand() / (float)RAND_MAX))));                      \
        }                                                                                                                    \
    }                                                                                                                        \
    while(0);                                                                                                                \


#endif //_QHL_COMMON_H
