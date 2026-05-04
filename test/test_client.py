#!/usr/bin/env python3
"""
============================================================
ESP32 WiFi Provisioning — Cliente de Prueba
============================================================
Cliente interactivo en Python para probar los endpoints REST
del sistema de aprovisionamiento WiFi del ESP32.

Requisitos:
    pip install requests

Uso:
    python test_client.py                    # IP por defecto: 192.168.4.1
    python test_client.py 192.168.1.105      # IP personalizada

Autor: Sergio
Fecha: 2026-05-04
============================================================
"""

import sys
import json
import time

try:
    import requests
except ImportError:
    print("Error: Se requiere la librería 'requests'.")
    print("Instálela con: pip install requests")
    sys.exit(1)

# ============================================================
# Configuración
# ============================================================

DEFAULT_IP = "192.168.4.1"
TIMEOUT = 20  # Timeout para requests HTTP (segundos)

# Colores ANSI para la terminal
class Colors:
    HEADER = '\033[95m'
    BLUE = '\033[94m'
    CYAN = '\033[96m'
    GREEN = '\033[92m'
    WARNING = '\033[93m'
    FAIL = '\033[91m'
    END = '\033[0m'
    BOLD = '\033[1m'


def print_header():
    """Imprime el encabezado del programa."""
    print(f"\n{Colors.HEADER}{'='*55}")
    print(f"  📡 ESP32 WiFi Provisioning — Cliente de Prueba")
    print(f"{'='*55}{Colors.END}\n")


def print_response(resp):
    """Imprime una respuesta HTTP formateada."""
    print(f"\n  {Colors.CYAN}HTTP {resp.status_code}{Colors.END}")
    print(f"  {Colors.BLUE}Content-Type:{Colors.END} {resp.headers.get('Content-Type', 'N/A')}")
    try:
        data = resp.json()
        print(f"  {Colors.GREEN}Respuesta JSON:{Colors.END}")
        print(f"  {json.dumps(data, indent=4, ensure_ascii=False)}")
        return data
    except ValueError:
        # No es JSON (probablemente HTML)
        content = resp.text[:200]
        print(f"  {Colors.WARNING}Respuesta (primeros 200 chars):{Colors.END}")
        print(f"  {content}...")
        return None


def make_request(method, url, **kwargs):
    """Realiza una request HTTP con manejo de errores."""
    try:
        print(f"\n  {Colors.BOLD}→ {method} {url}{Colors.END}")
        resp = requests.request(method, url, timeout=TIMEOUT, **kwargs)
        return print_response(resp)
    except requests.exceptions.ConnectTimeout:
        print(f"\n  {Colors.FAIL}✗ Timeout: No se pudo conectar al ESP32.{Colors.END}")
        print(f"  Verifique que está conectado a la red del ESP32.")
        return None
    except requests.exceptions.ConnectionError:
        print(f"\n  {Colors.FAIL}✗ Error de conexión: No se puede alcanzar el ESP32.{Colors.END}")
        print(f"  Verifique la IP y que el dispositivo está encendido.")
        return None
    except Exception as e:
        print(f"\n  {Colors.FAIL}✗ Error inesperado: {e}{Colors.END}")
        return None


# ============================================================
# Funciones de cada endpoint
# ============================================================

def get_portal(base_url):
    """GET / — Obtiene el portal web HTML."""
    print(f"\n{Colors.HEADER}── Portal Web ──{Colors.END}")
    make_request("GET", f"{base_url}/")


def scan_networks(base_url):
    """GET /scan — Escanea redes WiFi disponibles."""
    print(f"\n{Colors.HEADER}── Escanear Redes WiFi ──{Colors.END}")
    print(f"  {Colors.WARNING}⏳ Escaneando (puede tardar unos segundos)...{Colors.END}")
    data = make_request("GET", f"{base_url}/scan")
    if data and "networks" in data:
        nets = data["networks"]
        print(f"\n  {Colors.GREEN}✓ Se encontraron {len(nets)} redes:{Colors.END}")
        print(f"  {'#':<4} {'SSID':<30} {'RSSI':<8} {'Canal':<8} {'Segura'}")
        print(f"  {'─'*70}")
        for i, net in enumerate(nets, 1):
            lock = "🔒" if net.get("secure") else "🔓"
            print(f"  {i:<4} {net['ssid']:<30} {net['rssi']:<8} {net.get('channel','?'):<8} {lock}")


def connect_wifi(base_url):
    """POST /connect — Conecta a una red WiFi."""
    print(f"\n{Colors.HEADER}── Conectar a Red WiFi ──{Colors.END}")
    ssid = input(f"  SSID: ").strip()
    if not ssid:
        print(f"  {Colors.FAIL}✗ SSID es requerido.{Colors.END}")
        return
    password = input(f"  Contraseña (Enter para vacío): ").strip()

    print(f"\n  {Colors.WARNING}⏳ Conectando a '{ssid}'...{Colors.END}")
    data = make_request("POST", f"{base_url}/connect",
                        data={"ssid": ssid, "password": password},
                        headers={"Content-Type": "application/x-www-form-urlencoded"})
    if data:
        if data.get("success"):
            print(f"\n  {Colors.GREEN}✓ ¡Conectado exitosamente!{Colors.END}")
            print(f"  {Colors.GREEN}  Nueva IP: {data.get('ip')}{Colors.END}")
            print(f"  {Colors.WARNING}  Nota: La IP del ESP32 ha cambiado.{Colors.END}")
        else:
            print(f"\n  {Colors.FAIL}✗ {data.get('message', 'Error desconocido')}{Colors.END}")


def get_status(base_url):
    """GET /status — Obtiene el estado del dispositivo."""
    print(f"\n{Colors.HEADER}── Estado del Dispositivo ──{Colors.END}")
    data = make_request("GET", f"{base_url}/status")
    if data:
        states = {
            "0": "BOOT", "1": "CHECK_NVS", "2": "STA_CONNECTING",
            "3": "STA_CONNECTED", "4": "AP_MODE", "5": "CONFIGURING"
        }
        print(f"\n  {'Conectado:':<18} {'✅ Sí' if data.get('connected') else '❌ No'}")
        print(f"  {'SSID:':<18} {data.get('ssid', 'N/A')}")
        print(f"  {'IP:':<18} {data.get('ip', 'N/A')}")
        print(f"  {'RSSI:':<18} {data.get('rssi', 'N/A')} dBm")
        print(f"  {'MAC:':<18} {data.get('mac', 'N/A')}")
        print(f"  {'Modo AP:':<18} {'Sí' if data.get('apMode') else 'No'}")
        print(f"  {'Estado:':<18} {states.get(str(data.get('state','')), data.get('state','?'))}")
        print(f"  {'Uptime:':<18} {data.get('uptime', 0)} segundos")


def get_info(base_url):
    """GET /info — Información del dispositivo."""
    print(f"\n{Colors.HEADER}── Información del Dispositivo ──{Colors.END}")
    data = make_request("GET", f"{base_url}/info")
    if data:
        print(f"\n  {'Dispositivo:':<18} {data.get('device', 'N/A')}")
        print(f"  {'Firmware:':<18} {data.get('firmware', 'N/A')}")
        print(f"  {'MAC:':<18} {data.get('mac', 'N/A')}")
        heap = data.get('freeHeap', 0)
        print(f"  {'Heap libre:':<18} {heap:,} bytes ({heap/1024:.1f} KB)")
        print(f"  {'Chip:':<18} {data.get('chipModel', 'N/A')}")
        flash = data.get('flashSize', 0)
        print(f"  {'Flash:':<18} {flash:,} bytes ({flash/1024/1024:.1f} MB)")
        print(f"  {'AP SSID:':<18} {data.get('apSSID', 'N/A')}")


def reset_device(base_url):
    """POST /reset — Restablecer configuración."""
    print(f"\n{Colors.HEADER}── Restablecer Configuración ──{Colors.END}")
    confirm = input(f"  {Colors.WARNING}⚠️  ¿Seguro? El ESP32 se reiniciará (s/n): {Colors.END}").strip().lower()
    if confirm != 's':
        print(f"  Operación cancelada.")
        return
    data = make_request("POST", f"{base_url}/reset")
    if data and data.get("success"):
        print(f"\n  {Colors.GREEN}✓ Configuración restablecida.{Colors.END}")
        print(f"  {Colors.WARNING}  El ESP32 reiniciará en ~3 segundos.{Colors.END}")
        print(f"  {Colors.WARNING}  Busque la red ESP32-Setup-XXXX para reconfigurar.{Colors.END}")


def run_all_tests(base_url):
    """Ejecuta todas las pruebas automáticamente."""
    print(f"\n{Colors.HEADER}══ Ejecutando Todas las Pruebas ══{Colors.END}")
    tests = [
        ("GET /status", lambda: make_request("GET", f"{base_url}/status")),
        ("GET /info", lambda: make_request("GET", f"{base_url}/info")),
        ("GET /scan", lambda: make_request("GET", f"{base_url}/scan")),
        ("GET /", lambda: make_request("GET", f"{base_url}/")),
    ]
    passed = 0
    for name, test_fn in tests:
        print(f"\n  {Colors.BOLD}Probando: {name}{Colors.END}")
        result = test_fn()
        if result is not None:
            passed += 1
            print(f"  {Colors.GREEN}✓ PASS{Colors.END}")
        else:
            print(f"  {Colors.FAIL}✗ FAIL{Colors.END}")
        time.sleep(0.5)

    print(f"\n  {Colors.HEADER}Resultado: {passed}/{len(tests)} pruebas exitosas{Colors.END}")


# ============================================================
# Menú principal
# ============================================================

def main():
    """Función principal con menú interactivo."""
    # Determinar IP del ESP32
    ip = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_IP
    base_url = f"http://{ip}"

    print_header()
    print(f"  {Colors.CYAN}ESP32 URL:{Colors.END} {base_url}")
    print(f"  {Colors.CYAN}Timeout:{Colors.END} {TIMEOUT}s\n")

    menu_options = {
        "1": ("Escanear redes WiFi", scan_networks),
        "2": ("Conectar a red WiFi", connect_wifi),
        "3": ("Ver estado del dispositivo", get_status),
        "4": ("Información del dispositivo", get_info),
        "5": ("Ver portal web (HTML)", get_portal),
        "6": ("Restablecer configuración", reset_device),
        "7": ("Ejecutar todas las pruebas", run_all_tests),
        "0": ("Salir", None),
    }

    while True:
        print(f"\n{Colors.HEADER}── Menú Principal ──{Colors.END}")
        for key, (label, _) in menu_options.items():
            print(f"  {Colors.BOLD}{key}.{Colors.END} {label}")

        choice = input(f"\n  Seleccione una opción: ").strip()

        if choice == "0":
            print(f"\n  {Colors.CYAN}¡Hasta luego! 👋{Colors.END}\n")
            break
        elif choice in menu_options:
            _, func = menu_options[choice]
            if func:
                func(base_url)
        else:
            print(f"  {Colors.FAIL}Opción no válida.{Colors.END}")


if __name__ == "__main__":
    main()
