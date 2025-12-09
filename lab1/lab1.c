#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>

pthread_mutex_t mutex;
pthread_cond_t condition;
int ready = 0;
void* event_data = NULL;
int shutdown = 0;

void* producer_thread(void* arg) {
    int count = 0;
    while(!shutdown){
        pthread_mutex_lock(&mutex);
        if(ready){
            pthread_mutex_unlock(&mutex);
            continue;
        }
        sleep(1);
        ready = 1;
        count += 1;
        event_data = &count;
        pthread_cond_signal(&condition);
        printf("Поставщик отправил уведомление %d раз\n", count);
        pthread_mutex_unlock(&mutex);
    }
    printf("Поставщик завершил работу\n");
    return NULL;
}

void* consumer_thread(void* arg) {
    

    while (!shutdown) {
        pthread_mutex_lock(&mutex);
        while(!ready){
            pthread_cond_wait(&condition,&mutex);
        }
        ready = 0;
        printf("Потребитель получил сообщение от поставщика: %d\n", *(int*)event_data);
        pthread_mutex_unlock(&mutex);
    }
    
    printf("Потребитель завершил работу\n");
    return NULL;
}

int main() {

    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&condition, NULL);
    pthread_t producer, consumer;
    pthread_create(&consumer, NULL, consumer_thread, NULL);
    pthread_create(&producer, NULL, producer_thread, NULL);
    sleep(3);

    shutdown = 1;
    pthread_mutex_lock(&mutex);
    pthread_cond_broadcast(&condition);
    pthread_mutex_unlock(&mutex);
    pthread_cond_destroy(&condition);
    pthread_mutex_destroy(&mutex);
    pthread_join(consumer, NULL);
    pthread_join(producer, NULL);
    return 0;
}