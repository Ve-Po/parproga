#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/time.h>

#define TOTAL_BYTES (100 * 1024 * 1024) // 100 МБ
#define BUFFER_SIZE (1024 * 1024)          // 
/*код для замера времени коммуникации через shared memory*/

typedef struct {
    char buffer[BUFFER_SIZE];
    size_t bytes_in_buffer;
    int done;
    int buffer_has_data; // Флаг состояния: 1 - полная, 0 - пустая
    
    pthread_mutex_t mutex;
    pthread_cond_t cond_can_produce;
    pthread_cond_t cond_can_consume;
} shared_data_t;

shared_data_t shared;

// Поток-Отправитель 
void* sender_thread(void* arg) {
    size_t total_sent = 0;
    
    while (total_sent < TOTAL_BYTES) {
        pthread_mutex_lock(&shared.mutex);
        
        // Ждем, пока буфер освободится
        while (shared.buffer_has_data) {
            pthread_cond_wait(&shared.cond_can_produce, &shared.mutex);
        }
        
        // "Записываем" данные в общую память
        shared.bytes_in_buffer = BUFFER_SIZE;
        total_sent += BUFFER_SIZE;
        shared.buffer_has_data = 1;
        
        // Сигнализируем получателю
        pthread_cond_signal(&shared.cond_can_consume);
        pthread_mutex_unlock(&shared.mutex);
    }
    
    // Сигнал об окончании
    pthread_mutex_lock(&shared.mutex);
    shared.done = 1;
    pthread_cond_signal(&shared.cond_can_consume);
    pthread_mutex_unlock(&shared.mutex);
    
    return NULL;
}

// Поток-Получатель (Consumer)
void* receiver_thread(void* arg) {
    size_t total_received = 0;
    
    while (1) {
        pthread_mutex_lock(&shared.mutex);
        
        // Ждем, пока в буфере появятся данные (или сигнал завершения)
        while (!shared.buffer_has_data && !shared.done) {
            pthread_cond_wait(&shared.cond_can_consume, &shared.mutex);
        }
        
        if (shared.done && !shared.buffer_has_data) {
            pthread_mutex_unlock(&shared.mutex);
            break;
        }
        
        // "Читаем" данные из общей памяти
        total_received += shared.bytes_in_buffer;
        shared.buffer_has_data = 0;
        
        // Сигнализируем отправителю, что место освободилось
        pthread_cond_signal(&shared.cond_can_produce);
        pthread_mutex_unlock(&shared.mutex);
    }
    
    return NULL;
}

double calculate_time(struct timeval *start, struct timeval *end) {
    return (end->tv_sec - start->tv_sec) + 
           (end->tv_usec - start->tv_usec) / 1000000.0;
}

int main() {
    // Инициализация примитивов синхронизации
    pthread_mutex_init(&shared.mutex, NULL);
    pthread_cond_init(&shared.cond_can_produce, NULL);
    pthread_cond_init(&shared.cond_can_consume, NULL);
    shared.buffer_has_data = 0;
    shared.done = 0;

    pthread_t tid_sender, tid_receiver;
    struct timeval start, end;
    
    gettimeofday(&start, NULL);

    // Запуск потоков
    pthread_create(&tid_receiver, NULL, receiver_thread, NULL);
    pthread_create(&tid_sender, NULL, sender_thread, NULL);

    // Ожидание завершения
    pthread_join(tid_sender, NULL);
    pthread_join(tid_receiver, NULL);

    gettimeofday(&end, NULL);
    double elapsed = calculate_time(&start, &end);

    printf("=== Threads Shared Memory Test ===\n");
    printf("Передано данных: %d МБ\n", TOTAL_BYTES / (1024 * 1024));
    printf("Затраченное время: %.6f сек\n", elapsed);
    printf("Скорость: %.2f МБ/сек\n", (TOTAL_BYTES / (1024.0 * 1024.0)) / elapsed);

    // Очистка ресурсов
    pthread_mutex_destroy(&shared.mutex);
    pthread_cond_destroy(&shared.cond_can_produce);
    pthread_cond_destroy(&shared.cond_can_consume);

    return 0;
}