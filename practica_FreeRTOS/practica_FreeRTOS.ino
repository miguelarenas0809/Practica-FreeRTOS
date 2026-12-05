/*
  Practica FreeRTOS: Proteger el Serial Monitor utilizando un mutex
 
  Dos tareas escriben una linea en el Serial caracter por caracter.
  Entre cada caracter se cede la CPU (taskYIELD) para forzar el cambio de tarea
  y mostrar el problema del recurso compartido cuando dos tareas intentan acceder a este 
  al mismo tiempo.
 
    USAR_MUTEX = 0 -> sin mutex: las lineas se imprimen mezcladas
    USAR_MUTEX = 1 -> con mutex: cada linea se imprime completa
 
  LEDs indicadores:
    Pin 8 -> LED de la tarea A
    Pin 9 -> LED de la tarea B
    Cada LED se enciende cuando su tarea comienza a imprimir una linea.
 
  Libreria: "FreeRTOS" de Phillip Stevens (Arduino_FreeRTOS.h)
  Monitor serie: 9600 baudios
 */

#include <Arduino_FreeRTOS.h>
#include <semphr.h>

#define USAR_MUTEX       0     
#define FORZAR_CAMBIO    1    
#define LARGO_LINEA      20
#define PERIODO_MS       300 
#define STACK_TAREA      128 
#define PIN_LED_A        8
#define PIN_LED_B        9 
#define PULSO_LED_MS     100

struct ParametrosTarea {
  char     letra;
  uint16_t periodo_ms;
  uint8_t  pinLed;
};

static ParametrosTarea cfgA = { 'A', PERIODO_MS, PIN_LED_A };
static ParametrosTarea cfgB = { 'B', PERIODO_MS, PIN_LED_B };

static SemaphoreHandle_t xMutexSerial = NULL;

extern int __heap_start, *__brkval;

static int freeRam(){
  int v;
  return (int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}

static bool tomarSerial(){
  if(USAR_MUTEX){
    return xSemaphoreTake(xMutexSerial, pdMS_TO_TICKS(500)) == pdTRUE;
  }
  else{
    return true;
  }
}

static void soltarSerial(){
  if(USAR_MUTEX){
    xSemaphoreGive(xMutexSerial);
  }
}

static bool imprimirLinea(char letra, uint16_t n, uint8_t pinLed){
  if(!tomarSerial()){
    return false;               
  }

  digitalWrite(pinLed, HIGH);

  Serial.print(F("[Tarea "));
  Serial.print(letra);
  Serial.print(F("] #"));
  Serial.print(n);
  Serial.print(' ');

  for(uint8_t i = 0; i < LARGO_LINEA; i++){
    Serial.write(letra);
  
    if(FORZAR_CAMBIO){
      taskYIELD();
    }
  }

  Serial.println();

  soltarSerial();
  return true;
}

void vTareaImpresora(void *pvParameters){
  ParametrosTarea *cfg = (ParametrosTarea *)pvParameters;
  uint16_t contador = 0;

  while(1){
    contador++;
    bool imprimio = imprimirLinea(cfg->letra, contador, cfg->pinLed);

    /* Mantener el LED encendido un rato para que se vea (fuera del mutex) */
    if(imprimio && PULSO_LED_MS > 0){
      vTaskDelay(pdMS_TO_TICKS(PULSO_LED_MS));
    }
    digitalWrite(cfg->pinLed, LOW);

    uint16_t espera = cfg->periodo_ms;
    if(imprimio && espera > PULSO_LED_MS){
      espera -= PULSO_LED_MS;
    }
    vTaskDelay(pdMS_TO_TICKS(espera));
  }
}

void setup(){
  Serial.begin(9600);

  pinMode(PIN_LED_A, OUTPUT);
  pinMode(PIN_LED_B, OUTPUT);
  digitalWrite(PIN_LED_A, LOW);
  digitalWrite(PIN_LED_B, LOW);

  Serial.println(F("\n=== Practica FreeRTOS: Serial con mutex ==="));
  Serial.print(F("USAR_MUTEX = "));    Serial.println(USAR_MUTEX);
  Serial.print(F("FORZAR_CAMBIO = ")); Serial.println(FORZAR_CAMBIO);

  Serial.print(F("RAM libre ANTES del mutex:   "));
  Serial.println(freeRam());

  if(USAR_MUTEX){
    xMutexSerial = xSemaphoreCreateMutex(); // Creación del mutex
    if(xMutexSerial == NULL){
      Serial.println(F("Error: no se pudo crear el mutex (sin heap)"));
      while (1);
    }
    Serial.print(F("RAM libre DESPUES del mutex: "));
    Serial.println(freeRam());
  }

  if(xTaskCreate(vTareaImpresora, "A", STACK_TAREA, &cfgA, 2, NULL) != pdPASS)
    Serial.println(F("Error creando tarea A"));

  if(xTaskCreate(vTareaImpresora, "B", STACK_TAREA, &cfgB, 2, NULL) != pdPASS)
    Serial.println(F("Error creando tarea B"));

  Serial.print(F("RAM libre con las 2 tareas:  "));
  Serial.println(freeRam());
  Serial.println(F("-------------------------------------\n"));

}

void loop(){

}
