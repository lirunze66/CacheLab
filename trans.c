/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, k, c, n;
    int t[8];

    if (M == 32 && N == 32) {
        /* 32x32：8x8 分块，一次接住一整行（= 一个缓存块） */
        for (i = 0; i < 32; i += 8)
            for (j = 0; j < 32; j += 8)
                for (k = 0; k < 8; k++) {
                    for (c = 0; c < 8; c++)
                        t[c] = A[i + k][j + c];
                    for (c = 0; c < 8; c++)
                        B[j + c][i + k] = t[c];
                }
    } else if (M == 64 && N == 64) {
        /* 64x64：8x8 块里再切 4x4，右上角先暂存到 B 的右上角 */
        for (i = 0; i < 64; i += 8) {
            for (j = 0; j < 64; j += 8) {
                for (k = i; k < i + 4; k++) {
                    for (c = 0; c < 8; c++)
                        t[c] = A[k][j + c];
                    for (c = 0; c < 4; c++)
                        B[j + c][k] = t[c];
                    for (c = 0; c < 4; c++)
                        B[j + c][k + 4] = t[4 + c];
                }
                for (k = j; k < j + 4; k++) {
                    for (c = 0; c < 4; c++)
                        t[c] = B[k][i + 4 + c];
                    for (c = 0; c < 4; c++)
                        t[4 + c] = A[i + 4 + c][k];
                    for (c = 0; c < 4; c++)
                        B[k][i + 4 + c] = t[4 + c];
                    for (c = 0; c < 4; c++)
                        B[k + 4][i + c] = t[c];
                }
                for (k = i + 4; k < i + 8; k++) {
                    for (c = 0; c < 4; c++)
                        t[c] = A[k][j + 4 + c];
                    for (c = 0; c < 4; c++)
                        B[j + 4 + c][k] = t[c];
                }
            }
        }
    } else {
        /* 61x67 以及其它尺寸：16x16 分块，每行 8 个一段，带边界检查 */
        for (i = 0; i < N; i += 16)
            for (j = 0; j < M; j += 16)
                for (k = i; k < N && k < i + 16; k++)
                    for (c = j; c < M && c < j + 16; c += 8) {
                        for (n = 0; n < 8 && c + n < M; n++)
                            t[n] = A[k][c + n];
                        for (n = 0; n < 8 && c + n < M; n++)
                            B[c + n][k] = t[n];
                    }
    }
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}

