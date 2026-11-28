# cnfx-line-sensor-lib

Bibliothèque et firmware pour la carte CNFX Line Sensor 1. La carte lit dix
capteurs QRE1113 et envoie leurs valeurs brutes sur le bus CAN.

La bibliothèque et le firmware se trouvent dans le même dépôt. Le firmware est
dans `firmware/cnfx-line-sensor-1`, l’exemple côté contrôleur dans
`examples/esp32-line`.

## Structure

| Élément | Contenu |
| --- | --- |
| `include/cnfx_line_sensor/messages.h` | Messages CAN |
| `include/cnfx_line_sensor/line_sensor.h` | API cliente `LineSensor` |
| `firmware/cnfx-line-sensor-1` | Firmware STM32 de la carte |
| `firmware/cnfx-line-sensor-1/src/adc_sync.*` | PWM LED et acquisitions ADC synchronisées |
| `examples/esp32-line` | Exemple de lecture côté contrôleur |

## API cliente

```cpp
#include <cnfx_can/cnfx_can.h>
#include <cnfx_line_sensor/line_sensor.h>

using cnfx::can::CanController;
using cnfx::line::LineSensor;

CanController can;
LineSensor sensor(can, 2);

void setup() {
  can.begin(GPIO_NUM_47, GPIO_NUM_48);
  sensor.begin();
  sensor.configure(255, 1000, 50);
}

void loop() {
  can.poll();
  const cnfx::line::Reading& r = sensor.reading();
  // r.ls1 ... r.ls10
}
```

`Reading` contient les dix valeurs. Chaque `LineSensor` possède son propre
handler avec contexte, donc plusieurs instances peuvent coexister sur le même
`CanController`. La limite est le nombre de handlers du contrôleur, 32 par
défaut.

`configure(led_duty, modulation_hz, refresh_hz)` envoie la configuration à la
carte. Elle est stockée uniquement en RAM et revient aux valeurs par défaut au
redémarrage.

## Messages

Chaque valeur est la différence entre la mesure LED allumée et la mesure LED
éteinte, ramenée dans `0..4095` et envoyée dans sa propre trame. Il n’y a pas de
champ de séquence.

| Message | ID CAN | Contenu |
| --- | --- | --- |
| `t_raw` | 2 / 0 | nœud, numéro de capteur de 0 à 9, valeur de 0 à 4095 |
| `t_config` | 2 / 1 | nœud, duty LED, fréquence de modulation, fréquence de rafraîchissement |

À `50 Hz`, la carte envoie donc 500 trames par seconde.

## Firmware

Valeurs par défaut :

- duty LED `0`
- modulation `1000 Hz`
- rafraîchissement CAN `50 Hz`

Les LED restent éteintes tant que le contrôleur n’a pas envoyé de configuration.
La broche `/LED_PWM` est aussi tirée à GND par R19 sur la carte, donc le driver
LED est désactivé au reset.

Le PWM LED est généré par TIM1 sur PA8. Deux séquences ADC sont déclenchées par
le timer : ADC1 sur `TIM1_CC2` pendant la phase allumée, ADC2 sur `TIM1_CC1`
pendant la phase éteinte. Les deux ADC utilisent un DMA circulaire, et
`adc_sync_read()` renvoie `max(allumé - éteint, 0)`.

La fréquence de modulation est limitée à `100..1000 Hz`. Les phases allumée et
éteinte sont maintenues à au moins 80 µs pour laisser le temps aux conversions
ADC.

L’UART2 par défaut utilise PA2/PA3, qui sont `LS3` et `LS4` sur cette carte.

## Compilation

```sh
pio run -d firmware/cnfx-line-sensor-1
pio run -d examples/esp32-line
```

## Importation

```ini
lib_deps =
	https://github.com/Valrobotik/cnfx-can.git
	https://github.com/Valrobotik/cnfx-line-sensor-lib.git
```
