# Diagrama de Arquitectura del Sistema

## Arquitectura General

```mermaid
graph TB
    subgraph "Dispositivo ESP32"
        subgraph "Capa de Aplicación"
            WS["WebServer<br/>(HTTP Port 80)"]
            DNS["DNSServer<br/>(Port 53)"]
            SM["State Machine<br/>(Máquina de Estados)"]
        end

        subgraph "Capa de Servicios"
            CM["Credential Manager<br/>(Gestión de credenciales)"]
            NS["Network Scanner<br/>(Escaneo WiFi)"]
            RC["Reconnect Controller<br/>(Reconexión automática)"]
            LS["LED Status<br/>(Indicador visual)"]
        end

        subgraph "Capa de Hardware Abstraction"
            WIFI["WiFi Driver<br/>(STA + AP)"]
            NVS["NVS / Preferences<br/>(Flash Storage)"]
            GPIO["GPIO Controller<br/>(LED + Botón)"]
        end
    end

    subgraph "Clientes Externos"
        PHONE["Smartphone / PC<br/>(Navegador Web)"]
        POSTMAN["Postman / cURL<br/>(Testing API)"]
        PYTHON["Cliente Python<br/>(Automatización)"]
    end

    subgraph "Red WiFi"
        ROUTER["Router / AP<br/>(Red destino)"]
    end

    PHONE -->|"HTTP/DNS"| WS
    POSTMAN -->|"HTTP REST"| WS
    PYTHON -->|"HTTP REST"| WS

    WS --> SM
    DNS --> SM
    SM --> CM
    SM --> NS
    SM --> RC
    SM --> LS

    CM --> NVS
    NS --> WIFI
    RC --> WIFI
    LS --> GPIO
    
    WIFI -->|"STA Mode"| ROUTER
    WIFI -->|"AP Mode"| PHONE

    style WS fill:#7c3aed,color:#fff
    style DNS fill:#7c3aed,color:#fff
    style SM fill:#6366f1,color:#fff
    style CM fill:#2563eb,color:#fff
    style NS fill:#2563eb,color:#fff
    style RC fill:#2563eb,color:#fff
    style LS fill:#2563eb,color:#fff
    style WIFI fill:#059669,color:#fff
    style NVS fill:#059669,color:#fff
    style GPIO fill:#059669,color:#fff
```

## Flujo de Datos

```mermaid
graph LR
    subgraph "Entrada"
        A["Portal Web<br/>(SSID + Pass)"]
        B["Botón BOOT<br/>(GPIO 0)"]
        C["API REST<br/>(HTTP POST)"]
    end

    subgraph "Procesamiento"
        D["Validación"]
        E["State Machine"]
        F["WiFi Manager"]
    end

    subgraph "Almacenamiento"
        G["NVS Flash<br/>(Preferences)"]
    end

    subgraph "Salida"
        H["Respuesta JSON"]
        I["LED Status"]
        J["Serial Monitor"]
        K["Conexión WiFi"]
    end

    A --> D
    B --> E
    C --> D
    D --> E
    E --> F
    E --> G
    F --> G
    F --> K
    E --> H
    E --> I
    E --> J
```

## Componentes del Sistema

| Componente | Archivo | Responsabilidad |
|---|---|---|
| **WebServer** | `wifi_provisioning.ino` | Servidor HTTP, manejo de endpoints REST |
| **DNSServer** | `wifi_provisioning.ino` | Portal cautivo, redirección DNS |
| **State Machine** | `wifi_provisioning.ino` | Control de flujo del sistema |
| **Credential Manager** | `wifi_provisioning.ino` | CRUD de credenciales en NVS |
| **HTML Portal** | `html_content.h` | Interfaz web del portal cautivo |
| **Postman Collection** | `postman_collection.json` | Testing de endpoints |
| **Python Client** | `test_client.py` | Cliente de pruebas automatizado |
