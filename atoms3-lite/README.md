# AtomS3 Lite + MQTT

## Visión general

Este firmware convierte un AtomS3 Lite de M5Stack en un nodo IoT: se conecta por Wi-Fi a un broker MQTT, detecta las pulsaciones del botón frontal y cambia el color de su LED según las órdenes que recibe.

Hace dos cosas: **interacción física** (el botón, con interrupciones por hardware, y el LED RGB) y **comunicación MQTT** (enviar datos y recibir órdenes de un servidor central a través de un broker MQTT; en este montaje, Mosquitto, con Node-RED como cliente).

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 18, "rankSpacing": 45}}}%%
flowchart LR
  subgraph SRV["Servidor"]
    direction TB
    BRK["<b>Broker MQTT</b><br/>Mosquitto, puerto 1883<br/>reparte los mensajes"]
    NR["<b>Node-RED</b><br/>cliente: publica y se suscribe"]
    GRA["<b>Grafana</b><br/>visualizador de datos (futuro)"]
    BRK <-->|MQTT| NR
    NR ~~~ GRA
  end
  ROUTER["<b>Router Wi-Fi</b><br/>2,4 GHz"]
  subgraph PLACA["AtomS3 Lite (ESP32-S3)"]
    direction TB
    CON["<b>Conexión Wi-Fi y MQTT</b><br/>se reconecta sola si se cae"]
    BTN["<b>Botón (GPIO 41)</b><br/>publicador: envía PRESIONADO o SOLTADO"]
    LAT["<b>Latido</b><br/>publicador: envía un contador cada 10 s"]
    LED["<b>LED RGB (GPIO 35)</b><br/>suscriptor: recibe órdenes de color"]
    OTRAS["<b>Otras funciones posibles</b><br/>sensores o actuadores (publicar o recibir)"]
    CON ~~~ BTN ~~~ LAT ~~~ LED ~~~ OTRAS
  end
  SRV <-->|red local| ROUTER
  ROUTER <-->|Wi-Fi| PLACA
  classDef comp fill:#ffeee8,stroke:#f26a3d,color:#222
  classDef func fill:#e6f4ec,stroke:#1aa66a,color:#222
  classDef futuroComp fill:#ffffff,stroke:#f26a3d,stroke-dasharray:5 4,color:#222
  classDef futuroFunc fill:#ffffff,stroke:#1aa66a,stroke-dasharray:5 4,color:#222
  class BRK,NR,ROUTER comp
  class GRA futuroComp
  class CON,BTN,LAT,LED func
  class OTRAS futuroFunc
  style SRV fill:#fff7f3,stroke:#f26a3d,color:#222
  style PLACA fill:#fff7f3,stroke:#f26a3d,color:#222
```

En el dibujo, los componentes físicos y de red van en naranja, las funciones del firmware (dentro de la placa) en verde y las posibles ampliaciones con línea discontinua. Quien publica envía mensajes a un tópico y quien se suscribe recibe los de los tópicos que elige; el broker los reparte. La placa publica el botón y el latido y se suscribe a las órdenes de color; Node-RED actúa como cliente al otro lado y más adelante podría añadirse Grafana para visualizar los datos.

## Funcionamiento del dispositivo

Una vez encendido, el AtomS3 Lite se conecta solo a la red Wi-Fi y al broker MQTT, y el color de su LED indica en todo momento cómo va la conexión. Si se cae el Wi-Fi o el broker, el dispositivo vuelve a conectar solo.

### Qué indica el LED

| LED | Significado | Qué hacer |
| --- | --- | --- |
| Rojo parpadeando | Sin Wi-Fi | Revisa nombre y contraseña de la red. Debe ser de 2,4 GHz. |
| Azul parpadeando | Wi-Fi conectado, pero sin conexión con el broker MQTT | Revisa la IP del broker, que esté encendido y que use el puerto 1883. Reintenta sin parar; cada ciclo dura unos 15 segundos. |
| Un solo parpadeo verde | Conectado a Wi-Fi y a MQTT | Nada: el dispositivo ya funciona. |
| Apagado o color fijo | Funcionamiento normal | El color fijo lo decide la última orden recibida por MQTT. |

Parpadeando significa problema; fijo significa que se ha recibido una orden de color.

### Qué hace una vez conectado

- **Botón frontal:** cada vez que lo pulsas o lo sueltas, publica `PRESIONADO` o `SOLTADO` al instante.
- **Latido:** cada 10 segundos publica un mensaje con un contador (de 0 a 1000), para comprobar que sigue activo.
- **LED:** escucha órdenes y cambia de color según el valor recibido.

| Tópico | Sentido | Contenido |
| --- | --- | --- |
| `ME/taller/NOMBREsENSORoUsUARIO/estado_boton` | Publica | `PRESIONADO` o `SOLTADO` |
| `ME/taller/NOMBREsENSORoUsUARIO/estado_contador` | Publica | Texto con el nombre del cliente y el número del latido |
| `ME/taller/NOMBREsENSORoUsUARIO/color_led` | Escucha | Un número de la tabla de colores |

### Colores del LED

Publica uno de estos valores en el tópico `color_led`:

| Valor | Color | Valor | Color |
| --- | --- | --- | --- |
| -1 | Rojo | 6 | Cian |
| 0 | Apagado | 7 | Magenta |
| 1 | Verde | 8 | Rosa |
| 2 | Naranja | 9 | Morado |
| 3 | Azul | 10 | Marrón |
| 4 | Blanco | 11 | Turquesa |
| 5 | Amarillo |  |  |

Cualquier otro valor se ignora y se avisa por el Monitor Serie. Ejemplo desde un equipo con Mosquitto:

```bash
mosquitto_pub -h IP_DEL_BROKER -t ME/taller/NOMBREsENSORoUsUARIO/color_led -m 1
```

## Puesta en marcha

Para ponerlo en marcha hay que preparar el entorno una sola vez, escribir en el código los datos de tu Wi-Fi y de tu broker, y cargar el programa en la placa. El programa está en [`atoms3-lite-mqtt/atoms3-lite-mqtt.ino`](atoms3-lite-mqtt/atoms3-lite-mqtt.ino).

### Qué necesitas

- Un **AtomS3 Lite** (ESP32-S3 con Wi-Fi, LED RGB en el GPIO 35 y botón en el GPIO 41) y un cable USB-C, que lo alimenta a 5 V y sirve para cargar el programa.
- Un punto de acceso Wi-Fi de **2,4 GHz**.
- Un **broker MQTT** accesible en la red local (puerto 1883 por defecto), como Mosquitto.
- Arduino IDE (o PlatformIO).

### Preparar el entorno (solo la primera vez)

1. En **Archivo → Preferencias**, añade en *Gestor de URLs Adicionales de Tarjetas*: `https://static-cdn.m5stack.com/resource/arduino/package_m5stack_index.json`
2. En **Herramientas → Placa → Gestor de tarjetas**, busca **M5Stack** e instálalo. Este paquete incluye `WiFi.h`.
3. En **Herramientas → Administrar bibliotecas**, instala **PubSubClient** (autor: Nick O'Leary).
4. Conecta la placa por USB-C y en **Herramientas → Placa** elige **M5AtomS3**.
5. En **Herramientas → Puerto**, elige el puerto que aparece al conectar la placa.
6. Comprueba que **Herramientas → USB CDC On Boot** está en **Enabled**. Si no lo está, el programa funciona pero el Monitor Serie aparece vacío.

### Datos que hay que escribir en el código

| Variable | Qué poner |
| --- | --- |
| `ssid` | Nombre de tu red Wi-Fi (2,4 GHz) |
| `password` | Contraseña de tu Wi-Fi |
| `mqtt_server` | IP o nombre del equipo donde está el broker MQTT |
| `mqtt_client_id` | Un nombre único tuyo; si dos dispositivos lo repiten, el broker desconecta a uno |

Los tópicos también se personalizan: se explica en el apartado siguiente.

> **Importante:** no subas nunca a GitHub el programa con tu contraseña de Wi-Fi real. En este repositorio las credenciales son textos de ejemplo (`Escribe_...`).

### Cargar y comprobar

1. Abre `atoms3-lite-mqtt.ino` y pulsa **Subir**.
2. Abre **Herramientas → Monitor Serie** a **115200 baudios**.
3. Debes ver `¡Wi-Fi conectado!` y `¡Conectado al Broker MQTT!`, y el LED hace un parpadeo verde.

Si el LED parpadea en rojo o en azul, consulta la tabla de colores del apartado de funcionamiento.

## Configurar los tópicos del equipo

Cada dispositivo debe tener sus propios tópicos: sustituye `NOMBREsENSORoUsUARIO` por un nombre único en las tres líneas del código que lo contienen.

```cpp
const char* estado    = "ME/taller/NOMBREsENSORoUsUARIO/estado_contador";
const char* boton     = "ME/taller/NOMBREsENSORoUsUARIO/estado_boton";
const char* topic_led = "ME/taller/NOMBREsENSORoUsUARIO/color_led";
```

Por ejemplo, con el nombre `juan` quedan así:

| Función | Tópico |
| --- | --- |
| Latido | `ME/taller/juan/estado_contador` |
| Botón | `ME/taller/juan/estado_boton` |
| Orden de color del LED | `ME/taller/juan/color_led` |

Reglas para el nombre:

- Usa **exactamente el mismo** en las tres líneas.
- Evita espacios, tildes y caracteres especiales. Los tópicos distinguen mayúsculas de minúsculas, así que lo más seguro es escribirlo todo en minúsculas.
- Que no lo use ningún otro dispositivo: si dos comparten nombre, sus datos se mezclan y los dos LED obedecen las mismas órdenes.
- Usa también un `mqtt_client_id` distinto en cada dispositivo.

## Lógica del programa

El programa mantiene la conexión, vigila el botón y envía un latido en un bucle continuo, y reacciona a dos eventos: una orden de color y un cambio del botón.

Los diagramas siguen el orden real del código: `setup()`, `loop()`, `reconnect()`, `callback()` y la interrupción `ISR_Boton()`. En ellos, el recuadro azul marca los pasos en los que el LED indica el estado o el dispositivo publica un mensaje.

### 1. Arranque

```mermaid
flowchart TD
  A["Se enciende la placa"] --> B["Configura el botón (interrupción)<br/>y deja el LED apagado"]
  B --> C{"¿Wi-Fi conectado?"}
  C -- no --> R["Parpadea en rojo<br/>mientras espera"]
  R -- repite --> C
  C -- sí --> D["Indica la dirección del broker<br/>y la función que recibe mensajes"]
  D --> E["Entra en el bucle principal"]
  classDef destacado fill:#e3eefc,stroke:#2a74d6,stroke-width:2px,color:#222
  class R destacado
```

La placa no sigue hasta tener red: mientras no conecta, el LED parpadea en rojo.

### 2. Bucle principal

```mermaid
flowchart TD
  A{"¿MQTT conectado?"} -- no --> R["Reconecta<br/>(diagrama siguiente)"]
  R --> M
  A -- sí --> M["Atiende los mensajes recibidos<br/>por MQTT (órdenes de color)"]
  M --> B{"¿Cambió el botón?"}
  B -- sí --> PB["Publica PRESIONADO<br/>o SOLTADO"]
  PB --> L
  B -- no --> L{"¿Pasaron 10 s?"}
  L -- sí --> PL["Publica el latido<br/>(contador de 0 a 1000)"]
  PL --> F
  L -- no --> F["Empieza otra vuelta"]
  F -- repite --> A
  classDef destacado fill:#e3eefc,stroke:#2a74d6,stroke-width:2px,color:#222
  class PB,PL destacado
```

En cada vuelta se comprueba la conexión MQTT, se atienden los mensajes, se revisa el botón y, cada 10 segundos, se publica el latido.

### 3. Reconexión

```mermaid
flowchart TD
  S["Se pierde la conexión MQTT"] --> W{"¿Hay Wi-Fi?"}
  W -- no --> RW["Reconecta al Wi-Fi<br/>(parpadeo rojo)"]
  RW --> I
  W -- sí --> I["Intenta conectar con el broker"]
  I --> OK{"¿Lo consigue?"}
  OK -- sí --> SU["Se suscribe a color_led<br/>y hace un parpadeo verde"]
  SU --> V["Vuelve al bucle principal"]
  OK -- no --> AZ["Hace 5 parpadeos azules<br/>(5 segundos de espera)"]
  AZ -- reintenta --> W
  classDef destacado fill:#e3eefc,stroke:#2a74d6,stroke-width:2px,color:#222
  class RW,SU,AZ destacado
```

Reintenta hasta conectar (cada ciclo dura unos 15 segundos); si el Wi-Fi se cae, vuelve al parpadeo rojo antes de probar con MQTT.

### 4. Orden de color recibida

```mermaid
flowchart TD
  A["Llega un mensaje al tópico color_led"] --> V{"¿Valor de -1 a 11?"}
  V -- sí --> C["Cambia el color del LED<br/>según la tabla de colores"]
  V -- no --> I["Lo ignora y avisa<br/>por el Monitor Serie"]
  C --> F["Vuelve al bucle principal"]
  I --> F
  classDef destacado fill:#e3eefc,stroke:#2a74d6,stroke-width:2px,color:#222
  class C destacado
```

Solo los valores de la tabla de colores cambian el LED; cualquier otro se ignora con un aviso por el Monitor Serie. En ambos casos el programa vuelve al bucle principal y sigue con la revisión del botón.

### 5. Pulsación del botón

```mermaid
flowchart TD
  A["El botón cambia de estado<br/>(se activa la interrupción)"] --> T{"¿Pasaron más de 50 ms?"}
  T -- no --> I["Ignora el cambio<br/>(rebote del botón)"]
  T -- sí --> P{"¿Pin en LOW (pulsado)?"}
  P -- sí --> MP["Marca: botón pulsado"]
  P -- no --> MS["Marca: botón soltado"]
  I --> F
  MP --> F
  MS --> F
  F["Termina la interrupción:<br/>el programa sigue donde estaba"] -. "más tarde, al llegar a la revisión del botón" .-> PUB["Más tarde, el bucle principal<br/>publica PRESIONADO o SOLTADO"]
  classDef destacado fill:#e3eefc,stroke:#2a74d6,stroke-width:2px,color:#222
  class PUB destacado
```

La interrupción solo anota el cambio; quien publica el mensaje es el bucle principal, cuando llega a la revisión del botón. Mientras tanto, la interrupción devuelve el control al punto exacto donde estaba el programa.
