
#include <WiFi.h>
#include <FS.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

// O IP padrão é 192.168.4.1
#include "pagina_html.h"

const char *NOME_WIFI = "HOEF Synth ESP32";
const char *SENHA_WIFI = "hoefsynth";

int sel[8];
int selBpm = 60;

bool valoresMudaram = false;

WebServer servidor(80);
WebSocketsServer webSocket(81);

void enviaPagina() { servidor.send_P(200, "text/html; charset=utf-8", PAGINA_HTML); }
void naoEncontrado() { servidor.send(404, "text/plain", "Nao encontrado"); }

void processaMensagem(uint8_t cliente, String mensagem)
{
  if (mensagem == "PING")
  {
    webSocket.sendTXT(cliente, "PONG");
    return;
  }

  int posicaoIgual = mensagem.indexOf('=');
  if (posicaoIgual < 0)
    return;

  String nome = mensagem.substring(0, posicaoIgual);
  int valor = mensagem.substring(posicaoIgual + 1).toInt();

  if (nome == "BPM")
  {
    if (valor == 0 || (valor >= 60 && valor <= 300))
    {
      selBpm = valor;
      valoresMudaram = true;
    }
  }
  else
  {
    int numero = nome.toInt();
    
    if (numero >= 1 && numero <= 8 && valor >= 0 && valor <= 50)
    {
      sel[numero - 1] = valor;
      valoresMudaram = true;
    }
  }
}

void webEventHandler(uint8_t cliente, WStype_t tipo, uint8_t *dados, size_t tamanho)
{
  switch (tipo)
  {
  case WStype_CONNECTED:
    Serial.println("Navegador conectado");
    break;
  case WStype_DISCONNECTED:
    Serial.println("Navegador desconectado");
    break;
  case WStype_TEXT:
  {
    String mensagem = "";
    for (size_t i = 0; i < tamanho; i++)
      mensagem += (char)dados[i];
    processaMensagem(cliente, mensagem);
    break;
  }
  default:
    break;
  }
}

void web_setup()
{
  WiFi.mode(WIFI_AP);
  WiFi.softAP(NOME_WIFI, SENHA_WIFI);
  Serial.println(NOME_WIFI);
  Serial.println(WiFi.softAPIP());

  servidor.on("/", enviaPagina);
  servidor.onNotFound(naoEncontrado);
  servidor.begin();

  webSocket.begin();
  webSocket.onEvent(webEventHandler);
  webSocket.enableHeartbeat(15000, 3000, 2);
}

bool web_loop()
{
  servidor.handleClient();
  webSocket.loop();

  if (valoresMudaram)
  {
    valoresMudaram = false;
    return true;
  }

  return false;
}

// Copia os valores dos steps: 0 = desativado
//   int steps[8];
//   getSteps(steps);
void getSteps(int destino[8])
{
  for (int i = 0; i < 8; i++)
  {
    destino[i] = sel[i];
  }
  
}

// Retorna o valor do SEL_EXTRA (0 = desativado, ou 60 a 300)
//   int bpm = getBpm();
int getBpm()
{
  return max(selBpm, 60);
}