/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, kk, ii, jj, c, a;
    int t[8];

    if (N % 8 != 0 || M % 8 != 0) {          /* 保底：非 8 倍数走朴素 */
        for (i = 0; i < N; i++)
            for (j = 0; j < N; j++) {
                a = 0;
                for (k = 0; k < M; k++)
                    a += A[i][k] * B[k][j];
                C[i][j] = a;
            }
        return;
    }

    for (kk = 0; kk < M; kk += 8)            /* ① k 的块最外层：B 才能复用 */
        for (ii = 0; ii < N; ii += 8)
            for (jj = 0; jj < N; jj += 8)
                for (i = ii; i < ii + 8; i++) {
                    if (kk == 0) {                    /* ② 第一次：清零 */
                        for (c = 0; c < 8; c++)
                            t[c] = 0;
                    } else {                          /* 后面：接着部分和 */
                        for (c = 0; c < 8; c++)
                            t[c] = C[i][jj + c];
                    }
                    for (k = kk; k < kk + 8; k++) {
                        a = A[i][k];                  /* ③ 读一个 A，用 8 次 */
                        for (c = 0; c < 8; c++)
                            t[c] += a * B[k][jj + c]; /* ④ 累加在手里 */
                    }
                    for (c = 0; c < 8; c++)
                        C[i][jj + c] = t[c];          /* ⑤ 一行只写回一次 */
                }
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);

    /* Register any additional multiply functions */
    registerMulFunction(mul, mul_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}
