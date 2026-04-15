const { invoke } = window.__TAURI__.core;
const { listen } = window.__TAURI__.event;

let hostBtn = document.getElementById("btn-host");
let clientBtn = document.getElementById("btn-client");
let hostSection = document.getElementById("host-section");
let clientSection = document.getElementById("client-section");

let launchHost = document.getElementById("launch-host");
let launchClient = document.getElementById("launch-client");
let systemMsg = document.getElementById("system-msg");

let remoteContainer = document.getElementById("remote-container");
let remoteScreen = document.getElementById("remote-screen");

// Listen for incoming frames from the Rust backend
listen('remote-frame', (event) => {
    remoteScreen.src = event.payload;
    remoteContainer.style.display = "block";
    systemMsg.textContent = "Viewing Remote Desktop";
});

hostBtn.addEventListener("click", () => {
    hostBtn.classList.add("active");
    clientBtn.classList.remove("active");
    hostSection.style.display = "block";
    clientSection.style.display = "none";
});

clientBtn.addEventListener("click", () => {
    clientBtn.classList.add("active");
    hostBtn.classList.remove("active");
    clientSection.style.display = "block";
    hostSection.style.display = "none";
});

launchHost.addEventListener("click", async () => {
    let hostStatusInput = document.getElementById("host-status");
    systemMsg.textContent = "Detecting Local IP...";
    try {
        const localIp = await invoke("start_sharing", { port: 8080 });
        hostStatusInput.value = localIp;
        systemMsg.textContent = "Broadcasting! Share your IP with the client.";
    } catch (e) {
        systemMsg.textContent = "Error: " + e;
    }
});

launchClient.addEventListener("click", async () => {
    let ip = document.getElementById("session-id").value;
    if (!ip) {
        systemMsg.textContent = "Please enter a Host IP Address";
        return;
    }
    systemMsg.textContent = "Opening Stream to " + ip + "...";
    try {
        await invoke("connect_to_host", { ip: ip });
    } catch (e) {
        systemMsg.textContent = "Error: " + e;
    }
});

// Input Injection (Sending mouse events to Host)
remoteScreen.addEventListener('mousemove', (e) => {
    const rect = remoteScreen.getBoundingClientRect();
    const x = (e.clientX - rect.left) / rect.width;
    const y = (e.clientY - rect.top) / rect.height;
    
    invoke("send_event", { 
        event: { type: "mousemove", x, y } 
    });
});

remoteScreen.addEventListener('mousedown', () => {
    invoke("send_event", { event: { type: "mousedown" } });
});

remoteScreen.addEventListener('mouseup', () => {
    invoke("send_event", { event: { type: "mouseup" } });
});
