# P11 - Elevator Scheduler Simulation

## Project overview
A procedural C++ simulation of two shared elevators serving floors 0 through 9. Each elevator has a maximum capacity of 6 passengers.

## Implemented requirements
- Procedural C++ using `struct`, fixed-size arrays, functions, loops and file streams.
- `Request requests[100]` and `Elevator elevators[2]`.
- Input validation for floors 0-9, different source/destination floors, request time >= 0 and passenger count 1-6.
- A request above 6 passengers is rejected in full. Requests are never split.
- One shared pending request pool is evaluated by both elevators.
- Capacity is reserved when a request is assigned; current passengers plus assigned groups never exceed 6.
- If one elevator cannot accept a group, the other suitable elevator is checked. If neither can accept it, the request remains pending.
- FCFS baseline and a proposed direction-based multi-stop scheduler run on the same accepted requests and same starting floors.
- Direction mode serves suitable same-direction pickups and drop-offs along its route, then reverses when no stop remains ahead.
- The simulation continues while pending requests or active trips remain.
- Passenger-weighted average waiting time and total floors travelled are calculated.
- Elevator positions and project counters are saved between runs.

## File handling
All generated files are written in the `devCpp` folder when the program is run from its Dev-C++ project directory:
- `requests.txt` - accepted input requests, with a labelled CSV-style header and matching field order.
- `simulation_log.txt` - readable chronological event log.
- `simulation_log.csv` - structured event data for the dashboard.
- `results.txt` - FCFS and Direction performance reports.
- `simulation_history.json` - run summaries in JSON format.
- `elevator_state.txt` - saved final elevator floors.
- `project_counters.txt` - next request and run identifiers.

## Run the C++ simulation
1. Open `devCpp/ElevatorScheduler.dev` or `devCpp/main.cpp` in Dev-C++.
2. Compile with F9 and run with F10.
3. Enter 1-100 requests.
4. For each request, enter source floor, destination floor, passenger count (1-6), and request time (0 or later).
5. A request with 7 or more passengers is rejected; it is not divided.

## Run the dashboard (automatic CSV reading)
1. Open the project root folder in VS Code.
2. Open Terminal > New Terminal.
3. Run `node server.js`.
4. Keep the terminal open and open `http://localhost:3000`.
5. Run the C++ simulation, then refresh the dashboard.
6. The Node server reads `devCpp/simulation_log.csv` automatically. Manual CSV upload is not required.

The CSV file is still generated and retained as a project output and data record. Only the manual upload control has been removed.
