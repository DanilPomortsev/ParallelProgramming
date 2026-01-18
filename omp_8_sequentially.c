#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include <time.h>
#include <unistd.h>

#define FILENAME "vectors.bin"

// Глобальные переменные
double** vectors;
double** dot_products;
double** seq_dot_products;
int vectors_ready = 0;
int QUAN_VECTORS;
int VECTOR_SIZE;

// Последовательное решение
void sequential_solution() {
    for (int i = 0; i < QUAN_VECTORS/4; i++) {
        for (int j = 0; j < QUAN_VECTORS; j++) {
            double sum = 0.0;
            for (int k = 0; k < VECTOR_SIZE; k++) {
                sum += vectors[i][k] * vectors[j][k];
            }
            seq_dot_products[i][j] = sum;
            if (i != j) {
                seq_dot_products[j][i] = sum;
            }
        }
    }
}

int main() {
    // Ввод параметров
    printf("Введите количество векторов: ");
    scanf("%d", &QUAN_VECTORS);
    printf("Введите размер векторов: ");
    scanf("%d", &VECTOR_SIZE);

    // Выделение памяти
    vectors = malloc(QUAN_VECTORS * sizeof(double*));
    dot_products = malloc(QUAN_VECTORS * sizeof(double*));
    seq_dot_products = malloc(QUAN_VECTORS * sizeof(double*));

    for (int i = 0; i < QUAN_VECTORS; i++) {
        vectors[i] = malloc(VECTOR_SIZE * sizeof(double));
        dot_products[i] = calloc(QUAN_VECTORS, sizeof(double));
        seq_dot_products[i] = calloc(QUAN_VECTORS, sizeof(double));
    }

    // Генерация данных
    FILE* file = fopen(FILENAME, "wb");
    if (file) {
        fwrite(&QUAN_VECTORS, sizeof(int), 1, file);
        for (int i = 0; i < QUAN_VECTORS; i++) {
            double* vec = malloc(VECTOR_SIZE * sizeof(double));
            for (int j = 0; j < VECTOR_SIZE; j++) {
                vec[j] = (double)rand() / RAND_MAX * 10.0;
            }
            fwrite(vec, sizeof(double), VECTOR_SIZE, file);
            free(vec);
        }
        fclose(file);
    }

    double seq_start = omp_get_wtime();
    // Считываем векторы для последовательного решения
    file = fopen(FILENAME, "rb");
    if (file) {
        int num_vectors;
        fread(&num_vectors, sizeof(int), 1, file);
        for (int i = 0; i < QUAN_VECTORS; i++) {
            fread(vectors[i], sizeof(double), VECTOR_SIZE, file);
        }
        fclose(file);
    }

    printf("\n=== Сравнение решений ===\n");

    // Последовательное решение
    sequential_solution();
    double seq_time = omp_get_wtime() - seq_start;
    printf("Последовательное время: %.3f сек\n", seq_time);


    // Освобождение памяти
    for (int i = 0; i < QUAN_VECTORS; i++) {
        free(vectors[i]);
        free(dot_products[i]);
        free(seq_dot_products[i]);
    }
    free(vectors);
    free(dot_products);
    free(seq_dot_products);

    return 0;
}
