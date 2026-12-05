# Práctica FreeRTOS: Protección del Serial con mutex (Arduino Uno)

Práctica de sistemas operativos en tiempo real que muestra cómo crear y administrar tareas con `xTaskCreate()` y cómo proteger un recurso compartido (el puerto Serial) con un mutex. Dos tareas escriben en el Serial al mismo tiempo; sin protección sus mensajes se mezclan, y con el mutex cada línea sale completa. Dos LEDs (uno por tarea) hacen visible el comportamiento.

## Contenido

- [Objetivos](#objetivos)
- [Materiales](#materiales)
- [Conexiones](#conexiones)
- [Software necesario](#software-necesario)
- [Cómo ejecutar la práctica](#cómo-ejecutar-la-práctica)
- [Configuración del experimento](#configuración-del-experimento)
- [Configuración de `xTaskCreate`](#configuración-de-xtaskcreate)
- [Resultados esperados](#resultados-esperados)
- [Estructura del repositorio](#estructura-del-repositorio)
- [Limitaciones del Arduino Uno](#limitaciones-del-arduino-uno)
- [Solución de problemas](#solución-de-problemas)
- [Ideas para ampliar la práctica](#ideas-para-ampliar-la-práctica)

## Objetivos

1. Crear tareas con `xTaskCreate()` reutilizando una sola función con distintos parámetros.
2. Observar el problema de acceso concurrente a un recurso compartido.
3. Resolverlo con un mutex y medir su costo en memoria.
4. Visualizar el resultado con LEDs y con el monitor serie.
5. Realizar buenas prácticas de FreeRTOS en una placa de recursos limitados: `vTaskDelay()` en lugar de `delay()`, verificación del valor devuelto por `xTaskCreate()` y medición de RAM libre.

## Materiales

| Cantidad | Componente |
|---|---|
| 1 | Arduino Uno |
| 1 | Protoboard |
| 2 | LEDs (cualquier color) |
| 2 | Resistencias de 220 Ω |
| 3 | Cables de conexión (jumpers) |
| 1 | Cable USB |

## Conexiones

| Desde | Pasa por | Hasta |
|---|---|---|
| Pin 8 (Arduino) | Resistencia de 220 Ω | Ánodo del LED A |
| Pin 9 (Arduino) | Resistencia de 220 Ω | Ánodo del LED B |
| Cátodo del LED A | — | Riel GND de la protoboard |
| Cátodo del LED B | — | Riel GND de la protoboard |
| GND (Arduino) | — | Riel GND de la protoboard |


```markdown
![Diagrama de conexiones](./docs/circuito.png)
```

## Software necesario

- [Arduino IDE](https://www.arduino.cc/en/software)
- Librería **FreeRTOS** de Phillip Stevens (`Arduino_FreeRTOS.h`). Se instala desde *Herramientas → Administrar bibliotecas → buscar "FreeRTOS"*.

## Cómo ejecutar la práctica

1. Clona o descarga este repositorio.
2. Abre `serial_con_mutex_uno/serial_con_mutex_uno.ino` en el Arduino IDE.
3. Selecciona la placa **Arduino Uno** y el puerto correspondiente.
4. Sube el sketch.
5. Abre el **Monitor Serie a 9600 baudios**.
6. Observa el monitor serial y los LEDs. Después cambia `USAR_MUTEX` a `1`, vuelve a subir el sketch y compara.



## Configuración del experimento

Las constantes están al inicio del sketch.

| Constante | Valor por defecto | Descripción |
|---|---|---|
| `USAR_MUTEX` | `0` | `0` = sin protección, `1` = protege el Serial con un mutex |
| `FORZAR_CAMBIO` | `1` | `1` = llama a `taskYIELD()` entre caracteres para hacer visible el problema |
| `LARGO_LINEA` | `20` | Caracteres que imprime cada tarea por línea |
| `PERIODO_MS` | `300` | Tiempo entre impresiones de cada tarea |
| `STACK_TAREA` | `128` | Stack de cada tarea, en **palabras** (128 = 256 bytes en AVR) |
| `PIN_LED_A` / `PIN_LED_B` | `8` / `9` | Pines de los LEDs indicadores |
| `PULSO_LED_MS` | `100` | Tiempo que el LED permanece encendido tras imprimir |

## Configuración de `xTaskCreate`

```cpp
xTaskCreate(vTareaImpresora, "A", STACK_TAREA, &cfgA, 2, NULL);
xTaskCreate(vTareaImpresora, "B", STACK_TAREA, &cfgB, 2, NULL);
```

| Parámetro | Tarea A | Tarea B | Qué se prueba |
|---|---|---|---|
| Función | `vTareaImpresora` | `vTareaImpresora` | Una misma función reutilizada en varias tareas |
| Nombre | `"A"` | `"B"` | Identificación |
| Stack | 128 palabras | 128 palabras | Dimensionamiento con poca RAM |
| `pvParameters` | `&cfgA` | `&cfgB` | Paso de una estructura con letra, periodo y pin del LED |
| Prioridad | 2 | 2 | Prioridades iguales: el planificador alterna entre las tareas |
| Handle | `NULL` | `NULL` | No se suspende ni elimina ninguna tarea |
| Retorno | se compara con `pdPASS` | se compara con `pdPASS` | Detección de fallos por falta de memoria |

## Resultados esperados

**Sin mutex (`USAR_MUTEX 0`)**: las líneas de las dos tareas se entrelazan y los dos LEDs se encienden casi a la vez.

```
[A] #1 [B] #1 ABABABABABABABABABABABABABABABABABABABAB
```

**Con mutex (`USAR_MUTEX 1`)**: cada línea sale completa y los LEDs se encienden de forma alternada.

```
[A] #1 AAAAAAAAAAAAAAAAAAAA
[B] #1 BBBBBBBBBBBBBBBBBBBB
```

## Estructura del repositorio

```
.
├── README.md
├── practica_FreeRTOS/
│   └── practica_FreeRTOS.ino
└── docs/
    ├── circuito.png     (diagrama de conexiones)
    └── reporte practica FreeRTOS.pdf      (reporte de la práctica)
```

## Limitaciones del Arduino Uno

- Solo hay **2 KB de RAM**: el número de tareas, el tamaño del stack y el uso de colas o semáforos deben administrarse con cuidado.
- El tick del planificador dura aproximadamente 15 ms, por lo que los tiempos de espera se redondean a múltiplos de ese valor.
- `Serial.print()` puede esperar si el búfer de transmisión (64 bytes) se llena, lo que también provoca cambios de tarea.
- La función `freeRam()` solo es confiable si se llama desde `setup()`, antes de que arranque el planificador.

## Autor

- Autor: Miguel Arenas Garita
