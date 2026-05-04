# 📡 Documentación de Endpoints REST

## Información General

| Propiedad | Valor |
|---|---|
| **Base URL (Modo AP)** | `http://192.168.4.1` |
| **Base URL (Modo STA)** | `http://<IP_asignada>` |
| **Puerto** | `80` |
| **Content-Type respuestas** | `application/json` (excepto `/`) |
| **CORS** | Habilitado |

---

## GET `/`

**Descripción:** Sirve la página HTML del portal cautivo con el formulario de configuración WiFi.

| Campo | Valor |
|---|---|
| URL | `http://192.168.4.1/` |
| Método | `GET` |
| Headers | Ninguno requerido |
| Query Params | Ninguno |
| Body | N/A |

**Respuesta exitosa (200):**
```
Content-Type: text/html
Body: Página HTML del portal cautivo
```

---

## GET `/scan`

**Descripción:** Escanea las redes WiFi disponibles en el entorno y retorna una lista con información de cada red.

| Campo | Valor |
|---|---|
| URL | `http://192.168.4.1/scan` |
| Método | `GET` |
| Headers | Ninguno requerido |
| Query Params | Ninguno |
| Body | N/A |

**Respuesta exitosa (200):**
```json
{
  "success": true,
  "networks": [
    {
      "ssid": "MiRedCasa",
      "rssi": -45,
      "secure": true,
      "channel": 6
    },
    {
      "ssid": "Vecino_WiFi",
      "rssi": -72,
      "secure": true,
      "channel": 11
    },
    {
      "ssid": "Red_Abierta",
      "rssi": -80,
      "secure": false,
      "channel": 1
    }
  ]
}
```

| Campo | Tipo | Descripción |
|---|---|---|
| `success` | boolean | Siempre `true` si la operación se completó |
| `networks` | array | Lista de redes encontradas |
| `networks[].ssid` | string | Nombre de la red |
| `networks[].rssi` | integer | Intensidad de señal en dBm |
| `networks[].secure` | boolean | `true` si la red tiene contraseña |
| `networks[].channel` | integer | Canal WiFi de la red |

> **Nota:** El escaneo puede tardar 2-5 segundos. Durante el escaneo en modo AP, se usa temporalmente `WIFI_AP_STA`.

---

## POST `/connect`

**Descripción:** Guarda las credenciales WiFi en NVS e intenta conectarse a la red especificada.

| Campo | Valor |
|---|---|
| URL | `http://192.168.4.1/connect` |
| Método | `POST` |
| Headers | `Content-Type: application/x-www-form-urlencoded` |
| Query Params | Ninguno |

**Body (form-urlencoded):**
```
ssid=MiRedCasa&password=MiPassword123
```

| Parámetro | Tipo | Requerido | Descripción |
|---|---|---|---|
| `ssid` | string | ✅ Sí | Nombre de la red WiFi |
| `password` | string | ❌ No | Contraseña (vacío para redes abiertas) |

**Respuesta exitosa (200):**
```json
{
  "success": true,
  "ip": "192.168.1.105",
  "message": "Conectado exitosamente a MiRedCasa"
}
```

**Respuesta error — SSID vacío (400):**
```json
{
  "success": false,
  "message": "SSID es requerido"
}
```

**Respuesta error — conexión fallida (200):**
```json
{
  "success": false,
  "message": "No se pudo conectar a MiRedCasa. Verifique las credenciales."
}
```

---

## GET `/status`

**Descripción:** Retorna el estado actual del dispositivo, incluyendo información de conexión y operación.

| Campo | Valor |
|---|---|
| URL | `http://192.168.4.1/status` |
| Método | `GET` |
| Headers | Ninguno requerido |
| Query Params | Ninguno |
| Body | N/A |

**Respuesta (200):**
```json
{
  "connected": true,
  "ssid": "MiRedCasa",
  "ip": "192.168.1.105",
  "rssi": -42,
  "mac": "AA:BB:CC:DD:EE:FF",
  "apMode": false,
  "state": "4",
  "uptime": 3847
}
```

| Campo | Tipo | Descripción |
|---|---|---|
| `connected` | boolean | `true` si está conectado a una red WiFi |
| `ssid` | string | SSID de la red conectada o del AP |
| `ip` | string | Dirección IP actual |
| `rssi` | integer | Intensidad de señal (0 si está en modo AP) |
| `mac` | string | Dirección MAC del dispositivo |
| `apMode` | boolean | `true` si el modo AP está activo |
| `state` | string | Estado interno del sistema (0-5) |
| `uptime` | integer | Tiempo activo en segundos |

**Estados del sistema:**
| Código | Estado | Descripción |
|---|---|---|
| 0 | `STATE_BOOT` | Arranque inicial |
| 1 | `STATE_CHECK_NVS` | Verificando credenciales |
| 2 | `STATE_STA_CONNECTING` | Conectando a red |
| 3 | `STATE_STA_CONNECTED` | Conectado en modo STA |
| 4 | `STATE_AP_MODE` | Modo AP activo |
| 5 | `STATE_CONFIGURING` | Usuario configurando |

---

## POST `/reset`

**Descripción:** Borra las credenciales WiFi almacenadas en NVS y reinicia el ESP32 en modo AP.

| Campo | Valor |
|---|---|
| URL | `http://<IP_DEL_ESP32>/reset` |
| Método | `POST` |
| Headers | Ninguno requerido |
| Query Params | Ninguno |
| Body | N/A |

**Respuesta (200):**
```json
{
  "success": true,
  "message": "Configuracion restablecida. Reiniciando en 3 segundos..."
}
```

> **⚠️ Importante:** Después de esta llamada, el ESP32 se reiniciará en ~3 segundos. La conexión se perderá y el dispositivo iniciará en modo AP.

---

## GET `/info`

**Descripción:** Retorna información técnica del dispositivo ESP32.

| Campo | Valor |
|---|---|
| URL | `http://<IP_DEL_ESP32>/info` |
| Método | `GET` |
| Headers | Ninguno requerido |
| Query Params | Ninguno |
| Body | N/A |

**Respuesta (200):**
```json
{
  "device": "ESP32",
  "firmware": "1.0.0",
  "mac": "AA:BB:CC:DD:EE:FF",
  "freeHeap": 245760,
  "chipModel": "ESP32-D0WDQ6",
  "flashSize": 4194304,
  "apSSID": "ESP32-Setup-EEFF"
}
```

| Campo | Tipo | Descripción |
|---|---|---|
| `device` | string | Tipo de dispositivo |
| `firmware` | string | Versión del firmware |
| `mac` | string | Dirección MAC |
| `freeHeap` | integer | Memoria RAM libre (bytes) |
| `chipModel` | string | Modelo del chip ESP32 |
| `flashSize` | integer | Tamaño de flash (bytes) |
| `apSSID` | string | Nombre del AP generado |

---

## Manejo de Errores

### Ruta no encontrada (modo STA)
```json
{
  "error": "Endpoint no encontrado"
}
```
**HTTP Status:** `404`

### Ruta no encontrada (modo AP)
**HTTP Status:** `302` — Redirección a `http://192.168.4.1/`

---

## Ejemplos con cURL

```bash
# Escanear redes
curl http://192.168.4.1/scan

# Conectar a una red
curl -X POST http://192.168.4.1/connect \
  -d "ssid=MiRed&password=MiPassword123"

# Ver estado
curl http://192.168.4.1/status

# Ver información del dispositivo
curl http://192.168.4.1/info

# Restablecer configuración
curl -X POST http://192.168.4.1/reset
```
