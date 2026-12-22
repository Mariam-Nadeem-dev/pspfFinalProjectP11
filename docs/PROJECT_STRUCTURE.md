# Project Structure

## 1. devCpp
- `main.cpp` - procedural C++ simulation and scheduling logic.
- `ElevatorScheduler.dev` - Dev-C++ project file.
- `requests.txt` - accepted request input.
- `simulation_log.txt` - readable chronological event log.
- `simulation_log.csv` - structured dashboard event data.
- `results.txt` - FCFS and Direction performance reports.
- `simulation_history.json` - JSON run summaries.
- `elevator_state.txt` - saved elevator positions.
- `project_counters.txt` - persistent request and run IDs.

## 2. vs code
- `index.html` - dashboard structure.
- `style.css` - dashboard styling.
- `script.js` - reads and plays event data supplied by the local Node API.

## 3. Project Workflow
1. Run the C++ simulation in Dev-C++.
2. C++ writes the text, CSV and JSON output files in `devCpp`.
3. Start `node server.js` from the project root.
4. Open `http://localhost:3000`.
5. The dashboard automatically reads the latest CSV data through the Node API. Manual CSV upload is not required.
