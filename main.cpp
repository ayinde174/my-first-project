#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <string>

using namespace std;

struct Process {
    string name;
    int arrival;
    int burst;
    int priority;
    int order;
};

struct Result {
    int finish = 0;
    int turnaround = 0;
    int waiting = 0;
    int response = 0;
};

struct Segment {
    string name;
    int start;
    int end;
};

struct Schedule {
    vector<Result> results;
    vector<Segment> gantt;
    double avgWaiting = 0;
    double avgTurnaround = 0;
    double avgResponse = 0;
};

// Extract process number: P1 -> 1
int processNumber(string name) {
    return stoi(name.substr(1));
}

// Read processes from input.txt
vector<Process> readFile() {

    vector<Process> processes;
    ifstream file("input.txt");

    if (!file.is_open()) {
        cout << "Error: Cannot open input.txt\n";
        return processes;
    }

    string line;
    int order = 0;

    while (getline(file, line)) {

        if (line.empty() || line[0] == '#')
            continue;

        stringstream ss(line);

        Process p;

        if (ss >> p.name >> p.arrival
               >> p.burst >> p.priority) {

            if (p.arrival < 0 || p.burst <= 0) {
                cout << "Invalid process data!\n";
                return {};
            }

            p.order = order++;
            processes.push_back(p);
        }
    }

    file.close();

    return processes;
}

// Calculate statistics
void calculate(
    const vector<Process>& processes,
    Schedule& s
) {

    int n = processes.size();

    s.results.resize(n);

    double totalWaiting = 0;
    double totalTurnaround = 0;
    double totalResponse = 0;

    for (int i = 0; i < n; i++) {

        Result& r = s.results[i];

        r.turnaround =
            r.finish - processes[i].arrival;

        r.waiting =
            r.turnaround - processes[i].burst;

        r.response =
            r.finish - processes[i].burst
            - processes[i].arrival;

        totalWaiting += r.waiting;
        totalTurnaround += r.turnaround;
        totalResponse += r.response;
    }

    s.avgWaiting = totalWaiting / n;
    s.avgTurnaround = totalTurnaround / n;
    s.avgResponse = totalResponse / n;
}

// FCFS Scheduling
Schedule FCFS(vector<Process> p) {

    Schedule s;

    sort(p.begin(), p.end(),
        [](const Process& a, const Process& b) {

            if (a.arrival != b.arrival)
                return a.arrival < b.arrival;

            return a.order < b.order;
        });

    int time = 0;

    for (const Process& x : p) {

        if (time < x.arrival) {

            s.gantt.push_back({
                "IDLE", time, x.arrival
            });

            time = x.arrival;
        }

        int start = time;

        time += x.burst;

        s.gantt.push_back({
            x.name, start, time
        });

        s.results.resize(
            max(s.results.size(),
                (size_t)x.order + 1)
        );

        s.results[x.order].finish = time;
    }

    calculate(
        [&]() {
            vector<Process> original(p);
            sort(original.begin(), original.end(),
                [](const Process& a, const Process& b) {
                    return a.order < b.order;
                });
            return original;
        }(),
        s
    );

    return s;
}

// SJF Non-Preemptive Scheduling
Schedule SJF(vector<Process> p) {

    Schedule s;

    int n = p.size();
    vector<bool> done(n, false);

    int completed = 0;
    int time = 0;

    while (completed < n) {

        int best = -1;

        for (int i = 0; i < n; i++) {

            if (done[i] || p[i].arrival > time)
                continue;

            if (best == -1 ||
                p[i].burst < p[best].burst ||
                (p[i].burst == p[best].burst &&
                 p[i].arrival < p[best].arrival) ||
                (p[i].burst == p[best].burst &&
                 p[i].arrival == p[best].arrival &&
                 processNumber(p[i].name) <
                 processNumber(p[best].name))) {

                best = i;
            }
        }

        // CPU is idle if no process has arrived
        if (best == -1) {

            int nextArrival = -1;

            for (int i = 0; i < n; i++) {

                if (!done[i] &&
                    (nextArrival == -1 ||
                     p[i].arrival < nextArrival)) {

                    nextArrival = p[i].arrival;
                }
            }

            s.gantt.push_back({
                "IDLE", time, nextArrival
            });

            time = nextArrival;
            continue;
        }

        int start = time;

        time += p[best].burst;

        s.gantt.push_back({
            p[best].name, start, time
        });

        s.results.resize(n);

        s.results[p[best].order].finish = time;

        done[best] = true;
        completed++;
    }

    // Restore original process order
    vector<Process> original = p;

    sort(original.begin(), original.end(),
        [](const Process& a, const Process& b) {
            return a.order < b.order;
        });

    calculate(original, s);

    return s;
}

// Print Gantt Chart
void printGantt(const Schedule& s) {

    cout << "\nGantt Chart:\n";

    for (const Segment& x : s.gantt) {

        cout << "| " << x.name << " "
             << x.start << "-" << x.end << " ";
    }

    cout << "|\n";
}

// Print results table
void printResults(
    const vector<Process>& p,
    const Schedule& s
) {

    cout << "\n";
    cout << left
         << setw(10) << "Process"
         << setw(10) << "Finish"
         << setw(13) << "Turnaround"
         << setw(10) << "Waiting"
         << setw(10) << "Response"
         << "\n";

    for (int i = 0; i < p.size(); i++) {

        cout << left
             << setw(10) << p[i].name
             << setw(10) << s.results[i].finish
             << setw(13) << s.results[i].turnaround
             << setw(10) << s.results[i].waiting
             << setw(10) << s.results[i].response
             << "\n";
    }

    cout << fixed << setprecision(2);

    cout << "\nAverage Waiting Time = "
         << s.avgWaiting << "\n";

    cout << "Average Turnaround Time = "
         << s.avgTurnaround << "\n";

    cout << "Average Response Time = "
         << s.avgResponse << "\n";
}

// Compare algorithms
void compare(const Schedule& f, const Schedule& s) {

    cout << "\n========== Comparison ==========\n";

    cout << fixed << setprecision(2);

    cout << "\nWaiting Time:\n";

    cout << (f.avgWaiting < s.avgWaiting
        ? "FCFS is better"
        : f.avgWaiting > s.avgWaiting
        ? "SJF is better"
        : "Both are equal");

    cout << " (FCFS = " << f.avgWaiting
         << ", SJF = " << s.avgWaiting << ")\n";

    cout << "\nTurnaround Time:\n";

    cout << (f.avgTurnaround < s.avgTurnaround
        ? "FCFS is better"
        : f.avgTurnaround > s.avgTurnaround
        ? "SJF is better"
        : "Both are equal");

    cout << " (FCFS = " << f.avgTurnaround
         << ", SJF = " << s.avgTurnaround << ")\n";

    cout << "\nResponse Time:\n";

    cout << (f.avgResponse < s.avgResponse
        ? "FCFS is better"
        : f.avgResponse > s.avgResponse
        ? "SJF is better"
        : "Both are equal");

    cout << " (FCFS = " << f.avgResponse
         << ", SJF = " << s.avgResponse << ")\n";
}

// Main Function
int main() {

    vector<Process> processes = readFile();

    if (processes.empty()) {
        cout << "No processes found!\n";
        return 1;
    }

    cout << "CPU SCHEDULING SIMULATOR\n";

    cout << "\nNumber of Processes: "
         << processes.size() << "\n";

    // Run FCFS
    Schedule fcfs = FCFS(processes);

    cout << "\n========== FCFS ==========\n";

    printGantt(fcfs);

    printResults(processes, fcfs);

    // Run SJF
    Schedule sjf = SJF(processes);

    cout << "\n========== SJF ==========\n";

    printGantt(sjf);

    printResults(processes, sjf);

    // Compare both algorithms
    compare(fcfs, sjf);

    cout << "\nProgram Finished Successfully!\n";

    return 0;
}