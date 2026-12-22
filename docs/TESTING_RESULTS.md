# Testing Results

## Checks performed on the revised source
- C++ source compiled with `g++ -std=c++11 -Wall -Wextra -pedantic` without compiler warnings.
- A test containing two same-direction requests (2 passengers and 4 passengers) assigned both to one direction-based elevator route while respecting the capacity of 6.
- A request containing 7 passengers was rejected in full and was not split.
- A later request travelling in the opposite direction was assigned to the other suitable idle elevator.
- FCFS and Direction were run against the same accepted request set and same starting elevator positions.
- The run generated `requests.txt`, `simulation_log.txt`, `simulation_log.csv`, `results.txt`, `simulation_history.json`, `elevator_state.txt` and `project_counters.txt`.
- The Node server and frontend JavaScript passed syntax checks.

## Remaining student-side verification
- Open and run the project in Dev-C++ on the submission laptop.
- Start `node server.js` from the project root and verify `http://localhost:3000`.
- Check the dashboard animation and capture genuine screenshots from the student's machine.
- Run the remaining capacity-pending, invalid-floor, same-floor, no-completion and equal-distance tie-break test cases.

## Request Time
Request Time is the simulated arrival second, not Windows wall-clock time. A request becomes eligible when the simulation clock reaches that value.
