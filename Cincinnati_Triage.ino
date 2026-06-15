#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Adafruit_NeoPixel.h>

// Hardware Configurations for ESP32-C3-Zero
#define RGB_LED_PIN 10
#define NUM_PIXELS   1
Adafruit_NeoPixel pixels(NUM_PIXELS, RGB_LED_PIN, NEO_GRB + NEO_KHZ800);

// Network Settings
const char* ssid = "EMS_Ictus_Triage";
WebServer server(80);
DNSServer dnsServer;

// HTML Dashboard (Self-contained clinical triage only)
const char DIAGNOSTIC_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Ictus Prehospital Triage</title>
  <style>
    body { font-family: system-ui, -apple-system, sans-serif; background: #10141d; color: #e2e8f0; padding: 12px; margin: 0; }
    .container { max-width: 450px; margin: 0 auto; background: #1a202c; padding: 15px; border-radius: 8px; box-shadow: 0 4px 15px rgba(0,0,0,0.5); }
    h2 { text-align: center; color: #38bdf8; margin: 5px 0 15px 0; font-size: 20px; text-transform: uppercase; letter-spacing: 0.5px;}
    .section-title { font-size: 13px; font-weight: bold; text-transform: uppercase; color: #94a3b8; border-bottom: 1px solid #334155; padding-bottom: 4px; margin: 15px 0 10px 0; }
    .row { display: flex; justify-content: space-between; align-items: center; padding: 10px 8px; background: #242f41; margin-bottom: 6px; border-radius: 4px; }
    .row-label { font-size: 14px; padding-right: 10px; }
    .checkbox-group { display: flex; align-items: center; font-size: 13px; color: #cbd5e1; gap: 6px; }
    select { background: #0f172a; color: #fff; border: 1px solid #475569; padding: 6px 10px; border-radius: 4px; font-size: 14px; outline: none; }
    input[type=number] { background: #0f172a; color: #fff; border: 1px solid #475569; padding: 6px; border-radius: 4px; width: 65px; text-align: center; }
    .btn-submit { width: 100%; background: #0284c7; color: white; padding: 12px; border: none; border-radius: 4px; font-size: 16px; font-weight: bold; cursor: pointer; margin-top: 15px; }
    .btn-submit:hover { background: #0369a1; }
    .result-card { margin-top: 15px; padding: 15px; border-radius: 6px; display: none; text-align: center; }
    .danger { background: #7f1d1d; border: 2px solid #ef4444; color: #fecaca; }
    .stable { background: #064e3b; border: 2px solid #10b981; color: #d1fae5; }
    .alert-title { font-size: 18px; font-weight: bold; margin-bottom: 5px; }
  </style>
</head>
<body>

<div class="container">
  <h2>Ictus Prehospital Triage</h2>
  
  <form id="triageForm" action="/evaluate" method="POST">
    <div class="section-title">1. Exclusions (Mimic Check)</div>
    <div class="row">
      <span class="row-label">Blood Glucose (mg/dL):</span>
      <div style="display: flex; align-items: center; gap: 10px;">
        <input type="number" id="glucose" name="glucose" value="100" min="20" max="400" required>
        <label class="checkbox-group">
          <input type="checkbox" id="noGlucose" name="no_glucose" value="true"> No glicèmic / No data
        </label>
      </div>
    </div>

    <div class="section-title">2. Cincinnati Scale (CPSS)</div>
    <div class="row">
      <span class="row-label">Facial Droop (Asymmetry):</span>
      <select name="cpss_face">
        <option value="0">Normal</option>
        <option value="1">Abnormal / Present</option>
      </select>
    </div>
    <div class="row">
      <span class="row-label">Arm Drift (10 seconds hold):</span>
      <select name="cpss_arm">
        <option value="0">Normal</option>
        <option value="1">Abnormal (One arm drifts/falls)</option>
      </select>
    </div>
    <div class="row">
      <span class="row-label">Abnormal Speech (Slurred/Mute):</span>
      <select name="cpss_speech">
        <option value="0">Normal</option>
        <option value="1">Abnormal / Inappropriate words</option>
      </select>
    </div>

    <div class="section-title">3. Advanced LVO Assessment (RACE Context)</div>
    <div class="row">
      <span class="row-label">Gaze Deviation (Eyes forced to side):</span>
      <select name="race_gaze">
        <option value="0">Absent</option>
        <option value="1">Present (Gaze preference)</option>
      </select>
    </div>
    <div class="row">
      <span class="row-label">Motor Function Leg Paresis:</span>
      <select name="race_leg">
        <option value="0">Normal / Mild weakness</option>
        <option value="1">Severe (Cannot lift leg at all)</option>
      </select>
    </div>

    <button type="submit" class="btn-submit">SUBMIT TRIAGE DATA</button>
  </form>

  <div id="resultBox" class="result-card"></div>
</div>

<script>
  const glucoseInput = document.getElementById('glucose');
  const noGlucoseCheck = document.getElementById('noGlucose');

  noGlucoseCheck.addEventListener('change', function() {
    if (this.checked) {
      glucoseInput.disabled = true;
      glucoseInput.removeAttribute('required');
      glucoseInput.style.opacity = "0.4";
    } else {
      glucoseInput.disabled = false;
      glucoseInput.setAttribute('required', '');
      glucoseInput.style.opacity = "1";
    }
  });

  document.getElementById('triageForm').addEventListener('submit', function(e) {
    e.preventDefault();
    const formData = new FormData(this);
    
    fetch('/evaluate', {
      method: 'POST',
      body: formData
    })
    .then(response => response.json())
    .then(data => {
      const resBox = document.getElementById('resultBox');
      resBox.style.display = 'block';
      
      if (data.status === "CRITICAL") {
        resBox.className = "result-card danger";
        resBox.innerHTML = "<div class='alert-title'>🚨 STROKE CODE ACTIVATED 🚨</div>" +
                           "<p>High clinical probability of Large Vessel Occlusion (LVO).<br>" +
                           "<strong>Action:</strong> Route to Comprehensive Stroke Center.</p>";
      } else {
        if (data.status === "MIMIC") {
          resBox.className = "result-card danger";
          resBox.innerHTML = "<div class='alert-title'>⚠️ HYPOGLYCEMIA CRITICAL</div>" +
                             "<p>Glucose is below 60 mg/dL.<br>" +
                             "<strong>Action:</strong> Correct blood sugar. Symptoms may resolve.</p>";
        } else {
          resBox.className = "result-card stable";
          resBox.innerHTML = "<div class='alert-title'>✅ LOW COMPR. RISK</div>" +
                             "<p>Scale threshold not triggered. Follow standard protocols.</p>";
        }
      }
    });
  });
</script>

</body>
</html>
)rawliteral";

void setup() {
  // 1. Reduce CPU Frequency to 80MHz (Slashes heat and power)
  setCpuFrequencyMhz(80);
  Serial.begin(115200);

  pixels.begin();
  pixels.setPixelColor(0, pixels.Color(0, 40, 0)); 
  pixels.show();

  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid);

  dnsServer.start(53, "*", WiFi.softAPIP());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/evaluate", HTTP_POST, handleEvaluate); 
  
  server.onNotFound([]() {
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/", true);
    server.send(302, "text/plain", "");
  });

  server.begin();
  Serial.println("Triage Core Portal Active.");
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
  delay(2);
}

void handleRoot() {
  server.send(200, "text/html", FPSTR(DIAGNOSTIC_HTML));
}

void handleEvaluate() {
  bool noGlucoseChecked = server.hasArg("no_glucose");
  int glucose = noGlucoseChecked ? 100 : server.arg("glucose").toInt();
  
  int face = server.arg("cpss_face").toInt();
  int arm = server.arg("cpss_arm").toInt();
  int speech = server.arg("cpss_speech").toInt();
  int gaze = server.arg("race_gaze").toInt();
  int leg = server.arg("race_leg").toInt();

  String status = "NORMAL";
  
  if (!noGlucoseChecked && glucose < 60) {
    status = "MIMIC";
    pixels.setPixelColor(0, pixels.Color(30, 15, 0)); 
    pixels.show();
  } else {
    int cpssTotal = face + arm + speech;
    int advancedMarkers = gaze + leg;
    
    if (cpssTotal >= 2 || (cpssTotal >= 1 && advancedMarkers >= 1)) {
      status = "CRITICAL";
      pixels.setPixelColor(0, pixels.Color(60, 0, 0)); 
      pixels.show();
    } else {
      status = "NORMAL";
      pixels.setPixelColor(0, pixels.Color(0, 30, 0)); 
      pixels.show();
    }
  }

  String jsonResponse = "{\"status\":\"" + status + "\"}";
  server.send(200, "application/json", jsonResponse);
}