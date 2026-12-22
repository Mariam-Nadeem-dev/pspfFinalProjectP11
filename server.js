const http = require("http");
const fs = require("fs");
const path = require("path");

const projectFolder = __dirname;
const frontendFolder = path.join(projectFolder, "vs code");
const port = 3000;

function readText(fileName, fallback) {
    try {
        return fs.readFileSync(path.join(projectFolder, "devCpp", fileName), "utf8");
    } catch (error) {
        return fallback;
    }
}

function parseCSVLine(line) {
    const values = [];
    let value = "";
    let insideQuotes = false;

    for (let i = 0; i < line.length; i++) {
        const ch = line[i];

        if (ch === '"') {
            if (insideQuotes && line[i + 1] === '"') {
                value += '"';
                i++;
            } else {
                insideQuotes = !insideQuotes;
            }
        } else if (ch === "," && !insideQuotes) {
            values.push(value);
            value = "";
        } else {
            value += ch;
        }
    }

    values.push(value);
    return values;
}

function parseCSV(text) {
    const lines = text.split(/\r?\n/).filter(line => line.trim() !== "");
    if (lines.length < 2) return [];

    const headers = parseCSVLine(lines[0]).map(value => value.trim());

    return lines.slice(1).map(line => {
        const values = parseCSVLine(line);
        const row = {};

        headers.forEach((header, index) => {
            row[header] = values[index] === undefined ? "" : values[index].trim();
        });

        return row;
    });
}

const server = http.createServer((request, response) => {
    const urlPath = decodeURIComponent(request.url.split("?")[0]);

    if (urlPath === "/api/data") {
        const csvText = readText("simulation_log.csv", "");
        const historyText = readText("simulation_history.json", "[]");
        let history = [];
        try { history = JSON.parse(historyText); } catch (error) { history = []; }

        response.writeHead(200, { "Content-Type": "application/json; charset=utf-8" });
        response.end(JSON.stringify({
            events: parseCSV(csvText),
            history: history,
            state: readText("elevator_state.txt", "0\n0\n")
        }));
        return;
    }

    let requestedFile = urlPath === "/" ? "index.html" : urlPath.replace(/^\/+/, "");
    const fullPath = path.normalize(path.join(frontendFolder, requestedFile));

    if (!fullPath.startsWith(frontendFolder)) {
        response.writeHead(403);
        response.end("Forbidden");
        return;
    }

    fs.readFile(fullPath, (error, data) => {
        if (error) {
            response.writeHead(404);
            response.end("File not found");
            return;
        }

        const extension = path.extname(fullPath).toLowerCase();
        const types = {
            ".html": "text/html",
            ".css": "text/css",
            ".js": "application/javascript"
        };
        response.writeHead(200, { "Content-Type": (types[extension] || "text/plain") + "; charset=utf-8" });
        response.end(data);
    });
});

server.listen(port, () => {
    console.log("Elevator Scheduler dashboard running at http://localhost:" + port);
    console.log("Keep this terminal open while using the dashboard.");
});
