
const modeSelect = document.getElementById("modeSelect");
const speedSelect = document.getElementById("speedSelect");

const playBtn = document.getElementById("playBtn");
const pauseBtn = document.getElementById("pauseBtn");
const resetBtn = document.getElementById("resetBtn");

const fileStatus = document.getElementById("fileStatus");
const eventTable = document.getElementById("eventTable");
const journeyTable = document.getElementById("journeyTable");

let requestRecords = {};

let allEvents = [];
let events = [];
let currentIndex = 0;
let timer = null;
let totalFloorsTravelled = 0;
let latestRunID = null;
let initialFloors = { 1: 0, 2: 0 };

const elevators = {
    1: { floor: 0, passengers: 0, direction: 0, status: "Idle" },
    2: { floor: 0, passengers: 0, direction: 0, status: "Idle" }
};

function getModeEvents() {
    const selectedMode = modeSelect.value.toUpperCase();

    events = allEvents.filter(event => {
        const rowMode = (event.Mode || "").toUpperCase();
        const sameRun = latestRunID === null ||
            Number(event.RunID || 0) === Number(latestRunID);

        if (!sameRun) return false;
        if (selectedMode === "FCFS") return rowMode === "FCFS";
        return rowMode === "DIRECTION";
    });

    events.sort((a, b) => Number(a.Time) - Number(b.Time));
    resetSimulation();
}

modeSelect.addEventListener("change", function () {
    if (allEvents.length > 0) {
        pauseSimulation();
        getModeEvents();
    }

    document.getElementById("activeMode").textContent =
        modeSelect.value === "FCFS" ? "FCFS" : "DIRECTION";
});

function updateElevatorDisplay(id) {
    const elevator = elevators[id];
    const car = document.getElementById("elevator" + id);

    // Floor 9 top par aur Floor 0 bottom par hoga.
    const position = (9 - elevator.floor) * 10;

    car.style.top = position + "%";

    document.getElementById("floor" + id).textContent =
        elevator.floor;

    document.getElementById("passengers" + id).textContent =
        elevator.passengers + " / 6";

    document.getElementById("capacity" + id).style.width =
        (elevator.passengers / 6 * 100) + "%";

    document.getElementById("status" + id).textContent =
        elevator.status;

    let directionText = "IDLE";

    if (elevator.direction === 1) {
        directionText = "↑ UP";
    } else if (elevator.direction === -1) {
        directionText = "↓ DOWN";
    }

    document.getElementById("direction" + id).textContent =
        directionText;
}

function updateStats(time) {
    document.getElementById("simTime").textContent = time;

    document.getElementById("floorsTravelled").textContent =
        totalFloorsTravelled;

    document.getElementById("completedEvents").textContent =
        currentIndex;

    document.getElementById("activeMode").textContent =
        modeSelect.value === "FCFS" ? "FCFS" : "DIRECTION";
}

function addEventToTable(event) {
    if (currentIndex === 0) {
        eventTable.innerHTML = "";
    }

    const eventName = (event.Event || "EVENT").toUpperCase();
    const elevatorID = event.ElevatorID || "-";
    const requestID = event.RequestID || "-";
    const floor = event.Floor !== "" ? event.Floor : "-";
    const source = event.Source !== "" ? event.Source : "-";
    const destination = event.Destination !== "" ? event.Destination : "-";
    const passengers = event.Passengers !== "" ? event.Passengers : "0";

    let detail = "Simulation activity";

    if (eventName === "ASSIGNED") {
        detail = "Assigned: Floor " + source +
            " → Floor " + destination +
            " | " + passengers + " passenger(s)";
    } else if (eventName === "PICKUP") {
        detail = "Picked up " + passengers + " passenger(s) at Floor " +
            floor + " | Destination: Floor " + destination;
    } else if (eventName === "COMPLETED" || eventName === "DROPOFF") {
        detail = "Dropped off " + passengers + " passenger(s) at Floor " +
            floor + " | From Floor " + source;
    } else if (eventName === "MOVE") {
        detail = "Elevator moved to Floor " + floor +
            " | Request route: " + source + " → " + destination;
    }

    let eventClass = "";

    if (eventName.includes("MOVE")) eventClass = "move";
    if (eventName.includes("ASSIGNED")) eventClass = "assigned";
    if (eventName.includes("PICKUP")) eventClass = "pickup";
    if (eventName.includes("DROPOFF") || eventName.includes("COMPLETED")) {
        eventClass = "dropoff";
    }

    const row = document.createElement("tr");

    row.innerHTML = `
        <td>${event.Time || 0}</td>
        <td><span class="event-pill ${eventClass}">${eventName}</span></td>
        <td>${elevatorID}</td>
        <td>${requestID}</td>
        <td>${floor}</td>
        <td>${detail}</td>
    `;

    eventTable.prepend(row);

    while (eventTable.children.length > 30) {
        eventTable.removeChild(eventTable.lastChild);
    }

    document.getElementById("eventCount").textContent =
        (currentIndex + 1) + " EVENTS";
}

function updateRequestHistory(event) {
    const requestID = event.RequestID;

    if (!requestID || requestID === "-") return;
    const recordKey = String(requestID);

    if (!requestRecords[recordKey]) {
        requestRecords[recordKey] = {
            requestID: requestID,
            elevatorID: event.ElevatorID || "-",
            source: event.Source || "-",
            destination: event.Destination || "-",
            passengers: event.Passengers || "0",
            requestTime: event.RequestTime || "-",
            pickupTime: "-",
            waitingTime: "-",
            completionTime: "-",
            status: "Waiting"
        };
    }

    const request = requestRecords[recordKey];
    const eventName = (event.Event || "").toUpperCase();

    request.elevatorID = event.ElevatorID || request.elevatorID;
    request.source = event.Source || request.source;
    request.destination = event.Destination || request.destination;
    request.passengers = event.Passengers || request.passengers;
    request.requestTime = event.RequestTime || request.requestTime;

    if (eventName === "PICKUP") {
        request.pickupTime = event.PickupTime || event.Time;
        request.waitingTime =
            Number(request.pickupTime) - Number(request.requestTime);
        request.status = "Onboard";
    }

    if (eventName === "COMPLETED" || eventName === "DROPOFF") {
        request.completionTime = event.Time || "-";
        request.status = "Completed";
    }

    renderRequestHistory();
}

function renderRequestHistory() {
    const records = Object.values(requestRecords).sort(
        (a, b) => Number(a.requestID) - Number(b.requestID)
    );

    document.getElementById("requestCount").textContent =
        records.length + " REQUESTS";

    if (records.length === 0) {
        journeyTable.innerHTML = `
            <tr><td colspan="10" class="empty-message">
                Request details will appear when the simulation starts.
            </td></tr>
        `;
        return;
    }

    journeyTable.innerHTML = "";

    records.forEach(request => {
        const statusClass = request.status.toLowerCase();
        const row = document.createElement("tr");

        row.innerHTML = `
            <td>#${request.requestID}</td>
            <td>${request.elevatorID}</td>
            <td>Floor ${request.source}</td>
            <td>Floor ${request.destination}</td>
            <td>${request.passengers}</td>
            <td>${request.requestTime}</td>
            <td>${request.pickupTime}</td>
            <td>${request.waitingTime}</td>
            <td>${request.completionTime}</td>
            <td><span class="request-status ${statusClass}">${request.status}</span></td>
        `;

        journeyTable.appendChild(row);
    });
}

function processEvent(event) {
    const elevatorID = Number(event.ElevatorID);
    const eventName = (event.Event || "").toUpperCase();
    const floor = Number(event.Floor);

    if (elevators[elevatorID]) {
        const elevator = elevators[elevatorID];

        if (eventName.includes("MOVE")) {
            if (Number.isFinite(floor)) {
                elevator.floor = floor;
            }

            const directionValue = Number(event.Direction);

            if (directionValue === 1 || directionValue === -1) {
                elevator.direction = directionValue;
            }

            elevator.status = "Moving";
            totalFloorsTravelled++;
        }

        if (eventName.includes("ASSIGNED")) {
            elevator.status = "Assigned";

            const directionValue = Number(event.Direction);
            if (directionValue === 1 || directionValue === -1) {
                elevator.direction = directionValue;
            }
        }

        if (eventName.includes("PICKUP")) {
            const passengers = Number(event.Passengers) || 0;
            elevator.passengers += passengers;
            elevator.status = "Picking Up";
        }

        if (eventName.includes("DROPOFF") || eventName.includes("COMPLETED")) {
            const passengers = Number(event.Passengers) || 0;
            elevator.passengers = Math.max(0, elevator.passengers - passengers);
            elevator.status = "Dropping Off";
        }

        if (eventName.includes("IDLE")) {
            elevator.status = "Idle";
            elevator.direction = 0;
        }

        updateElevatorDisplay(elevatorID);
    }

    updateStats(event.Time || 0);
    updateRequestHistory(event);
    addEventToTable(event);
}

function playSimulation() {
    if (events.length === 0) {
        alert("Pehle Dev-C++ mein simulation run karo, phir dashboard refresh karo.");
        return;
    }

    if (currentIndex >= events.length) {
        resetSimulation();
    }

    if (timer !== null) return;

    timer = setInterval(function () {
        if (currentIndex >= events.length) {
            pauseSimulation();

            Object.keys(elevators).forEach(id => {
                elevators[id].status = "Completed";
                elevators[id].direction = 0;
                updateElevatorDisplay(id);
            });

            return;
        }

        const event = events[currentIndex];

        processEvent(event);
        currentIndex++;
        updateStats(event.Time || 0);

    }, Number(speedSelect.value));
}

function pauseSimulation() {
    if (timer !== null) {
        clearInterval(timer);
        timer = null;
    }
}

function resetSimulation() {
    pauseSimulation();

    currentIndex = 0;
    totalFloorsTravelled = 0;
    requestRecords = {};

    elevators[1] = {
        floor: initialFloors[1],
        passengers: 0,
        direction: 0,
        status: "Idle"
    };

    elevators[2] = {
        floor: initialFloors[2],
        passengers: 0,
        direction: 0,
        status: "Idle"
    };

    updateElevatorDisplay(1);
    updateElevatorDisplay(2);

    updateStats(0);

    eventTable.innerHTML = `
        <tr>
            <td colspan="6" class="empty-message">
                Press Play to start the simulation.
            </td>
        </tr>
    `;

    document.getElementById("eventCount").textContent = "0 EVENTS";
    document.getElementById("requestCount").textContent = "0 REQUESTS";

    journeyTable.innerHTML = `
        <tr>
            <td colspan="10" class="empty-message">
                Press Play to view request journeys.
            </td>
        </tr>
    `;
}

playBtn.addEventListener("click", playSimulation);
pauseBtn.addEventListener("click", pauseSimulation);
resetBtn.addEventListener("click", resetSimulation);

async function loadSimulationAutomatically() {
    try {
        const response = await fetch("/api/data");
        if (!response.ok) throw new Error("Backend server not available");
        const data = await response.json();
        allEvents = data.events || [];
        const savedFloors = String(data.state || "0\n0").trim().split(/\s+/);
        if (savedFloors.length >= 2) {
            initialFloors[1] = Number(savedFloors[0]) || 0;
            initialFloors[2] = Number(savedFloors[1]) || 0;
        }

        if (allEvents.length > 0) {
            latestRunID = Math.max(...allEvents.map(event => Number(event.RunID || 0)));
            const latestEvents = allEvents.filter(event => Number(event.RunID || 0) === latestRunID);
            [1, 2].forEach(id => {
                const firstAssignment = latestEvents.find(event =>
                    Number(event.ElevatorID) === id && event.Event === "ASSIGNED");
                if (firstAssignment) initialFloors[id] = Number(firstAssignment.Floor);
            });
            getModeEvents();
            fileStatus.textContent = "Latest run " + latestRunID + " loaded automatically from the C++ output";
            fileStatus.style.color = "#25875f";
        } else {
            fileStatus.textContent = "Backend connected. Run the C++ simulation first, then refresh this page.";
        }
    } catch (error) {
        fileStatus.textContent = "Backend not connected. Start server.js with Node.js.";
        fileStatus.style.color = "#b45309";
    }
}
// =====================================
// MANUAL CSV FILE UPLOAD
// =====================================

const csvFileInput = document.getElementById("csvFileInput");

// CSV parser: commas inside quotation marks ko bhi handle karta hai.
function parseCSV(text) {
    const rows = [];
    let row = [];
    let value = "";
    let insideQuotes = false;

    for (let i = 0; i < text.length; i++) {
        const char = text[i];
        const nextChar = text[i + 1];

        if (char === '"' && insideQuotes && nextChar === '"') {
            value += '"';
            i++;
        } else if (char === '"') {
            insideQuotes = !insideQuotes;
        } else if (char === "," && !insideQuotes) {
            row.push(value.trim());
            value = "";
        } else if ((char === "\n" || char === "\r") && !insideQuotes) {
            if (char === "\r" && nextChar === "\n") i++;

            row.push(value.trim());

            if (row.some(cell => cell !== "")) {
                rows.push(row);
            }

            row = [];
            value = "";
        } else {
            value += char;
        }
    }

    row.push(value.trim());

    if (row.some(cell => cell !== "")) {
        rows.push(row);
    }

    if (rows.length < 2) {
        throw new Error("CSV file is empty or has no event records.");
    }

    const headers = rows[0].map(header =>
        header.replace(/^\uFEFF/, "").trim()
    );

    return rows.slice(1).map(columns => {
        const event = {};

        headers.forEach((header, index) => {
            event[header] = columns[index] || "";
        });

        return event;
    });
}


// When user selects a CSV file
csvFileInput.addEventListener("change", async function () {
    const file = this.files[0];

    if (!file) return;

    if (!file.name.toLowerCase().endsWith(".csv")) {
        fileStatus.textContent = "Please select a CSV file.";
        fileStatus.style.color = "#b45309";
        this.value = "";
        return;
    }

    try {
        pauseSimulation();

        const csvText = await file.text();
        const uploadedEvents = parseCSV(csvText);

        // Required columns used by the dashboard
        const requiredColumns = [
            "Time",
            "Event",
            "ElevatorID",
            "Floor"
        ];

        const headers = Object.keys(uploadedEvents[0] || {});

        const missingColumns = requiredColumns.filter(
            column => !headers.includes(column)
        );

        if (missingColumns.length > 0) {
            throw new Error(
                "Missing CSV columns: " + missingColumns.join(", ")
            );
        }

        if (!uploadedEvents.some(event => event.Event)) {
            throw new Error("No valid simulation events found.");
        }

        allEvents = uploadedEvents;

        // Use latest RunID if available.
        const runIDs = allEvents
            .map(event => Number(event.RunID))
            .filter(id => Number.isFinite(id));

        latestRunID = runIDs.length > 0
            ? Math.max(...runIDs)
            : null;

        // Find starting floors from first elevator assignments.
        initialFloors = { 1: 0, 2: 0 };

        [1, 2].forEach(id => {
            const assignment = allEvents.find(event =>
                Number(event.ElevatorID) === id &&
                String(event.Event).toUpperCase() === "ASSIGNED" &&
                (latestRunID === null ||
                    Number(event.RunID) === latestRunID)
            );

            if (assignment && assignment.Floor !== "") {
                initialFloors[id] = Number(assignment.Floor) || 0;
            }
        });

        // Apply selected scheduling mode.
        getModeEvents();

        if (events.length === 0) {
            throw new Error(
                "No events found for the selected scheduling mode."
            );
        }

        fileStatus.textContent =
            file.name + " loaded successfully (" +
            events.length + " events).";

        fileStatus.style.color = "#25875f";

    } catch (error) {
        fileStatus.textContent = error.message;
        fileStatus.style.color = "#b45309";

        console.error("CSV Upload Error:", error);
    }
});

// Initial dashboard state
updateElevatorDisplay(1);
updateElevatorDisplay(2);
updateStats(0);
loadSimulationAutomatically();
