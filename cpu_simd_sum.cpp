#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <random>
#include <immintrin.h>
#include <cassert>
#include <algorithm>

uint64_t ARR_DIM = 8194; // 8192 + 2 border
constexpr int SQUARE_RADIUS = 4;
constexpr int SQUARE_SIZE = 2*SQUARE_RADIUS + 1;

#define IDX(i,j) ((i)*ARR_DIM+(j))

template <typename TYPE>
TYPE* makeArray() {
    return new TYPE[ARR_DIM * ARR_DIM];
}
template <typename TYPE>
void reclaimArray(TYPE* arr) {
    delete[] arr;
}
template <typename TYPE>
void warmArray(TYPE* arr) {
    for (uint64_t i = 0; i < ARR_DIM * ARR_DIM; i++) {
        arr[i] = 0;
    }
}
template <typename TYPE>
void loadArray(TYPE* arr) {
    std::mt19937 gen;
    gen.seed(1);
    std::uniform_int_distribution<> distrib(0, ARR_DIM * ARR_DIM - 1);
    for (uint64_t i = 0; i < ARR_DIM * ARR_DIM; i++) {
        arr[distrib(gen)] += 1;
    }
}
template <typename TYPE>
void printRegion(TYPE* arr, const unsigned int i_center, const unsigned int j_center) {
    printf("At (%u,%u):\n", i_center, j_center);
    for (int i = i_center - SQUARE_RADIUS; i <= (int)i_center + SQUARE_RADIUS; i++) {
        for (int j = j_center - SQUARE_RADIUS; j <= (int)j_center + SQUARE_RADIUS; j++) {
            printf("%6u", arr[IDX(i,j)]);
        }
        printf("\n");
    }
    printf("---------------------------------------------------\n");
}

// NAIVE (Round 1)
void sum9x9_naive(const uint32_t* in, uint32_t* out) {
    for (uint64_t i = SQUARE_RADIUS; i < ARR_DIM-SQUARE_RADIUS; ++i) {
        for (uint64_t j = SQUARE_RADIUS; j < ARR_DIM-SQUARE_RADIUS; ++j) {
            uint32_t sum = 0;
            for (int di = -SQUARE_RADIUS; di <= SQUARE_RADIUS; ++di) {
                for (int dj = -SQUARE_RADIUS; dj <= SQUARE_RADIUS; ++dj) {
                    sum += in[IDX(i+di, j+dj)];
                }
            }
            out[IDX(i, j)] = sum;
        }
    }
}

// AVX-512 SIMD (Round 2) - with scalar remainder for each row
void sum9x9_avx512(const uint32_t* in, uint32_t* out) {
    constexpr int STRIDE = 16; // 16*4B = 64B for zmm
    for (uint64_t i = SQUARE_RADIUS; i < ARR_DIM-SQUARE_RADIUS; ++i) {
        uint64_t j = SQUARE_RADIUS;
        // Vectorized main loop
        for (; j + STRIDE - 1 < ARR_DIM - SQUARE_RADIUS; j += STRIDE) {
            __m512i sum = _mm512_setzero_si512();
            for (int di = -SQUARE_RADIUS; di <= SQUARE_RADIUS; ++di) {
                for (int dj = -SQUARE_RADIUS; dj <= SQUARE_RADIUS; ++dj) {
                    __m512i vals = _mm512_loadu_si512(
                        (const void*)(&in[IDX(i+di, j+dj)])
                    );
                    sum = _mm512_add_epi32(sum, vals);
                }
            }
            _mm512_storeu_si512(
                (void*)(&out[IDX(i, j)]), sum
            );
        }
        // Scalar cleanup for remainder columns in this row
        for (; j < ARR_DIM - SQUARE_RADIUS; ++j) {
            uint32_t sum = 0;
            for (int di = -SQUARE_RADIUS; di <= SQUARE_RADIUS; ++di) {
                for (int dj = -SQUARE_RADIUS; dj <= SQUARE_RADIUS; ++dj) {
                    sum += in[IDX(i+di, j+dj)];
                }
            }
            out[IDX(i, j)] = sum;
        }
    }
}

// Cache-tiled with AVX-512 (Round 3) - with scalar remainder for each tile row
void sum9x9_cache_tiled(const uint32_t* in, uint32_t* out) {
    constexpr int TILE = 24;
    constexpr int STRIDE = 16;
    for (uint64_t i_tile = SQUARE_RADIUS; i_tile < ARR_DIM-SQUARE_RADIUS; i_tile += TILE) {
        for (uint64_t j_tile = SQUARE_RADIUS; j_tile < ARR_DIM-SQUARE_RADIUS; j_tile += TILE) {
            uint64_t i_tile_end = std::min(i_tile+TILE, ARR_DIM-SQUARE_RADIUS);
            uint64_t j_tile_end = std::min(j_tile+TILE, ARR_DIM-SQUARE_RADIUS);
            for (uint64_t i = i_tile; i < i_tile_end; ++i) {
                uint64_t j = j_tile;
                // Vectorized main loop inside the tile row
                for (; j + STRIDE - 1 < j_tile_end; j += STRIDE) {
                    __m512i sum = _mm512_setzero_si512();
                    for (int di = -SQUARE_RADIUS; di <= SQUARE_RADIUS; ++di) {
                        for (int dj = -SQUARE_RADIUS; dj <= SQUARE_RADIUS; ++dj) {
                            __m512i vals = _mm512_loadu_si512(
                                (const void*)(&in[IDX(i+di, j+dj)])
                            );
                            sum = _mm512_add_epi32(sum, vals);
                        }
                    }
                    _mm512_storeu_si512(
                        (void*)(&out[IDX(i, j)]), sum
                    );
                }
                // Scalar cleanup for remainder columns in this tile row
                for (; j < j_tile_end; ++j) {
                    uint32_t sum = 0;
                    for (int di = -SQUARE_RADIUS; di <= SQUARE_RADIUS; ++di) {
                        for (int dj = -SQUARE_RADIUS; dj <= SQUARE_RADIUS; ++dj) {
                            sum += in[IDX(i+di, j+dj)];
                        }
                    }
                    out[IDX(i, j)] = sum;
                }
            }
        }
    }
}

// Compare Results and Print Summary of Mismatches
void verify_results(const uint32_t* arr1, const uint32_t* arr2, const uint32_t* arr3, int max_print=10) {
    int mismatch_count = 0;
    for (uint64_t i = SQUARE_RADIUS; i < ARR_DIM-SQUARE_RADIUS; ++i) {
        for (uint64_t j = SQUARE_RADIUS; j < ARR_DIM-SQUARE_RADIUS; ++j) {
            uint32_t v1 = arr1[IDX(i, j)];
            uint32_t v2 = arr2[IDX(i, j)];
            uint32_t v3 = arr3[IDX(i, j)];
            if (!(v1 == v2 && v2 == v3)) {
                ++mismatch_count;
                if (mismatch_count <= max_print) {
                    printf("Mismatch at (%lu, %lu): naive=%u, avx512=%u, tiled=%u\n", i, j, v1, v2, v3);
                }
            }
        }
    }
    if (mismatch_count == 0) {
        printf("All results match across all implementations.\n");
    } else {
        printf("Total mismatches found: %d (showing up to %d)\n", mismatch_count, max_print);
    }
}

// Timing Wrapper and Validation
typedef void(*SumKernel)(const uint32_t*, uint32_t*);
float runAndTime(SumKernel kernel, const uint32_t* in, uint32_t* out) {
    auto t1 = std::chrono::high_resolution_clock::now();
    kernel(in, out);
    auto t2 = std::chrono::high_resolution_clock::now();
    std::chrono::duration<float, std::milli> fp_ms = t2 - t1;
    return fp_ms.count() / 1000;
}

// Print values at [1000,1000], [2000,2000], ..., [9000,9000]
void printValidation(uint32_t* arr) {
    for (int coord = 1000; coord <= 9000; coord += 1000) {
        printf("Sum at (%d,%d): %u\n", coord, coord, arr[IDX(coord, coord)]);
    }
}

// Main
int main() {
    auto arr = makeArray<uint32_t>();
    warmArray(arr);
    loadArray(arr);
    auto out_naive = makeArray<uint32_t>();
    auto out_avx512 = makeArray<uint32_t>();
    auto out_tiled = makeArray<uint32_t>();

    printf("Starting Naive Kernel...\n");
    float t_naive = runAndTime(sum9x9_naive, arr, out_naive);
    printValidation(out_naive);

    printf("Starting AVX-512 Kernel...\n");
    float t_avx = runAndTime(sum9x9_avx512, arr, out_avx512);
    printValidation(out_avx512);

    printf("Starting Tiled Cache Kernel...\n");
    float t_tiled = runAndTime(sum9x9_cache_tiled, arr, out_tiled);
    printValidation(out_tiled);

    printf("Timing Summary (seconds):\n");
    printf("Naive:    %f\n", t_naive);
    printf("AVX-512:  %f\n", t_avx);
    printf("Tiled:    %f\n", t_tiled);

    // Verify all results and print mismatches summary
    verify_results(out_naive, out_avx512, out_tiled);

    reclaimArray(arr);
    reclaimArray(out_naive);
    reclaimArray(out_avx512);
    reclaimArray(out_tiled);

    return 0;
}
