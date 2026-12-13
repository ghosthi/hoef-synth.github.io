#ifndef WEB_INTERFACE
#define WEB_INTERFACE

#include <WiFi.h>
#include <FS.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

// O IP padrão é 192.168.4.1
#include "pagina_html.h"

void web_setup();

bool web_loop();

// Copia os valores dos steps: 0 = desativado
//   int steps[8];
//   getSteps(steps);
void getSteps(int destino[8]);

// Retorna o valor do SEL_EXTRA (0 = desativado, ou 60 a 300)
//   int bpm = getBpm();
int getBpm();

#endif
