// Dashboard Elements
const temperatureElement = document.getElementById("temperature");
const humidityElement = document.getElementById("humidity");
const alarmElement = document.getElementById("alarm-status");
const wifiElement = document.getElementById("wifi-status");

const historyElement = document.getElementById("measurement-history");
const lastUpdatedElement = document.getElementById("last-updated");

const temperatureCanvas = document.getElementById("temperature-chart");
const humidityCanvas = document.getElementById("humidity-chart");

// Initialization Test
console.log("Weather Station Dashboard initialized.");
// Data Source Settings
const SIMULATION_MODE = false;
const UPDATE_INTERVAL = 3000;
const API_ENDPOINT = "/api/status";

// Demo Alarm Thresholds
const TEMP_THRESHOLD = 30.0;
const HUMIDITY_THRESHOLD = 40.0;
// Measurement History Settings
const MAX_HISTORY = 20;
const measurementHistory = [];
// Chart Settings
const themeColors = getComputedStyle(
    document.documentElement
);

const CHART_COLORS = {
    temperature: themeColors
        .getPropertyValue("--temperature-color").trim(),

    humidity: themeColors
        .getPropertyValue("--humidity-color").trim(),

    grid: themeColors
        .getPropertyValue("--border-color").trim(),

    text: themeColors
        .getPropertyValue("--text-secondary").trim()
};

const CHART_PADDING = {
    top: 20,
    right: 20,
    bottom: 35,
    left: 45
}; 
// Chart Interaction Data
const chartInteractionData = new WeakMap();

// Initial Measurement Values
let currentTemperature = 24.5;
let currentHumidity = 55.0;
// Generate Simulated Measurements
function generateMockData() {
    currentTemperature += (Math.random() - 0.5) * 0.8;
    currentHumidity += (Math.random() - 0.5) * 2;

    currentTemperature = Math.max(
        18, Math.min(38, currentTemperature)
    );

    currentHumidity = Math.max(
        30, Math.min(85, currentHumidity)
    );

    const temperature = Number(
        currentTemperature.toFixed(1)
    );

    const humidity = Number(
        currentHumidity.toFixed(1)
    );

    const alarmActive =
        temperature > TEMP_THRESHOLD ||
        humidity < HUMIDITY_THRESHOLD;

    return {
        temperature: temperature,
        humidity: humidity,
        alarmActive: alarmActive,
        wifiConnected: null,
        timestamp: new Date()
    };
}
// Update Dashboard Cards
function updateDashboard(data) {
    temperatureElement.textContent =
        `${data.temperature.toFixed(1)} °C`;

    humidityElement.textContent =
        `${data.humidity.toFixed(1)} %`;

    // Alarm Status
    alarmElement.textContent =
    data.alarmActive ? "⚠ Alarm Active" : "✓ Normal";

    alarmElement.className =
        data.alarmActive
            ? "value status-danger"
            : "value status-success";

    // Wi-Fi Status
    if (SIMULATION_MODE) {
        wifiElement.textContent = "◉ Demo Mode";
        wifiElement.className = "value status-warning";
    } else {
        wifiElement.textContent =
            data.wifiConnected ? "✓ Connected" : "✕ Disconnected";

        wifiElement.className =
            data.wifiConnected
                ? "value status-success"
                : "value status-danger";
    }

    // Last Update
    lastUpdatedElement.textContent =
        data.timestamp.toLocaleTimeString("en-GB");
}
// Fetch Real Sensor Data from ESP32
async function fetchSensorData() {
    const response = await fetch(API_ENDPOINT, {
        cache: "no-store",
        signal: AbortSignal.timeout(2500)
    });

    if (!response.ok) {
        throw new Error(`HTTP Error: ${response.status}`);
    }

    const data = await response.json();

    // Validate Sensor Data
    if (
        !Number.isFinite(data.temperature) ||
        !Number.isFinite(data.humidity) ||
        data.humidity < 0 ||
        data.humidity > 100 ||
        typeof data.alarmActive !== "boolean" ||
        typeof data.wifiConnected !== "boolean"
    ) {
        throw new Error("Invalid sensor data");
    }

    return {
        temperature: data.temperature,
        humidity: data.humidity,
        alarmActive: data.alarmActive,
        wifiConnected: data.wifiConnected,
        timestamp: new Date()
    };
}
// Handle Connection Errors
function handleConnectionError(error) {
    console.error("Connection error:", error);

    wifiElement.textContent = "✕ Connection Lost";
    wifiElement.className = "value status-danger";

    alarmElement.textContent = "? Unknown";
    alarmElement.className = "value status-warning";

    temperatureElement.textContent = "-- °C";
    humidityElement.textContent = "-- %";
}
// Update Measurement Cycle
let isUpdating = false;

async function updateMeasurements() {
    if (isUpdating) {
        return;
    }

    isUpdating = true;

    try {
        const data = SIMULATION_MODE
            ? generateMockData()
            : await fetchSensorData();

        updateDashboard(data);
        addMeasurement(data);
        updateHistoryTable();
        updateCharts();

    } catch (error) {
        handleConnectionError(error);

    } finally {
        isUpdating = false;
    }
}
// Store Measurement Data
function addMeasurement(data) {
    measurementHistory.unshift(data);

    if (measurementHistory.length > MAX_HISTORY) {
        measurementHistory.pop();
    }
}
// Update Measurement History Table
function updateHistoryTable() {
    historyElement.innerHTML = measurementHistory
        .map(data => `
            <tr>
                <td>${data.timestamp.toLocaleTimeString("en-GB")}</td>
                <td>${data.temperature.toFixed(1)} °C</td>
                <td>${data.humidity.toFixed(1)} %</td>
                <td class="${data.alarmActive
                    ? "status-danger"
                    : "status-success"}">
                    ${data.alarmActive ? "⚠ Alarm Active" : "✓ Normal"}
                </td>
            </tr>
        `)
        .join("");
}
// Draw Line Chart
function drawChart(canvas, values, color, unit, labels) {
    const ctx = canvas.getContext("2d");

    const width = canvas.clientWidth;
    const height = canvas.clientHeight;
    const dpr = window.devicePixelRatio || 1;

    if (width === 0 || height === 0) {
        return;
    }

    canvas.width = width * dpr;
    canvas.height = height * dpr;

    ctx.scale(dpr, dpr);
    ctx.clearRect(0, 0, width, height);

    if (values.length === 0) {
        return;
    }

    const padding = CHART_PADDING;

    const chartWidth =
        width - padding.left - padding.right;

    const chartHeight =
        height - padding.top - padding.bottom;

    const minValue = Math.floor(Math.min(...values)) - 1;
    const maxValue = Math.ceil(Math.max(...values)) + 1;

    const range = maxValue - minValue;

    // Draw Horizontal Grid Lines
    ctx.font = "11px sans-serif";
    ctx.lineWidth = 1;

    for (let i = 0; i <= 4; i++) {
        const y = padding.top + (chartHeight / 4) * i;
        const value = maxValue - (range / 4) * i;

        ctx.strokeStyle = CHART_COLORS.grid;
        ctx.beginPath();
        ctx.moveTo(padding.left, y);
        ctx.lineTo(width - padding.right, y);
        ctx.stroke();

        ctx.fillStyle = CHART_COLORS.text;
        ctx.textAlign = "right";
        ctx.textBaseline = "middle";

        ctx.fillText(
            value.toFixed(1) + unit,
            padding.left - 8,
            y
        );
    }

    // Calculate Data Points
    const points = values.map((value, index) => ({
        x: padding.left +
            (index / Math.max(values.length - 1, 1))
            * chartWidth,

        y: padding.top +
            ((maxValue - value) / range)
            * chartHeight
    }));
// Draw Time Labels
ctx.fillStyle = CHART_COLORS.text;
ctx.font = "10px sans-serif";
ctx.textAlign = "center";
ctx.textBaseline = "top";

const labelStep = Math.max(
    1,
    Math.ceil((labels.length - 1) /
        Math.max(1, Math.floor(chartWidth / 75)))
);

points.forEach((point, index) => {
    if (index % labelStep === 0) {
        ctx.fillText(
            labels[index],
            point.x,
            height - padding.bottom + 12
        );
    } 
// Store Chart Interaction Data
chartInteractionData.set(canvas, {
    points,
    values,
    labels,
    color,
    unit
});
});
// Draw Gradient Area
if (points.length > 1) {
    const gradient = ctx.createLinearGradient(
        0,
        padding.top,
        0,
        height - padding.bottom
    );

    gradient.addColorStop(0, color + "40");
    gradient.addColorStop(1, color + "00");

    ctx.beginPath();

    ctx.moveTo(
        points[0].x,
        height - padding.bottom
    );

    points.forEach(point => {
        ctx.lineTo(point.x, point.y);
    });

    ctx.lineTo(
        points[points.length - 1].x,
        height - padding.bottom
    );

    ctx.closePath();
    ctx.fillStyle = gradient;
    ctx.fill();
}
    // Draw Measurement Line
    ctx.strokeStyle = color;
    ctx.lineWidth = 2.5;
    ctx.lineJoin = "round";
    ctx.lineCap = "round";

    ctx.beginPath();

    points.forEach((point, index) => {
        if (index === 0) {
            ctx.moveTo(point.x, point.y);
        } else {
            ctx.lineTo(point.x, point.y);
        }
    });

    ctx.stroke();

    // Draw Measurement Points
    ctx.fillStyle = color;

    points.forEach(point => {
        ctx.beginPath();
        ctx.arc(point.x, point.y, 3, 0, Math.PI * 2);
        ctx.fill();
    });
}
// Update Dashboard Charts
function updateCharts() {
    const chronologicalData = [...measurementHistory].reverse();

    const temperatureValues = chronologicalData.map(
        data => data.temperature
    );

    const humidityValues = chronologicalData.map(
        data => data.humidity
    );

    const timeLabels = chronologicalData.map(
        data => data.timestamp.toLocaleTimeString("en-GB")
    );

    drawChart(
        temperatureCanvas,
        temperatureValues,
        CHART_COLORS.temperature,
        "°",
        timeLabels
    );

    drawChart(
        humidityCanvas,
        humidityValues,
        CHART_COLORS.humidity,
        "%",
        timeLabels
    );
}
// Redraw Charts on Window Resize
window.addEventListener("resize", updateCharts);
// Initialize Chart Tooltip
function initChartTooltip(canvas) {
    const container = canvas.parentElement;

    const tooltip = document.createElement("div");
    tooltip.className = "chart-tooltip";
    tooltip.hidden = true;

    container.appendChild(tooltip);

    canvas.addEventListener("pointermove", event => {
        const chartData = chartInteractionData.get(canvas);

        if (!chartData || chartData.points.length === 0) {
            tooltip.hidden = true;
            return;
        }

        const rect = canvas.getBoundingClientRect();
        const mouseX = event.clientX - rect.left;

        let closestIndex = 0;
        let minDistance = Infinity;

        chartData.points.forEach((point, index) => {
            const distance = Math.abs(point.x - mouseX);

            if (distance < minDistance) {
                minDistance = distance;
                closestIndex = index;
            }
        });

        const point = chartData.points[closestIndex];
        const value = chartData.values[closestIndex];
        const time = chartData.labels[closestIndex];

        tooltip.innerHTML = `
            <div class="tooltip-time">${time}</div>
            <div class="tooltip-value"
                 style="color: ${chartData.color}">
                ${value.toFixed(1)}${chartData.unit}
            </div>
        `;

        tooltip.hidden = false;

        const left = Math.max(
            0,
            Math.min(
                point.x + 12,
                container.clientWidth - tooltip.offsetWidth
            )
        );

        const top = Math.max(
            0,
            point.y - tooltip.offsetHeight - 12
        );

        tooltip.style.left = `${left}px`;
        tooltip.style.top = `${top}px`;
    });

    canvas.addEventListener("pointerleave", () => {
        tooltip.hidden = true;
    });

    canvas.addEventListener("pointercancel", () => {
        tooltip.hidden = true;
    });
}
// Enable Chart Tooltips
initChartTooltip(temperatureCanvas);
initChartTooltip(humidityCanvas);
// Start Dashboard Updates
updateMeasurements();
setInterval(updateMeasurements, UPDATE_INTERVAL);
