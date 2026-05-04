/* 
 *  MonitorAberturaGaroaTelegramSend.ino
 *  Initial Author: Marcelo Campos - Garoa Hacker Clube - www.github.com/marcelocampos
 *  
 *  Versão 0.1 - 01/Nov/2020 - Inicial 
 * 
 *  Hardware: 
 *    ESP32S / Placa Franzininho WiFi com base board LAB01 
 *    https://docs.franzininho.com.br/docs/franzininho-wifi-lab01/
 *
 *  Dependências:
 *   OLed: Wire, Adafruit_GFX, Adafruit_SSD1306
 *   Wifi: WiFiMulti  
*/

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiMulti.h>
#include <HTTPClient.h>
#include "Credentials.h"

#define USE_SERIAL Serial

// ESP32 pinos:
#define Rele 14      // futuro
#define LED 21
#define PortSensor 5 // ou: 0 para o IO 0 que é o do Bootoloader do ESP
#define BOTAO_1 7    // Pino do Botão 1 na placa
#define LED_VERMELHO 14   // Pino do LED Vermelho
#define LED_VERDE 13      // Pino do LED Verde
#define LED_AZUL 12       // Pino do LED Azul

void TelegramSend(String msgStrToSend, String imgUrlToSend, bool forceSend = false);

WiFiMulti wifiMulti;
HTTPClient https;   // usado com Telegram API site
Credentials credentials;

bool ledStatus = false;
bool isToTelegramSendDoorClosed = false;
bool firstTelegramSent = true;    // pra forçar envio na 1a vez

const unsigned long SensorTelegramSentInterval = 3600 * 8 * 1000; /* 3600 sec = 1h ;-) em milisegundos please */
unsigned long SensorLastTelegramSent = 0; /* valor inicial p/ conseguir mandar ao ligar... */

void setup() 
{
  int apCount = 0;
  String apName = "";
  apName.reserve(96); 

  pinMode(LED,OUTPUT);  
  pinMode(LED_VERMELHO, OUTPUT);    // Indica Porta fechada
  pinMode(LED_VERDE, OUTPUT);       // Indica Porta Aberta
  pinMode(LED_AZUL, OUTPUT);        // Indica WiFi conexão: conectando se aceso

  pinMode(BUZZER, OUTPUT);          // Indica Porta Fechada

  pinMode(Rele,OUTPUT);
  pinMode(PortSensor,INPUT_PULLUP);
  
  digitalWrite(LED,HIGH);
  digitalWrite(LED_VERMELHO,LOW);
  digitalWrite(LED_AZUL,LOW);
  digitalWrite(BUZZER,LOW);
  digitalWrite(Rele,LOW);

  digitalWrite(Rele,LOW);
  
  Serial.begin(57600);                                           
  
  Serial.println(F("Garoa Hacker Clube !"));     

  oled_setup();
  
  for(uint8_t t = 4; t > 0; t--) 
  {
      digitalWrite(LED, ledStatus);
      USE_SERIAL.printf("[SETUP] WAIT %d...\n", t);
      USE_SERIAL.flush();
      delay(750);  
      ledStatus = !ledStatus;       
  }

  digitalWrite(LED_AZUL, HIGH);

  oled_printText("Conectando WiFi", 0, 16, 1);

  while(/*millis() < 600000*/ true )  // tenta infinitamente aqui até conseguir
  {
    apName = String(credentials.ssid[apCount]);

    wifiMulti.addAP(credentials.ssid[apCount], credentials.ssid_passw[apCount]);
    USE_SERIAL.println(" [HTTP] WiFi tentando conexao: " + apName);

    if((wifiMulti.run() == WL_CONNECTED)) 
    {
        USE_SERIAL.println(" [HTTP] WiFi Conectado " + apName);
        USE_SERIAL.println(" [HTTP] IP: " + WiFi.localIP().toString() );
        break;
    } 
    
    if(apCount++ >= credentials.qtdAps)
       apCount = 0;
  }
  
  digitalWrite(LED,LOW);
  digitalWrite(LED_AZUL,LOW);

  oled_printText("Conectado WiFi:", 0, 32, 1);
  oled_printText(apName, 0, 44, 1);
  delay(3000);
}


void loop() 
{
  bool isPortOpen = digitalRead(PortSensor);
  unsigned long tLedTick = 1000;      
  unsigned long t_Tick = 0;

  SinalizeDoor(isPortOpen);  

  String strToSend;
  strToSend.reserve(256); 

  strToSend = "Garoa Hacker Clube%0D%0ASistemaAviso Abertura Ligado";
  
  TelegramSend(strToSend, "", true);
  
  while(true)
  {   
    if( millis() - t_Tick >= tLedTick  )
    {
      digitalWrite(LED, ledStatus); 
      ledStatus = !ledStatus;       
      t_Tick = millis();
    }   

    if( digitalRead(PortSensor) == HIGH && !isPortOpen )       // sensor Aberto ?
    {
      strToSend = "Garoa Hacker Clube Aberto ! :-)"; 
      isPortOpen = true;
      USE_SERIAL.println(" Porta Aberta");
      
      SinalizeDoor(true);
      
      TelegramSend(strToSend, "https://garoa.net.br/w/images/Garoa_aberto.png", firstTelegramSent); // nota: var firstTelegramSent pra forçar envio 1a vez ao ligar independente do tempo

      HttpWGet("https://garoa.net.br/api/?token=" + credentials.strStatusApiToken + "&status=aberto");   

      if(firstTelegramSent)
        firstTelegramSent = false;      
    }
    else if ( digitalRead(PortSensor) == LOW && isPortOpen ) // sensor fechado ?
    {
      strToSend = "Garoa Hacker Clube Fechado :-(";  
      isPortOpen = false;
      USE_SERIAL.println(" Porta Fechada");

      SinalizeDoor(false);
  
      if(isToTelegramSendDoorClosed)        
        TelegramSend(strToSend, "https://garoa.net.br/w/images/Garoa_fechado.png", firstTelegramSent); // nota: var firstTelegramSent pra forçar envio 1a vez ao ligar independente do tempo
              
      HttpWGet("https://garoa.net.br/api/?token=" + credentials.strStatusApiToken + "&status=fechado");

      if(firstTelegramSent)
        firstTelegramSent = false;
    }     
  } 
  Serial.println(F("\n**Oooops caiu aqui ?**\n"));
}

void SinalizeDoor(bool isOpen)
{
  SinalizaPortaLed(isOpen);

  if(!isOpen)
  {
    SinalizaPortaBuzzer();
    oled_door_closed();
  }
  else
  {
    oled_door_open();
  }
    
}

void TelegramSend(String msgStrToSend, String imgUrlToSend, bool forceSend)
{
  String finalStrToSend;
  String baseStrToSend;
  
  if(!forceSend && millis() - SensorLastTelegramSent < SensorTelegramSentInterval )
  {
    USE_SERIAL.println("Short Telegram Sent Interval");
    return;
  }

  SensorLastTelegramSent = millis();
  USE_SERIAL.print("[HTTP] TelegramSend(): begin...\n");

  if(imgUrlToSend != "")  // envia com imagem ?
  {
    baseStrToSend = "https://api.telegram.org/bot" + credentials.strBotKey + "/sendMessage?chat_id=" + credentials.strChatId + "&parse_mode=markdown&text=[​​​​​​​​​​​](" + imgUrlToSend + ")";
  }
  else  // senão envia só texto
  {
    baseStrToSend = "https://api.telegram.org/bot" + credentials.strBotKey + "/sendMessage?chat_id=" + credentials.strChatId + "&text=";      
  }
  
  finalStrToSend = String(baseStrToSend + msgStrToSend);
  
  finalStrToSend.replace(" ", "%20");
  Serial.println("[HTTP]: " + finalStrToSend);
  
  HTTPClient https;  

  https.begin(finalStrToSend);

  USE_SERIAL.print("[HTTP] GET...\n");

  int httpCode = https.GET();

  if(httpCode > 0) 
  {
      USE_SERIAL.printf("[HTTP] GET... code: %d\n", httpCode);

      if(httpCode == HTTP_CODE_OK) {
          String payload = https.getString();
          USE_SERIAL.println(payload);
      }
  } 
  else 
  {
      USE_SERIAL.printf("[HTTP] GET... falhou, Erro# : %s\n", https.errorToString(httpCode).c_str());
  }

  https.end();
}

void HttpWGet(String url)
{   
  Serial.print("[HTTPS] begin...\n");

  HTTPClient https;  

  if (https.begin(url)) 
  {  
    Serial.println("[HTTPS] GET: " + url);
    
    int httpCode = https.GET();
  
    if (httpCode > 0)  
    {    
      Serial.printf("[HTTPS] GET... code: %d\n", httpCode);

      if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_MOVED_PERMANENTLY) {
        String payload = https.getString();
        Serial.println(payload);
      }
    } 
    else 
    {
      Serial.printf("[HTTPS] GET... failed, error: %s\n", https.errorToString(httpCode).c_str());
    }

    https.end();
  } 
  else 
  {
    Serial.printf("[HTTPS] Unable to connect\n");
  }
  
}

void SinalizaPortaLed(bool isOpen)
{
  if(isOpen)
  {
    digitalWrite(LED_VERMELHO,LOW);
    digitalWrite(LED_VERDE,HIGH);
  } 
  else
  {
    digitalWrite(LED_VERMELHO,HIGH);
    digitalWrite(LED_VERDE,LOW);
  } 
}

void SinalizaPortaBuzzer()
{
  digitalWrite(BUZZER,HIGH);
  delay(1000);
  digitalWrite(BUZZER,LOW);  
}
