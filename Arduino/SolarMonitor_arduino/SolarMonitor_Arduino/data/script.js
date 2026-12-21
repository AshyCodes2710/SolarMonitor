
async function updateDashboard() {
    const status = document.getElementById("status");

    try {
        const response = await fetch("/api/data");

        if (!response.ok) {
            throw new Error("API request failed");
        }

        const data = await response.json();

        if (!data.sensorReady) {
            status.textContent = "● SENSOR DISCONNECTED";
        return;
}

        document.getElementById("voltage").textContent =
            data.voltage.toFixed(2);

        document.getElementById("current").textContent =
            data.current.toFixed(2);

        document.getElementById("power").textContent =
            data.power.toFixed(2);

        document.getElementById("energy").textContent =
            data.energy.toFixed(2);

        status.textContent = "● SYSTEM ONLINE";

    } catch (error) {
        status.textContent = "● CONNECTION LOST";
        console.error(error);
    }
}

updateDashboard();

setInterval(updateDashboard, 1000);
