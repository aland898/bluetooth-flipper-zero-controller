#include <NimBLEDevice.h>

// Your Flipper Zero's Bluetooth MAC address
std::string flipperAddress = "80:e1:26:5a:bf:f6";

static BLEUUID serviceUUID("8fe5b3d5-2e7f-4a98-2a48-7acc60fe0000");
static BLEUUID charRX_UUID("19ed82ae-ed21-4c9d-4145-228e62fe0000");       // Write to Flipper
static BLEUUID charTX_UUID("19ed82ae-ed21-4c9d-4145-228e61fe0000");       // Indicate from Flipper
static BLEUUID charFLOW_UUID("19ed82ae-ed21-4c9d-4145-228e63fe0000");     // Flow control Notify
static BLEUUID charRPCState_UUID("19ed82ae-ed21-4c9d-4145-228e64fe0000"); // RPC State (0x01 = start RPC)

BLERemoteCharacteristic* pRemoteRX = nullptr;
BLERemoteCharacteristic* pRemoteTX = nullptr;
BLERemoteCharacteristic* pRemoteFlow = nullptr;
BLERemoteCharacteristic* pRemoteRpcState = nullptr;
BLEClient* pClient = nullptr;
bool connected = false;
uint32_t rpcCmdId = 1;

const int BTN_LEFT = 0;   // GPIO 0
const int BTN_RIGHT = 35; // GPIO 35

const unsigned long LONG_PRESS_MS = 600;
const unsigned long DOUBLE_CLICK_MS = 300;
const unsigned long DEBOUNCE_MS = 30;

bool leftLastState = HIGH;
unsigned long leftPressTime = 0;
unsigned long leftReleaseTime = 0;
bool leftLongHandled = false;
int leftClickCount = 0;

bool rightLastState = HIGH;
unsigned long rightPressTime = 0;
bool rightLongHandled = false;

void notifyCallback(BLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify) {
  Serial.print("[Flipper TX ");
  Serial.print(length);
  Serial.print("B]: ");
  for (size_t i = 0; i < length; i++) {
    Serial.print("\\x");
    if (pData[i] < 16) Serial.print("0");
    Serial.print(pData[i], HEX);
  }
  Serial.println();
}

void flowCallback(BLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify) {
  // Keeps Flipper BLE serial buffer credits updated
}

// Flipper InputKey enum: UP=0, DOWN=1, RIGHT=2, LEFT=3, OK=4, BACK=5
// Flipper InputType enum: PRESS=0, RELEASE=1, SHORT=2, LONG=3, REPEAT=4
void sendFlipperKey(uint8_t key, bool isLong = false) {
  if (!connected || pRemoteRX == nullptr) return;

  auto sendEvent = [&](uint8_t type) {
    uint8_t body[16];
    int bLen = 0;

    // Field 1: command_id (tag 0x08)
    uint8_t id = (rpcCmdId++ % 120) + 1;
    body[bLen++] = 0x08;
    body[bLen++] = id;

    // Inner Gui.SendInputEventRequest
    uint8_t sub[6];
    int sLen = 0;
    if (key != 0) {
      sub[sLen++] = 0x08;
      sub[sLen++] = key;
    }
    if (type != 0) {
      sub[sLen++] = 0x10;
      sub[sLen++] = type;
    }

    // Field 23: gui_send_input_event_request (0xBA 0x01)
    body[bLen++] = 0xBA;
    body[bLen++] = 0x01;
    body[bLen++] = sLen;
    for (int i = 0; i < sLen; i++) body[bLen++] = sub[i];

    // Delimited Protobuf frame
    uint8_t pkt[20];
    pkt[0] = bLen;
    for (int i = 0; i < bLen; i++) pkt[i + 1] = body[i];

    bool ok = pRemoteRX->writeValue(pkt, bLen + 1, true);
    if (!ok) Serial.println("Write to 62fe failed!");
  };

  sendEvent(0); // PRESS
  vTaskDelay(30 / portTICK_PERIOD_MS);
  sendEvent(isLong ? 3 : 2); // LONG (3) or SHORT (2)
  vTaskDelay(30 / portTICK_PERIOD_MS);
  sendEvent(1); // RELEASE

  Serial.print("Sent Flipper Key: ");
  Serial.println(key);
}

class ClientCallbacks : public NimBLEClientCallbacks {
  uint32_t onPassKeyRequest() {
    Serial.println("\n>>> TYPE THE 6-DIGIT FLIPPER PIN NOW AND PRESS ENTER <<<");
    Serial.setTimeout(30000);
    while (Serial.available() == 0) {
      vTaskDelay(50 / portTICK_PERIOD_MS);
    }
    String input = Serial.readStringUntil('\n');
    input.trim();
    uint32_t pin = input.toInt();
    Serial.print("Sending PIN: ");
    Serial.println(pin);
    return pin;
  }

  void onPassKeyEntry(NimBLEConnInfo& connInfo) {
    Serial.println("\n>>> TYPE THE 6-DIGIT FLIPPER PIN NOW AND PRESS ENTER <<<");
    while (Serial.available() == 0) {
      vTaskDelay(50 / portTICK_PERIOD_MS);
    }
    String input = Serial.readStringUntil('\n');
    input.trim();
    uint32_t pin = input.toInt();
    Serial.print("Sending PIN: ");
    Serial.println(pin);
    NimBLEDevice::injectPassKey(connInfo, pin);
  }

  void onDisconnect(NimBLEClient* pClient) {
    connected = false;
    Serial.println("Disconnected from Flipper.");
  }
  void onDisconnect(NimBLEClient* pClient, int reason) {
    connected = false;
    Serial.print("Disconnected, reason: ");
    Serial.println(reason);
  }
};

bool connectToFlipper() {
  if (pClient == nullptr) {
    pClient = NimBLEDevice::createClient();
    pClient->setClientCallbacks(new ClientCallbacks(), false);
  }

  NimBLEAddress addr(flipperAddress, BLE_ADDR_PUBLIC);
  if (!pClient->connect(addr)) {
    addr = NimBLEAddress(flipperAddress, BLE_ADDR_RANDOM);
    if (!pClient->connect(addr)) {
      Serial.println("Failed to connect. Retrying...");
      return false;
    }
  }

  Serial.println("Connected! Securing connection...");
  if (!pClient->secureConnection()) {
    Serial.println("Pairing failed/timed out.");
    pClient->disconnect();
    return false;
  }

  BLERemoteService* pService = pClient->getService(serviceUUID);
  if (pService == nullptr) {
    Serial.println("Serial service not found.");
    return false;
  }

  pRemoteRX = pService->getCharacteristic(charRX_UUID);
  pRemoteTX = pService->getCharacteristic(charTX_UUID);
  pRemoteFlow = pService->getCharacteristic(charFLOW_UUID);
  pRemoteRpcState = pService->getCharacteristic(charRPCState_UUID);

  if (pRemoteRX == nullptr) {
    Serial.println("RX characteristic (62fe) not found!");
    return false;
  }

  // 1. Subscribe to Flipper TX (61fe Indicate) and Flow Control (63fe Notify)
  if (pRemoteTX != nullptr) {
    bool subTx = pRemoteTX->subscribe(false, notifyCallback);
    Serial.println(subTx ? "TX (61fe) Indicate subscribed." : "TX subscribe failed.");
  }
  if (pRemoteFlow != nullptr) {
    bool subFl = pRemoteFlow->subscribe(true, flowCallback);
    Serial.println(subFl ? "Flow Control (63fe) subscribed." : "Flow subscribe failed.");
  }

  vTaskDelay(200 / portTICK_PERIOD_MS);

  // 2. Activate Flipper's BLE RPC session by writing 0x01 to RPC_STATE (64fe)
  if (pRemoteRpcState != nullptr) {
    uint8_t rpcOn = 0x01;
    bool rpcOk = pRemoteRpcState->writeValue(&rpcOn, 1, true);
    Serial.println(rpcOk ? "RPC_STATE (64fe) set to 0x01!" : "RPC_STATE write failed!");
  }

  vTaskDelay(300 / portTICK_PERIOD_MS);

  connected = true;
  Serial.println("=== CONNECTED & RPC SESSION ACTIVE! ===");
  return true;
}

void setup() {
  Serial.begin(115200);
  vTaskDelay(1000 / portTICK_PERIOD_MS);
  pinMode(BTN_LEFT, INPUT_PULLUP);
  pinMode(BTN_RIGHT, INPUT);

  NimBLEDevice::init("T-Display-Remote");
  NimBLEDevice::setSecurityAuth(true, true, true);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_KEYBOARD_ONLY);

  Serial.println("Connecting to Flipper Zero...");
}

void loop() {
  if (!connected) {
    connectToFlipper();
    vTaskDelay(2000 / portTICK_PERIOD_MS);
    return;
  }

  unsigned long now = millis();

  // ================= LEFT BUTTON (GPIO 0) =================
  bool leftState = digitalRead(BTN_LEFT);

  if (leftState == LOW && leftLastState == HIGH && (now - leftReleaseTime > DEBOUNCE_MS)) {
    leftPressTime = now;
    leftLongHandled = false;
  }

  // Left Long Press -> DOWN (1)
  if (leftState == LOW && !leftLongHandled && (now - leftPressTime >= LONG_PRESS_MS)) {
    sendFlipperKey(1, false);
    leftLongHandled = true;
    leftClickCount = 0;
  }

  if (leftState == HIGH && leftLastState == LOW && (now - leftPressTime > DEBOUNCE_MS)) {
    leftReleaseTime = now;
    if (!leftLongHandled) {
      leftClickCount++;
      if (leftClickCount == 2) {
        // Left Double Click -> BACK (5)
        sendFlipperKey(5, false);
        leftClickCount = 0;
      }
    }
  }

  // Left Short Press -> UP (0)
  if (leftClickCount == 1 && (now - leftReleaseTime > DOUBLE_CLICK_MS)) {
    sendFlipperKey(0, false);
    leftClickCount = 0;
  }
  leftLastState = leftState;

  // ================= RIGHT BUTTON (GPIO 35) =================
  bool rightState = digitalRead(BTN_RIGHT);

  if (rightState == LOW && rightLastState == HIGH) {
    rightPressTime = now;
    rightLongHandled = false;
  }

  // Right Long Press -> OK LONG (4, true)
  if (rightState == LOW && !rightLongHandled && (now - rightPressTime >= LONG_PRESS_MS)) {
    sendFlipperKey(4, true);
    rightLongHandled = true;
  }

  // Right Short Press -> OK SHORT (4, false)
  if (rightState == HIGH && rightLastState == LOW && (now - rightPressTime > DEBOUNCE_MS)) {
    if (!rightLongHandled) {
      sendFlipperKey(4, false);
    }
  }
  rightLastState = rightState;

  vTaskDelay(10 / portTICK_PERIOD_MS);
}
