# Final Submission Checklist

## Before submission
- [ ] Compile and run `devCpp/main.cpp` in Dev-C++ on the submission laptop.
- [ ] Verify that a 7-passenger request is rejected in full and is not split.
- [ ] Test exact capacity 6, both elevators busy/full, a request left pending, invalid floors, same source/destination and a no-completion case.
- [ ] Verify a same-direction route with multiple pickup/drop-off stops.
- [ ] Check that `requests.txt`, `simulation_log.txt`, `simulation_log.csv`, `results.txt`, `simulation_history.json`, `elevator_state.txt` and `project_counters.txt` are updated.
- [ ] Start `node server.js` from the project root and verify `http://localhost:3000`.
- [ ] Test both FCFS and Direction Based dashboard playback. Manual CSV upload is not required; the server reads the generated CSV automatically.
- [ ] Capture genuine screenshots from the running application: C++ input/validation, FCFS report, Direction report, dashboard elevator movement, request journey table, event log and generated files.
- [ ] Add screenshots under `docs/screenshots/`.
- [ ] Verify README, setup instructions and AI Use Log.
- [ ] Commit the final files to the team's Git repository and confirm the repository URL.

## Deployment note
GitHub Pages alone cannot run the Node.js API or compile/run the C++ backend. For the live demo, run the C++ program and Node server locally unless a Node-capable host is explicitly required.
