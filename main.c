#include <stdio.h>
#include <stdlib.h>
#include "utils.h"
#include "simulation.h"

#define MAX_QUEUE_CAPACITY 5000 
#define MAX_SERVER_LIMIT 100

int main() {
    // Create Logging
    if (!initLogger("simulator.log")) {
        printf("Cannot start logger. Exiting...\n");
        return 1;
    }

    // Create distributed engine
    SimulationEngine* engine = initSimulationEngine(MAX_QUEUE_CAPACITY);
    if (!engine) {
        sysLog(LOG_ERROR, "Failed to initialize Simulation Engine.");
        return 1;
    }

    bool is_running = true;

    while (is_running) {
        printHeader();
        printMenu();
        
        int choice = getSafeIntInput(COLOR_CYAN "\nSelect command [1-6]: " COLOR_RESET, 1, 6);

        switch (choice) {
            case 1: { // Initialize Server
                int num_srv = getSafeIntInput("Enter number of servers to deploy (1-100): ", 1, MAX_SERVER_LIMIT);
                setServersForEngine(engine, num_srv);
                printf(COLOR_GREEN "\n[SUCCESS] %d Servers deployed successfully.\n" COLOR_RESET, num_srv);
                pauseScreen();
                break;
            }
            case 2: { // Load Requests
                printf("\nSelect data source:\n");
                printf("  1. Load from 'requests.txt'\n");
                printf("  2. Generate Random Workload\n");
                int req_choice = getSafeIntInput("Choice [1-2]: ", 1, 2);
                
                int loaded = 0;
                if (req_choice == 1) {
                    loaded = loadRequestsFromFile(engine->pending_queue, "requests.txt");
                    if (loaded == -1) {
                        printWarning("File 'requests.txt' not found! Falling back to 0 loaded.");
                    } else {
                        printf(COLOR_GREEN "\n[SUCCESS] %d requests queued from file.\n" COLOR_RESET, loaded);
                    }
                } else {
                    int num_req = getSafeIntInput("Enter number of requests to generate: ", 1, MAX_QUEUE_CAPACITY);
                    loaded = generateRandomRequests(engine->pending_queue, num_req);
                    printf(COLOR_GREEN "\n[SUCCESS] %d random requests queued.\n" COLOR_RESET, loaded);
                }
                pauseScreen();
                break;
            }
            case 3: { // Run Simulation
                runSimulation(engine);
                break;
            }
            case 4: { // Show Statistics
                showDetailedStatistics(engine);
                break;
            }
            case 5: { // Purge & Reset
                printf(COLOR_RED "\n[WARNING] You are about to DELETE ALL simulation data and reset the engine.\n" COLOR_RESET);
                printf("Are you sure you want to proceed? (y/n): ");
                
                char confirm;
                scanf(" %c", &confirm);
                
                // Xóa bộ đệm bàn phím để tránh trôi lệnh cho các lần nhập sau
                int c;
                while ((c = getchar()) != '\n' && c != EOF);

                if (confirm == 'y' || confirm == 'Y') {
                    destroySimulationEngine(engine);
                    engine = initSimulationEngine(MAX_QUEUE_CAPACITY);
                    printf(COLOR_GREEN "[SUCCESS] System memory purged and re-initialized.\n" COLOR_RESET);
                    sysLog(LOG_SYSTEM, "User executed manual system reset.");
                } else {
                    printf(COLOR_BLUE "[INFO] System reset canceled. Your data is safe.\n" COLOR_RESET);
                    sysLog(LOG_INFO, "User canceled manual system reset.");
                }
                
                pauseScreen();
                break;
            }
            case 6: { // Exit
                is_running = false;
                break;
            }
        } // Đóng ngoặc của switch (choice)
    } // Đóng ngoặc của while (is_running)

    // Dọn dẹp tài nguyên trước khi thoát để tránh Memory Leak
    destroySimulationEngine(engine);
    closeLogger();
    
    printf(COLOR_CYAN "\nSimulator safely shutdown. Goodbye!\n" COLOR_RESET);
    return 0;
} // Đóng ngoặc của hàm main()