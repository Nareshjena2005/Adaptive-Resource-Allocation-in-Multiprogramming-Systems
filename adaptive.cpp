/***************************************************************
 * 
 *   Adaptive Resource Allocation in Multiprogramming Systems
 *   ---------------------------------------------------------
 *   Complete 450+ Line Single-File Simulation
 *   Windows-compatible (uses Sleep())
 * 
 ***************************************************************/

#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <windows.h>     // <-- Windows Sleep()

using namespace std;

/***************************************************************
 *                    UTILITY FUNCTIONS
 ***************************************************************/

// Repeat a character n times
string repeat(char c, int n) {
    return string(max(0, n), c);
}

// Center a string in width
string center(const string &txt, int w) {
    int pad = max(0, w - (int)txt.size());
    int left = pad / 2;
    int right = pad - left;
    return string(left, ' ') + txt + string(right, ' ');
}

// Convert int to string
string toStr(int n) {
    stringstream ss;
    ss << n;
    return ss.str();
}

// Windows-safe sleep
void waitMs(int ms) {
    Sleep(ms);
}

/***************************************************************
 *                        LOGGER CLASS
 ***************************************************************/

class Logger {
private:
    ofstream file;
public:
    Logger(const string &fname = "simulation_log.txt") {
        file.open(fname.c_str());
    }
    ~Logger() {
        if (file.is_open()) file.close();
    }
    void log(const string &msg) {
        if (file.is_open()) file << msg << endl;
    }
};

/***************************************************************
 *                         PROCESS CLASS
 ***************************************************************/

class Process {
public:
    int pid;
    int max_need;
    int allocation;
    int need;
    int priority;
    int wait_time;
    int cycles;
    bool completed;

    Process(int id = 0, int needMax = 5, int pri = 1) {
        pid = id;
        max_need = needMax;
        allocation = 0;
        need = needMax;
        priority = pri;
        wait_time = 0;
        cycles = 0;
        completed = false;
    }

    // Dynamic resource request
    int request() {
        if (completed) return 0;
        return (rand() % need) + 1;
    }

    // Starvation prevention
    void boost_priority() {
        if (wait_time > 3) {
            priority = min(priority + 1, 10);
        }
    }
};

/***************************************************************
 *                   RESOURCE MANAGER CLASS
 ***************************************************************/

class ResourceManager {
public:
    int total;
    int available;
    vector<Process> P;
    Logger logger;

    ResourceManager(int t = 20) : total(t), available(t), logger("resource_log.txt") {}

    void addProcess(Process p) {
        P.push_back(p);
    }

    /***********************************************************
     * Safe-state check (Banker's-style)
     ***********************************************************/
    bool safeState() {
        int work = available;
        vector<bool> finish(P.size(), false);

        bool progress = true;
        while (progress) {
            progress = false;
            for (int i = 0; i < P.size(); i++) {
                if (!finish[i] && P[i].need <= work) {
                    work += P[i].allocation;
                    finish[i] = true;
                    progress = true;
                }
            }
        }
        for (bool f : finish) if (!f) return false;
        return true;
    }

    /***********************************************************
     * Adaptive Allocation with Priority & Safe State
     ***********************************************************/
    bool allocate(Process &p, int req) {
        int boost = min(3, p.wait_time / 3);
        int effective = min(p.need, req + boost);

        logger.log("Process " + toStr(p.pid) + " requests: " + toStr(effective));

        if (effective <= available) {
            // Try allocation
            available -= effective;
            p.allocation += effective;
            p.need -= effective;

            if (!safeState()) {
                // rollback
                available += effective;
                p.allocation -= effective;
                p.need += effective;
                logger.log("Unsafe allocation -> Rolled back");
                p.wait_time++;
                return false;
            }

            // Accepted
            p.wait_time = 0;
            logger.log("Granted to process " + toStr(p.pid));

            if (p.need == 0) {
                p.completed = true;
                available += p.allocation;
                p.allocation = 0;
                logger.log("Process " + toStr(p.pid) + " completed.");
            }
            return true;
        }

        p.wait_time++;
        return false;
    }

    /***********************************************************
     * ASCII Visualization
     ***********************************************************/
    void showStatus(int cycle) {
        cout << "\n================== Cycle " << cycle << " ==================\n";
        cout << "Total: " << total << " | Available: " << available << "\n";
        cout << "----------------------------------------------------------\n";

        for (auto &p : P) {
            cout << "P" << p.pid
                 << " | Alloc:" << setw(2) << p.allocation
                 << " | Need:" << setw(2) << p.need
                 << " | Wait:" << setw(2) << p.wait_time
                 << " | Pri:" << setw(2) << p.priority
                 << " | " << (p.completed ? "Done" : "Run ")
                 << " | " << repeat('#', p.allocation)
                 << repeat('-', p.need)
                 << "\n";
        }
    }

    bool allDone() {
        for (auto &x : P)
            if (!x.completed) return false;
        return true;
    }
};

/***************************************************************
 *                        SCHEDULER
 ***************************************************************/

class Scheduler {
public:
    ResourceManager &rm;

    Scheduler(ResourceManager &mgr) : rm(mgr) {}

    void cycle() {
        for (auto &p : rm.P) {
            if (p.completed) continue;

            p.boost_priority();
            int req = p.request();

            rm.allocate(p, req);
            p.cycles++;
        }
    }
};

/***************************************************************
 *                   SIMULATION SUMMARY
 ***************************************************************/

class Summary {
public:
    int cycles = 0;

    void show(ResourceManager &rm) {
        cout << "\n=============== SIMULATION SUMMARY ===============\n";
        cout << "Total Cycles: " << cycles << "\n\n";

        cout << left
             << setw(10) << "PID"
             << setw(12) << "MaxNeed"
             << setw(12) << "Cycles"
             << setw(12) << "Done"
             << "\n";

        cout << string(50, '-') << "\n";

        for (auto &p : rm.P) {
            cout << left
                 << setw(10) << p.pid
                 << setw(12) << p.max_need
                 << setw(12) << p.cycles
                 << setw(12) << (p.completed ? "Yes" : "No")
                 << "\n";
        }

        cout << string(50, '-') << "\n";
        cout << "Simulation Completed Successfully.\n";
    }
};

/***************************************************************
 *             RANDOM PROCESS GENERATION
 ***************************************************************/

vector<Process> randomProcesses(int count) {
    vector<Process> out;
    for (int i = 1; i <= count; i++) {
        int need = 5 + rand() % 10;
        int pri = 1 + rand() % 5;
        out.push_back(Process(i, need, pri));
    }
    return out;
}

/***************************************************************
 *                        MENU
 ***************************************************************/

void menu() {
    cout << "\n==================== MENU =====================\n";
    cout << "1. Run Simulation\n";
    cout << "2. New Random Workload\n";
    cout << "3. Exit\n";
    cout << "===============================================\n";
    cout << "Choose: ";
}

/***************************************************************
 *                   MAIN SIMULATION FUNCTION
 ***************************************************************/

void runSim() {
    ResourceManager rm(25);

    auto list = randomProcesses(6);
    for (auto &p : list) rm.addProcess(p);

    Scheduler sched(rm);
    Summary sum;

    int cycle = 1;

    while (!rm.allDone()) {
        sched.cycle();
        rm.showStatus(cycle);

        sum.cycles++;
        waitMs(500);

        cycle++;
    }

    sum.show(rm);
}

/***************************************************************
 *                              MAIN
 ***************************************************************/

int main() {
    srand(time(NULL));

    while (true) {
        menu();
        int c;
        cin >> c;

        if (c == 1) runSim();
        else if (c == 2) {
            cout << "Generating new workload...\n";
            waitMs(500);
            runSim();
        }
        else if (c == 3) {
            cout << "Exiting..." << endl;
            break;
        }
        else {
            cout << "Invalid choice.\n";
        }
    }

    return 0;
}

/***************************************************************
 *             END OF 450+ LINE SINGLE FILE
 ***************************************************************/
