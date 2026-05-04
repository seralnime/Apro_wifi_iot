/*
 * ============================================================
 * ESP32 WiFi Provisioning System
 * ============================================================
 * Descripción: Sistema de aprovisionamiento WiFi dinámico para ESP32.
 *   Permite configurar credenciales WiFi mediante portal cautivo
 *   sin necesidad de reprogramar el dispositivo.
 *
 * Autor: Sergio
 * Fecha: 2026-05-04
 * Versión: 1.0.0
 * Plataforma: ESP32 DevKit V1 (Arduino Framework)
 *
 * Librerías requeridas:
 *   - WiFi.h (incluida en ESP32 Arduino Core)
 *   - WebServer.h (incluida en ESP32 Arduino Core)
 *   - DNSServer.h (incluida en ESP32 Arduino Core)
 *   - Preferences.h (incluida en ESP32 Arduino Core)
 *
 * Pines utilizados:
 *   - GPIO 2: LED integrado (indicador de estado)
 *   - GPIO 0: Botón BOOT (reset de fábrica al mantener 5s)
 * ============================================================
 */

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include "html_content.h"  // Contenido HTML del portal cautivo

// ============================================================
// Configuración de pines y constantes
// ============================================================

#define LED_PIN           2       // LED integrado del ESP32 DevKit
#define RESET_BTN_PIN     0       // Botón BOOT para factory reset
#define DNS_PORT          53      // Puerto estándar DNS
#define WEB_PORT          80      // Puerto del servidor HTTP
#define AP_CHANNEL        1       // Canal WiFi del AP
#define MAX_AP_CLIENTS    4       // Máximo de clientes simultáneos en AP
#define CONNECT_TIMEOUT   15000   // Timeout de conexión STA (ms)
#define RECONNECT_INTERVAL 30000  // Intervalo de reconexión (ms)
#define MAX_RECONNECT     5       // Intentos máximos antes de volver a AP
#define RESET_HOLD_TIME   5000    // Tiempo para activar factory reset (ms)
#define LED_BLINK_AP      500     // Velocidad de parpadeo en modo AP (ms)

// ============================================================
// Espacio de nombres NVS para credenciales
// ============================================================
#define NVS_NAMESPACE     "wifi_creds"
#define NVS_KEY_SSID      "ssid"
#define NVS_KEY_PASS      "password"
#define NVS_KEY_CONFIGURED "configured"

// ============================================================
// Variables globales
// ============================================================

WebServer server(WEB_PORT);       // Servidor HTTP
DNSServer dnsServer;              // Servidor DNS para portal cautivo
Preferences preferences;          // Almacenamiento NVS

// Estado del sistema
enum SystemState {
  STATE_BOOT,            // Arranque inicial
  STATE_CHECK_NVS,       // Verificando credenciales guardadas
  STATE_STA_CONNECTING,  // Intentando conexión a red guardada
  STATE_STA_CONNECTED,   // Conectado exitosamente en modo STA
  STATE_AP_MODE,         // Modo AP activo (portal cautivo)
  STATE_CONFIGURING      // Usuario configurando credenciales
};

SystemState currentState = STATE_BOOT;
bool apModeActive = false;            // Flag de modo AP activo
String apSSID = "";                   // Nombre del AP generado
unsigned long lastReconnectAttempt = 0;  // Timestamp último intento
int reconnectCount = 0;               // Contador de reintentos
unsigned long resetBtnPressTime = 0;  // Timestamp presión botón reset
bool resetBtnPressed = false;         // Flag botón presionado
unsigned long lastLedBlink = 0;       // Timestamp último parpadeo LED
bool ledState = false;                // Estado actual del LED

// ============================================================
// Prototipos de funciones
// ============================================================

void setupAP();
void setupSTA();
void setupWebServer();
void handleRoot();
void handleScan();
void handleConnect();
void handleStatus();
void handleReset();
void handleInfo();
void handleNotFound();
void checkResetButton();
void updateLED();
void clearCredentials();
bool loadCredentials(String &ssid, String &password);
void saveCredentials(const String &ssid, const String &password);
String getDeviceMAC();
String generateAPName();

// ============================================================
// SETUP — Inicialización del sistema
// ============================================================

void setup() {
  // Inicializar Serial para debugging
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n========================================");
  Serial.println("  ESP32 WiFi Provisioning System v1.0");
  Serial.println("========================================");

  // Configurar pines
  pinMode(LED_PIN, OUTPUT);
  pinMode(RESET_BTN_PIN, INPUT_PULLUP);
  digitalWrite(LED_PIN, LOW);

  // Generar nombre único para el AP
  apSSID = generateAPName();
  Serial.println("[BOOT] AP Name: " + apSSID);
  Serial.println("[BOOT] MAC: " + getDeviceMAC());

  // Intentar cargar credenciales de NVS
  currentState = STATE_CHECK_NVS;
  String savedSSID, savedPass;

  if (loadCredentials(savedSSID, savedPass)) {
    Serial.println("[NVS] Credenciales encontradas para: " + savedSSID);
    currentState = STATE_STA_CONNECTING;

    // Intentar conexión con credenciales guardadas
    WiFi.mode(WIFI_STA);
    WiFi.begin(savedSSID.c_str(), savedPass.c_str());
    Serial.print("[STA] Conectando");

    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED &&
           millis() - startAttempt < CONNECT_TIMEOUT) {
      delay(500);
      Serial.print(".");
      updateLED();  // Parpadeo rápido durante conexión
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
      // Conexión exitosa en modo STA
      currentState = STATE_STA_CONNECTED;
      Serial.println("[STA] ¡Conectado exitosamente!");
      Serial.println("[STA] IP: " + WiFi.localIP().toString());
      Serial.println("[STA] RSSI: " + String(WiFi.RSSI()) + " dBm");
      digitalWrite(LED_PIN, HIGH);  // LED fijo = conectado

      // Iniciar servidor web en modo STA (para status y reset)
      setupWebServer();
      server.begin();
      Serial.println("[HTTP] Servidor iniciado en " + WiFi.localIP().toString());
    } else {
      // Conexión fallida, iniciar modo AP
      Serial.println("[STA] Conexión fallida. Iniciando modo AP...");
      WiFi.disconnect(true);
      setupAP();
    }
  } else {
    // No hay credenciales, iniciar modo AP directamente
    Serial.println("[NVS] No hay credenciales guardadas");
    setupAP();
  }
}

// ============================================================
// LOOP — Bucle principal
// ============================================================

void loop() {
  // Procesar requests DNS (solo en modo AP)
  if (apModeActive) {
    dnsServer.processNextRequest();
  }

  // Procesar requests HTTP
  server.handleClient();

  // Verificar botón de reset
  checkResetButton();

  // Actualizar LED indicador
  updateLED();

  // Reconexión automática en modo STA
  if (currentState == STATE_STA_CONNECTED && WiFi.status() != WL_CONNECTED) {
    Serial.println("[STA] Conexión perdida. Reintentando...");
    currentState = STATE_STA_CONNECTING;
  }

  if (currentState == STATE_STA_CONNECTING && !apModeActive) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt > RECONNECT_INTERVAL) {
      lastReconnectAttempt = now;
      reconnectCount++;
      Serial.println("[STA] Intento de reconexión " +
                     String(reconnectCount) + "/" + String(MAX_RECONNECT));

      String savedSSID, savedPass;
      if (loadCredentials(savedSSID, savedPass)) {
        WiFi.begin(savedSSID.c_str(), savedPass.c_str());

        unsigned long start = millis();
        while (WiFi.status() != WL_CONNECTED &&
               millis() - start < CONNECT_TIMEOUT) {
          delay(500);
        }

        if (WiFi.status() == WL_CONNECTED) {
          currentState = STATE_STA_CONNECTED;
          reconnectCount = 0;
          Serial.println("[STA] Reconectado. IP: " + WiFi.localIP().toString());
        }
      }

      // Después de N intentos fallidos, volver a AP
      if (reconnectCount >= MAX_RECONNECT && WiFi.status() != WL_CONNECTED) {
        Serial.println("[STA] Máximo de reintentos alcanzado. Volviendo a AP...");
        WiFi.disconnect(true);
        setupAP();
        reconnectCount = 0;
      }
    }
  }

  delay(10);  // Pequeño delay para estabilidad
}

// ============================================================
// Configuración del modo Access Point
// ============================================================

void setupAP() {
  currentState = STATE_AP_MODE;
  apModeActive = true;

  // Escanear redes ANTES de iniciar AP (evita conflictos de radio)
  Serial.println("[AP] Escaneando redes antes de iniciar AP...");
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);

  // Configurar modo AP
  WiFi.mode(WIFI_AP);
  WiFi.softAP(apSSID.c_str(), NULL, AP_CHANNEL, 0, MAX_AP_CLIENTS);
  delay(200);

  IPAddress apIP(192, 168, 4, 1);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));

  Serial.println("[AP] Access Point iniciado");
  Serial.println("[AP] SSID: " + apSSID);
  Serial.println("[AP] IP: " + WiFi.softAPIP().toString());

  // Iniciar DNS cautivo (redirige todo a nuestra IP)
  dnsServer.start(DNS_PORT, "*", apIP);
  Serial.println("[DNS] Servidor DNS cautivo iniciado");

  // Iniciar servidor web
  setupWebServer();
  server.begin();
  Serial.println("[HTTP] Portal cautivo activo en http://" +
                 WiFi.softAPIP().toString());
}

// ============================================================
// Configuración de endpoints del servidor web
// ============================================================

void setupWebServer() {
  // GET / — Portal web principal
  server.on("/", HTTP_GET, handleRoot);

  // GET /scan — Escanear redes WiFi disponibles
  server.on("/scan", HTTP_GET, handleScan);

  // POST /connect — Conectar a una red WiFi
  server.on("/connect", HTTP_POST, handleConnect);

  // GET /status — Estado actual del dispositivo
  server.on("/status", HTTP_GET, handleStatus);

  // POST /reset — Restablecer configuración
  server.on("/reset", HTTP_POST, handleReset);

  // GET /info — Información del dispositivo
  server.on("/info", HTTP_GET, handleInfo);

  // Cualquier otra ruta → redirigir al portal (captive portal)
  server.onNotFound(handleNotFound);

  // Headers CORS para compatibilidad
  server.enableCORS(true);
}

// ============================================================
// Handlers de endpoints HTTP
// ============================================================

/**
 * GET / — Página principal del portal cautivo.
 * Sirve el HTML con formulario de configuración WiFi.
 */
void handleRoot() {
  Serial.println("[HTTP] GET /");
  server.send(200, "text/html", INDEX_HTML);
}

/**
 * GET /scan — Escanea redes WiFi disponibles.
 * Retorna JSON con lista de redes encontradas.
 *
 * Respuesta: {
 *   "success": true,
 *   "networks": [
 *     {"ssid": "MiRed", "rssi": -45, "secure": true, "channel": 6},
 *     ...
 *   ]
 * }
 */
void handleScan() {
  Serial.println("[HTTP] GET /scan");

  // Si estamos en AP, usar WIFI_AP_STA para escanear sin apagar AP
  if (apModeActive) {
    WiFi.mode(WIFI_AP_STA);
  }

  int n = WiFi.scanNetworks();
  Serial.println("[SCAN] " + String(n) + " redes encontradas");

  String json = "{\"success\":true,\"networks\":[";
  for (int i = 0; i < n; i++) {
    if (i > 0) json += ",";
    json += "{\"ssid\":\"" + WiFi.SSID(i) + "\",";
    json += "\"rssi\":" + String(WiFi.RSSI(i)) + ",";
    json += "\"secure\":" + String(WiFi.encryptionType(i) != WIFI_AUTH_OPEN ? "true" : "false") + ",";
    json += "\"channel\":" + String(WiFi.channel(i)) + "}";
  }
  json += "]}";

  WiFi.scanDelete();
  if (apModeActive) {
    WiFi.mode(WIFI_AP);
  }

  server.send(200, "application/json", json);
}

/**
 * POST /connect — Guarda credenciales e intenta conexión WiFi.
 *
 * Content-Type: application/x-www-form-urlencoded
 * Body: ssid=MiRed&password=MiPassword
 *
 * Respuesta exitosa: {"success":true,"ip":"192.168.1.100","message":"Conectado"}
 * Respuesta error: {"success":false,"message":"No se pudo conectar al SSID"}
 */
void handleConnect() {
  Serial.println("[HTTP] POST /connect");

  // Validar que se recibió el SSID
  if (!server.hasArg("ssid") || server.arg("ssid").length() == 0) {
    server.send(400, "application/json",
                "{\"success\":false,\"message\":\"SSID es requerido\"}");
    return;
  }

  String newSSID = server.arg("ssid");
  String newPass = server.hasArg("password") ? server.arg("password") : "";

  Serial.println("[CONNECT] Intentando conexión a: " + newSSID);
  currentState = STATE_CONFIGURING;

  // Guardar credenciales en NVS ANTES de intentar conexión
  saveCredentials(newSSID, newPass);
  Serial.println("[NVS] Credenciales guardadas");

  // Intentar conexión en modo STA (manteniendo AP activo temporalmente)
  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(newSSID.c_str(), newPass.c_str());

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED &&
         millis() - startAttempt < CONNECT_TIMEOUT) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    String ip = WiFi.localIP().toString();
    Serial.println("[CONNECT] ¡Conectado! IP: " + ip);

    // Enviar respuesta de éxito antes de apagar AP
    String response = "{\"success\":true,\"ip\":\"" + ip +
                      "\",\"message\":\"Conectado exitosamente a " + newSSID + "\"}";
    server.send(200, "application/json", response);

    // Esperar a que la respuesta se envíe, luego apagar AP
    delay(2000);
    dnsServer.stop();
    apModeActive = false;
    WiFi.mode(WIFI_STA);
    currentState = STATE_STA_CONNECTED;
    reconnectCount = 0;

    Serial.println("[STA] Modo AP desactivado. Operando en STA.");
    Serial.println("[STA] Servidor disponible en http://" + ip);
  } else {
    Serial.println("[CONNECT] Fallo al conectar a " + newSSID);
    WiFi.disconnect();
    WiFi.mode(WIFI_AP);

    // NO borrar credenciales — permitir reintentar
    server.send(200, "application/json",
                "{\"success\":false,\"message\":\"No se pudo conectar a " +
                newSSID + ". Verifique las credenciales.\"}");
    currentState = STATE_AP_MODE;
  }
}

/**
 * GET /status — Retorna el estado actual del dispositivo.
 *
 * Respuesta: {
 *   "connected": true/false,
 *   "ssid": "NombreRed",
 *   "ip": "192.168.1.100",
 *   "rssi": -45,
 *   "mac": "AA:BB:CC:DD:EE:FF",
 *   "apMode": false,
 *   "uptime": 12345
 * }
 */
void handleStatus() {
  Serial.println("[HTTP] GET /status");

  bool connected = (WiFi.status() == WL_CONNECTED);
  String json = "{";
  json += "\"connected\":" + String(connected ? "true" : "false") + ",";
  json += "\"ssid\":\"" + (connected ? WiFi.SSID() : apSSID) + "\",";
  json += "\"ip\":\"" + (connected ? WiFi.localIP().toString() : WiFi.softAPIP().toString()) + "\",";
  json += "\"rssi\":" + String(connected ? WiFi.RSSI() : 0) + ",";
  json += "\"mac\":\"" + getDeviceMAC() + "\",";
  json += "\"apMode\":" + String(apModeActive ? "true" : "false") + ",";
  json += "\"state\":\"" + String((int)currentState) + "\",";
  json += "\"uptime\":" + String(millis() / 1000);
  json += "}";

  server.send(200, "application/json", json);
}

/**
 * POST /reset — Borra credenciales y reinicia el ESP32 en modo AP.
 *
 * Respuesta: {"success":true,"message":"Configuración restablecida. Reiniciando..."}
 */
void handleReset() {
  Serial.println("[HTTP] POST /reset");
  Serial.println("[RESET] Borrando credenciales y reiniciando...");

  // Enviar respuesta antes de reiniciar
  server.send(200, "application/json",
              "{\"success\":true,\"message\":\"Configuracion restablecida. Reiniciando en 3 segundos...\"}");

  // Borrar credenciales de NVS
  clearCredentials();

  // Dar tiempo para que la respuesta HTTP se envíe
  delay(3000);

  // Reiniciar el ESP32
  ESP.restart();
}

/**
 * GET /info — Información general del dispositivo.
 *
 * Respuesta: {
 *   "device": "ESP32",
 *   "firmware": "1.0.0",
 *   "mac": "AA:BB:CC:DD:EE:FF",
 *   "freeHeap": 245760,
 *   "chipModel": "ESP32-D0WDQ6",
 *   "flashSize": 4194304,
 *   "apSSID": "ESP32-Setup-ABCD"
 * }
 */
void handleInfo() {
  Serial.println("[HTTP] GET /info");

  String json = "{";
  json += "\"device\":\"ESP32\",";
  json += "\"firmware\":\"1.0.0\",";
  json += "\"mac\":\"" + getDeviceMAC() + "\",";
  json += "\"freeHeap\":" + String(ESP.getFreeHeap()) + ",";
  json += "\"chipModel\":\"" + String(ESP.getChipModel()) + "\",";
  json += "\"flashSize\":" + String(ESP.getFlashChipSize()) + ",";
  json += "\"apSSID\":\"" + apSSID + "\"";
  json += "}";

  server.send(200, "application/json", json);
}

/**
 * Handler para rutas no encontradas.
 * En modo AP: redirige al portal cautivo.
 * En modo STA: responde 404.
 */
void handleNotFound() {
  if (apModeActive) {
    // Redirigir al portal cautivo
    server.sendHeader("Location", "http://192.168.4.1/", true);
    server.send(302, "text/plain", "Redirigiendo al portal de configuracion...");
  } else {
    server.send(404, "application/json",
                "{\"error\":\"Endpoint no encontrado\"}");
  }
}

// ============================================================
// Funciones de almacenamiento NVS (Non-Volatile Storage)
// ============================================================

/**
 * Carga credenciales WiFi desde NVS.
 * @param ssid Variable donde se almacena el SSID leído
 * @param password Variable donde se almacena la contraseña leída
 * @return true si se encontraron credenciales válidas
 */
bool loadCredentials(String &ssid, String &password) {
  preferences.begin(NVS_NAMESPACE, true);  // Solo lectura
  bool configured = preferences.getBool(NVS_KEY_CONFIGURED, false);

  if (configured) {
    ssid = preferences.getString(NVS_KEY_SSID, "");
    password = preferences.getString(NVS_KEY_PASS, "");
    preferences.end();
    return ssid.length() > 0;
  }

  preferences.end();
  return false;
}

/**
 * Guarda credenciales WiFi en NVS.
 * @param ssid SSID de la red WiFi
 * @param password Contraseña de la red WiFi
 */
void saveCredentials(const String &ssid, const String &password) {
  preferences.begin(NVS_NAMESPACE, false);  // Lectura/escritura
  preferences.putString(NVS_KEY_SSID, ssid);
  preferences.putString(NVS_KEY_PASS, password);
  preferences.putBool(NVS_KEY_CONFIGURED, true);
  preferences.end();
  Serial.println("[NVS] Credenciales guardadas para: " + ssid);
}

/**
 * Borra todas las credenciales WiFi de NVS.
 */
void clearCredentials() {
  preferences.begin(NVS_NAMESPACE, false);
  preferences.clear();
  preferences.end();
  Serial.println("[NVS] Credenciales borradas");
}

// ============================================================
// Funciones auxiliares
// ============================================================

/**
 * Obtiene la dirección MAC del dispositivo como String.
 * @return MAC en formato "AA:BB:CC:DD:EE:FF"
 */
String getDeviceMAC() {
  return WiFi.macAddress();
}

/**
 * Genera un nombre único para el AP basado en los últimos 4 dígitos del MAC.
 * @return String con formato "ESP32-Setup-XXXX"
 */
String generateAPName() {
  String mac = WiFi.macAddress();
  String suffix = mac.substring(mac.length() - 5);
  suffix.replace(":", "");
  return "ESP32-Setup-" + suffix;
}

/**
 * Verifica si el botón de reset ha sido presionado por más de RESET_HOLD_TIME.
 * GPIO0 (botón BOOT) con pull-up interno: LOW = presionado.
 */
void checkResetButton() {
  if (digitalRead(RESET_BTN_PIN) == LOW) {
    if (!resetBtnPressed) {
      resetBtnPressed = true;
      resetBtnPressTime = millis();
      Serial.println("[BTN] Botón de reset presionado...");
    }

    // Si se mantiene presionado por RESET_HOLD_TIME
    if (millis() - resetBtnPressTime >= RESET_HOLD_TIME) {
      Serial.println("[BTN] ¡Factory reset activado!");
      // Parpadeo rápido para indicar reset
      for (int i = 0; i < 10; i++) {
        digitalWrite(LED_PIN, !digitalRead(LED_PIN));
        delay(100);
      }
      clearCredentials();
      delay(500);
      ESP.restart();
    }
  } else {
    resetBtnPressed = false;
  }
}

/**
 * Actualiza el estado del LED indicador según el estado del sistema.
 * - AP Mode: parpadeo lento (500ms)
 * - STA Conectado: LED encendido fijo
 * - Conectando: parpadeo rápido (150ms)
 */
void updateLED() {
  unsigned long now = millis();

  switch (currentState) {
    case STATE_AP_MODE:
    case STATE_CONFIGURING:
      // Parpadeo lento
      if (now - lastLedBlink >= LED_BLINK_AP) {
        lastLedBlink = now;
        ledState = !ledState;
        digitalWrite(LED_PIN, ledState);
      }
      break;

    case STATE_STA_CONNECTING:
      // Parpadeo rápido
      if (now - lastLedBlink >= 150) {
        lastLedBlink = now;
        ledState = !ledState;
        digitalWrite(LED_PIN, ledState);
      }
      break;

    case STATE_STA_CONNECTED:
      // LED fijo encendido
      digitalWrite(LED_PIN, HIGH);
      break;

    default:
      digitalWrite(LED_PIN, LOW);
      break;
  }
}
