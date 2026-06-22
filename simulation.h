#ifndef SIMULATION_H
#define SIMULATION_H

#include "server.h"
#include "request.h"

// Engine distributes resources 
typedef struct {
    Server* servers;
    int num_servers;
    
    RequestQueue* pending_queue;   // Chứa requests chưa tới giờ
    RequestQueue* waiting_queue;   // Chứa requests đã tới giờ, đang đợi server rảnh
    RequestQueue* completed_queue; // Chứa requests đã xử lý xong để thống kê
    
    int current_time;
    int total_requests;
    int completed_requests;
    int dropped_requests;
} SimulationEngine;

SimulationEngine* initSimulationEngine(int max_queue_capacity);
void destroySimulationEngine(SimulationEngine* engine);

void setServersForEngine(SimulationEngine* engine, int num_servers);
void runSimulation(SimulationEngine* engine);
void showDetailedStatistics(SimulationEngine* engine);

#endif