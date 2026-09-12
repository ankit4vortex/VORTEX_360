#include <WiFi.h>
#include <WebServer.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEClient.h>

// === ESP32-C3 NATIVE NIMBLE KERNEL API ===
#include "host/ble_hs.h"

// VORTEX 360 Wi-Fi Credentials
const char* ssid = "VORTEX_360";
const char* password = "vortexpassword";

WebServer server(80);
BLEScan* pBLEScan;

// Global State
bool isGhostMode = false;
unsigned long lastGhostUpdate = 0;
int currentGhostIndex = 0;
String customTargetName = ""; 

// === 45+ FAKE DEVICES FOR GHOST MODE ===
const char* ghostNames[] = {
  "iPhone 15 Pro Max", "AirPods Pro", "Samsung Galaxy S24", "boAt Airdopes 141",
  "OnePlus Buds Z2", "JBL Flip 6", "Sony WH-1000XM5", "Dell XPS 15",
  "MacBook Air M2", "Smart TV LG", "Apple Watch Series 9", "Galaxy Watch 6",
  "Mi Smart Band 8", "Realme Buds Air", "HP Pavilion", "Vehicle Bluetooth",
  "Nothing Ear (2)", "Vivo TWS Neo", "Oppo Enco X", "Bose QuietComfort",
  "Pixel 8 Pro", "OnePlus 12", "Google Nest Hub", "Amazon Echo Dot",
  "Poco X6 Pro", "Redmi Note 13", "iPad Pro", "Apple Pencil", "Sony Bravia TV",
  "Skullcandy Crusher", "Noise ColorFit", "Fire TV Stick", "Lenovo ThinkPad",
  "ASUS ROG Strix", "Maruti Suzuki SmartPlay", "Hyundai Infotainment", "Tata Nexon AVN",
  "Mahindra AdrenoX", "KIA Connect", "Boult Audio Z40", "Mivi DuoPods",
  "OnePlus TV", "Xiaomi Smart TV", "VORTEX Ghost Node", "Unknown Device"
};
const int ghostNamesCount = 45;

// === HTML, CSS & JAVASCRIPT UI ===
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>VORTEX 360 - BLUETOOTH DECK</title>
    <style>
        body { background-color: #000; color: #0f0; font-family: 'Courier New', monospace; margin: 0; display: flex; flex-direction: column; height: 100vh; overflow: hidden; transition: background-color 0.2s;}
        
        /* TRIPWIRE SIREN ANIMATION */
        @keyframes siren { 0% {background-color: #000;} 50% {background-color: #3b0000;} 100% {background-color: #000;} }
        .tripwire-active { animation: siren 0.6s infinite !important; }

        .header { padding: 10px; color: #0f0; text-shadow: 0 0 10px #0f0; text-align:center; border-bottom: 1px solid #0f0;}
        .header h2 { margin: 0; font-size: 24px; display: inline-block;}
        .clock { color: yellow; font-size: 16px; margin-top: 5px; font-weight: bold;}
        
        .main-container { flex: 1; display: flex; flex-direction: column; overflow: hidden; }
        .view-pane { flex: 1; display: none; flex-direction: column; padding: 10px; overflow-y: auto; }
        .view-pane.active { display: flex; }
        
        /* RADAR UI */
        .radar-box { position: relative; display: flex; flex-direction: column; justify-content: center; align-items: center; min-height: 250px; margin-bottom: 5px;}
        .radar { width: 220px; height: 220px; border-radius: 50%; border: 2px solid #00ffff; position: relative; background: radial-gradient(circle, transparent 60%, rgba(0, 255, 255, 0.1)); }
        .ring1 { position: absolute; top: 25%; left: 25%; width: 50%; height: 50%; border-radius: 50%; border: 1px dotted #00ffff; }
        .ring2 { position: absolute; top: 10%; left: 10%; width: 80%; height: 80%; border-radius: 50%; border: 1px dotted #00ffff; }
        .owner-dot { position: absolute; top: 50%; left: 50%; width: 14px; height: 14px; background-color: #00ffff; border-radius: 50%; transform: translate(-50%, -50%); box-shadow: 0 0 15px #00ffff; z-index: 10; }
        .scanner-line { position: absolute; top: 0; left: 50%; width: 2px; height: 50%; background-color: #00ffff; transform-origin: bottom center; animation: scan 2s infinite linear; box-shadow: 0 0 15px #00ffff; z-index: 5; display:none;}
        @keyframes scan { from { transform: rotate(0deg); } to { transform: rotate(360deg); } }
        
        .dot { position: absolute; width: 18px; height: 18px; border-radius: 50%; display: flex; justify-content: center; align-items: center; color: white; font-size: 10px; font-weight: bold; z-index: 8; transform: translate(-50%, -50%); cursor: pointer; border: 1px solid white;}
        .dot.blue { background-color: #007bff; box-shadow: 0 0 10px #007bff; }
        .dot.purple { background-color: #9400D3; box-shadow: 0 0 10px #9400D3; }
        .dot.apple { background-color: #fff; color: #000; box-shadow: 0 0 10px #fff; border: 1px solid #999;}
        .dot.red { background-color: #ff0000; box-shadow: 0 0 15px #ff0000; }
        
        .status-text { color: yellow; text-align: center; font-size: 14px; margin-top: 10px; }
        
        table { width: 100%; border-collapse: collapse; font-size: 11px; color: #0f0; margin-top: 5px; }
        th, td { border: 1px solid #0f0; padding: 6px; text-align: left; }
        th { background-color: #0f0; color: #000; position: sticky; top: 0;}
        tr:hover { background-color: rgba(0, 255, 0, 0.2); cursor: pointer;}
        
        /* GHOST MODE UI */
        #ghostMode { justify-content: center; align-items: center; padding: 20px; text-align: center; background: rgba(255,0,0,0.1); }
        .ghost-icon { font-size: 60px; animation: float 2s infinite ease-in-out; }
        @keyframes float { 0% { transform: translateY(0px); } 50% { transform: translateY(-15px); } 100% { transform: translateY(0px); } }
        .warning-box { border: 2px solid red; padding: 15px; border-radius: 10px; background: rgba(0,0,0,0.8); box-shadow: 0 0 20px red; margin-top: 20px;}
        .warning-box h3 { color: red; margin-top:0;}
        
        /* INPUTS & BOTTOM CONTROLS */
        .target-container { display: flex; flex-direction: column; gap: 5px; padding: 10px; background: #222; border-top: 1px solid #444;}
        .target-input { padding: 10px; background: #000; color: #0f0; border: 1px solid #0f0; border-radius: 5px; font-family: monospace; font-size: 13px;}
        
        .bottom-controls { display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 5px; border-top: 2px solid #333; padding: 10px; background: #111; }
        .btn { border: none; padding: 12px; font-size: 11px; font-weight: bold; cursor: pointer; border-radius: 5px; transition: 0.3s;}
        .btn-scan { background-color: #007bff; color: white; box-shadow: 0 0 10px #007bff; }
        .btn-radar { background-color: #9400D3; color: white; box-shadow: 0 0 10px #9400D3; }
        .btn-ghost { background-color: red; color: white; box-shadow: 0 0 10px red; }
        .btn-xray { background-color: #ff8c00; color: white; box-shadow: 0 0 10px #ff8c00; margin-top:10px; width: 100%;}
        .btn:disabled { opacity: 0.5; cursor: not-allowed; }
        
        /* MODAL */
        #detailsModal { display: none; position: fixed; top: 10%; left: 5%; width: 80%; background: #000; border: 2px solid yellow; padding: 20px; box-shadow: 0 0 30px yellow; z-index: 300; text-align: left; overflow-wrap: break-word;}
        .close-modal { float: right; color: red; font-size: 26px; font-weight: bold; cursor: pointer;}
        #xrayResults { margin-top: 10px; padding: 10px; background: #111; border: 1px dashed #0f0; display: none; color: #0ff;}
    </style>
</head>
<body>
    <div class="header">
        <h2>⚡ VORTEX BLE DECK</h2>
        <div id="liveClock" class="clock">--:--:--</div>
    </div>
    
    <div class="main-container">
        <!-- 1. STATIC SCANNER -->
        <div id="scannerMode" class="view-pane active">
            <div id="scanStatus" class="status-text">System Ready. Select a mode below.</div>
            <table id="dataTable" style="display:none;">
                <thead><tr><th>#</th><th>Target Device</th><th>MAC</th><th>Dist</th></tr></thead>
                <tbody id="tableBody"></tbody>
            </table>
        </div>

        <!-- 2. LIVE RADAR MODE -->
        <div id="radarMode" class="view-pane">
            <div class="radar-box">
                <div class="radar" id="radarScreen">
                    <div class="ring1"></div>
                    <div class="ring2"></div>
                    <div class="owner-dot"></div>
                    <div class="scanner-line" id="radarScanner"></div>
                </div>
                <div id="radarStatusText" class="status-text">📡 Catching BLE Beacons...</div>
            </div>
            <table id="radarTable">
                <thead><tr><th>#</th><th>Live Target</th><th>MAC / Type</th><th>Dist</th></tr></thead>
                <tbody id="radarTableBody"></tbody>
            </table>
        </div>
        
        <!-- 3. GHOST UI -->
        <div id="ghostMode" class="view-pane">
            <div class="ghost-icon">👻</div>
            <h2 style="color:red; text-shadow: 0 0 10px red;">GHOST MODE ACTIVE</h2>
            <div class="warning-box">
                <h3 id="ghostTypeTitle">⚠️ SPAMBOT DEPLOYED</h3>
                <p id="ghostTypeDesc" style="color:white; font-size:14px;"></p>
            </div>
        </div>
    </div>

    <!-- TARGET INPUT BOXES -->
    <div class="target-container">
        <input type="text" id="targetName" class="target-input" placeholder="Ghost: Custom Clone Name (Blank for 45+)">
        <input type="text" id="tripwireMac" class="target-input" placeholder="Tripwire: Enter Target MAC (e.g. AA:BB:CC...)">
    </div>

    <!-- BOTTOM BUTTONS -->
    <div class="bottom-controls">
        <button class="btn btn-scan" id="scanBtn" onclick="triggerStaticScan()">1. QUICK SCAN</button>
        <button class="btn btn-radar" id="radarBtn" onclick="toggleRadarMode()">2. LIVE RADAR</button>
        <button class="btn btn-ghost" id="ghostBtn" onclick="toggleGhostMode()">3. DEPLOY GHOST</button>
    </div>

    <!-- DETAILS & X-RAY MODAL -->
    <div id="detailsModal">
        <span class="close-modal" onclick="closeDetailsModal()">&times;</span>
        <h3 id="modalTitle" style="color: yellow; margin-top:0;">Target Info</h3>
        <div id="modalDetails"></div>
        <button class="btn btn-xray" id="xrayBtn" style="display:none;" onclick="runXRay()">🔬 RUN GATT X-RAY SCAN</button>
        <div id="xrayResults"></div>
    </div>

    <script>
        setInterval(() => {
            let now = new Date();
            document.getElementById('liveClock').innerText = now.toLocaleTimeString('en-US', { hour12: true });
        }, 1000);

        let currentScanResults = [];
        let isGhosting = false;
        let isRadarActive = false;
        let radarInterval = null;
        let selectedMacForXray = "";

        const appearanceDB = {
            "0000": "📦", "0040": "📱", "0041": "💻", "0042": "📺", 
            "0080": "⌚", "0140": "🎧", "0141": "🎧", "0142": "📢", 
            "0240": "⌨️", "0241": "🖱️", "0340": "❤️"
        };
        const vendorDB = {
            "56:28:50": "OnePlus/Oppo", "4C:24:98": "Apple", "00:1A:11": "Google",
            "CC:9E:A2": "Samsung", "E4:17:D8": "Xiaomi", "00:41:39": "Lenovo/Moto"
        };

        function switchView(viewId) {
            document.querySelectorAll('.view-pane').forEach(v => v.classList.remove('active'));
            document.getElementById(viewId).classList.add('active');
        }

        function calculateDistance(rssi) {
            if (rssi === 0) return 0;
            return Math.pow(10, (-59 - rssi) / 20).toFixed(1);
        }

        function parseDeviceData(device) {
            let dist = calculateDistance(device.rssi);
            let macPrefix = device.mac.substring(0, 8).toUpperCase();
            let secondChar = device.mac.charAt(1).toLowerCase();
            let isFake = (secondChar === '2' || secondChar === '6' || secondChar === 'a' || secondChar === 'e');
            
            // Ecosystem Check overrides normal vendors
            let vendor = device.ecosystem !== "Unknown" ? device.ecosystem : (vendorDB[macPrefix] || "Unknown");
            
            let finalName = (device.name !== 'Unknown Device') ? device.name.replace("Limited discovery mode, LE connectable", "") : (isFake ? "Randomized MAC" : vendor);
            
            let icon = "📦";
            let dotColor = "purple";
            if (device.ecosystem === "Apple") { icon = "🍎"; dotColor = "apple"; }
            else if (device.ecosystem === "Google") { icon = "🇬"; dotColor = "blue"; }
            else if (device.ecosystem === "Samsung") { icon = "🔵"; dotColor = "blue"; }
            else if (device.name !== 'Unknown Device') { icon = appearanceDB[device.appearance] || "📦"; }
            else if (isFake) { icon = "🔴"; dotColor = "blue"; }
            
            if (device.tripwire) dotColor = "red"; // Tripwire turns dot red

            return { name: finalName, icon: icon, distance: dist, isFake: isFake, dotColor: dotColor };
        }

        // === 1. QUICK SCAN ===
        function triggerStaticScan() {
            if(isGhosting) return alert("Deactivate Ghost Mode first!");
            if(isRadarActive) toggleRadarMode(); 
            
            switchView('scannerMode');
            document.getElementById('scanBtn').disabled = true;
            document.getElementById('scanStatus').innerHTML = "<span style='color:red;'>Sniffing Airwaves... Wait 4 Sec.</span>";
            document.getElementById('dataTable').style.display = "none";
            
            let tMac = encodeURIComponent(document.getElementById('tripwireMac').value.trim());
            fetch(`/scan?tripwire=${tMac}`).then(res => res.json()).then(data => {
                document.getElementById('scanStatus').innerHTML = `✅ Scan Complete! Found ${data.length} targets.`;
                document.getElementById('scanBtn').disabled = false;
                currentScanResults = data;
                
                let tbody = document.getElementById('tableBody');
                tbody.innerHTML = "";
                data.sort((a,b) => b.rssi - a.rssi).forEach((dev, idx) => {
                    let parsed = parseDeviceData(dev);
                    let rowColor = dev.tripwire ? "background-color: #500;" : "";
                    tbody.innerHTML += `<tr style="${rowColor}" onclick="openDetailsById(${idx + 1})">
                        <td>${idx + 1}</td>
                        <td style="color:${parsed.isFake ? 'gray' : '#0f0'}">${parsed.icon} ${parsed.name}</td>
                        <td style="color:yellow">${dev.mac}</td>
                        <td style="color:red">${parsed.distance}m</td>
                    </tr>`;
                });
                document.getElementById('dataTable').style.display = "table";
            }).catch(e => {
                document.getElementById('scanBtn').disabled = false;
                document.getElementById('scanStatus').innerHTML = "<span style='color:red;'>Scan Failed.</span>";
            });
        }

        // === 2. LIVE RADAR + TRIPWIRE ===
        function toggleRadarMode() {
            if(isGhosting) return alert("Deactivate Ghost Mode first!");
            let btn = document.getElementById('radarBtn');
            
            if(!isRadarActive) {
                isRadarActive = true;
                switchView('radarMode');
                btn.innerHTML = "🛑 STOP RADAR";
                btn.style.backgroundColor = "darkred";
                document.getElementById('radarScanner').style.display = "block";
                
                fetchRadar();
                radarInterval = setInterval(fetchRadar, 3000);
            } else {
                isRadarActive = false;
                clearInterval(radarInterval);
                document.body.classList.remove('tripwire-active'); // Stop siren
                switchView('scannerMode');
                btn.innerHTML = "2. LIVE RADAR";
                btn.style.backgroundColor = "#9400D3";
                document.getElementById('radarScanner').style.display = "none";
            }
        }

        function fetchRadar() {
            let tMac = encodeURIComponent(document.getElementById('tripwireMac').value.trim());
            fetch(`/radarScan?tripwire=${tMac}`).then(res => res.json()).then(data => {
                currentScanResults = data;
                document.querySelectorAll('#radarScreen .dot').forEach(dot => dot.remove());
                
                let isSirenActive = false;
                let tbody = document.getElementById('radarTableBody');
                tbody.innerHTML = "";
                
                data.sort((a,b) => b.rssi - a.rssi).forEach((dev, idx) => {
                    let parsed = parseDeviceData(dev);
                    let id = idx + 1;
                    
                    if (dev.tripwire) isSirenActive = true;

                    // Plot Radar
                    let radiusPercent = (parseFloat(parsed.distance) / 20) * 50; 
                    if (radiusPercent > 48) radiusPercent = 48; if (radiusPercent < 8) radiusPercent = 8;
                    let angle = Math.random() * 2 * Math.PI;
                    let top = 50 + radiusPercent * Math.sin(angle); let left = 50 + radiusPercent * Math.cos(angle);
                    
                    document.getElementById('radarScreen').insertAdjacentHTML('beforeend', 
                        `<div class="dot ${parsed.dotColor}" style="top: ${top}%; left: ${left}%;" onclick="openDetailsById(${id})"><span>${id}</span></div>`);

                    let rowColor = dev.tripwire ? "background-color: #800000;" : "";
                    tbody.innerHTML += `<tr style="${rowColor}" onclick="openDetailsById(${id})">
                        <td>${id}</td>
                        <td style="color:${parsed.isFake ? 'gray' : '#0f0'}">${parsed.icon} ${parsed.name}</td>
                        <td style="color:yellow; font-size:9px;">${dev.mac}</td>
                        <td style="color:red">${parsed.distance}m</td>
                    </tr>`;
                });

                if(isSirenActive) {
                    document.body.classList.add('tripwire-active');
                    document.getElementById('radarStatusText').innerHTML = "🚨 TRIPWIRE BREACHED! TARGET IN PROXIMITY! 🚨";
                } else {
                    document.body.classList.remove('tripwire-active');
                    document.getElementById('radarStatusText').innerHTML = `📡 Live Tracking: ${data.length} Devices`;
                }
            });
        }

        // === MODAL & GATT X-RAY ===
        function openDetailsById(id) {
            let dev = currentScanResults[id - 1];
            if(dev) {
                let parsed = parseDeviceData(dev);
                selectedMacForXray = dev.mac;
                document.getElementById('modalTitle').innerText = `Target: ${dev.mac}`;
                
                let connStr = dev.connectable ? "<span style='color:#0f0'>YES (Open for Interrogation)</span>" : "<span style='color:gray'>NO (Encrypted/Closed)</span>";
                
                document.getElementById('modalDetails').innerHTML = `
                    <p><b>Identity:</b> ${parsed.icon} ${parsed.name}</p>
                    <p><b>Ecosystem:</b> <span style="color:#0ff;">${dev.ecosystem}</span></p>
                    <p><b>Distance:</b> <span style="color:red;">${parsed.distance}m</span> (${dev.rssi} dBm)</p>
                    <p><b>Connectable:</b> ${connStr}</p>
                `;
                
                document.getElementById('xrayResults').style.display = 'none';
                if(dev.connectable) document.getElementById('xrayBtn').style.display = 'block';
                else document.getElementById('xrayBtn').style.display = 'none';
                
                document.getElementById('detailsModal').style.display = 'block';
            }
        }
        
        function closeDetailsModal() { document.getElementById('detailsModal').style.display = 'none'; }

        function runXRay() {
            let btn = document.getElementById('xrayBtn');
            let resBox = document.getElementById('xrayResults');
            btn.innerText = "⏳ EXECUTING X-RAY (Takes 5-10s)...";
            btn.disabled = true;
            resBox.style.display = 'block';
            resBox.innerHTML = "Attempting to breach GATT Server...";
            
            if(isRadarActive) clearInterval(radarInterval); // Pause radar during connection

            fetch(`/xray?mac=${encodeURIComponent(selectedMacForXray)}`)
                .then(res => res.json())
                .then(data => {
                    btn.innerText = "🔬 RUN GATT X-RAY SCAN";
                    btn.disabled = false;
                    if(data.error) {
                        resBox.innerHTML = `<span style="color:red">Breach Failed: ${data.error}</span>`;
                    } else {
                        resBox.innerHTML = `
                            <span style="color:#0f0">✅ Breach Successful!</span><br>
                            <b>Battery:</b> ${data.battery}<br>
                            <b>Model:</b> ${data.model}<br>
                            <b>Manufacturer:</b> ${data.manufacturer}
                        `;
                    }
                    if(isRadarActive) radarInterval = setInterval(fetchRadar, 3000); // Resume radar
                }).catch(e => {
                    btn.innerText = "🔬 RUN GATT X-RAY SCAN";
                    btn.disabled = false;
                    resBox.innerHTML = `<span style="color:red">System Error during breach.</span>`;
                    if(isRadarActive) radarInterval = setInterval(fetchRadar, 3000);
                });
        }

        // === 3. GHOST MODE ===
        function toggleGhostMode() {
            if(isRadarActive) toggleRadarMode(); 
            let btn = document.getElementById('ghostBtn');
            let targetInput = document.getElementById('targetName');
            
            if(!isGhosting) {
                let tName = targetInput.value.trim();
                let params = new URLSearchParams();
                
                if (tName === "") {
                    document.getElementById('ghostTypeTitle').innerText = "⚠️ RANDOM SWARM DEPLOYED";
                    document.getElementById('ghostTypeDesc').innerText = "Broadcasting 45+ unique fake devices.";
                    params.append("mode", "random");
                } else {
                    document.getElementById('ghostTypeTitle').innerText = "⚠️ CLONE SWARM DEPLOYED";
                    document.getElementById('ghostTypeDesc').innerText = "Broadcasting 40+ clones of: '" + tName + "'";
                    params.append("mode", "clone");
                    params.append("name", tName);
                }

                targetInput.disabled = true; 
                fetch('/startGhost?' + params.toString()).then(() => {
                    isGhosting = true;
                    switchView('ghostMode');
                    btn.innerHTML = "🛑 STOP GHOST";
                    btn.style.backgroundColor = "darkred";
                });
            } else {
                fetch('/stopGhost').then(() => {
                    isGhosting = false;
                    switchView('scannerMode');
                    btn.innerHTML = "3. DEPLOY GHOST";
                    btn.style.backgroundColor = "red";
                    targetInput.disabled = false; 
                });
            }
        }
    </script>
</body>
</html>
)rawliteral";

// === C++ ESP32 BACKEND ===

// Build JSON from Scan Results (Includes Ecosystem & Tripwire Checks)


    
    
            // Build JSON from Scan Results (Includes Ecosystem & Tripwire Checks)
String buildScanJson(BLEScanResults* foundDevices, String tripwireMac) {
  int count = foundDevices->getCount();
  String json = "[";
  for (int i = 0; i < count; i++) {
    BLEAdvertisedDevice dev = foundDevices->getDevice(i);
    String mac = dev.getAddress().toString().c_str();
    String name = dev.haveName() ? dev.getName().c_str() : "Unknown Device";
    int rssi = dev.getRSSI();

    String appearance = "0000"; 
    if(dev.haveAppearance()) {
        char hexBuffer[5];
        sprintf(hexBuffer, "%04x", dev.getAppearance());
        appearance = String(hexBuffer);
    }

    // FEATURE 1: ECOSYSTEM SNIFFER (FIXED TYPE MISMATCH)
    String ecosystem = "Unknown";
    if (dev.haveManufacturerData()) {
        String md = dev.getManufacturerData(); // <-- FIXED: Changed std::string to String
        if (md.length() >= 2) {
            // Safely cast to uint8_t to prevent negative value bugs
            uint16_t comp = ((uint8_t)md[1] << 8) | (uint8_t)md[0]; 
            if (comp == 0x004C) ecosystem = "Apple";
            else if (comp == 0x00E0) ecosystem = "Google";
            else if (comp == 0x0075) ecosystem = "Samsung";
            else if (comp == 0x0006) ecosystem = "Microsoft";
        }
    }

    // FEATURE 2: TARGET TRIPWIRE
    bool tripwireAlert = false;
    if (tripwireMac.length() == 17 && mac.equalsIgnoreCase(tripwireMac)) {
        if (rssi > -75) tripwireAlert = true; // Alarm if closer than ~5m
    }

    // CHECK CONNECTABLE (Parse raw payload)
    bool connectable = false;
    uint8_t* rawPayload = dev.getPayload();
    size_t payloadLen = dev.getPayloadLength();
    size_t offset = 0;
    while(offset < payloadLen) {
        uint8_t len = rawPayload[offset++];
        if(len == 0 || offset + len > payloadLen) break;
        uint8_t type = rawPayload[offset++];
        if(type == 0x01 && len == 0x02) { 
            uint8_t flags = rawPayload[offset];
            if(flags & 0x02 || flags & 0x04) connectable = true;
        }
        offset += len - 1; 
    }

    json += "{\"name\":\"" + name + "\"" +
            ",\"mac\":\"" + mac + "\"" +
            ",\"rssi\":" + String(rssi) + 
            ",\"appearance\":\"" + appearance + "\"" +
            ",\"ecosystem\":\"" + ecosystem + "\"" +
            ",\"connectable\":" + (connectable ? "true" : "false") + 
            ",\"tripwire\":" + (tripwireAlert ? "true" : "false") + 
            "}";
    if (i < count - 1) json += ",";
  }
  json += "]";
  pBLEScan->clearResults(); 
  return json;
}

// Routes
void handleScan() {
  if(isGhostMode) { server.send(400, "text/plain", "Stop Ghost"); return; }
  String tMac = server.hasArg("tripwire") ? server.arg("tripwire") : "";
  BLEScanResults* foundDevices = pBLEScan->start(4, false);
  server.send(200, "application/json", buildScanJson(foundDevices, tMac));
}

void handleRadarScan() {
  if(isGhostMode) { server.send(400, "text/plain", "Stop Ghost"); return; }
  String tMac = server.hasArg("tripwire") ? server.arg("tripwire") : "";
  BLEScanResults* foundDevices = pBLEScan->start(2, false);
  server.send(200, "application/json", buildScanJson(foundDevices, tMac));
}

// FEATURE 3: BLE GATT X-RAY (Active Interrogation)
// FEATURE 3: BLE GATT X-RAY (Active Interrogation) - FIXED VERSION
void handleXRay() {
  if (!server.hasArg("mac")) { server.send(400, "text/plain", "MAC missing"); return; }
  String targetMac = server.arg("mac");
  BLEAddress addr(targetMac.c_str());

  BLEClient* pClient = BLEDevice::createClient();
  Serial.println("Attempting X-RAY connection to: " + targetMac);
  
  bool connected = pClient->connect(addr);
  if (!connected) {
    delete pClient;
    server.send(200, "application/json", "{\"error\":\"Target rejected connection / Out of range.\"}");
    return;
  }

  String batt = "Encrypted/Missing";
  String model = "Encrypted/Missing";
  String mfg = "Encrypted/Missing";

  // 🚨 FIX: Wrapped Hex codes in BLEUUID() to solve the Linker Error
  BLERemoteService* pBattery = pClient->getService(BLEUUID((uint16_t)0x180F)); // Battery Service
  if (pBattery) {
      BLERemoteCharacteristic* pChar = pBattery->getCharacteristic(BLEUUID((uint16_t)0x2A19));
      if (pChar && pChar->canRead()) batt = String(pChar->readValue()[0]) + "%";
  }

  BLERemoteService* pInfo = pClient->getService(BLEUUID((uint16_t)0x180A)); // Device Info Service
  if (pInfo) {
      BLERemoteCharacteristic* pModel = pInfo->getCharacteristic(BLEUUID((uint16_t)0x2A24));
      if (pModel && pModel->canRead()) model = String(pModel->readValue().c_str());

      BLERemoteCharacteristic* pMfg = pInfo->getCharacteristic(BLEUUID((uint16_t)0x2A29));
      if (pMfg && pMfg->canRead()) mfg = String(pMfg->readValue().c_str());
  }

  pClient->disconnect();
  delete pClient; // Prevent memory leak

  String json = "{\"battery\":\"" + batt + "\",\"model\":\"" + model + "\",\"manufacturer\":\"" + mfg + "\"}";
  server.send(200, "application/json", json);
}

void handleStartGhost() {
  if (server.hasArg("mode")) {
    if (server.arg("mode") == "clone" && server.hasArg("name")) customTargetName = server.arg("name");
    else customTargetName = ""; 
  }
  isGhostMode = true;
  currentGhostIndex = 0;
  server.send(200, "text/plain", "Ghost On");
}

void handleStopGhost() {
  isGhostMode = false;
  ble_gap_adv_stop(); 
  server.send(200, "text/plain", "Ghost Off");
}

void setup() {
  Serial.begin(115200);
  WiFi.softAP(ssid, password);
  Serial.println("VORTEX Hotspot started.");

  BLEDevice::init("VORTEX_CORE");
  pBLEScan = BLEDevice::getScan();
  pBLEScan->setActiveScan(true); 
  pBLEScan->setInterval(100);
  pBLEScan->setWindow(99);

  server.on("/", []() { server.send(200, "text/html", index_html); });
  server.on("/scan", handleScan);
  server.on("/radarScan", handleRadarScan);
  server.on("/xray", handleXRay);
  server.on("/startGhost", handleStartGhost);
  server.on("/stopGhost", handleStopGhost);

  server.begin();
  Serial.println("Web Server running.");
}

void loop() {
  server.handleClient();

  // === THE DYNAMIC KERNEL SPAMBOT ===
  if (isGhostMode) {
    if (millis() - lastGhostUpdate > 100) { 
      lastGhostUpdate = millis();

      ble_gap_adv_stop();

      uint8_t rnd_addr[6];
      for (int i = 0; i < 6; i++) { rnd_addr[i] = random(0, 256); }
      rnd_addr[5] |= 0xC0; 

      ble_hs_id_set_rnd(rnd_addr);

      struct ble_hs_adv_fields fields;
      memset(&fields, 0, sizeof(fields));

      fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;

      String currentName = "";
      if (customTargetName.length() > 0) {
        currentName = customTargetName; 
      } else {
        currentName = ghostNames[currentGhostIndex];
        currentGhostIndex++;
        if (currentGhostIndex >= ghostNamesCount) currentGhostIndex = 0;
      }

      fields.name = (uint8_t*)currentName.c_str();
      fields.name_len = currentName.length();
      fields.name_is_complete = 1;

      uint8_t mfg_data[5];
      for (int i = 0; i < 5; i++) { mfg_data[i] = random(0, 256); }
      fields.mfg_data = mfg_data;
      fields.mfg_data_len = 5;

      ble_gap_adv_set_fields(&fields);

      struct ble_gap_adv_params adv_params;
      memset(&adv_params, 0, sizeof(adv_params));
      adv_params.conn_mode = BLE_GAP_CONN_MODE_NON;
      adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;

      ble_gap_adv_start(BLE_OWN_ADDR_RANDOM, NULL, BLE_HS_FOREVER, &adv_params, NULL, NULL);
    }
  }
}