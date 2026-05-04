# 📝 Preguntas Teóricas

## Pregunta 1: ¿Es posible conectarse a redes WiFi con seguridad PEAP Enterprise con el ESP32? ¿Qué se necesita?

### Respuesta

**Sí, el ESP32 soporta conexión a redes WiFi con seguridad WPA2 Enterprise (802.1X)**, incluyendo el método de autenticación **EAP-PEAP** (Protected Extensible Authentication Protocol). Este es el protocolo utilizado comúnmente en redes universitarias (como **eduroam**) y corporativas.

### ¿Qué se necesita?

#### 1. Librerías y Headers
Se requiere incluir el header `esp_wpa2.h` además del estándar `WiFi.h`:

```cpp
#include <WiFi.h>
#include "esp_wpa2.h"
```

#### 2. Credenciales EAP
A diferencia de WPA2-Personal (que usa solo SSID + contraseña), WPA2 Enterprise requiere:
- **Identity (Identidad):** Identificador del usuario en la red (puede ser anónimo en algunos casos)
- **Username (Usuario):** Nombre de usuario de autenticación
- **Password (Contraseña):** Contraseña del usuario
- **Certificado CA (opcional):** Certificado de la autoridad certificadora del servidor RADIUS

#### 3. Configuración en el Código

```cpp
#include <WiFi.h>
#include "esp_wpa2.h"

// Credenciales Enterprise
const char* ssid         = "eduroam";
const char* eap_identity = "usuario@universidad.edu";
const char* eap_username = "usuario@universidad.edu";
const char* eap_password = "password123";

void setup() {
  Serial.begin(115200);
  
  // Paso 1: Desconectar y configurar modo estación
  WiFi.disconnect(true);
  WiFi.mode(WIFI_STA);
  
  // Paso 2: Configurar credenciales WPA2 Enterprise
  esp_wifi_sta_wpa2_ent_set_identity(
    (uint8_t *)eap_identity, strlen(eap_identity));
  esp_wifi_sta_wpa2_ent_set_username(
    (uint8_t *)eap_username, strlen(eap_username));
  esp_wifi_sta_wpa2_ent_set_password(
    (uint8_t *)eap_password, strlen(eap_password));
  
  // Paso 3: (Opcional) Configurar certificado CA
  // esp_wifi_sta_wpa2_ent_set_ca_cert(
  //   (uint8_t *)ca_cert, strlen(ca_cert) + 1);
  
  // Paso 4: Habilitar WPA2 Enterprise
  esp_wpa2_config_t config = WPA2_CONFIG_INIT_DEFAULT();
  esp_wifi_sta_wpa2_ent_enable(&config);
  
  // Paso 5: Iniciar conexión
  WiFi.begin(ssid);
  
  // Esperar conexión
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\n¡Conectado!");
  Serial.println("IP: " + WiFi.localIP().toString());
}
```

#### 4. Consideraciones Importantes

| Aspecto | Detalle |
|---|---|
| **Registro MAC** | Algunas redes Enterprise requieren registrar la dirección MAC del ESP32 con el administrador de red |
| **Certificados** | Redes con verificación estricta requieren el certificado CA del servidor RADIUS |
| **Identidad Anónima** | Algunos servidores RADIUS permiten una identidad anónima para la fase externa |
| **Debugging** | Activar `Core Debug Level: Debug` en Arduino IDE para ver logs detallados de conexión |
| **Compatibilidad** | Soporta EAP-PEAP, EAP-TTLS. NO soporta EAP-TLS (autenticación por certificado cliente) de forma nativa |
| **Librería alternativa** | `ESP32WiFiEnterprise` simplifica el proceso con: `WiFiEnterprise.begin(ssid, user, pass)` |

#### 5. Limitaciones
- El ESP32 **no soporta EAP-TLS** (autenticación mutua por certificados) de forma nativa sin modificaciones al ESP-IDF
- La gestión de certificados requiere almacenarlos en flash, lo que consume espacio
- Algunas implementaciones de RADIUS pueden ser incompatibles dependiendo de la versión del protocolo

---

## Pregunta 2: ¿Cuántas conexiones/clientes simultáneos soporta la librería WebServer? ¿Qué alternativas hay?

### Respuesta

### Límites de la librería `WebServer.h`

La librería estándar `WebServer.h` del ESP32 Arduino Core tiene las siguientes limitaciones:

| Recurso | Límite | Descripción |
|---|---|---|
| **Conexiones TCP (LwIP)** | ~16 | Límite del stack TCP/IP LwIP configurado por defecto |
| **Estaciones en SoftAP** | 10 | Máximo de dispositivos conectados al Access Point |
| **Procesamiento** | 1 | La librería es **síncrona** — procesa UN request a la vez |

#### Naturaleza Síncrona (Blocking)
El aspecto más limitante de `WebServer.h` es su naturaleza **síncrona**:
- Cada request se procesa secuencialmente en el `loop()` mediante `server.handleClient()`
- Si un handler tarda en responder (ej: escaneo WiFi), los demás clientes deben esperar
- No hay procesamiento paralelo de requests

#### Ejemplo del problema:
```
Cliente A → solicita /scan (tarda 3 seg) → ⏳ procesando...
Cliente B → solicita /status            → ⏳ esperando que A termine
Cliente C → solicita /                  → ⏳ esperando que A y B terminen
```

### Alternativas

#### 1. ESPAsyncWebServer (Recomendada)

```
Librería: ESPAsyncWebServer + AsyncTCP
Ventaja: Maneja múltiples requests simultáneamente sin bloqueo
Límite real: ~10-16 conexiones TCP concurrentes (limitado por LwIP)
```

```cpp
#include <ESPAsyncWebServer.h>
AsyncWebServer server(80);

void setup() {
  server.on("/status", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "application/json", "{\"status\":\"ok\"}");
  });
  server.begin();
  // No requiere handleClient() en loop()
}
```

**Ventajas:**
- No bloquea el `loop()` — basado en callbacks asíncronos
- Maneja múltiples requests en paralelo
- Soporta WebSockets nativamente
- Mejor rendimiento para archivos estáticos

**Desventajas:**
- Más compleja de depurar
- Mayor uso de memoria RAM
- Puede presentar inestabilidad con muchas conexiones simultáneas

#### 2. esp32_https_server

```
Librería: esp32_https_server
Ventaja: Soporte nativo HTTPS/TLS
Límite: Similar al WebServer (~16 TCP)
```

**Ideal para:** Aplicaciones que requieren comunicación cifrada (HTTPS) en la red local.

#### 3. aWOT (Arduino Web Of Things)

```
Librería: aWOT
Ventaja: Ligera, portable, API estilo Express.js
Límite: Similar al WebServer
```

**Ideal para:** Proyectos que requieren una API REST estructurada con middleware.

#### 4. ESP-IDF httpd (Nativo)

```
Framework: ESP-IDF (no Arduino)
Ventaja: Control total sobre LwIP y sockets
Límite: Configurable, hasta el máximo de RAM
```

**Ideal para:** Producción comercial donde se necesita máxima estabilidad y control.

### Tabla Comparativa

| Característica | WebServer | ESPAsyncWebServer | esp32_https_server | ESP-IDF httpd |
|---|---|---|---|---|
| **Tipo** | Síncrono | Asíncrono | Síncrono | Asíncrono |
| **HTTPS** | ❌ | ❌ | ✅ | ✅ |
| **WebSocket** | ❌ | ✅ | ✅ | ✅ |
| **Conexiones** | ~16 | ~16 | ~16 | Configurable |
| **Facilidad** | ⭐⭐⭐ | ⭐⭐ | ⭐⭐ | ⭐ |
| **Estabilidad** | ⭐⭐ | ⭐⭐ | ⭐⭐⭐ | ⭐⭐⭐ |
| **RAM** | Bajo | Medio | Medio | Bajo |
| **Framework** | Arduino | Arduino | Arduino | ESP-IDF |

### Recomendación

Para este proyecto de **aprovisionamiento WiFi**, la librería estándar `WebServer.h` es **adecuada** porque:
1. El portal cautivo típicamente tiene **1-2 clientes** simultáneos
2. Las operaciones son rápidas (excepto el escaneo, que es inevitable)
3. Simplicidad de implementación y depuración
4. No requiere librerías externas

Para proyectos con **mayor demanda de concurrencia** (dashboards IoT, APIs de sensores), se recomienda **ESPAsyncWebServer**.
