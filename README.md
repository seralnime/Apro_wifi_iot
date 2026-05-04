# 📡 ESP32 WiFi Provisioning System

Sistema de aprovisionamiento WiFi dinámico para ESP32 que permite configurar credenciales de red mediante un **portal cautivo** sin necesidad de reprogramar el dispositivo.

![Plataforma](https://img.shields.io/badge/Plataforma-ESP32-blue)
![Framework](https://img.shields.io/badge/Framework-Arduino-teal)
![Versión](https://img.shields.io/badge/Versión-1.0.0-green)
![Licencia](https://img.shields.io/badge/Licencia-MIT-yellow)

---

## 📋 Tabla de Contenidos

- [Descripción](#descripción)
- [Características](#características)
- [Requisitos](#requisitos)
- [Instalación](#instalación)
- [Uso](#uso)
- [Arquitectura](#arquitectura)
- [Endpoints API](#endpoints-api)
- [Diagrama de Conexiones](#diagrama-de-conexiones)
- [Documentación Adicional](#documentación-adicional)
- [Preguntas Teóricas](#preguntas-teóricas)

---

## 📝 Descripción

Este proyecto implementa un sistema completo de aprovisionamiento WiFi para el microcontrolador ESP32. Al encender por primera vez (o después de un reset), el dispositivo crea un punto de acceso WiFi con un portal cautivo donde el usuario puede seleccionar y configurar la red WiFi deseada.

Las credenciales se almacenan en **memoria no volátil (NVS)**, permitiendo que el dispositivo se reconecte automáticamente en futuros reinicios sin necesidad de reconfiguración.

---

## ✨ Características

| Característica | Descripción |
|---|---|
| **Portal Cautivo** | Interfaz web moderna y responsiva accesible desde cualquier dispositivo |
| **Escaneo de Redes** | Listado automático de redes WiFi disponibles con intensidad de señal |
| **Almacenamiento NVS** | Credenciales persistentes en Non-Volatile Storage del ESP32 |
| **Reconexión Automática** | Reintento automático con fallback a modo AP tras 5 intentos |
| **Reset de Fábrica** | Software (endpoint REST) y hardware (botón BOOT 5 segundos) |
| **LED Indicador** | Feedback visual del estado: parpadeo = AP, fijo = conectado |
| **API REST** | 6 endpoints para control programático del dispositivo |
| **DNS Cautivo** | Redirección automática al portal al conectarse al AP |

---

## 🔧 Requisitos

### Hardware
- **ESP32 DevKit V1** (o compatible)
- Cable USB Micro-B / Type-C (según placa)
- (Opcional) Botón externo conectado a GPIO0

### Software
- [Arduino IDE 2.x](https://www.arduino.cc/en/software) o [PlatformIO](https://platformio.org/)
- **ESP32 Board Package** instalado en Arduino IDE
  - URL del Board Manager: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
- No se requieren librerías externas (todas están incluidas en el core ESP32)

### Librerías Utilizadas (incluidas en ESP32 Core)
| Librería | Propósito |
|---|---|
| `WiFi.h` | Gestión de conexiones WiFi (STA + AP) |
| `WebServer.h` | Servidor HTTP síncrono |
| `DNSServer.h` | DNS para portal cautivo |
| `Preferences.h` | Almacenamiento en Non-Volatile Storage |

---

## 📥 Instalación

### 1. Configurar Arduino IDE

```
1. Abrir Arduino IDE
2. Ir a File → Preferences
3. En "Additional Board Manager URLs" agregar:
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
4. Ir a Tools → Board → Board Manager
5. Buscar "esp32" e instalar "ESP32 by Espressif Systems"
```

### 2. Cargar el Firmware

```
1. Abrir firmware/wifi_provisioning/wifi_provisioning.ino
2. Seleccionar placa: Tools → Board → ESP32 Dev Module
3. Seleccionar puerto COM correspondiente
4. Click en Upload (→)
```

### 3. Verificar en Monitor Serial

```
Abrir Tools → Serial Monitor (115200 baud)
Debería ver:
  ========================================
    ESP32 WiFi Provisioning System v1.0
  ========================================
  [BOOT] AP Name: ESP32-Setup-ABCD
  [NVS] No hay credenciales guardadas
  [AP] Access Point iniciado
  [AP] SSID: ESP32-Setup-ABCD
  [AP] IP: 192.168.4.1
```

---

## 🚀 Uso

### Primera Configuración

1. **Encender el ESP32** — El LED comenzará a parpadear (modo AP)
2. **Buscar la red** `ESP32-Setup-XXXX` en tu celular/PC
3. **Conectarse** a la red (sin contraseña)
4. **El portal** se abrirá automáticamente (o navegar a `http://192.168.4.1`)
5. **Escanear redes** disponibles con el botón "Escanear"
6. **Seleccionar** la red deseada o escribir el SSID
7. **Ingresar contraseña** y presionar "Conectar"
8. **Verificar** — El LED se enciende fijo al conectarse exitosamente

### Restablecer Configuración

**Opción A — Botón BOOT (Hardware):**
- Mantener presionado el botón BOOT por 5 segundos
- El LED parpadeará rápidamente y el dispositivo se reiniciará en modo AP

**Opción B — Endpoint REST (Software):**
```bash
curl -X POST http://<IP_DEL_ESP32>/reset
```

---

## 🏗️ Arquitectura

```
┌─────────────────────────────────────────────────┐
│                  ESP32 DevKit                    │
│                                                  │
│  ┌──────────┐  ┌───────────┐  ┌──────────────┐  │
│  │ WiFi     │  │ WebServer │  │ Preferences  │  │
│  │ STA / AP │◄─┤ (HTTP)    │  │ (NVS Flash)  │  │
│  └──────────┘  └─────┬─────┘  └──────┬───────┘  │
│       ▲              │               │           │
│       │         ┌────┴────┐    ┌─────┴─────┐    │
│       │         │ DNS     │    │ Credencial │    │
│       │         │ Server  │    │ Manager    │    │
│       │         └─────────┘    └───────────┘    │
│       │                                          │
│  ┌────┴───┐  ┌──────────┐  ┌──────────────┐    │
│  │ LED    │  │ Reset    │  │ State        │    │
│  │ GPIO 2 │  │ BTN GP0  │  │ Machine      │    │
│  └────────┘  └──────────┘  └──────────────┘    │
└─────────────────────────────────────────────────┘
```

Consulte la [documentación de diagramas](docs/diagrams/) para diagramas UML detallados.

---

## 🌐 Endpoints API

| Método | Endpoint | Descripción |
|--------|----------|-------------|
| `GET` | `/` | Portal web (HTML) |
| `GET` | `/scan` | Escanear redes WiFi |
| `POST` | `/connect` | Conectar a red WiFi |
| `GET` | `/status` | Estado del dispositivo |
| `POST` | `/reset` | Restablecer config. |
| `GET` | `/info` | Info del dispositivo |

📄 Documentación completa de endpoints: [docs/endpoints.md](docs/endpoints.md)

---

## ⚡ Diagrama de Conexiones

```
  ESP32 DevKit V1
  ┌─────────────────┐
  │                  │
  │  GPIO 2  ──────── LED Integrado (indicador de estado)
  │                  │
  │  GPIO 0  ──────── Botón BOOT (factory reset, 5 seg)
  │                  │
  │  USB     ──────── Alimentación + Serial Monitor
  │                  │
  └─────────────────┘

  Nota: No se requieren componentes externos.
  El LED y botón BOOT están integrados en la placa DevKit.
```

---

## 📚 Documentación Adicional

| Documento | Descripción |
|---|---|
| [Endpoints REST](docs/endpoints.md) | Documentación detallada de la API |
| [Preguntas Teóricas](docs/preguntas.md) | Respuestas a preguntas de evaluación |
| [Diagrama de Secuencia](docs/diagrams/sequence_diagram.md) | Flujo UML del sistema |
| [Diagrama de Estados](docs/diagrams/state_diagram.md) | Máquina de estados del firmware |
| [Arquitectura](docs/diagrams/architecture_diagram.md) | Arquitectura del sistema |
| [Esquemático](docs/diagrams/schematic.md) | Diagrama de conexiones detallado |

### Testing
| Recurso | Descripción |
|---|---|
| [Colección Postman](test/postman_collection.json) | Colección para probar endpoints |
| [Cliente Python](test/test_client.py) | Script interactivo de pruebas |

---

## 📄 Licencia

Este proyecto fue desarrollado como trabajo académico para el curso de **Internet de las Cosas** — 9° Semestre, 2026.
