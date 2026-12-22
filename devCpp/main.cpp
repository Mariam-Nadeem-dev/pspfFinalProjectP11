#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>
using namespace std;

const int MAX_REQUESTS = 100;
const int FLOORS = 10;
const int ELEVATORS = 2;

struct Request {
    int requestID;
    int sourceFloor;
    int destinationFloor;
    int passengerCount;
    int requestTime;
    int pickupTime;
    int assignedElevator;
    int status; // 0 pending, 1 completed, 2 assigned, 3 onboard
    int completionTime;
    int waitingTime;
};

struct Elevator {
    int elevatorID;
    int currentFloor;
    int direction; // 1 up, -1 down, 0 idle
    int currentPassengers;
    int capacity;
    int totalFloorsTravelled;
    int available;
};

struct SimulationResult {
    int totalRequests;
    int completedRequests;
    int pendingRequests;
    double averageWaitingTime;
    int totalFloorsTravelled;
    int simulationTime;
    int elevator1FloorsTravelled;
    int elevator2FloorsTravelled;
};

int absValue(int value) {
    return value < 0 ? -value : value;
}

int getDirection(int source, int destination) {
    if (destination > source) return 1;
    return -1;
}

bool validRequest(int source, int destination, int passengers, int requestTime) {
    return source >= 0 && source < FLOORS &&
           destination >= 0 && destination < FLOORS &&
           source != destination &&
           passengers >= 1 && passengers <= 6 &&
           requestTime >= 0;
}

bool readInteger(const char prompt[], int &value) {
    while (true) {
        cout << prompt;
        if (cin >> value) return true;

        if (cin.eof()) return false;

        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Invalid non-numeric input. Please enter a whole number.\n";
    }
}

void initializeElevators(Elevator elevators[], int floor1, int floor2) {
    for (int i = 0; i < ELEVATORS; i++) {
        elevators[i].elevatorID = i + 1;
        elevators[i].currentFloor = (i == 0 ? floor1 : floor2);
        elevators[i].direction = 0;
        elevators[i].currentPassengers = 0;
        elevators[i].capacity = 6;
        elevators[i].totalFloorsTravelled = 0;
        elevators[i].available = 1;
    }
}

void loadState(int &floor1, int &floor2, int &nextRequestID, int &nextRunID) {
    floor1 = 0;
    floor2 = 0;
    nextRequestID = 1;
    nextRunID = 1;

    ifstream state("elevator_state.txt");
    if (state >> floor1 >> floor2) {
        if (floor1 < 0 || floor1 >= FLOORS) floor1 = 0;
        if (floor2 < 0 || floor2 >= FLOORS) floor2 = 0;
    }
    state.close();

    ifstream counters("project_counters.txt");
    if (counters >> nextRequestID >> nextRunID) {
        if (nextRequestID < 1) nextRequestID = 1;
        if (nextRunID < 1) nextRunID = 1;
    }
    counters.close();
}

void saveState(int floor1, int floor2, int nextRequestID, int nextRunID) {
    ofstream state("elevator_state.txt");
    state << floor1 << "\n" << floor2 << "\n";
    state.close();

    ofstream counters("project_counters.txt");
    counters << nextRequestID << " " << nextRunID << "\n";
    counters.close();
}

int reservedPassengers(Request requests[], int count, int elevatorID) {
    int total = 0;
    for (int i = 0; i < count; i++) {
        if (requests[i].assignedElevator == elevatorID &&
            (requests[i].status == 2 || requests[i].status == 3)) {
            total += requests[i].passengerCount;
        }
    }
    return total;
}

bool elevatorHasWork(Request requests[], int count, int elevatorID) {
    for (int i = 0; i < count; i++) {
        if (requests[i].assignedElevator == elevatorID &&
            (requests[i].status == 2 || requests[i].status == 3)) {
            return true;
        }
    }
    return false;
}

bool stopAhead(Request requests[], int count, Elevator &e, int direction) {
    for (int i = 0; i < count; i++) {
        if (requests[i].assignedElevator != e.elevatorID) continue;

        if (requests[i].status == 2) {
            int floor = requests[i].sourceFloor;
            if ((direction == 1 && floor >= e.currentFloor) ||
                (direction == -1 && floor <= e.currentFloor)) return true;
        } else if (requests[i].status == 3) {
            int floor = requests[i].destinationFloor;
            if ((direction == 1 && floor >= e.currentFloor) ||
                (direction == -1 && floor <= e.currentFloor)) return true;
        }
    }
    return false;
}

int nearestStop(Request requests[], int count, Elevator &e, int direction) {
    int bestFloor = -1;
    int bestDistance = 100000;

    for (int i = 0; i < count; i++) {
        if (requests[i].assignedElevator != e.elevatorID) continue;

        int floor = -1;
        if (requests[i].status == 2) floor = requests[i].sourceFloor;
        if (requests[i].status == 3) floor = requests[i].destinationFloor;
        if (floor == -1) continue;

        if (direction == 1 && floor < e.currentFloor) continue;
        if (direction == -1 && floor > e.currentFloor) continue;

        int distance = absValue(floor - e.currentFloor);
        if (distance < bestDistance) {
            bestDistance = distance;
            bestFloor = floor;
        }
    }
    return bestFloor;
}

void updateDirection(Request requests[], int count, Elevator &e) {
    if (!elevatorHasWork(requests, count, e.elevatorID)) {
        e.direction = 0;
        e.available = 1;
        return;
    }

    e.available = 0;

    if (e.direction == 0) {
        int bestFloor = -1;
        int bestDistance = 100000;
        int bestDirection = 0;

        for (int i = 0; i < count; i++) {
            if (requests[i].assignedElevator != e.elevatorID) continue;
            int floor = -1;
            int d = 0;
            if (requests[i].status == 2) {
                floor = requests[i].sourceFloor;
                d = (floor == e.currentFloor)
                    ? getDirection(requests[i].sourceFloor, requests[i].destinationFloor)
                    : (floor > e.currentFloor ? 1 : -1);
            } else if (requests[i].status == 3) {
                floor = requests[i].destinationFloor;
                d = (floor > e.currentFloor ? 1 : -1);
            }
            if (floor == -1) continue;
            int distance = absValue(floor - e.currentFloor);
            if (distance < bestDistance) {
                bestDistance = distance;
                bestFloor = floor;
                bestDirection = d;
            }
        }
        if (bestFloor != -1) e.direction = bestDirection;
    }

    if (e.direction != 0 && !stopAhead(requests, count, e, e.direction)) {
        int reverseDirection = -e.direction;
        if (stopAhead(requests, count, e, reverseDirection)) {
            e.direction = reverseDirection;
        } else {
            e.direction = 0;
        }
    }
}

void logEvent(ofstream &csv, ofstream &textLog, const char mode[],
              int runID, int time, const char eventName[],
              Elevator &e, Request &r) {
    csv << mode << "," << runID << "," << time << "," << eventName << ","
        << e.elevatorID << "," << r.requestID << ",1,"
        << e.currentFloor << "," << r.sourceFloor << ","
        << r.destinationFloor << "," << r.passengerCount << ","
        << e.direction << "," << r.requestTime << ","
        << r.pickupTime << "," << r.completionTime << "\n";

    textLog << "Time " << time << " | " << eventName
            << " | Elevator " << e.elevatorID
            << " | Request " << r.requestID
            << " | Floor " << e.currentFloor
            << " | Route " << r.sourceFloor << " -> " << r.destinationFloor
            << " | Passengers " << r.passengerCount << "\n";
}

bool continuesAssignedRoute(Request requests[], int count, Elevator &e,
                            Request &newRequest) {
    if (!elevatorHasWork(requests, count, e.elevatorID)) return false;

    int requiredDirection = getDirection(newRequest.sourceFloor,
                                         newRequest.destinationFloor);
    if (e.direction != requiredDirection) return false;

    // A new request is a route continuation if its pickup is on the
    // already-planned path, up to the furthest assigned destination.
    if (requiredDirection == 1) {
        int furthestDestination = -1;
        for (int i = 0; i < count; i++) {
            if (requests[i].assignedElevator != e.elevatorID) continue;
            if (requests[i].status == 2 || requests[i].status == 3) {
                if (requests[i].destinationFloor > furthestDestination)
                    furthestDestination = requests[i].destinationFloor;
            }
        }
        return newRequest.sourceFloor >= e.currentFloor &&
               newRequest.sourceFloor <= furthestDestination;
    }

    int lowestDestination = FLOORS;
    for (int i = 0; i < count; i++) {
        if (requests[i].assignedElevator != e.elevatorID) continue;
        if (requests[i].status == 2 || requests[i].status == 3) {
            if (requests[i].destinationFloor < lowestDestination)
                lowestDestination = requests[i].destinationFloor;
        }
    }
    return newRequest.sourceFloor <= e.currentFloor &&
           newRequest.sourceFloor >= lowestDestination;
}

int chooseElevator(Request requests[], int count, Elevator elevators[],
                   Request &r, bool directionBased) {
    int selected = -1;
    int bestScore = 1000000;

    for (int i = 0; i < ELEVATORS; i++) {
        Elevator &e = elevators[i];
        int reserved = reservedPassengers(requests, count, e.elevatorID);

        // Include both onboard and already-assigned groups in capacity checks.
        if (reserved + r.passengerCount > e.capacity) continue;

        bool hasWork = elevatorHasWork(requests, count, e.elevatorID);
        int distance = absValue(e.currentFloor - r.sourceFloor);
        int score = 0;

        if (!directionBased) {
            // FCFS baseline: assign the next request to an idle elevator.
            if (hasWork) continue;
            score = i;
        } else {
            int requiredDirection = getDirection(r.sourceFloor, r.destinationFloor);

            if (hasWork) {
                if (e.direction != requiredDirection) continue;
                if (e.direction == 1 && r.sourceFloor < e.currentFloor) continue;
                if (e.direction == -1 && r.sourceFloor > e.currentFloor) continue;

                // Prefer joining an elevator whose existing route already
                // passes this pickup floor; this avoids unnecessary travel.
                score = distance * 100 + reserved * 10 + i;
                if (continuesAssignedRoute(requests, count, e, r))
                    score -= 10000;
            } else {
                // Otherwise choose the nearest idle elevator; stable tie-break.
                score = distance * 100 + i;
            }
        }

        if (score < bestScore) {
            bestScore = score;
            selected = i;
        }
    }
    return selected;
}

void assignRequests(Request requests[], int count, Elevator elevators[],
                    bool directionBased, const char mode[], int runID,
                    int currentTime, ofstream &csv, ofstream &textLog) {
    for (int i = 0; i < count; i++) {
        Request &r = requests[i];
        if (r.status != 0 || r.requestTime > currentTime) continue;

        int selected = chooseElevator(requests, count, elevators, r, directionBased);
        if (selected == -1) continue;

        Elevator &e = elevators[selected];
        r.assignedElevator = e.elevatorID;
        r.status = 2;
        e.available = 0;

        if (e.direction == 0) {
            if (r.sourceFloor == e.currentFloor)
                e.direction = getDirection(r.sourceFloor, r.destinationFloor);
            else
                e.direction = (r.sourceFloor > e.currentFloor ? 1 : -1);
        }

        logEvent(csv, textLog, mode, runID, currentTime, "ASSIGNED", e, r);
        cout << "Time " << currentTime << ": Request " << r.requestID
             << " assigned to Elevator " << e.elevatorID << "\n";
    }
}

void processFloor(Request requests[], int count, Elevator elevators[],
                  const char mode[], int runID, int currentTime,
                  ofstream &csv, ofstream &textLog,
                  int &completedRequests) {
    for (int eIndex = 0; eIndex < ELEVATORS; eIndex++) {
        Elevator &e = elevators[eIndex];

        // Drop-offs happen first, freeing capacity before new pickups.
        for (int i = 0; i < count; i++) {
            Request &r = requests[i];
            if (r.assignedElevator == e.elevatorID &&
                r.status == 3 && r.destinationFloor == e.currentFloor) {
                e.currentPassengers -= r.passengerCount;
                if (e.currentPassengers < 0) e.currentPassengers = 0;
                r.status = 1;
                r.completionTime = currentTime;
                completedRequests++;
                logEvent(csv, textLog, mode, runID, currentTime, "DROPOFF", e, r);
                cout << "Time " << currentTime << ": Request " << r.requestID
                     << " dropped off at Floor " << e.currentFloor << "\n";
            }
        }

        // Then pick up all assigned groups at this floor, if capacity permits.
        for (int i = 0; i < count; i++) {
            Request &r = requests[i];
            if (r.assignedElevator == e.elevatorID &&
                r.status == 2 && r.sourceFloor == e.currentFloor) {
                if (e.currentPassengers + r.passengerCount <= e.capacity) {
                    e.currentPassengers += r.passengerCount;
                    r.status = 3;
                    r.pickupTime = currentTime;
                    r.waitingTime = currentTime - r.requestTime;
                    e.direction = getDirection(r.sourceFloor, r.destinationFloor);
                    logEvent(csv, textLog, mode, runID, currentTime, "PICKUP", e, r);
                    cout << "Time " << currentTime << ": Request " << r.requestID
                         << " picked up by Elevator " << e.elevatorID << "\n";
                }
            }
        }
    }
}

void moveElevators(Request requests[], int count, Elevator elevators[],
                   const char mode[], int runID, int currentTime,
                   ofstream &csv, ofstream &textLog) {
    for (int i = 0; i < ELEVATORS; i++) {
        Elevator &e = elevators[i];
        updateDirection(requests, count, e);
        if (e.direction == 0) continue;

        int target = nearestStop(requests, count, e, e.direction);
        if (target == -1) {
            e.direction = 0;
            e.available = 1;
            continue;
        }

        if (target > e.currentFloor) e.currentFloor++;
        else if (target < e.currentFloor) e.currentFloor--;

        e.totalFloorsTravelled++;

        Request *related = NULL;
        int bestDistance = 100000;
        for (int j = 0; j < count; j++) {
            if (requests[j].assignedElevator != e.elevatorID) continue;
            int stop = -1;
            if (requests[j].status == 2) stop = requests[j].sourceFloor;
            if (requests[j].status == 3) stop = requests[j].destinationFloor;
            if (stop == -1) continue;
            int d = absValue(stop - e.currentFloor);
            if (d < bestDistance) {
                bestDistance = d;
                related = &requests[j];
            }
        }

        if (related != NULL) {
            logEvent(csv, textLog, mode, runID, currentTime + 1, "MOVE", e, *related);
        }
    }
}

void writeJsonSummary(int runID, const char mode[], int total, int completed,
                      int pending, double averageWaiting, int floors,
                      int simTime, Elevator elevators[]) {
    const char *path = "simulation_history.json";
    ifstream input(path);
    string oldData, line;
    while (getline(input, line)) oldData += line;
    input.close();

    if (oldData.empty() || oldData[0] != '[' ||
        oldData[oldData.size() - 1] != ']') oldData = "[]";

    oldData.erase(oldData.size() - 1);
    bool hasRecords = oldData.size() > 1;

    ofstream output(path);
    output << oldData;
    if (hasRecords) output << ",";
    output << "\n{\"runID\":" << runID
           << ",\"mode\":\"" << mode << "\""
           << ",\"totalRequests\":" << total
           << ",\"completedRequests\":" << completed
           << ",\"pendingRequests\":" << pending
           << ",\"averageWaitingTime\":";
    if (averageWaiting < 0) output << "null";
    else output << fixed << setprecision(2) << averageWaiting;
    output << ",\"totalFloorsTravelled\":" << floors
           << ",\"simulationTime\":" << simTime
           << ",\"elevator1Floor\":" << elevators[0].currentFloor
           << ",\"elevator2Floor\":" << elevators[1].currentFloor
           << "}\n]";
    output.close();
}

void simulate(Request requests[], int requestCount, bool directionBased,
              const char mode[], int runID, int start1, int start2,
              int &end1, int &end2, SimulationResult &result,
              ofstream &csv, ofstream &textLog) {
    Elevator elevators[ELEVATORS];
    initializeElevators(elevators, start1, start2);

    int weightedWaiting = 0;
    int passengersPicked = 0;
    int completedRequests = 0;
    // Start at the first arrival time. This avoids wasting simulation steps
    // while every request is still in the future, without changing wait times.
    int currentTime = requests[0].requestTime;
    int safetyCounter = 0;

    cout << "\n========== " << mode << " SIMULATION ==========\n";

    while (completedRequests < requestCount && safetyCounter < 200000) {
        assignRequests(requests, requestCount, elevators, directionBased,
                       mode, runID, currentTime, csv, textLog);

        processFloor(requests, requestCount, elevators, mode, runID,
                     currentTime, csv, textLog, completedRequests);

        if (completedRequests == requestCount) break;

        moveElevators(requests, requestCount, elevators, mode, runID,
                      currentTime, csv, textLog);

        currentTime++;
        safetyCounter++;
    }

    int pending = requestCount - completedRequests;
    int totalFloors = 0;
    for (int i = 0; i < ELEVATORS; i++) {
        totalFloors += elevators[i].totalFloorsTravelled;
    }

    // Calculate the average from completed requests only.
    weightedWaiting = 0;
    passengersPicked = 0;
    for (int i = 0; i < requestCount; i++) {
        if (requests[i].status == 1) {
            weightedWaiting += requests[i].waitingTime * requests[i].passengerCount;
            passengersPicked += requests[i].passengerCount;
        }
    }

    double averageWaiting = -1.0;
    if (passengersPicked > 0)
        averageWaiting = (double)weightedWaiting / passengersPicked;

    cout << "\n========== " << mode << " PERFORMANCE REPORT ==========\n";
    cout << "Total Requests: " << requestCount << "\n";
    cout << "Completed Requests: " << completedRequests << "\n";
    cout << "Pending Requests: " << pending << "\n";
    cout << "Average Passenger Waiting Time: ";
    if (averageWaiting < 0) cout << "N/A\n";
    else cout << fixed << setprecision(2) << averageWaiting << "\n";
    cout << "Total Floors Travelled: " << totalFloors << "\n";
    cout << "Simulation Time: " << currentTime << " seconds\n";
    for (int i = 0; i < ELEVATORS; i++) {
        cout << "Elevator " << i + 1 << " Final Floor: "
             << elevators[i].currentFloor
             << " | Passengers: " << elevators[i].currentPassengers
             << " / " << elevators[i].capacity
             << " | Floors Travelled: " << elevators[i].totalFloorsTravelled
             << "\n";
    }

    ofstream results("results.txt", ios::app);
    results << "\n========== " << mode << " RESULTS ==========\n"
            << "Run ID: " << runID << "\n"
            << "Total Requests: " << requestCount << "\n"
            << "Completed Requests: " << completedRequests << "\n"
            << "Pending Requests: " << pending << "\n"
            << "Average Passenger Waiting Time: ";
    if (averageWaiting < 0) results << "N/A\n";
    else results << fixed << setprecision(2) << averageWaiting << "\n";
    results << "Total Floors Travelled: " << totalFloors << "\n"
            << "Simulation Time: " << currentTime << " seconds\n"
            << "Elevator 1 Final Floor: " << elevators[0].currentFloor << "\n"
            << "Elevator 2 Final Floor: " << elevators[1].currentFloor << "\n";
    results.close();

    end1 = elevators[0].currentFloor;
    end2 = elevators[1].currentFloor;

    result.totalRequests = requestCount;
    result.completedRequests = completedRequests;
    result.pendingRequests = pending;
    result.averageWaitingTime = averageWaiting;
    result.totalFloorsTravelled = totalFloors;
    result.simulationTime = currentTime;
    result.elevator1FloorsTravelled = elevators[0].totalFloorsTravelled;
    result.elevator2FloorsTravelled = elevators[1].totalFloorsTravelled;

    writeJsonSummary(runID, mode, requestCount, completedRequests, pending,
                     averageWaiting, totalFloors, currentTime, elevators);
}

void printComparison(SimulationResult &fcfs, SimulationResult &direction) {
    cout << "\n================ FCFS VS DIRECTION COMPARISON ================\n";
    cout << left << setw(30) << "Metric"
         << setw(18) << "FCFS" << "Direction-Based\n";
    cout << "---------------------------------------------------------------\n";
    cout << left << setw(30) << "Total Requests"
         << setw(18) << fcfs.totalRequests << direction.totalRequests << "\n";
    cout << left << setw(30) << "Completed Requests"
         << setw(18) << fcfs.completedRequests << direction.completedRequests << "\n";
    cout << left << setw(30) << "Pending Requests"
         << setw(18) << fcfs.pendingRequests << direction.pendingRequests << "\n";
    cout << left << setw(30) << "Average Waiting Time"
         << setw(18);
    if (fcfs.averageWaitingTime < 0) cout << "N/A";
    else cout << fixed << setprecision(2) << fcfs.averageWaitingTime;
    if (direction.averageWaitingTime < 0) cout << "N/A";
    else cout << fixed << setprecision(2) << direction.averageWaitingTime;
    cout << "\n";
    cout << left << setw(30) << "Total Floors Travelled"
         << setw(18) << fcfs.totalFloorsTravelled
         << direction.totalFloorsTravelled << "\n";
    cout << left << setw(30) << "Simulation Time"
         << setw(18) << fcfs.simulationTime << direction.simulationTime << "\n";
    cout << left << setw(30) << "Elevator 1 Floors Travelled"
         << setw(18) << fcfs.elevator1FloorsTravelled
         << direction.elevator1FloorsTravelled << "\n";
    cout << left << setw(30) << "Elevator 2 Floors Travelled"
         << setw(18) << fcfs.elevator2FloorsTravelled
         << direction.elevator2FloorsTravelled << "\n";

    ofstream results("results.txt", ios::app);
    if (results) {
        results << "\n================ FCFS VS DIRECTION COMPARISON ================\n";
        results << left << setw(30) << "Metric"
                << setw(18) << "FCFS" << "Direction-Based\n";
        results << "---------------------------------------------------------------\n";
        results << left << setw(30) << "Total Requests"
                << setw(18) << fcfs.totalRequests << direction.totalRequests << "\n";
        results << left << setw(30) << "Completed Requests"
                << setw(18) << fcfs.completedRequests << direction.completedRequests << "\n";
        results << left << setw(30) << "Pending Requests"
                << setw(18) << fcfs.pendingRequests << direction.pendingRequests << "\n";
        results << left << setw(30) << "Average Waiting Time" << setw(18);
        if (fcfs.averageWaitingTime < 0) results << "N/A";
        else results << fixed << setprecision(2) << fcfs.averageWaitingTime;
        if (direction.averageWaitingTime < 0) results << "N/A";
        else results << fixed << setprecision(2) << direction.averageWaitingTime;
        results << "\n";
        results << left << setw(30) << "Total Floors Travelled"
                << setw(18) << fcfs.totalFloorsTravelled
                << direction.totalFloorsTravelled << "\n";
        results << left << setw(30) << "Simulation Time"
                << setw(18) << fcfs.simulationTime << direction.simulationTime << "\n";
        results << left << setw(30) << "Elevator 1 Floors Travelled"
                << setw(18) << fcfs.elevator1FloorsTravelled
                << direction.elevator1FloorsTravelled << "\n";
        results << left << setw(30) << "Elevator 2 Floors Travelled"
                << setw(18) << fcfs.elevator2FloorsTravelled
                << direction.elevator2FloorsTravelled << "\n";
    } else {
        cout << "Warning: could not append comparison table to results.txt.\n";
    }
}

int main() {
    int start1, start2, nextRequestID, nextRunID;
    loadState(start1, start2, nextRequestID, nextRunID);

    cout << "====================================\n";
    cout << "       ELEVATOR SCHEDULER SYSTEM\n";
    cout << "====================================\n";
    cout << "Saved starting positions: Elevator 1 = Floor " << start1
         << ", Elevator 2 = Floor " << start2 << "\n";
    cout << "Floors: 0-9 | Elevators: 2 | Capacity: 6 each\n";
    cout << "Requests above 6 passengers are REJECTED, never split.\n";

    int numberOfRequests;
    if (!readInteger("\nEnter Number of Requests (1-100): ", numberOfRequests)) {
        cout << "Input ended before a valid request count was entered.\n";
        return 1;
    }
    if (numberOfRequests < 1 || numberOfRequests > MAX_REQUESTS) {
        cout << "Invalid request count. Enter a value from 1 to 100.\n";
        return 1;
    }

    Request requests[MAX_REQUESTS];
    int validCount = 0;

    for (int i = 0; i < numberOfRequests; i++) {
        int source, destination, passengers, requestTime;
        cout << "\n========== REQUEST " << i + 1 << " ==========\n";
        if (!readInteger("Source Floor (0-9): ", source) ||
            !readInteger("Destination Floor (0-9): ", destination) ||
            !readInteger("Passenger Count (1-6): ", passengers) ||
            !readInteger("Arrival Time (0 or later): ", requestTime)) {
            cout << "Input ended before this request was completed.\n";
            return 1;
        }

        if (!validRequest(source, destination, passengers, requestTime)) {
            cout << "REQUEST REJECTED: invalid floor, same floors, passenger count, or time.\n";
            continue;
        }

        Request r;
        r.requestID = nextRequestID++;
        r.sourceFloor = source;
        r.destinationFloor = destination;
        r.passengerCount = passengers;
        r.requestTime = requestTime;
        r.pickupTime = -1;
        r.assignedElevator = 0;
        r.status = 0;
        r.completionTime = -1;
        r.waitingTime = -1;
        requests[validCount++] = r;
        cout << "REQUEST ACCEPTED.\n";
    }

    if (validCount == 0) {
        cout << "\nNo valid requests to simulate.\n";
        return 0;
    }

    // Sort by arrival time; equal times preserve the original input order.
    for (int i = 0; i < validCount - 1; i++) {
        for (int j = i + 1; j < validCount; j++) {
            if (requests[j].requestTime < requests[i].requestTime) {
                Request temp = requests[i];
                requests[i] = requests[j];
                requests[j] = temp;
            }
        }
    }

    // Save the exact accepted input format used by this program.
    ofstream requestFile("requests.txt");
    requestFile << "RequestID,SourceFloor,DestinationFloor,PassengerCount,RequestTime\n";
    for (int i = 0; i < validCount; i++) {
        requestFile << requests[i].requestID << ","
                    << requests[i].sourceFloor << ","
                    << requests[i].destinationFloor << ","
                    << requests[i].passengerCount << ","
                    << requests[i].requestTime << "\n";
    }
    requestFile.close();

    ofstream textLog("simulation_log.txt", ios::app);
    textLog << "\nP11 Elevator Scheduler - Run " << nextRunID << "\n";

    // Each mode receives an independent copy of the same request pool.
    Request fcfs[MAX_REQUESTS];
    Request direction[MAX_REQUESTS];
    for (int i = 0; i < validCount; i++) {
        fcfs[i] = requests[i];
        direction[i] = requests[i];
    }

    bool csvNeedsHeader = true;
    ifstream csvCheck("simulation_log.csv");
    if (csvCheck.good()) {
        csvCheck.seekg(0, ios::end);
        csvNeedsHeader = (csvCheck.tellg() == 0);
    }
    csvCheck.close();

    ofstream csv("simulation_log.csv", ios::app);
    if (!csv) {
        cout << "Cannot create simulation_log.csv\n";
        return 1;
    }
    if (csvNeedsHeader) {
        csv << "Mode,RunID,Time,Event,ElevatorID,RequestID,Part,Floor,Source,Destination,"
            << "Passengers,Direction,RequestTime,PickupTime,CompletionTime\n";
    }

    int fcfsEnd1 = start1, fcfsEnd2 = start2;
    int directionEnd1 = start1, directionEnd2 = start2;

    SimulationResult fcfsResult;
    SimulationResult directionResult;
    simulate(fcfs, validCount, false, "FCFS", nextRunID, start1, start2,
             fcfsEnd1, fcfsEnd2, fcfsResult, csv, textLog);
    simulate(direction, validCount, true, "DIRECTION", nextRunID, start1, start2,
             directionEnd1, directionEnd2, directionResult, csv, textLog);
    printComparison(fcfsResult, directionResult);

    csv.close();
    textLog.close();

    // Keep the proposed scheduler's final elevator positions for the next run.
    saveState(directionEnd1, directionEnd2, nextRequestID, nextRunID + 1);

    cout << "\n====================================\n";
    cout << "SIMULATION FINISHED\n";
    cout << "Saved Elevator 1 at Floor " << directionEnd1 << "\n";
    cout << "Saved Elevator 2 at Floor " << directionEnd2 << "\n";
    cout << "Generated: requests.txt, simulation_log.txt, simulation_log.csv,\n";
    cout << "results.txt, simulation_history.json, elevator_state.txt, project_counters.txt\n";
    cout << "====================================\n";
    return 0;
}
