
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

/* Bounded Circular Buffer */
typedef struct {
    int *buffer;
    int capacity;
    int front;
    int rear;
    int count;

    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
} Buffer;

Buffer sharedBuffer;

/* Global variables */
int *input;
int N, P, C, S;

int producers_finished = 0;

long long total_consumed = 0;
long long total_sum = 0;

/* Producer thread arguments */
typedef struct {
    int id;
} ThreadArg;

/* Initialize the buffer */
void initializeBuffer(int capacity)
{
    sharedBuffer.buffer = malloc(capacity * sizeof(int));

    if (sharedBuffer.buffer == NULL) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
    }

    sharedBuffer.capacity = capacity;
    sharedBuffer.front = 0;
    sharedBuffer.rear = 0;
    sharedBuffer.count = 0;

    pthread_mutex_init(&sharedBuffer.mutex, NULL);
    pthread_cond_init(&sharedBuffer.not_full, NULL);
    pthread_cond_init(&sharedBuffer.not_empty, NULL);
}

/* Insert an element into the buffer */
void insert(int value)
{
    pthread_mutex_lock(&sharedBuffer.mutex);

    /* Wait if buffer is full */
    while (sharedBuffer.count == sharedBuffer.capacity) {
        pthread_cond_wait(
            &sharedBuffer.not_full,
            &sharedBuffer.mutex
        );
    }

    sharedBuffer.buffer[sharedBuffer.rear] = value;

    sharedBuffer.rear =
        (sharedBuffer.rear + 1) % sharedBuffer.capacity;

    sharedBuffer.count++;

    /* Notify waiting consumers */
    pthread_cond_signal(&sharedBuffer.not_empty);

    pthread_mutex_unlock(&sharedBuffer.mutex);
}

/* Remove an element from the buffer */
int removeItem(int *value)
{
    pthread_mutex_lock(&sharedBuffer.mutex);

    /* Wait if buffer is empty and producers are active */
    while (sharedBuffer.count == 0 &&
           producers_finished < P) {

        pthread_cond_wait(
            &sharedBuffer.not_empty,
            &sharedBuffer.mutex
        );
    }

    /* All producers finished and buffer is empty */
    if (sharedBuffer.count == 0 &&
        producers_finished == P) {

        pthread_mutex_unlock(&sharedBuffer.mutex);
        return 0;
    }

    *value = sharedBuffer.buffer[sharedBuffer.front];

    sharedBuffer.front =
        (sharedBuffer.front + 1) % sharedBuffer.capacity;

    sharedBuffer.count--;

    /* Update consumption statistics */
    total_consumed++;
    total_sum += *value;

    /* Notify waiting producers */
    pthread_cond_signal(&sharedBuffer.not_full);

    pthread_mutex_unlock(&sharedBuffer.mutex);

    return 1;
}

/* Producer thread function */
void *produce(void *arg)
{
    ThreadArg *data = (ThreadArg *)arg;

    int id = data->id;

    /* Divide input elements among producers */
    int start = (id * N) / P;
    int end = ((id + 1) * N) / P;

    for (int i = start; i < end; i++) {
        insert(input[i]);
    }

    /* Mark this producer as finished */
    pthread_mutex_lock(&sharedBuffer.mutex);

    producers_finished++;

    pthread_cond_broadcast(&sharedBuffer.not_empty);

    pthread_mutex_unlock(&sharedBuffer.mutex);

    return NULL;
}

/* Consumer thread function */
void *consume(void *arg)
{
    (void)arg;

    int value;

    while (removeItem(&value)) {
        /* Element processed successfully */
    }

    return NULL;
}

/* Destroy buffer and synchronization objects */
void destroyBuffer()
{
    pthread_mutex_destroy(&sharedBuffer.mutex);

    pthread_cond_destroy(&sharedBuffer.not_full);
    pthread_cond_destroy(&sharedBuffer.not_empty);

    free(sharedBuffer.buffer);
}

/* Main function */
int main()
{
    /* Read input */
    if (scanf("%d %d %d %d", &N, &P, &C, &S) != 4) {
        printf("Invalid input.\n");
        return EXIT_FAILURE;
    }

    /* Validate constraints */
    if (N < 1 || N > 100000 ||
        P < 1 || P > 10 ||
        C < 1 || C > 10 ||
        S < 1 || S > 1000) {

        printf("Invalid input constraints.\n");
        return EXIT_FAILURE;
    }

    input = malloc(N * sizeof(int));

    if (input == NULL) {
        perror("Memory allocation failed");
        return EXIT_FAILURE;
    }

    /* Read input elements */
    for (int i = 0; i < N; i++) {
        if (scanf("%d", &input[i]) != 1 || input[i] <= 0) {
            printf("Invalid input element.\n");
            free(input);
            return EXIT_FAILURE;
        }
    }

    /* Initialize shared buffer */
    initializeBuffer(S);

    pthread_t producers[10];
    pthread_t consumers[10];

    ThreadArg producer_args[10];

    /* Create consumer threads */
    for (int i = 0; i < C; i++) {
        if (pthread_create(
                &consumers[i],
                NULL,
                consume,
                NULL) != 0) {

            perror("Consumer thread creation failed");
            exit(EXIT_FAILURE);
        }
    }

    /* Create producer threads */
    for (int i = 0; i < P; i++) {

        producer_args[i].id = i;

        if (pthread_create(
                &producers[i],
                NULL,
                produce,
                &producer_args[i]) != 0) {

            perror("Producer thread creation failed");
            exit(EXIT_FAILURE);
        }
    }

    /* Wait for all producers */
    for (int i = 0; i < P; i++) {
        pthread_join(producers[i], NULL);
    }

    /* Wait for all consumers */
    for (int i = 0; i < C; i++) {
        pthread_join(consumers[i], NULL);
    }

    /* Print final results */
    printf("Total elements consumed: %lld\n", total_consumed);
    printf("Sum of elements: %lld\n", total_sum);

    /* Release resources */
    destroyBuffer();

    free(input);

    return 0;
}
