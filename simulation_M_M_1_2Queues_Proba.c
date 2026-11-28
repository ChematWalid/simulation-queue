#include <stdio.h>
#include <stdlib.h>
#include "queue_2q.h"
#include "sorted_list_2q.h"
#include <math.h>
#include <time.h>

double expRandom(double mean) {
    double u = (double)rand() / ((double)RAND_MAX + 1.0);
    return -mean * log(1.0 - u);
}

typedef enum AdditionalEvent{
    REENTER,
    LEAVE
} AdditionalEvent;

typedef enum QueueSelection{
    QUEUE_1,
    QUEUE_2
} QueueSelection;


AdditionalEvent getAdditionalEvent(double p){
    double u = (double)rand() / ((double)RAND_MAX + 1.0); // [0, 1)
    if(u < p){
        return REENTER;
    } else {
        return LEAVE;
    }
}

QueueSelection getQueueSelection(double p){
    double u = (double)rand() / ((double)RAND_MAX + 1.0); // [0, 1)
    if(u < p){
        return QUEUE_1;
    } else {
        return QUEUE_2;
    }
}

typedef enum ServerState {
    IDLE,
    BUSY
} ServerState;

double Tnow;
ServerState server1, server2;
Queue waitingQueue1, waitingQueue2;
Client clientInService1, clientInService2;
SortedList eventList;

int nextId = 1;
double sumResponse = 0.0;
double sumWaiting = 0.0;
long clientServed = 0;

void createEvent(EventType type, double time) {
    Event e = {type, time};
    insertInPlace(&eventList, e);
}

Event getEvent() {
    return popSortedList(&eventList);
}

void initialisation() {
    server1 = IDLE;
    server2 = IDLE;

    initQueue(&waitingQueue1);
    initQueue(&waitingQueue2);
    initSortedList(&eventList);

    Tnow = 0.0;

    sumResponse = 0.0;
    sumWaiting = 0.0;
    clientServed = 0;
    nextId = 1;

    createEvent(ARRIVAL, Tnow);
}

void Arrival(double arrivalTime, double serviceTime) {
    Client c;
    c.id = nextId++;
    c.ArrivalTime = Tnow;
    c.QueueArrivalTime = Tnow;
    c.StartServiceTime = 0.0;
    c.ServiceTime = expRandom(serviceTime);
    c.TotalWaiting = 0.0;

    pushQueue(&waitingQueue1, c);

    if (server1 == IDLE) {
        server1 = BUSY;
        createEvent(START_SERVICE_1, Tnow);
    }

    createEvent(ARRIVAL, Tnow + expRandom(arrivalTime));
}

void StartService1() {
    server1 = BUSY;

    clientInService1 = popQueue(&waitingQueue1);
    clientInService1.TotalWaiting += Tnow - clientInService1.QueueArrivalTime;
    clientInService1.StartServiceTime = Tnow;

    createEvent(DEPARTURE_1, Tnow + clientInService1.ServiceTime);
}

void Departure1() {
    Client c = clientInService1;
    c.QueueArrivalTime = Tnow;

    pushQueue(&waitingQueue2, c);

    //5dma t3 departure
    if (isQueueEmpty(&waitingQueue1)) {
        server1 = IDLE;
    } else {
        createEvent(START_SERVICE_1, Tnow);
    }

    //5dma t3 arrival
    if (server2 == IDLE) {
        server2 = BUSY;
        createEvent(START_SERVICE_2, Tnow);
    }
}

void StartService2() {
    server2 = BUSY;

    clientInService2 = popQueue(&waitingQueue2);
    clientInService2.TotalWaiting += Tnow - clientInService2.QueueArrivalTime;
    clientInService2.StartServiceTime = Tnow;
    createEvent(DEPARTURE_2, Tnow + clientInService2.ServiceTime);
}

void Departure2(double reenterProbability , double queue1Probability) {
    

    AdditionalEvent event = getAdditionalEvent(reenterProbability);
    if(event == REENTER){
        QueueSelection queueSelection = getQueueSelection(queue1Probability);
        clientInService2.QueueArrivalTime = Tnow;
        if(queueSelection == QUEUE_1){
            pushQueue(&waitingQueue1, clientInService2);
            if(server1 == IDLE){
                server1 = BUSY;
                createEvent(START_SERVICE_1, Tnow);
            }
        } else {
            pushQueue(&waitingQueue2, clientInService2);
        }
    }
    else{
        sumResponse += Tnow - clientInService2.ArrivalTime;
        sumWaiting += clientInService2.TotalWaiting;
        clientServed++;
    }
    
    if (isQueueEmpty(&waitingQueue2)) {
        server2 = IDLE;
    } else {
        createEvent(START_SERVICE_2, Tnow);
    }
}

void statistics() {
    printf("Clients served %ld\n", clientServed);
    printf("Mean response time %f\n", sumResponse / clientServed);
    printf("Mean waiting time %f\n", sumWaiting / clientServed);
    printf("Throughput %f\n", (double)clientServed / Tnow);
}

void simulate(double arrivalTime, double serviceTime, long maxClients, double reenterProbability, double queue1Probability) {
    srand(time(NULL));
    initialisation();

    while (clientServed < maxClients) {
        Event e = getEvent();
        Tnow = e.time;

        switch (e.type) {
            case ARRIVAL:
                Arrival(arrivalTime, serviceTime);
                break;

            case START_SERVICE_1:
                StartService1();
                break;

            case DEPARTURE_1:
                Departure1();
                break;

            case START_SERVICE_2:
                StartService2();
                break;

            case DEPARTURE_2:
                Departure2(reenterProbability, queue1Probability);
                break;
        }
    }

    statistics();

    clearQueue(&waitingQueue1);
    clearQueue(&waitingQueue2);
    clearSortedList(&eventList);
}

int main(int argc, char* argv[]) {
    double arrivalTime = 6.0;
    double serviceTime = 5.0;
    long maxClients = 10000000;
    double reenterProbability = 0.5;
    double queue1Probability = 0.5;
    if (argc > 1) {
        arrivalTime = atof(argv[1]);
    }
    if (argc > 2) {
        serviceTime = atof(argv[2]);
    }
    if (argc > 3) {
        maxClients = atol(argv[3]);
    }
    if (argc > 4) {
        reenterProbability = atof(argv[4]);
    }
    if (argc > 5) {
        queue1Probability = atof(argv[5]);
    }

    simulate(arrivalTime, serviceTime, maxClients, reenterProbability, queue1Probability);

    return 0;
}