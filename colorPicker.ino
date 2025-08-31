/*********
  Rui Santos
  Complete project details at https://randomnerdtutorials.com  
*********/

// Load Wi-Fi library
#include <ESP8266WiFi.h>
//OneWire Config
#define R_PIN 5
#define G_PIN 4
#define B_PIN 0          

// Set web server port number to 80
WiFiServer server(80); 
// Variable to store the HTTP request
String header;
// Current time
unsigned long currentTime = millis();
// Previous time
unsigned long previousTime = 0; 
// Define timeout time in milliseconds (example: 2000ms = 2s)
const long timeoutTime = 2000;
//Variables for WiFi Credentials 
String ssid = "Nalaland";
String password = "Bazylia 3000";
//Variables for default AP
const char* ssidAP     = "LEDCollorPicker";
const char* passwordAP = "color123";
String localIp;

int lastR;
int lastG;
int lastB;

boolean connecting = false;
boolean WiFiConnect(){
  //Connect to Wi-Fi network with SSID and password
  Serial.println("Connecting to ");
  Serial.println(ssid);
  connecting = true;
  WiFi.begin(ssid, password);
  boolean isTimeouted = false;
  int counter = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    if(counter > 40){
      Serial.println("Nie udalo sie polaczyc z WiFi");
      connecting = false;
      return false;
    }
  counter++;
  }
  Serial.println("Polaczono z WiFI");
  connecting = false;
  return true;
}

void softAPConnect(){
  Serial.print("Setting AP (Access Point)…");
  WiFi.softAP(ssidAP, passwordAP);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);
}

//-------------------------------SETUP-------------------------------------------
void setup() {
  Serial.begin(9600);
  Serial.println("--------SETUP--------");

  WiFiConnect();    //Uruchomienie Wifi
  softAPConnect();  //Uruchomienie SoftAP
  
  server.begin();
  Serial.println("---------------------");

  pinMode(R_PIN, OUTPUT);
  pinMode(G_PIN, OUTPUT);
  pinMode(B_PIN, OUTPUT);

  digitalWrite(R_PIN, lastR);
  digitalWrite(G_PIN, lastG);
  digitalWrite(B_PIN, lastB);

}

//-------------------------------LOOP-------------------------------------------
WiFiClient client;
//-----------------
void loop(){
  client = server.available();   // Listen for incoming clients
  if (client) {                             // If a new client connects,
    Serial.println("New Client.");          // print a message out in the serial port
    String currentLine = "";                // make a String to hold incoming data from the client
    currentTime = millis();
    previousTime = currentTime;
    while (client.connected() && currentTime - previousTime <= timeoutTime) { // loop while the client's connected
      currentTime = millis();         
      if (client.available()) {             // if there's bytes to read from the client,
        char c = client.read();             // read a byte, then
        Serial.write(c);                    // print it out the serial monitor
        header += c;
        if (c == '\n') {                    // if the byte is a newline character
          // if the current line is blank, you got two newline characters in a row.
          // that's the end of the client HTTP request, so send a response:
          if (currentLine.length() == 0) {
            // HTTP headers always start with a response code (e.g. HTTP/1.1 200 OK)
            // and a content-type so the client knows what's coming, then a blank line:
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println("Connection: close");
            client.println();
            //----------------  /hello  ---------------------
            if (header.indexOf("GET /hello") >= 0) {
              sayHello();
            }
            //----------------  /setSSID  -------------------
            else if(header.indexOf("GET /setSSID") >= 0){
              setSSID();
            }
            //----------------  /setPASS  -------------------
            else if(header.indexOf("GET /setPASS") >= 0){
              setPass();
            }
            //----------------  /UPDATE_WIFI  -------------------
            else if(header.indexOf("GET /UPDATE_WIFI") >= 0){
              updateWiFi();
            }
            else if(header.indexOf("GET /CHECK_STATUS") >= 0){
              sendStatus();
            }
            else if(header.indexOf("GET /SET_COLOR") >= 0){
              setColor();
            }
            else{
            // Display the HTML web page
            }
            
            // The HTTP response ends with another blank line
            client.println();
            // Break out of the while loop
            break;
          } 
          else { // if you got a newline, then clear currentLine
            currentLine = "";
          }
        } else if (c != '\r') {  // if you got anything else but a carriage return character,
          currentLine += c;      // add it to the end of the currentLine
        }
      }
    }
    // Clear the header variable
    header = "";
    // Close the connection
    client.stop();
    Serial.println("Client disconnected.");
    Serial.println("");
  }
}


//--------------------------------------------------------------------------
/**
 * Konwersja ipAddress na String
 */
String IpAddress2String(const IPAddress& ipAddress)
{
  return String(ipAddress[0]) + String(".") +\
  String(ipAddress[1]) + String(".") +\
  String(ipAddress[2]) + String(".") +\
  String(ipAddress[3])  ;
}


void setSSID(){
  int index = header.indexOf("GET /setSSID");
  String substring = header.substring(index);
  String newSSID = substring.substring(13);
  //Pobieranie indexu koncowego odpowiedzi
  index = newSSID.indexOf("HTTP/1.1");
  ssid = newSSID.substring(0,index-1);
  ssid.replace("%20", " ");
  String response = "SSID SET: " + ssid;
  client.println(response);
  Serial.println("--> " + response);
}

void setPass(){
  String response;
  int index = header.indexOf("GET /setPASS");
  String substring = header.substring(index);
  String newPASS = substring.substring(13);
  //Pobieranie indexu koncowego odpowiedzi
  index = newPASS.indexOf("HTTP/1.1");
  password = newPASS.substring(0,index-1);
  password.replace("%20", " ");
  response = "PASS SET: " + password;
  client.println(response);
  Serial.println("--> " + response);
}

void updateWiFi(){
  WiFi.disconnect();
  String response;
  if(!WiFiConnect()){
    response = "Connection Timeout. Please check your SSID and Password.";
    WiFi.softAP(ssidAP, passwordAP);
    server.begin();
  }
  else{
    // Print local IP address and start web server
    localIp = IpAddress2String(WiFi.localIP());
    Serial.println(WiFi.localIP());
    server.begin();
    response = "Connected:" + localIp;
  }
  client.println(response);
  Serial.println("--> " + response);
}

void sayHello(){
  String response = "HELLO";
  client.println(response);
  Serial.println("--> " + response);
}

void sendStatus(){
  String response;
  if(connecting){
    response = "CONNECTING";
  }
  else{
    response = "STATUS:" + localIp;
  }
  client.println(response);
  Serial.println("--> " + response);
}


void setColor(){
  int index = header.indexOf("GET /SET_COLOR");
  String response = header.substring(index);
  String color = response.substring(14);
  color = color.substring(0,9);
  
  analogWrite(R_PIN, color.substring(0,3).toInt());
  analogWrite(G_PIN, color.substring(3,6).toInt());
  analogWrite(B_PIN, color.substring(6,9).toInt());
  lastR = color.substring(0,3).toInt();
  lastG = color.substring(3,6).toInt();
  lastB = color.substring(6,9).toInt();
  
  client.println("COLOR SET");
}
