# Esquemático de Conexiones

## Diagrama de Conexiones del ESP32 DevKit V1

```
                    ESP32 DevKit V1
              ┌──────────────────────────┐
              │          USB-C           │
              │       ┌────────┐         │
              │       │  USB   │         │
              │       └────────┘         │
              │                          │
    3V3  ─────┤ 3V3              VIN ├───── 5V (opcional)
    GND  ─────┤ GND              GND ├───── GND
              │                          │
              │ GPIO 36 (VP)   GPIO 23 ├─────
              │ GPIO 39 (VN)   GPIO 22 ├─────
              │ GPIO 34        GPIO 1  ├───── TX
              │ GPIO 35        GPIO 3  ├───── RX
              │ GPIO 32        GPIO 21 ├─────
              │ GPIO 33        GPIO 19 ├─────
              │ GPIO 25        GPIO 18 ├─────
              │ GPIO 26        GPIO 5  ├─────
              │ GPIO 27        GPIO 17 ├─────
              │ GPIO 14        GPIO 16 ├─────
              │ GPIO 12        GPIO 4  ├─────
              │ GPIO 13        GPIO 15 ├─────
              │                          │
    LED  ◄────┤ GPIO 2    ★    GPIO 0  ├───── BTN BOOT
              │             (integrados)     │
              │                          │
              │       ┌────────┐         │
              │       │  EN    │         │
              │       └────────┘         │
              └──────────────────────────┘

    ★ Componentes integrados en la placa:

    GPIO 2  ──── LED Azul (integrado)
                 └─ Indicador de estado del sistema
                    • Parpadeo lento (500ms) = Modo AP
                    • Parpadeo rápido (150ms) = Conectando
                    • Encendido fijo = Conectado STA

    GPIO 0  ──── Botón BOOT (integrado, pull-up interno)
                 └─ Factory reset al mantener 5 segundos
                    • LOW = Presionado
                    • HIGH = No presionado
```

## Notas de Hardware

> **No se requieren componentes externos.** Todo el hardware necesario está integrado en la placa ESP32 DevKit V1.

### Componentes Integrados Utilizados

| Componente | GPIO | Función en el Proyecto |
|---|---|---|
| LED Azul | GPIO 2 | Indicador visual de estado del sistema |
| Botón BOOT | GPIO 0 | Factory reset (mantener 5 segundos) |
| USB | — | Alimentación + Serial Monitor (115200 baud) |
| Antena WiFi | — | Comunicación STA/AP (2.4 GHz, 802.11 b/g/n) |
| Flash NVS | — | Almacenamiento persistente de credenciales |

### Especificaciones Técnicas del ESP32

| Parámetro | Valor |
|---|---|
| Procesador | Xtensa LX6 dual-core @ 240 MHz |
| RAM | 520 KB SRAM |
| Flash | 4 MB (típico) |
| WiFi | 802.11 b/g/n, 2.4 GHz |
| Modos WiFi | STA, AP, STA+AP |
| Max AP Clients | 10 estaciones |
| Voltaje operación | 3.3V (alimentación USB 5V) |
| Consumo WiFi TX | ~240 mA |
| Consumo Deep Sleep | ~10 µA |

### Alimentación

```
Opción A: USB (recomendado para desarrollo)
  PC/Cargador USB ──── Cable USB ──── ESP32 DevKit

Opción B: VIN (para despliegue)
  Fuente 5V ──── VIN pin
  GND       ──── GND pin
```
