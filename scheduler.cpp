#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <climits>
using namespace std;

struct Process {
    string name;
    int arrival, burst, priority, order;
    int start = -1, finish = 0;
};

struct Segment {
    string name;
    int start, finish;
};

struct Metrics {
    double avgWT = 0.0;
    double avgTAT = 0.0;
    double avgRT = 0.0;
    double cpuUtil = 0.0;
};

vector<Process> readInput(const string& filename) {
    ifstream file(filename);
    if (!file) {
        cerr << "Error: cannot open " << filename << '\n';
        exit(1);
    }

    vector<Process> processes;
    string line;
    int order = 0;

    while (getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        istringstream row(line);
        Process p;
        if (row >> p.name >> p.arrival >> p.burst >> p.priority) {
            p.order = order++;
            if (p.arrival < 0 || p.burst <= 0) {
                cerr << "Error: arrival must be >= 0 and burst must be > 0.\n";
                exit(1);
            }
            processes.push_back(p);
        }
    }

    if (processes.empty()) {
        cerr << "Error: no processes found in input file.\n";
        exit(1);
    }
    return processes;
}

void printGantt(const vector<Segment>& gantt) {
    cout << "\nGantt Chart:\n";
    for (const auto& s : gantt) cout << "| " << s.name << " ";
    cout << "|\n";

    if (!gantt.empty()) {
        cout << gantt[0].start;
        for (const auto& s : gantt) {
            cout << "    " << s.finish;
        }
        cout << '\n';
    }
}

Metrics printTableAndMetrics(const vector<Process>& p, const vector<Segment>& gantt) {
    double totalWT = 0, totalTAT = 0, totalRT = 0;
    int idleTime = 0;
    int totalTime = gantt.empty() ? 0 : gantt.back().finish;

    for (const auto& s : gantt) {
        if (s.name == "IDLE") {
            idleTime += (s.finish - s.start);
        }
    }

    cout << "\nProcess  Arrival  Burst  Start  Finish  WT  TAT  RT\n";
    for (const auto& x : p) {
        int wt = x.start - x.arrival;
        int tat = x.finish - x.arrival;
        int rt = x.start - x.arrival;
        totalWT += wt;
        totalTAT += tat;
        totalRT += rt;
        cout << left << setw(9) << x.name
             << setw(9) << x.arrival << setw(7) << x.burst
             << setw(7) << x.start << setw(8) << x.finish
             << setw(4) << wt << setw(5) << tat << rt << '\n';
    }

    Metrics m;
    m.avgWT = totalWT / p.size();
    m.avgTAT = totalTAT / p.size();
    m.avgRT = totalRT / p.size();
    m.cpuUtil = (totalTime > 0) ? (static_cast<double>(totalTime - idleTime) / totalTime * 100.0) : 0.0;

    cout << fixed << setprecision(2);
    cout << "Average WT  = " << m.avgWT << '\n';
    cout << "Average TAT = " << m.avgTAT << '\n';
    cout << "Average RT  = " << m.avgRT << '\n';
    cout << "CPU Util    = " << m.cpuUtil << "%\n";
    return m;
}

Metrics runFCFS(const vector<Process>& input) {
    vector<Process> p = input;
    stable_sort(p.begin(), p.end(), [](const Process& a, const Process& b) {
        if (a.arrival != b.arrival) return a.arrival < b.arrival;
        return a.order < b.order;
    });

    vector<Segment> gantt;
    int time = 0;

    for (auto& x : p) {
        if (time < x.arrival) {
            gantt.push_back({"IDLE", time, x.arrival});
            time = x.arrival;
        }
        x.start = time;
        time += x.burst;
        x.finish = time;
        gantt.push_back({x.name, x.start, x.finish});
    }

    cout << "\n========== FCFS ==========\n";
    printGantt(gantt);
    return printTableAndMetrics(p, gantt);
}

Metrics runSJF(const vector<Process>& input) {
    vector<Process> p = input;
    vector<bool> done(p.size(), false);
    vector<Segment> gantt;
    int completed = 0, time = 0;

    while (completed < static_cast<int>(p.size())) {
        int best = -1;

        for (int i = 0; i < static_cast<int>(p.size()); ++i) {
            if (done[i] || p[i].arrival > time) continue;

            if (best == -1 ||
                p[i].burst < p[best].burst ||
                (p[i].burst == p[best].burst && p[i].arrival < p[best].arrival) ||
                (p[i].burst == p[best].burst && p[i].arrival == p[best].arrival &&
                 p[i].order < p[best].order)) {
                best = i;
            }
        }

        if (best == -1) {
            int nextArrival = INT_MAX;
            for (int i = 0; i < static_cast<int>(p.size()); ++i) {
                if (!done[i]) nextArrival = min(nextArrival, p[i].arrival);
            }
            gantt.push_back({"IDLE", time, nextArrival});
            time = nextArrival;
            continue;
        }

        p[best].start = time;
        time += p[best].burst;
        p[best].finish = time;
        gantt.push_back({p[best].name, p[best].start, p[best].finish});
        done[best] = true;
        ++completed;
    }

    cout << "\n========== SJF (Non-Preemptive) ==========\n";
    printGantt(gantt);
    return printTableAndMetrics(p, gantt);
}

void printComparison(const Metrics& fcfs, const Metrics& sjf) {
    cout << "\n========== Comparison (FCFS vs SJF) ==========\n";
    cout << left << setw(16) << "Metric"
         << setw(10) << "FCFS"
         << setw(10) << "SJF"
         << "Better\n";
    cout << "----------------------------------------------\n";
    cout << fixed << setprecision(2);
    cout << left << setw(16) << "Avg WT"
         << setw(10) << fcfs.avgWT
         << setw(10) << sjf.avgWT
         << (sjf.avgWT < fcfs.avgWT ? "SJF" : (fcfs.avgWT < sjf.avgWT ? "FCFS" : "Tie")) << '\n';

    cout << left << setw(16) << "Avg TAT"
         << setw(10) << fcfs.avgTAT
         << setw(10) << sjf.avgTAT
         << (sjf.avgTAT < fcfs.avgTAT ? "SJF" : (fcfs.avgTAT < sjf.avgTAT ? "FCFS" : "Tie")) << '\n';

    cout << left << setw(16) << "Avg RT"
         << setw(10) << fcfs.avgRT
         << setw(10) << sjf.avgRT
         << (sjf.avgRT < fcfs.avgRT ? "SJF" : (fcfs.avgRT < sjf.avgRT ? "FCFS" : "Tie")) << '\n';
}

int main() {
    const string filename = "input.txt";
    vector<Process> processes = readInput(filename);

    cout << "CPU Scheduling Simulator - Group 4P9X\n";
    cout << "Input file: " << filename << '\n';

    Metrics fcfsMetrics = runFCFS(processes);
    Metrics sjfMetrics = runSJF(processes);
    printComparison(fcfsMetrics, sjfMetrics);

    return 0;
