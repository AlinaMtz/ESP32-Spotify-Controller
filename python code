"""Puente Spotify <-> ESP32 (Windows 10/11)
Detecta el puerto del ESP32 automaticamente y se reconecta solo.

Instalacion (una sola vez):
    py -3.12 -m pip install pyserial winsdk
"""
#ruta\al\archivo\spotify_bridge.py" 
#poner esto en el terminal para que funcione el script

import asyncio
import time
import unicodedata

import serial
from serial.tools import list_ports
from winsdk.windows.media.control import (
    GlobalSystemMediaTransportControlsSessionManager as MediaManager,
)

PUERTO = None        # None = detectar solo. Si quieres fijarlo: "COM5"
BAUDIOS = 115200
REENVIO_SEG = 5

CLAVES = ("cp210", "ch340", "ch910", "usb-serial", "usb serial",
          "silicon labs", "ftdi", "esp32")


def buscar_puerto():
    """Busca el ESP32 entre los puertos COM conectados."""
    puertos = list_ports.comports()
    for p in puertos:
        texto = f"{p.description} {p.manufacturer or ''}".lower()
        if any(c in texto for c in CLAVES):
            return p.device
    if len(puertos) == 1:
        return puertos[0].device
    return None


def limpiar(texto: str) -> str:
    texto = unicodedata.normalize("NFKD", texto or "")
    return texto.encode("ascii", "ignore").decode("ascii").replace("|", "-").strip()


async def obtener_sesion(manager):
    for s in manager.get_sessions():
        if "spotify" in s.source_app_user_model_id.lower():
            return s
    return manager.get_current_session()


async def info_cancion(sesion):
    if sesion is None:
        return "Spotify cerrado", ""
    props = await sesion.try_get_media_properties_async()
    return limpiar(props.title) or "Sin titulo", limpiar(props.artist)


async def ejecutar_comando(sesion, cmd):
    if sesion is None:
        return
    if cmd == "PLAY":
        await sesion.try_toggle_play_pause_async()
    elif cmd == "NEXT":
        await sesion.try_skip_next_async()
    elif cmd == "PREV":
        await sesion.try_skip_previous_async()


async def sesion_serial(ser, manager):
    ultimo = None
    ultimo_envio = 0.0
    buffer = ""

    while True:
        sesion = await obtener_sesion(manager)

        datos = ser.read(ser.in_waiting or 1).decode("ascii", "ignore")
        buffer += datos
        while "\n" in buffer:
            linea, buffer = buffer.split("\n", 1)
            cmd = linea.strip()
            if cmd in ("PLAY", "NEXT", "PREV"):
                print("Boton:", cmd)
                await ejecutar_comando(sesion, cmd)

        actual = await info_cancion(sesion)
        ahora = time.time()
        if actual != ultimo or ahora - ultimo_envio > REENVIO_SEG:
            ser.write(f"{actual[0]}|{actual[1]}\n".encode("ascii"))
            ultimo, ultimo_envio = actual, ahora
            print("LCD:", actual)

        await asyncio.sleep(0.15)


async def main():
    manager = await MediaManager.request_async()
    print("Buscando el ESP32... (Ctrl+C para salir)")

    while True:
        puerto = PUERTO or buscar_puerto()
        if not puerto:
            await asyncio.sleep(2)
            continue

        try:
            ser = serial.Serial(puerto, BAUDIOS, timeout=0)
        except serial.SerialException:
            await asyncio.sleep(2)
            continue

        print(f"Conectado a {puerto}")
        await asyncio.sleep(2)  # el ESP32 se reinicia al abrir el puerto
        try:
            await sesion_serial(ser, manager)
        except serial.SerialException:
            print("ESP32 desconectado. Reintentando...")
        finally:
            ser.close()
        await asyncio.sleep(2)


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        pass
