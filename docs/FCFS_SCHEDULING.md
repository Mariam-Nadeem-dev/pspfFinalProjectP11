# FCFS Scheduling

FCFS processes valid requests in request-arrival-time order and assigns each request to the first available elevator (Elevator 1 is checked before Elevator 2). Both elevators can serve requests in parallel when both are free.

Request Time is a simulation-clock value in seconds. A request becomes eligible when the clock reaches its arrival time. Each floor movement advances the simulation clock by one second.

Each request must contain 1-6 passengers. Requests above 6 are rejected and are never split.

The mode records assignment, movement, pickup and completion events in `simulation_log.csv` and `simulation_log.txt`, and writes summary results to `results.txt` and `simulation_history.json`.
