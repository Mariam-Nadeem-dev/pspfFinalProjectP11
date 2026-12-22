# Setup and Execution

## Requirements
- Dev-C++ with a C++11 compiler
- Node.js
- Visual Studio Code (for editing frontend files)

## C++ simulation
1. Open `devCpp/ElevatorScheduler.dev` or `devCpp/main.cpp` in Dev-C++.
2. Compile with F9 and run with F10.
3. Enter 1-100 requests.
4. For each request, enter source floor (0-9), destination floor (0-9), passenger count (1-6), and request time (0 or greater).
5. A request with 7 or more passengers is rejected in full. It is not split.
6. Requests with invalid floors, identical source/destination, or negative request time are rejected.

## Dashboard
1. Open the project root (the folder containing `server.js`) in VS Code.
2. Open Terminal > New Terminal.
3. Run `node server.js`.
4. Keep the terminal open and open `http://localhost:3000`.
5. Run the C++ simulation, then refresh the dashboard.
6. Use the mode selector and Play/Pause/Reset controls.

The dashboard reads `devCpp/simulation_log.csv` automatically through the Node API. Manual CSV upload and Live Server are not required.

## Generated files
The C++ program creates or updates `requests.txt`, `simulation_log.txt`, `simulation_log.csv`, `results.txt`, `simulation_history.json`, `elevator_state.txt` and `project_counters.txt` in the `devCpp` folder when run from that project directory.
