# Diagrama de Estados del Sistema

## Máquina de Estados del Firmware

```mermaid
stateDiagram-v2
    [*] --> BOOT: Power ON

    BOOT --> CHECK_NVS: Inicialización completa

    CHECK_NVS --> STA_CONNECTING: Credenciales encontradas
    CHECK_NVS --> AP_MODE: Sin credenciales

    STA_CONNECTING --> STA_CONNECTED: Conexión exitosa
    STA_CONNECTING --> AP_MODE: Timeout / Max reintentos

    STA_CONNECTED --> STA_CONNECTING: Conexión perdida
    STA_CONNECTED --> AP_MODE: POST /reset
    STA_CONNECTED --> BOOT: Factory reset (botón 5s)

    AP_MODE --> CONFIGURING: Usuario envía credenciales
    AP_MODE --> BOOT: Factory reset (botón 5s)

    CONFIGURING --> STA_CONNECTED: Conexión exitosa
    CONFIGURING --> AP_MODE: Conexión fallida

    note right of BOOT
        LED: Apagado
        Inicializa Serial, GPIO, NVS
    end note

    note right of AP_MODE
        LED: Parpadeo lento (500ms)
        SSID: ESP32-Setup-XXXX
        DNS cautivo activo
        Portal web activo
    end note

    note right of STA_CONNECTING
        LED: Parpadeo rápido (150ms)
        Timeout: 15 segundos
        Reconexión: cada 30s, máx 5
    end note

    note right of STA_CONNECTED
        LED: Encendido fijo
        Servidor web activo
        Monitorea conexión
    end note

    note right of CONFIGURING
        LED: Parpadeo lento
        Guardando en NVS
        Intentando conexión
    end note
```

## Descripción de Estados

| Estado | ID | LED | Descripción |
|---|---|---|---|
| `BOOT` | 0 | Apagado | Inicialización del hardware y librerías |
| `CHECK_NVS` | 1 | Apagado | Lectura de credenciales de NVS |
| `STA_CONNECTING` | 2 | Parpadeo rápido | Intentando conexión a red guardada |
| `STA_CONNECTED` | 3 | Fijo ON | Conectado exitosamente en modo estación |
| `AP_MODE` | 4 | Parpadeo lento | Modo Access Point con portal cautivo |
| `CONFIGURING` | 5 | Parpadeo lento | Usuario configurando vía portal web |

## Transiciones

| Origen | Destino | Trigger |
|---|---|---|
| BOOT | CHECK_NVS | Setup completado |
| CHECK_NVS | STA_CONNECTING | Credenciales en NVS |
| CHECK_NVS | AP_MODE | NVS vacío |
| STA_CONNECTING | STA_CONNECTED | `WiFi.status() == WL_CONNECTED` |
| STA_CONNECTING | AP_MODE | Timeout o 5 reintentos |
| STA_CONNECTED | STA_CONNECTING | `WiFi.status() != WL_CONNECTED` |
| STA_CONNECTED | AP_MODE | `POST /reset` |
| AP_MODE | CONFIGURING | `POST /connect` recibido |
| CONFIGURING | STA_CONNECTED | Conexión WiFi exitosa |
| CONFIGURING | AP_MODE | Conexión WiFi fallida |
| Cualquiera | BOOT | Botón BOOT 5 segundos |
