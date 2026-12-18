#include <WiFi.h>
#include <PubSubClient.h>


// --- CONFIGURACIÓN DE HARDWARE (AtomS3 Lite) ---
#define LED_PIN  35  // Pin del LED RGB integrado
#define BTN_PIN  41  // Pin del botón frontal
#define LED_BRILLO 40   // 0 a 255


// --- CONFIGURACIÓN DE RED Y MQTT ---
const char* ssid = "Escribe_Nombre_SSID";         
const char* password = "Escribe_Password"; 
const char* mqtt_server = "Escribe_Tu_IP"; 
const int   mqtt_port       = 1883;
// Nombre / ID único de este cliente MQTT 
const char* mqtt_client_id = "Escribe_Su_Nombre"; 


const char* estado          = "ME/taller/NOMBREsENSORoUsUARIO/estado_contador";
const char* boton           = "ME/taller/NOMBREsENSORoUsUARIO/estado_boton";    
const char* topic_led             = "ME/taller/NOMBREsENSORoUsUARIO/color_led";   


WiFiClient espClient;
PubSubClient client(espClient);


// Temporizadores no bloqueantes
unsigned long ultimoMensaje = 0;
int contador = 0;


// --- VARIABLES DE INTERRUPCIÓN PARA EL BOTÓN ---
volatile bool botonPulsadoEvento = false;
volatile bool botonSoltadoEvento = false;
volatile unsigned long ultimoTiempoInterrupcion = 0;


// Rutina de Servicio de Interrupción (ISR) - Captura instantánea
void IRAM_ATTR ISR_Boton() {
 unsigned long tiempoActual = millis();
 if (tiempoActual - ultimoTiempoInterrupcion > 50) { // Antirrebote 50ms
   if (digitalRead(BTN_PIN) == LOW) {
     botonPulsadoEvento = true;
   } else {
     botonSoltadoEvento = true;
   }
   ultimoTiempoInterrupcion = tiempoActual;
 }
}


// --- FUNCIONES AUXILIARES PARA EL LED (API NATIVA ESP32) ---
void setLedColor(uint8_t r, uint8_t g, uint8_t b) {
 //neopixelWrite(LED_PIN, r, g, b); //esta manera satura mucho los colores
 neopixelWrite(LED_PIN, r * LED_BRILLO / 255, g * LED_BRILLO / 255, b * LED_BRILLO / 255);
}


void setLedBlack() {
 neopixelWrite(LED_PIN, 0, 0, 0);
}
// Parpadeo: 0,5 s encendido + 0,5 s apagado
void parpadeoLed(uint8_t r, uint8_t g, uint8_t b) {
  setLedColor(r, g, b);
  delay(500);
  setLedBlack();
  delay(500);
}


// --- CONEXIÓN WI-FI ---
void setup_wifi() {
 delay(10);
 Serial.print("Conectando a WiFi");
 Serial.println(ssid);


 WiFi.mode(WIFI_STA);
 WiFi.begin(ssid, password);


 while (WiFi.status() != WL_CONNECTED) {
   parpadeoLed(255, 0, 0);   // Rojo: sin Wi-Fi
   Serial.print(".");
 }


 Serial.println("\n¡Wi-Fi conectado!");
 Serial.print("Dirección IP: ");
 Serial.println(WiFi.localIP());
}


// --- FUNCIÓN CALLBACK (Recepción de mensajes MQTT) ---
void callback(char* topic, byte* payload, unsigned int length) {
 String mensaje = "";
 for (unsigned int i = 0; i < length; i++) {
   mensaje += (char)payload[i];
 }
 mensaje.trim();


 Serial.print("Mensaje recibido en [");
 Serial.print(topic);
 Serial.print("]: ");
 Serial.println(mensaje);


 String topicStr = String(topic);


 // --- FILTRADO POR TOPIC ---
 if (topicStr == topic_led) {
   if (mensaje == "1") {
     setLedColor(0, 255, 0); // Verde
     Serial.println("LED -> Verde");
   } else if (mensaje == "0") {
     setLedBlack();         // Apagado
     Serial.println("LED -> Apagado");
   } else if (mensaje == "-1") {
     setLedColor(255, 0, 0); // Rojo
     Serial.println("LED -> Rojo");
   }
     else if (mensaje == "2") {
     setLedColor(255, 128, 0); // Naranja
     Serial.println("LED -> Naranja");
   }
    else if (mensaje == "3") {
     setLedColor(0, 0, 255); // Azul
     Serial.println("LED -> Azul");
   }
    else if (mensaje == "4") {
     setLedColor(255, 255, 255); // Blanco
     Serial.println("LED -> Blanco");
   }
    else if (mensaje == "5") {
     setLedColor(255, 255, 0); // Amarillo
     Serial.println("LED -> Amarillo");
   }
    else if (mensaje == "6") {
     setLedColor(0, 255, 255); // Cian
     Serial.println("LED -> Cian");
   }
    else if (mensaje == "7") {
     setLedColor(255, 0, 255); // Magenta
     Serial.println("LED -> Magenta");
   }
    else if (mensaje == "8") {
     setLedColor(255, 192, 203); // Rosa
     Serial.println("LED -> Rosa");
   }
    else if (mensaje == "9") {
     setLedColor(128, 0, 128); // Morado/Purpura
     Serial.println("LED -> Morado/Purpura");
   }
    else if (mensaje == "10") {
     setLedColor(165, 42, 42); // Marron
     Serial.println("LED -> Marron");
   }
    else if (mensaje == "11") {
     setLedColor(64, 224, 208); // Turquesa
     Serial.println("LED -> Turquesa");
   }
   else {
    Serial.println("LED -> Comando desconocido: " + mensaje);
   }
 }
}


void reconnect() {
 while (!client.connected()) {
  if (WiFi.status() != WL_CONNECTED) {   // NUEVO: ¿hay Wi-Fi?
      setup_wifi();              
    }
   Serial.print("Intentando conexión MQTT...");
   if (client.connect(mqtt_client_id)) {
      Serial.println("¡Conectado al Broker MQTT!");
      client.subscribe(topic_led);
      Serial.print("Suscrito a: ");
      Serial.println(topic_led);
      parpadeoLed(0, 255, 0);   // NUEVO: un parpadeo Verde = todo conectado
    } 
    else {
      Serial.print("Fallo, rc=");
      Serial.print(client.state());
      Serial.println(" Reintentando en 5 segundos...");
      for (int i = 0; i < 5; i++) {   // antes: delay(5000);
        parpadeoLed(0, 0, 255);       // Azul parpadeando: Wi-Fi OK, sin MQTT
      }
    }
  }
}


void setup() {
 Serial.begin(115200);
 // Configurar pin del botón e interrupción HW
 pinMode(BTN_PIN, INPUT_PULLUP);
 attachInterrupt(digitalPinToInterrupt(BTN_PIN), ISR_Boton, CHANGE);


 // Apagar LED inicialmente
 setLedBlack();


 setup_wifi();
 client.setServer(mqtt_server, mqtt_port);
 client.setCallback(callback);
}


void loop() {
 if (!client.connected()) {
   reconnect();
 }
 client.loop();


 // --- 1. PROCESAR EVENTOS DE BOTÓN (INTERRUPCIÓN INSTANTÁNEA) ---
 if (botonPulsadoEvento) {
   botonPulsadoEvento = false;
   Serial.println("¡Botón presionado!");
   client.publish(boton, "PRESIONADO");
 }


 if (botonSoltadoEvento) {
   botonSoltadoEvento = false;
   Serial.println("¡Botón soltado!");
   client.publish(boton, "SOLTADO");
 }


 // --- 2. MENSAJE CONTADOR PERIÓDICO (CADA 10 SEGUNDOS) ---
 unsigned long ahora = millis();
 if (ahora - ultimoMensaje > 10000) {
   ultimoMensaje = ahora;
   contador++;
   if (contador>1000){
      contador = 0;
   }


   String payload = "Mensaje " + String(mqtt_client_id) + " contador numero: " + String(contador);
   client.publish(estado, payload.c_str());
   Serial.print("Mensaje enviado: ");
   Serial.println(payload);
 }
}

