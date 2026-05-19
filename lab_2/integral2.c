#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <pthread.h>
#include <time.h> 
/*  

В коде используется адаптивный метод трапеций. Берется отрезок -> считается площадь. Далее считается площадь
для отрезка деленного пополам. если разница между суммой этих двух площадей и 1 площади меньше заданного
эпсилон -> возвращается результат.Если нет, снова дробим пополам
По результатам работы:
Результат: 1.1366346007

=== Время работы потоков ===
Поток 0: 0.021119 сек
Поток 1: 0.021143 сек
Поток 2: 0.021120 сек
Поток 3: 0.021084 сек
-----------------------------
Дисбаланс (Max - Min): 0.000060 сек


*/
typedef struct {
    double l_a;
    double l_b;
} Task;

typedef struct {
    Task* tasks;
    int num_chunks;
    int current_chunk;
    double global_a;
    double global_b;
    double EPS;            
    double total_sum;
    pthread_mutex_t mutex;
} SharedData;

typedef struct {
    int thread_id;
    SharedData* shared;
    double* thread_times; 
} ThreadArg;

double f(double x) {
    return sin(1.0 / x);
}

double adaptive_trap(double a, double b, double eps, double fa, double fb, double whole) {
    double c = (a + b) / 2.0;
    double fc = f(c);
    
    double left = (fa + fc) * (c - a) / 2.0;
    double right = (fc + fb) * (b - c) / 2.0;
    
    if (fabs(whole - (left + right)) <= 15.0 * eps) {
        return left + right + (left + right - whole) / 15.0;
    }
    return adaptive_trap(a, c, eps / 2.0, fa, fc, left) + 
           adaptive_trap(c, b, eps / 2.0, fc, fb, right);
}

void* thread_func(void* arg) {
    // Распаковываем аргументы
    ThreadArg* t_arg = (ThreadArg*)arg;
    SharedData* data = t_arg->shared;
    
    // Включаем секундомер прямо на старте потока
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    double local_sum = 0.0;

    while (1) {
        Task current_task;
        int has_task = 0;

        pthread_mutex_lock(&data->mutex);
        if (data->current_chunk < data->num_chunks) {
            current_task = data->tasks[data->current_chunk];
            data->current_chunk++;
            has_task = 1;
        }
        pthread_mutex_unlock(&data->mutex);

        if (!has_task) break;

        double l_a = current_task.l_a;
        double l_b = current_task.l_b;
        double fa = f(l_a);
        double fb = f(l_b);
        double whole = (fa + fb) * (l_b - l_a) / 2.0;

        double local_eps = data->EPS * (l_b - l_a) / (data->global_b - data->global_a);
        local_sum += adaptive_trap(l_a, l_b, local_eps, fa, fb, whole);
    }

    pthread_mutex_lock(&data->mutex);
    data->total_sum += local_sum;
    pthread_mutex_unlock(&data->mutex);

    clock_gettime(CLOCK_MONOTONIC, &end);
    
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    
    // Сохраняем индивидуальное время этого потока
    t_arg->thread_times[t_arg->thread_id] = time_taken;

    return NULL;
}

int main() {
    int num_threads = 4; 
    
    SharedData data;
    data.global_a = 0.001;
    data.global_b = 2.0;
    data.num_chunks = 3000; 
    data.current_chunk = 0;
    data.EPS = 1e-8; 
    data.total_sum = 0.0;

    data.tasks = malloc(data.num_chunks * sizeof(Task));

    for (int i = 0; i < data.num_chunks; i++) {
        double t1 = (double)i / data.num_chunks;
        double t2 = (double)(i + 1) / data.num_chunks;
        data.tasks[i].l_a = data.global_a + pow(t1, 3.0) * (data.global_b - data.global_a);
        data.tasks[i].l_b = data.global_a + pow(t2, 3.0) * (data.global_b - data.global_a);
    }

    pthread_mutex_init(&data.mutex, NULL);

    pthread_t* threads = malloc(num_threads * sizeof(pthread_t));
    
    ThreadArg* thread_args = malloc(num_threads * sizeof(ThreadArg));
    double* thread_times = malloc(num_threads * sizeof(double));

    // Запуск
    for (int i = 0; i < num_threads; i++) {
        thread_args[i].thread_id = i;
        thread_args[i].shared = &data;
        thread_args[i].thread_times = thread_times;
        
        pthread_create(&threads[i], NULL, thread_func, &thread_args[i]);
    }

    // Ожидание
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    // Вывод результатов интегрирования
    printf("Результат: %.10lf\n", data.total_sum);

    printf("\n=== Время работы потоков ===\n");
    double max_time = 0, min_time = 1e9;
    for (int i = 0; i < num_threads; i++) {
        printf("Поток %d: %.6f сек\n", i, thread_times[i]);
        if (thread_times[i] > max_time) max_time = thread_times[i];
        if (thread_times[i] < min_time) min_time = thread_times[i];
    }
    printf("-----------------------------\n");
    printf("Дисбаланс (Max - Min): %.6f сек\n", max_time - min_time);

    // Очистка
    pthread_mutex_destroy(&data.mutex);
    free(threads);
    free(thread_args);
    free(thread_times);
    free(data.tasks);

    return 0;
}