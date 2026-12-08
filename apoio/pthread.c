#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>

#define	MAX_CAPACITY		100
#define	MAX_ITERATIONS		1000000000
#define	NUMBER_OF_THREADS	1

uint32_t counter = 0;
pthread_t consumer[NUMBER_OF_THREADS];
pthread_t  producer[NUMBER_OF_THREADS];
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void hardtime() {
	uint32_t i, a = 1, b = 2;
	for(i = 0; i < 10000000; i++)
		a = a * b;
}

void* consumer_behavior(void* p) {
	while(1);
	uint32_t i;
	for(i = 0; i < MAX_ITERATIONS; i++) {
		//pthread_mutex_lock(&mutex);
		if(counter > 0)
			counter--;
		//printf("CONSUMER #%u = %u\n", *(uint32_t*)(p), counter);
		//pthread_mutex_unlock(&mutex);
	}
	pthread_exit(p);
}

void* producer_behavior(void* p) {
	while(1);
	uint32_t i;
	for(i = 0; i < MAX_ITERATIONS; i++) {
		//pthread_mutex_lock(&mutex);
		if(counter < MAX_CAPACITY)
			counter++;
		//printf("PRODUCER #%u = %u\n", *(uint32_t*)(p), counter);
		//pthread_mutex_unlock(&mutex);
	}
	pthread_exit(p);
}

// HOW TO COMPILE ME: gcc -Wall -g -pg pthread.c -o pthread.bin -lpthread
int main() {
	uint32_t i;
	for(i = 0; i < NUMBER_OF_THREADS; i++) {
		uint32_t* index_c = (uint32_t*)malloc(sizeof(uint32_t));
		uint32_t* index_p = (uint32_t*)malloc(sizeof(uint32_t));
		*index_c = i;
		*index_p = i;
		pthread_create(&consumer[i], NULL, consumer_behavior, (void*)(index_c));
		pthread_create(&producer[i], NULL, producer_behavior, (void*)(index_p));
	}
	//hardtime();
	void* return_value = malloc(sizeof(uint32_t));
	for(i = 0; i < NUMBER_OF_THREADS; i++) {
		pthread_join(consumer[i], &return_value);
		printf("CONSUMER #%u STATUS = %u\n", i, *(uint32_t*)(return_value));
		pthread_join(producer[i], &return_value);
		printf("PRODUCER #%u STATUS = %u\n", i, *(uint32_t*)(return_value));
	}
	return 0;
}
