# Diagrama UML de Secuencia

## Flujo Principal: Arranque → Configuración → Conexión

```mermaid
sequenceDiagram
    participant U as Usuario
    participant ESP as ESP32
    participant NVS as NVS Storage
    participant AP as Modo AP
    participant DNS as DNS Server
    participant WS as Web Server
    participant WiFi as Red WiFi

    Note over ESP: Arranque del sistema

    ESP->>NVS: Leer credenciales guardadas
    
    alt Credenciales encontradas
        NVS-->>ESP: SSID + Password
        ESP->>WiFi: WiFi.begin(ssid, pass)
        
        alt Conexión exitosa
            WiFi-->>ESP: WL_CONNECTED
            ESP->>WS: Iniciar servidor HTTP
            Note over ESP: LED fijo ON
            Note over ESP: Estado: STA_CONNECTED
        else Conexión fallida (timeout 15s)
            WiFi-->>ESP: Timeout
            ESP->>AP: Iniciar modo AP
        end
    else Sin credenciales
        NVS-->>ESP: vacío
        ESP->>AP: Iniciar modo AP
    end

    Note over AP: SSID: ESP32-Setup-XXXX

    AP->>DNS: Iniciar DNS cautivo
    AP->>WS: Iniciar servidor HTTP
    Note over ESP: LED parpadeando
    Note over ESP: Estado: AP_MODE

    U->>AP: Conectar al AP WiFi
    AP-->>U: Conexión establecida
    U->>DNS: Consulta DNS (cualquier dominio)
    DNS-->>U: Redirigir a 192.168.4.1

    U->>WS: GET /
    WS-->>U: Portal HTML

    U->>WS: GET /scan
    ESP->>WiFi: WiFi.scanNetworks()
    WiFi-->>ESP: Lista de redes
    WS-->>U: JSON con redes

    U->>WS: POST /connect (ssid, password)
    ESP->>NVS: Guardar credenciales
    NVS-->>ESP: OK
    ESP->>WiFi: WiFi.begin(ssid, pass)
    
    alt Conexión exitosa
        WiFi-->>ESP: WL_CONNECTED
        WS-->>U: JSON success + IP
        Note over ESP: Apagar AP
        Note over ESP: LED fijo ON
        Note over ESP: Estado: STA_CONNECTED
    else Conexión fallida
        WiFi-->>ESP: Timeout
        WS-->>U: JSON error
        Note over ESP: Mantener AP activo
    end
```

## Flujo de Reset

```mermaid
sequenceDiagram
    participant U as Usuario
    participant ESP as ESP32
    participant NVS as NVS Storage
    participant BTN as Botón BOOT

    alt Reset por Software
        U->>ESP: POST /reset
        ESP->>NVS: Borrar credenciales
        NVS-->>ESP: OK
        ESP-->>U: JSON "Reiniciando..."
        Note over ESP: delay(3000)
        ESP->>ESP: ESP.restart()
        Note over ESP: Reinicia en modo AP
    else Reset por Hardware
        U->>BTN: Mantener presionado 5 seg
        BTN-->>ESP: GPIO0 = LOW (5 seg)
        Note over ESP: LED parpadeo rápido
        ESP->>NVS: Borrar credenciales
        ESP->>ESP: ESP.restart()
        Note over ESP: Reinicia en modo AP
    end
```

## Flujo de Reconexión Automática

```mermaid
sequenceDiagram
    participant ESP as ESP32
    participant WiFi as Red WiFi
    participant NVS as NVS Storage
    participant AP as Modo AP

    Note over ESP: Estado: STA_CONNECTED

    WiFi--xESP: Conexión perdida
    Note over ESP: Estado: STA_CONNECTING

    loop Cada 30 segundos (máx 5 intentos)
        ESP->>NVS: Leer credenciales
        NVS-->>ESP: SSID + Password
        ESP->>WiFi: WiFi.begin(ssid, pass)
        
        alt Reconexión exitosa
            WiFi-->>ESP: WL_CONNECTED
            Note over ESP: Estado: STA_CONNECTED
            Note over ESP: Contador = 0
        else Fallo
            WiFi-->>ESP: Timeout
            Note over ESP: Incrementar contador
        end
    end

    Note over ESP: 5 intentos fallidos
    ESP->>AP: Iniciar modo AP
    Note over ESP: Estado: AP_MODE
```
