// padrao
#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <vector>
#include <FS.h>
#include <WebServer.h>
// instaladas
#include "TFT_eSPI.h"
#include "Adafruit_MCP4725.h"

// proprias
#include "dac.h"
#include "web_interface.h"

#include "config.h"

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
// shared data
int32_t steps[8] = {0};
int current_step = 0;
bool halfBeat = false;
bool updated = false;

volatile bool dacUpdate = false;
volatile bool output_flag = false;

// Handlers para referência das tarefas
TaskHandle_t entrada;
TaskHandle_t saida;

hw_timer_t *timer = NULL;

void outputClockGate()
{
  if (!output_flag || CLK_GATE_ENABLED == 0)
  {
    return;
  }
  if (!halfBeat)
  {
    dacUpdate = true;

    digitalWrite(PIN_CLOCK, HIGH);
    digitalWrite(PIN_GATE, steps[current_step] != 0 ? HIGH : LOW);

    halfBeat = true;
  }
  else
  {
    digitalWrite(PIN_CLOCK, LOW);
    digitalWrite(PIN_GATE, LOW);

    current_step = (current_step + 1) % 8;

    halfBeat = false;
  }

  output_flag = false;
}

void IRAM_ATTR outputFlag()
{
  output_flag = true;
}

void update_steps_value()
{
  int tmp[8];
  getSteps(tmp);
  portENTER_CRITICAL(&mux);
  memcpy(steps, tmp, sizeof(steps));
  portEXIT_CRITICAL(&mux);
}

// Código executado pelo Núcleo 1
void output_task(void *pvParameters)
{
  int bpm = getBpm();
  int loop_bpm = bpm;
  while (true)
  {
    if (getBpm() != 0)
    {
      loop_bpm = getBpm();
    }
    outputClockGate(); // atualiza dacUpdate quando output_flag == TRUE && halfBeat == FALSE
    if (dacUpdate)
    {
      dacUpdate = false;
      dac_output(steps[current_step] / 12.0f);
    }

    if (loop_bpm != bpm)
    {
      bpm = loop_bpm;

      uint64_t usPorBatida = 60000000ULL / bpm;
      uint64_t usPorMeioBeat = usPorBatida / 2;

      timerAlarm(timer, usPorMeioBeat, true, 0);
    }
    vTaskDelay(50 / portTICK_PERIOD_MS); // Pausa de 0,5 segundo
  }
}

// Código executado pelo Núcleo 0
void input_task(void *pvParameters)
{
  while (true)
  {
    updated = web_loop();
    if (updated)
    {
      update_steps_value();
    }
    vTaskDelay(10 / portTICK_PERIOD_MS); // Pausa de 0.5 segundo
  }
}

void setup()
{
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(I2C_CLOCK_FREQUENCY);

  dac_setup();
  web_setup();

  if (CLK_GATE_ENABLED == 1)
  {
    pinMode(PIN_CLOCK, OUTPUT);
    pinMode(PIN_GATE, OUTPUT);
    digitalWrite(PIN_CLOCK, LOW);
    digitalWrite(PIN_GATE, LOW);
  }

  Serial.print("SETUP DONE\n");

  timer = timerBegin(1000000);
  timerAttachInterrupt(timer, &outputFlag);
  uint64_t usPorBatida = 60000000ULL / getBpm();
  uint64_t usPorMeioBeat = usPorBatida / 2;

  timerAlarm(timer, usPorMeioBeat, true, 0);

  // Cria a tarefa fixada no Núcleo 0
  xTaskCreatePinnedToCore(
      input_task, // Função que implementa a tarefa //
      "input",    // Nome da tarefa //
      20000,      // Tamanho da pilha (stack size em bytes) //
      NULL,       // Parâmetro passado para a função //
      1,          // Prioridade da tarefa (0 é a menor) //
      &entrada,   // 3. CORRIGIDO: Passando o Handle da tarefa, não a função //
      0           // Núcleo onde a tarefa será executada (0) //
  );

  // Cria a tarefa fixada no Núcleo 1
  xTaskCreatePinnedToCore(
      output_task, // Função que implementa a tarefa //
      "output",    // Nome da tarefa //
      20000,       // Tamanho da pilha //
      NULL,        // Parâmetro passado para a função //
      1,           // Prioridade da tarefa //
      &saida,      // 3. CORRIGIDO: Passando o Handle da tarefa, não a função //
      1            // Núcleo onde a tarefa será executada (1) //
  );
}

// Como as tarefas acima rodam em loops infinitos próprios,
// a tarefa do loop() principal pode ser deletada para liberar memória.
void loop()
{
  vTaskDelete(NULL);
}