#include <Arduino_MKRIoTCarrier.h>  // libreria che gestisce i sensori di Arduino IoT carrier
MKRIoTCarrier carrier;

// parametri del template creato su Blynk
#define BLYNK_TEMPLATE_ID "TMPL4s_TPNCSW"
#define BLYNK_TEMPLATE_NAME "allarme"
#define BLYNK_AUTH_TOKEN "KdrlUU4rSSjnmN-MRwOSlGwW5gFtv6Ih"
char auth[] = BLYNK_AUTH_TOKEN;

// parametri per la connessione WIFI
char ssid[] = "Lab_Ele"; //"Iphone di Alice(2)"; 
char pass[] = "paride21"; //"123456789"; 

#include <WiFiNINA.h> // libreria per la scheda wifi Arduino mk1010 WIFI
#include <BlynkSimpleWiFiNINA.h> // libreria che consente alla scheda WIFI di comunicare con Blynk

#define WHITE 0xFFFF
#define BLACK 0x0000
#define GREEN 0x07E0
#define RED 0xF800

// dichiarazione variabili di accelerazione
float a_x;
float a_y;
float a_z;
float atot;

// dichiarazione variabili di giroscopio
float g_x;
float g_y;
float g_z;
float gtot;

// dichiarazione variabili di tempo
unsigned long t1;
unsigned long t2;
unsigned long t3;
unsigned long t4;
unsigned long t5; 

// dichiarazione dei trigger delle fasi di caduta
bool check_fall = false; //inizio di caduta
bool check_impact = false; //urto con il pavimento
bool check_orient = false; //eccessivo cambio di orientazione totale
bool alarm = false;

WidgetLED led(V0); // crea l'oggetto led di Blynk collegato al pin virtuale V0

// funzione della libreria di Blynk che viene chiamata quando viene ricevuto un valore sul pin V1.
// Nello specifico è stata programmata per scrivere il messaggio sulla schermo del dispositivo
BLYNK_WRITE(V1){
  int msg = param.asInt();
  if (msg == 1){ //il bottone di Blynk e stato configurato per mandare un 1 quando viene premuto
    Screen_setup("Sto Arrivando!", WHITE, GREEN);
  }
}

// inizializzazione del sistema
void setup() {
  Serial.begin(115200);
  carrier.noCase(); // serve quando il carrier IoT non e inserito nel suo case
  carrier.begin();
  Screen_setup("Fall Detector", WHITE, BLACK);
  Blynk.begin(auth, ssid, pass); //Inizia la connessione con Blynk
}

// questa funzione crea i messaggi che devono comparire sullo schermo, i parametri necessari sono il testo, il colore del testo e il colore del background
void Screen_setup(const char* Text, uint16_t Color_text, uint16_t Color_bg){
  carrier.display.fillScreen(Color_bg);
  carrier.display.setTextColor(Color_text);
  carrier.display.setTextSize(2);
  carrier.display.setCursor(55, 100);
  carrier.display.print(Text);
}

// funzione che resetta sia il disposito che l'interfaccia Blynk
void reset(){
  led.off(); // spegne il led su BLynk
  Blynk.virtualWrite(V1, 0); // invia uno 0 al pin virtuale V1 di Blynk, resetta il bottone
  Blynk.virtualWrite(V2, "ok"); // invia la stringa la pin virtuale V2 di Blynk, resetta l'etichetta
  Screen_setup("Fall Detector", WHITE, BLACK); //reset dello schermo

}

// funzione che genera 5 coppie di bip (a 800Hz e di 300ms) intervallati da 500ms
void Buzzer(){
  for (int i = 0; i < 5; i++) {
    int frequency = 800;
    int duration = 300;
    carrier.Buzzer.beep(frequency, duration);
    delay(500);
    carrier.Buzzer.beep(frequency, duration);
    delay(100);
  }
}

// main loop
void loop() {
  Blynk.run(); 
  carrier.Buttons.update();  // ad ogni ciclo controlla se è stato premuto il tasto di reset
  if (carrier.Buttons.onTouchDown(TOUCH0)){  
    reset();
  }
  if (IMU.accelerationAvailable() && IMU.gyroscopeAvailable()) {  // controlla se arrivano dati sia dall'accelerometro che dal giroscopio
    IMU.readAcceleration(a_x, a_y, a_z);  // legge i dati dell'accelerometro
    IMU.readGyroscope(g_x, g_y, g_z);   // legge i dati del giroscopio

    atot = sqrt(a_x * a_x + a_y * a_y + a_z * a_z);
    gtot = sqrt(g_x * g_x + g_y * g_y + g_z * g_z);

    if (atot < 0.4 && check_fall == false){ // verifica se l'accelerazione totale è inferiore a 0.4g e se non è gia stato rilevato un inizio di caduta 
      check_fall = true; // attivazione del trigger di inizio caduta
      t1 = millis(); // istante di inizio caduta
      Serial.println("rilevato volo");
    }
    if (atot > 2 && check_fall){  //verifica se c'e stato un urto dopo un inizio di caduta
      t2 = millis();  //istante di urto
      if (t2 - t1 < 500){ //si assicura che non siano passati piu di 500ms tra un inizio di caduta t1 e l'urto t2
        t3 = millis();
        check_impact = true; // attivazione del trigger di urto
        check_fall = false;  // disattivazione del trigger di inzio caduta
        Serial.println("rilevato impatto");
      }
    }   
    if (gtot > 150 && check_impact){ //verifica se c'è stato un cambio di orientazione totale maggiore di 150 subito dopo un impatto
      t3 = millis(); // istante di cambio orientazione
      if (t3 - t1 < 500){  //si assicura che non siano passati piu di 500ms tra il cambio di orientazione t3 e l'inizio della caduta t1
        check_orient = true; // attivazione trigger di camibio orientazione
        t4 = millis(); // istante di cambio orientazione 
        check_impact = false; // disattivazione trigger di urto
        Serial.println("rilevato cambio di orientazione");
      }
    } 
    if (gtot < 100 && check_orient){ //controlla che non ci siano cambi di orientazione per 1,5s, fine della caduta
      t5 = millis(); // istante di fine caduta
      if (t5 - t4 > 1500){
        alarm = true; // attivazione del trigger di allarme
        check_orient = false; // disattivazione del trigger cambio di orientazione
        Serial.println("a terra");
      }
    }
    if (alarm){
      Serial.println("ALLARME");
      alarm = false; //disattivazion del trigger di allarme
      check_orient = false;
      led.on(); // accende il led su Blynk
      Blynk.virtualWrite(V2, "ALLARME"); // invia la stringa al pin virtuale 2 di Blynk
      Screen_setup("ALLARME", WHITE, RED);
      Buzzer(); 
      Blynk.logEvent("allarme_caduta", String("allarme")); //attiva l'evento "allarme caduta" di blynk, che fa apparire un popup sui dispositivi mobili configurati
    }

    //reset dei trigger dopo una caduta o se i trigger non si attivano tutti entro una determinato range di tempo  
    if (millis()-t1 > 3000){
      check_fall = false;
    }
    if (millis()-t2 > 2500){
      check_impact = false;
    }
    if (millis()-t3 > 2000){
      check_orient = false;
    }
  }
  else{
    Serial.println("error"); // messaggio di errore se non sono stati ricevuti dati dall'acclerometro e dal giroscopio
  }
  delay(100);
}

