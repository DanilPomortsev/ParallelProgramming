#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include <time.h>
#include <unistd.h>
#include <math.h>

#define FILENAME "vectors.bin"

// Глобальные переменные
double** vectors;
double** dot_products;
int vectors_ready = 0;
int QUAN_VECTORS;
int VECTOR_SIZE;
int calculation_done = 0;
const double EPSILON = 1e-10;

// Функция для генерации случайного вектора
void generate_vector(double* vector, int size, int seed) {
    srand(seed);
    for (int i = 0; i < size; i++) {
        vector[i] = (double)rand() / RAND_MAX * 10.0;
    }
}

// Функция для сохранения векторов в файл
void save_vectors_to_file(int num_vectors) {
    FILE* file = fopen(FILENAME, "wb");
    if (!file) {
        printf("Ошибка открытия файла для записи\n");
        return;
    }

    fwrite(&num_vectors, sizeof(int), 1, file);

    for (int i = 0; i < num_vectors; i++) {
        double* vector = (double*)malloc(VECTOR_SIZE * sizeof(double));
        generate_vector(vector, VECTOR_SIZE, time(NULL) + i);
        fwrite(vector, sizeof(double), VECTOR_SIZE, file);
        free(vector);
    }

    fclose(file);
}

// Функция для загрузки всех векторов из файла
void load_all_vectors() {
    FILE* file = fopen(FILENAME, "rb");
    if (!file) {
        printf("Ошибка открытия файла для чтения\n");
        return;
    }

    int num_vectors;
    fread(&num_vectors, sizeof(int), 1, file);

    for (int i = 0; i < num_vectors && i < QUAN_VECTORS; i++) {
        fread(vectors[i], sizeof(double), VECTOR_SIZE, file);
    }

    fclose(file);
}

// Задача 1: чтение векторов из файла
void read_vectors_task() {
    FILE* file = fopen(FILENAME, "rb");
    if (!file) {
        printf("Ошибка открытия файла для чтения\n");
        return;
    }

    int num_vectors;
    fread(&num_vectors, sizeof(int), 1, file);

    printf("Чтение: начинаю чтение %d векторов...\n", num_vectors);

    for (int i = 0; i < num_vectors && i < QUAN_VECTORS; i++) {
        fread(vectors[i], sizeof(double), VECTOR_SIZE, file);

        // Увеличиваем счетчик готовых векторов
        #pragma omp atomic
        vectors_ready++;
    }

    fclose(file);
    printf("Чтение: все вектора прочитаны\n");
}

// Задача 2: вычисление скалярных произведений
void compute_dot_product_task() {
    int processed_up_to = -1;  // Индекс последнего обработанного вектора

    while (processed_up_to < QUAN_VECTORS - 1) {
        // Ждем, пока появится новый вектор для обработки
        while (vectors_ready <= processed_up_to + 1) {
            if (vectors_ready >= QUAN_VECTORS) {
                break;
            }

            for (int i = 0; i < 1000; i++);
        }

        // Если есть новые вектора для обработки
        if (vectors_ready > processed_up_to + 1) {
            int new_vector_index = processed_up_to + 1;

            // Перемножаем новый вектор со всеми предыдущими
            for (int i = 0; i <= new_vector_index/4; i++) {
                double sum = 0.0;

                // Вычисляем скалярное произведение
                for (int j = 0; j < VECTOR_SIZE; j++) {
                    sum += vectors[i][j] * vectors[new_vector_index][j];
                }

                // Сохраняем результат в матрице dot_products
                dot_products[i][new_vector_index] = sum;

                // Также сохраняем симметричный результат
                if (i != new_vector_index) {
                    dot_products[new_vector_index][i] = sum;
                }
            }

            processed_up_to = new_vector_index;
        }
    }

    calculation_done = 1;
}

int main() {
    // Ввод параметров от пользователя
    printf("Введите количество векторов: ");
    scanf("%d", &QUAN_VECTORS);

    printf("Введите размер векторов: ");
    scanf("%d", &VECTOR_SIZE);


    // Инициализация памяти для матрицы vectors: QUAN_VECTORS x VECTOR_SIZE
    vectors = (double**)malloc(QUAN_VECTORS * sizeof(double*));
    if (vectors == NULL) {
        printf("Ошибка выделения памяти для vectors\n");
        return 1;
    }

    for (int i = 0; i < QUAN_VECTORS; i++) {
        vectors[i] = (double*)malloc(VECTOR_SIZE * sizeof(double));
        if (vectors[i] == NULL) {
            printf("Ошибка выделения памяти для vectors[%d]\n", i);
            return 1;
        }
    }

    // Инициализация памяти для матрицы dot_products: QUAN_VECTORS x QUAN_VECTORS
    dot_products = (double**)malloc(QUAN_VECTORS * sizeof(double*));
    if (dot_products == NULL) {
        printf("Ошибка выделения памяти для dot_products\n");
        return 1;
    }

    for (int i = 0; i < QUAN_VECTORS; i++) {
        dot_products[i] = (double*)malloc(QUAN_VECTORS * sizeof(double));
        if (dot_products[i] == NULL) {
            printf("Ошибка выделения памяти для dot_products[%d]\n", i);
            return 1;
        }
        for (int j = 0; j < QUAN_VECTORS; j++) {
            dot_products[i][j] = 0.0;
        }
    }

    printf("\n=== Программа вычисления скалярных произведений ===\n");
    printf("Размер вектора: %d элементов\n", VECTOR_SIZE);
    printf("Количество векторов: %d\n", QUAN_VECTORS);

    // Создаем тестовые данные
    save_vectors_to_file(QUAN_VECTORS);

    // 2. Параллельное решение
    printf("\n=== Параллельное решение ===\n");

    double par_start_time = omp_get_wtime();

    // Параллельное выполнение двух задач
    #pragma omp parallel sections num_threads(2)
    {
        #pragma omp section
        {
            printf("Поток %d: задача чтения\n", omp_get_thread_num());
            read_vectors_task();
        }

        #pragma omp section
        {
            printf("Поток %d: задача вычислений\n", omp_get_thread_num());
            compute_dot_product_task();
        }
    }

    double par_end_time = omp_get_wtime();
    double par_time = par_end_time - par_start_time;

    printf("Параллельное время: %.3f сек\n", par_time);

    printf("Матрица vectors [%d x %d]:\n", QUAN_VECTORS, VECTOR_SIZE);
    int zeroCount = 0;
    for (int i = 0; i < QUAN_VECTORS; i++) {
        for (int j = 0; j < VECTOR_SIZE; j++) {
            if(fabs(dot_products[i][j]) < EPSILON) ++zeroCount;
        }
    }
    printf("zeroCount %d\n", zeroCount);

    // Освобождаем память
    for (int i = 0; i < QUAN_VECTORS; i++) {
        free(vectors[i]);
        free(dot_products[i]);
    }
    free(vectors);
    free(dot_products);

    return 0;
}
