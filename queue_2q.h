#ifndef QUEUE_2Q_H
#define QUEUE_2Q_H

#include <stdio.h>
#include <stdlib.h>

typedef struct Client {
    int id;
    double ArrivalTime;
    double QueueArrivalTime;
    double StartServiceTime;
    double ServiceTime;
    double TotalWaiting;
} Client;

typedef struct QueueNode {
    Client data;
    struct QueueNode* next;
} QueueNode;

typedef struct Queue {
    QueueNode* front;
    QueueNode* rear;
    int size;
} Queue;

void initQueue(Queue* q) {
    q->front = NULL;
    q->rear = NULL;
    q->size = 0;
}

int isQueueEmpty(Queue* q) {
    return q->front == NULL;
}

void pushQueue(Queue* q, Client c) {
    QueueNode* newNode = malloc(sizeof(QueueNode));

    if (!newNode) {
        printf("Error: Memory allocation failed in pushQueue\n");
        exit(1);
    }

    newNode->data = c;
    newNode->next = NULL;

    if (q->rear == NULL) {
        q->front = newNode;
        q->rear = newNode;
    } else {
        q->rear->next = newNode;
        q->rear = newNode;
    }

    q->size++;
}

Client popQueue(Queue* q) {
    if (isQueueEmpty(q)) {
        printf("Error: popQueue called on empty queue\n");
        exit(1);
    }

    QueueNode* temp = q->front;
    Client data = temp->data;

    q->front = q->front->next;

    if (q->front == NULL) {
        q->rear = NULL;
    }

    free(temp);
    q->size--;

    return data;
}

void clearQueue(Queue* q) {
    while (!isQueueEmpty(q)) {
        popQueue(q);
    }
}

#endif