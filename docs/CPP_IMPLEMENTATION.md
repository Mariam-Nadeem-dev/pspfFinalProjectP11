# C++ Implementation

## Programming Approach
Procedural C++ using structures, fixed-size arrays, functions, loops and file handling.

## Main Structures
`Request` stores request ID, source/destination floors, passenger count, request time, pickup time, assigned elevator, status, completion time and waiting time.

`Elevator` stores elevator ID, current floor, direction, current passenger count, capacity, total floors travelled and availability.

The program uses a shared array of up to 100 requests and an array of two elevators.

## Capacity Management
Each elevator has capacity 6. A request must contain 1-6 passengers. A request above 6 is rejected as a whole and is never split. When assigning, the scheduler counts onboard passengers and already-assigned groups as reserved capacity. It checks the other elevator if the first cannot fit the group. If neither suitable elevator has enough room, the request remains pending.

## Scheduling
FCFS is the baseline: each elevator receives one request at a time in arrival order.

Direction Based is the proposed multi-stop scheduler: it can reserve multiple suitable requests on one elevator's route, provided the groups fit within remaining capacity. It serves pickups and drop-offs ahead in the current direction and reverses only when no assigned stop remains ahead. A request travelling in the opposite direction is not added to an elevator's current route.

## Metrics
Waiting time is measured from request arrival to pickup. Average passenger waiting time is passenger-weighted:
`sum(waiting time * passenger count) / total passengers picked up`.
Total floors travelled is counted one floor movement at a time. If no passengers are picked up, average waiting time is `N/A`.

## File Handling
- `requests.txt`: accepted requests in the exact labelled field order written by the program.
- `simulation_log.txt`: readable chronological events.
- `simulation_log.csv`: structured dashboard event data.
- `results.txt`: performance summaries.
- `simulation_history.json`: JSON run summaries.
- `elevator_state.txt`: saved final elevator floors.
- `project_counters.txt`: next request/run identifiers.
