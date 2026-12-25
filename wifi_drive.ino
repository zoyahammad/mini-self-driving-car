// Wi-Fi driving + automatic obstacle stop: ESP32 + TB6612FNG + HC-SR04
// The ESP32 creates its own Wi-Fi network. Connect your phone or laptop to it,
// open http://192.168.4.1 and drive with the buttons or the arrow keys.
//
// Safety features:
//  1. Watchdog: the car stops if no command arrives for 400 ms
//     (you let go of the button, or the connection drops).
//  2. Obstacle stop: "forward" is blocked when something is closer than STOP_CM.
//     Backward and turning still work, so you can get away from the obstacle.

#include <WiFi.h>
#include <WebServer.h>

// ---------- Wi-Fi network the car creates ----------
const char *WIFI_NAME = "MiniCar";
const char *WIFI_PASSWORD = "drive1234";  // at least 8 characters

// ---------- Motor pins (ESP32 -> TB6612) ----------
const int PWMA = 25;
const int AIN1 = 26;
const int AIN2 = 27;
const int PWMB = 14;
const int BIN1 = 33;
const int BIN2 = 32;

// If a wheel spins the wrong way, flip it here instead of swapping wires.
// (Your "back" button drove forward, so both start flipped.)
const bool FLIP_LEFT = true;
const bool FLIP_RIGHT = true;

const int PWM_FREQ = 20000;  // try 1000 if the motors feel weak on the floor
const int PWM_BITS = 8;      // speed 0..255

// ---------- Distance sensor pins (HC-SR04) ----------
const int TRIG = 13;
const int ECHO = 34;  // through the 1k / 2.2k resistor divider

const float STOP_CM = 15.0;  // block "forward" when closer than this

// ---------- State ----------
const unsigned long WATCHDOG_MS = 400;
unsigned long lastCommandTime = 0;
unsigned long lastDistanceTime = 0;
float distanceCm = -1;     // latest reading, -1 = nothing in range
String currentDir = "s";   // the direction currently being driven
int currentSpeed = 0;

WebServer server(80);

// ---------- Motors ----------
// speed: -255 (full backward) .. 0 (stop) .. 255 (full forward)
void setMotor(int pwmPin, int in1, int in2, int speed) {
  speed = constrain(speed, -255, 255);
  if (speed > 0) {
    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
  } else if (speed < 0) {
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
  } else {
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
  }
  ledcWrite(pwmPin, abs(speed));
}

// left = motor A, right = motor B
void drive(int left, int right) {
  if (FLIP_LEFT) left = -left;
  if (FLIP_RIGHT) right = -right;
  setMotor(PWMA, AIN1, AIN2, left);
  setMotor(PWMB, BIN1, BIN2, right);
}

// ---------- Distance sensor ----------
float readDistanceCm() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  unsigned long duration = pulseIn(ECHO, HIGH, 25000);  // ~4 m max
  if (duration == 0) return -1;
  return duration * 0.0343 / 2.0;
}

bool obstacleAhead() {
  return distanceCm > 0 && distanceCm < STOP_CM;
}

// Apply the current command, respecting the obstacle stop.
void applyCommand() {
  int s = currentSpeed;
  int turn = s * 7 / 10;  // turning in place a bit slower than driving

  if (currentDir == "f") {
    if (obstacleAhead()) drive(0, 0);  // blocked!
    else drive(s, s);
  } else if (currentDir == "b") {
    drive(-s, -s);
  } else if (currentDir == "l") {
    drive(-turn, turn);
  } else if (currentDir == "r") {
    drive(turn, -turn);
  } else {
    drive(0, 0);
  }
}

// ---------- Web page ----------
// While a button/key is held it sends a command every 100 ms.
// It also asks for the distance 4x per second and shows it.
const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html><html><head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>MiniCar</title>
<style>
 body{font-family:sans-serif;text-align:center;background:#111;color:#eee;user-select:none}
 .grid{display:grid;grid-template-columns:repeat(3,90px);gap:10px;justify-content:center;margin:20px}
 button{height:90px;font-size:32px;border:none;border-radius:14px;background:#333;color:#fff;touch-action:none}
 button:active{background:#0a7}
 input{width:260px}
 #dist{font-size:28px;margin:10px}
 .warn{color:#f55}
</style></head><body>
<h2>MiniCar</h2>
<div id="dist">-- cm</div>
<div class="grid">
 <div></div><button data-d="f">&#9650;</button><div></div>
 <button data-d="l">&#9664;</button><button data-d="s">&#9632;</button><button data-d="r">&#9654;</button>
 <div></div><button data-d="b">&#9660;</button><div></div>
</div>
<p>Speed: <span id="sv">220</span></p>
<input id="speed" type="range" min="80" max="255" value="220">
<p>Hold a button, or use the arrow keys.</p>
<script>
let dir = null, timer = null;
const speed = document.getElementById('speed');
speed.oninput = () => document.getElementById('sv').textContent = speed.value;
function send(d){ fetch('/cmd?d=' + d + '&s=' + speed.value).catch(()=>{}); }
function start(d){ if(dir===d) return; stop(); dir=d; send(d); timer=setInterval(()=>send(d),100); }
function stop(){ if(timer) clearInterval(timer); timer=null; dir=null; send('s'); }
document.querySelectorAll('button').forEach(b=>{
  b.addEventListener('pointerdown', e=>{ e.preventDefault(); start(b.dataset.d); });
  ['pointerup','pointerleave','pointercancel'].forEach(ev=>b.addEventListener(ev, stop));
});
const keys = {ArrowUp:'f', ArrowDown:'b', ArrowLeft:'l', ArrowRight:'r'};
document.addEventListener('keydown', e=>{ if(keys[e.key]){ e.preventDefault(); start(keys[e.key]); } });
document.addEventListener('keyup',   e=>{ if(keys[e.key]) stop(); });
setInterval(()=>{
  fetch('/dist').then(r=>r.json()).then(j=>{
    const el = document.getElementById('dist');
    el.textContent = j.cm < 0 ? 'clear' : j.cm.toFixed(1) + ' cm' + (j.blocked ? '  STOP' : '');
    el.className = j.blocked ? 'warn' : '';
  }).catch(()=>{});
}, 250);
</script></body></html>
)HTML";

void handleRoot() {
  server.send_P(200, "text/html", PAGE);
}

void handleCommand() {
  currentDir = server.arg("d");
  currentSpeed = server.hasArg("s") ? constrain(server.arg("s").toInt(), 0, 255) : 220;
  lastCommandTime = millis();
  applyCommand();
  server.send(200, "text/plain", "ok");
}

void handleDistance() {
  String json = "{\"cm\":" + String(distanceCm, 1) +
                ",\"blocked\":" + (obstacleAhead() ? "true" : "false") + "}";
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  ledcAttach(PWMA, PWM_FREQ, PWM_BITS);
  ledcAttach(PWMB, PWM_FREQ, PWM_BITS);
  drive(0, 0);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  digitalWrite(TRIG, LOW);

  WiFi.softAP(WIFI_NAME, WIFI_PASSWORD);
  Serial.print("Wi-Fi: ");
  Serial.print(WIFI_NAME);
  Serial.print("   open http://");
  Serial.println(WiFi.softAPIP());  // usually 192.168.4.1

  server.on("/", handleRoot);
  server.on("/cmd", handleCommand);
  server.on("/dist", handleDistance);
  server.begin();
}

void loop() {
  server.handleClient();

  // Measure distance ~16 times per second
  if (millis() - lastDistanceTime > 60) {
    distanceCm = readDistanceCm();
    lastDistanceTime = millis();
    applyCommand();  // re-check: stops "forward" the moment an obstacle appears
  }

  // Watchdog: no fresh command -> stop
  if (millis() - lastCommandTime > WATCHDOG_MS) {
    currentDir = "s";
    drive(0, 0);
  }
}
