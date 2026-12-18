# Micros, sensores y actuadores

Colección de microcontroladores, sensores y actuadores con sus programas y su documentación. Cada dispositivo tiene su propia carpeta con un README que explica cómo funciona, cómo ponerlo en marcha y cómo está hecho el programa.

## Dispositivos

| Dispositivo | Qué hace | Estado |
| --- | --- | --- |
| [AtomS3 Lite](atoms3-lite/) | Nodo MQTT: publica el botón y un latido, y cambia el color de su LED según órdenes remotas | Documentado |
| Atom Voice | — | En preparación |

## Cómo está organizado

```text
micros-sensores-actuadores/
├── README.md                     este archivo
└── atoms3-lite/
    ├── README.md                 documentación del dispositivo
    └── atoms3-lite-mqtt/
        └── atoms3-lite-mqtt.ino  programa (Arduino IDE)
```

- Cada dispositivo vive en su carpeta, con un `README.md` y una carpeta por programa.
- En Arduino IDE, la carpeta de un programa debe llamarse igual que su archivo `.ino`.

## Convenciones

- **Tópicos MQTT:** `ME/taller/<nombre>/<función>`, con un `<nombre>` único por dispositivo para que los datos no se mezclen.
- **Credenciales:** los programas llevan textos de ejemplo (`Escribe_Nombre_SSID`, `Escribe_Password`, `Escribe_Tu_IP`...). Escribe tus datos solo en tu copia local y no subas nunca tu contraseña de Wi-Fi.
- **Infraestructura de referencia:** un servidor con broker Mosquitto (puerto 1883) y Node-RED como cliente, y una red Wi-Fi de 2,4 GHz.
