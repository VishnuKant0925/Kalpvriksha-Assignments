#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct Buffer
{
    int *arr;
    int front;
    int rear;
    int count;
    int capacity;
} Buffer;

typedef struct ProducerArg
{
    int start;
    int end;
} ProducerArg;

Buffer buffer;

pthread_mutex_t mutex;
pthread_cond_t not_full;
pthread_cond_t not_empty;

int *input;
int totalConsumed = 0;
long long sum = 0;
int productionDone = 0;

void initializeBuffer(int capacity)
{
    buffer.arr = malloc(capacity * sizeof(int));

    if (buffer.arr == NULL)
    {
        printf("Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }

    buffer.front = 0;
    buffer.rear = 0;
    buffer.count = 0;
    buffer.capacity = capacity;

    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&not_full, NULL);
    pthread_cond_init(&not_empty, NULL);
}

void insert(int value)
{
    pthread_mutex_lock(&mutex);

    while (buffer.count == buffer.capacity)
    {
        pthread_cond_wait(&not_full, &mutex);
    }

    buffer.arr[buffer.rear] = value;
    buffer.rear = (buffer.rear + 1) % buffer.capacity;
    buffer.count++;

    pthread_cond_signal(&not_empty);

    pthread_mutex_unlock(&mutex);
}

int removeElement()
{
    pthread_mutex_lock(&mutex);

    while (buffer.count == 0 && !productionDone)
    {
        pthread_cond_wait(&not_empty, &mutex);
    }

    if (buffer.count == 0 && productionDone)
    {
        pthread_mutex_unlock(&mutex);
        return -1;
    }

    int value = buffer.arr[buffer.front];

    buffer.front = (buffer.front + 1) % buffer.capacity;
    buffer.count--;

    pthread_cond_signal(&not_full);

    pthread_mutex_unlock(&mutex);

    return value;
}

void *produce(void *arg)
{
    ProducerArg *data = arg;

    for (int i = data->start; i < data->end; i++)
    {
        insert(input[i]);
    }

    return NULL;
}

void *consume(void *arg)
{
    (void)arg;

    while (1)
    {
        int value = removeElement();

        if (value == -1)
        {
            break;
        }

        pthread_mutex_lock(&mutex);

        totalConsumed++;
        sum += value;

        pthread_mutex_unlock(&mutex);
    }

    return NULL;
}

void destroyBuffer()
{
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&not_full);
    pthread_cond_destroy(&not_empty);

    free(buffer.arr);
}

int main()
{
    int N, P, C, S;

    if (scanf("%d %d %d %d", &N, &P, &C, &S) != 4 ||
        N < 1 || N > 100000 ||
        P < 1 || P > 10 ||
        C < 1 || C > 10 ||
        S < 1 || S > 1000)
    {
        printf("Invalid input.\n");
        return 1;
    }

    input = malloc(N * sizeof(int));

    if (input == NULL)
    {
        printf("Memory allocation failed.\n");
        return 1;
    }

    for (int i = 0; i < N; i++)
    {
        if (scanf("%d", &input[i]) != 1 || input[i] <= 0)
        {
            printf("Invalid input.\n");
            free(input);
            return 1;
        }
    }

    initializeBuffer(S);

    pthread_t producers[10];
    pthread_t consumers[10];

    ProducerArg args[10];

    for (int i = 0; i < C; i++)
    {
        pthread_create(&consumers[i], NULL, consume, NULL);
    }

    for (int i = 0; i < P; i++)
    {
        args[i].start = (i * N) / P;
        args[i].end = ((i + 1) * N) / P;

        pthread_create(&producers[i], NULL, produce, &args[i]);
    }

    for (int i = 0; i < P; i++)
    {
        pthread_join(producers[i], NULL);
    }

    pthread_mutex_lock(&mutex);

    productionDone = 1;

    pthread_cond_broadcast(&not_empty);

    pthread_mutex_unlock(&mutex);

    for (int i = 0; i < C; i++)
    {
        pthread_join(consumers[i], NULL);
    }

    printf("Total elements consumed: %d\n", totalConsumed);
    printf("Sum of elements: %lld\n", sum);

    destroyBuffer();
    free(input);

    return 0;
}