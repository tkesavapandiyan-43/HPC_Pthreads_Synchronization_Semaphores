#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

typedef struct {
    int a;
    int b;
    char op;
} WorkTask;

WorkTask work_buffer;
sem_t sem_empty;
sem_t sem_full;
pthread_mutex_t file_mutex;

void* compute_worker(void* arg) {
    char my_op = *(char*)arg;

    while (1) {
        sem_wait(&sem_full);

        if (work_buffer.op == my_op) {
            int result = 0;
            FILE *fptr;

            if (my_op == '+') result = work_buffer.a + work_buffer.b;
            else if (my_op == '-') result = work_buffer.a - work_buffer.b;
            else if (my_op == '*') result = work_buffer.a * work_buffer.b;
            else if (my_op == '/') {
                result = (work_buffer.b != 0) ? work_buffer.a / work_buffer.b : 0;
            }

            pthread_mutex_lock(&file_mutex);
            fptr = fopen("result_file.txt", "a");
            if (fptr != NULL) {
                fprintf(fptr, "Thread [%c]: %d %c %d = %d\n",
                        my_op, work_buffer.a, my_op, work_buffer.b, result);
                fclose(fptr);
                printf("Thread [%c] processed: %d %c %d\n",
                        my_op, work_buffer.a, my_op, work_buffer.b);
            }
            pthread_mutex_unlock(&file_mutex);

            sem_post(&sem_empty);
        } else {
            // Not my task, put it back and wait a tiny bit
            sem_post(&sem_full);
            usleep(1000);
        }
    }
    return NULL;
}

int main() {
    pthread_t threads[4];
    char ops[4] = {'+', '-', '*', '/'};
    srand(time(NULL)); // Seed for better randomness

    sem_init(&sem_empty, 0, 1);
    sem_init(&sem_full, 0, 0);
    pthread_mutex_init(&file_mutex, NULL);
    int i;
    for (i = 0; i < 4; i++) {
        pthread_create(&threads[i], NULL, compute_worker, &ops[i]);
    }

    printf("Server started. Generating 10 tasks...\n");
    for (i = 0; i < 10; i++) {
        sem_wait(&sem_empty);

        work_buffer.a = rand() % 100;
        work_buffer.b = rand() % 99 + 1;

        // Force first 4 tasks to use each operator once, then go random
        if (i < 4) work_buffer.op = ops[i];
        else work_buffer.op = ops[rand() % 4];

        printf("Server: Created task %d %c %d\n", work_buffer.a, work_buffer.op, work_buffer.b);

        sem_post(&sem_full);
        usleep(500000); // 0.5s delay between tasks
    }

    // Crucial: Wait for the last thread to finish printing before exiting
    sleep(1);
    printf("\nAll tasks logged. Check result_file.txt\n");

    return 0;
}
